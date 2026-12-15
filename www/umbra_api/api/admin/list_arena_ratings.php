<?php
/**
 * POST /api/admin/list_arena_ratings.php — ranking da arena (etapa C, Manager → Arena → Ranking).
 * Body opcional: mode (1|3|5, padrão 1), season_id (padrão = temporada ativa), limit (1-500, padrão 100),
 * search (nome do personagem, parcial).
 * Resposta: has_table, season_id, ratings[{position, player_id, name, level, rating, wins, losses, draws,
 *           games, win_rate, updated_at}].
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
require_once __DIR__ . '/arena_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

$mode = (int)($data['mode'] ?? 1);
if (!in_array($mode, arena_modes(), true)) {
    $mode = 1;
}
$seasonId = (int)($data['season_id'] ?? 0);
$limit = (int)($data['limit'] ?? 100);
$limit = $limit <= 0 ? 100 : min(500, $limit);
$search = trim((string)($data['search'] ?? ''));
if (mb_strlen($search) > 32) {
    $search = mb_substr($search, 0, 32);
}

try {
    $pdo = getConnection();
    if (!arena_has_queue_tables($pdo)) {
        echo json_encode(['success' => true, 'has_table' => false, 'season_id' => 0, 'ratings' => []],
            JSON_UNESCAPED_UNICODE);
        exit;
    }
    if ($seasonId <= 0) {
        $seasonId = (int)$pdo->query(
            'SELECT season_id FROM arena_seasons WHERE is_active = 1 ORDER BY season_id DESC LIMIT 1'
        )->fetchColumn();
    }
    $where = 'r.mode = :mode AND r.season_id = :season';
    $params = [':mode' => $mode, ':season' => $seasonId];
    if ($search !== '') {
        $where .= ' AND p.character_name LIKE :search';
        $params[':search'] = '%' . addcslashes($search, '%_\\') . '%';
    }
    $stmt = $pdo->prepare(
        'SELECT r.player_id, p.character_name AS name, p.level, r.rating, r.wins, r.losses, r.draws, r.updated_at
           FROM arena_ratings r
           LEFT JOIN players p ON p.id = r.player_id
          WHERE ' . $where . '
          ORDER BY r.rating DESC, r.wins DESC, r.player_id ASC
          LIMIT ' . $limit
    );
    $stmt->execute($params);
    $out = [];
    $pos = 0;
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $wins = (int)$r['wins'];
        $losses = (int)$r['losses'];
        $draws = (int)$r['draws'];
        $games = $wins + $losses + $draws;
        $out[] = [
            'position' => ++$pos,
            'player_id' => (int)$r['player_id'],
            'name' => (string)($r['name'] ?? ''),
            'level' => (int)($r['level'] ?? 0),
            'rating' => (int)$r['rating'],
            'wins' => $wins,
            'losses' => $losses,
            'draws' => $draws,
            'games' => $games,
            'win_rate' => $games > 0 ? round($wins * 100.0 / $games, 1) : 0.0,
            'updated_at' => (string)$r['updated_at'],
        ];
    }
    echo json_encode(['success' => true, 'has_table' => true, 'season_id' => $seasonId, 'ratings' => $out],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_arena_ratings] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
