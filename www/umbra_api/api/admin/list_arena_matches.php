<?php
/**
 * POST /api/admin/list_arena_matches.php — histórico de partidas da arena (etapa B, Manager → Arena → Partidas).
 * Body opcional: limit (1-200, padrão 50), mode (1|3|5), player_id.
 * Resposta: matches[{match_id, mode, win_mode, instance_template_id, map_code, status, is_test, winner_team,
 *           end_reason, score_a, score_b, created_at, ended_at, duration_seconds,
 *           players[{player_id, name, team, is_bot, kills, deaths, assists, damage_done, healing_done, result}]}].
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

$limit = (int)($data['limit'] ?? 50);
$limit = $limit <= 0 ? 50 : min(200, $limit);
$mode = (int)($data['mode'] ?? 0);
$playerId = (int)($data['player_id'] ?? 0);

try {
    $pdo = getConnection();
    if (!$pdo->query("SHOW TABLES LIKE 'arena_matches'")->fetch()) {
        echo json_encode(['success' => true, 'has_table' => false, 'matches' => []], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $where = [];
    $params = [];
    if (in_array($mode, [1, 3, 5], true)) {
        $where[] = 'm.mode = :mode';
        $params[':mode'] = $mode;
    }
    if ($playerId > 0) {
        $where[] = 'EXISTS (SELECT 1 FROM arena_match_players x WHERE x.match_id = m.match_id AND x.player_id = :pid)';
        $params[':pid'] = $playerId;
    }
    $sql = 'SELECT m.match_id, m.mode, m.win_mode, m.instance_template_id, t.code AS map_code, m.status, m.is_test,
                   m.winner_team, m.end_reason, m.score_a, m.score_b, m.created_at, m.ended_at, m.duration_seconds
              FROM arena_matches m
              LEFT JOIN instance_templates t ON t.instance_template_id = m.instance_template_id'
        . (empty($where) ? '' : ' WHERE ' . implode(' AND ', $where))
        . ' ORDER BY m.match_id DESC LIMIT ' . $limit;
    $stmt = $pdo->prepare($sql);
    $stmt->execute($params);
    $matches = $stmt->fetchAll(PDO::FETCH_ASSOC);

    $byId = [];
    foreach ($matches as &$m) {
        foreach (['match_id', 'mode', 'instance_template_id', 'is_test', 'winner_team', 'end_reason', 'score_a',
                  'score_b', 'duration_seconds'] as $k) {
            $m[$k] = (int)$m[$k];
        }
        $m['map_code'] = (string)($m['map_code'] ?? '');
        $m['players'] = [];
        $byId[$m['match_id']] = &$m;
    }
    unset($m);

    if (!empty($byId)) {
        $ids = array_keys($byId);
        $in = implode(',', array_fill(0, count($ids), '?'));
        $ps = $pdo->prepare(
            "SELECT mp.match_id, mp.player_id, p.character_name AS name, mp.team, mp.is_bot, mp.kills, mp.deaths, mp.assists,
                    mp.damage_done, mp.healing_done, mp.result
               FROM arena_match_players mp
               LEFT JOIN players p ON p.id = mp.player_id
              WHERE mp.match_id IN ({$in})
              ORDER BY mp.match_id, mp.team, mp.player_id"
        );
        $ps->execute($ids);
        foreach ($ps->fetchAll(PDO::FETCH_ASSOC) as $r) {
            $mid = (int)$r['match_id'];
            if (!isset($byId[$mid])) {
                continue;
            }
            $byId[$mid]['players'][] = [
                'player_id' => (int)$r['player_id'],
                'name' => (string)($r['name'] ?? ''),
                'team' => (int)$r['team'],
                'is_bot' => (int)$r['is_bot'],
                'kills' => (int)$r['kills'],
                'deaths' => (int)$r['deaths'],
                'assists' => (int)$r['assists'],
                'damage_done' => (int)$r['damage_done'],
                'healing_done' => (int)$r['healing_done'],
                'result' => (string)$r['result'],
            ];
        }
    }
    echo json_encode(['success' => true, 'has_table' => true, 'matches' => $matches], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_arena_matches] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
