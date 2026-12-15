<?php
/**
 * POST /api/admin/list_arena_wagers.php — auditoria da aposta e da bilheteria (etapa E, Manager → Arena → Apostas).
 * Body opcional: limit (1-500, padrão 100), match_id, player_id, kind ('wager' | 'ticket' | '' = os dois).
 * Resposta: has_wagers, has_tickets, rows[{kind, match_id, player_id, name, team, amount, payout, state,
 *           match_status, mode, created_at, settled_at}] (mais recentes primeiro).
 * kind = wager: aposta (amount = apostado, payout = o que voltou: prêmio ou devolução).
 * kind = ticket: ingresso (amount = preço; team = 0; payout = preço se devolvido).
 * Só leitura: o acerto é feito pela zone (servidor de arena), uma vez por partida.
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

$limit = (int)($data['limit'] ?? 100);
$limit = $limit <= 0 ? 100 : min(500, $limit);
$matchId = (int)($data['match_id'] ?? 0);
$playerId = (int)($data['player_id'] ?? 0);
$kind = strtolower(trim((string)($data['kind'] ?? '')));
if (!in_array($kind, ['', 'wager', 'ticket'], true)) {
    $kind = '';
}

try {
    $pdo = getConnection();
    $hasWagers = (bool)$pdo->query("SHOW TABLES LIKE 'arena_wagers'")->fetch();
    $hasTickets = (bool)$pdo->query("SHOW TABLES LIKE 'arena_tickets'")->fetch();
    $parts = [];
    $params = [];
    $filter = function (string $alias, string $suffix) use ($matchId, $playerId, &$params): string {
        $where = [];
        if ($matchId > 0) {
            $where[] = "{$alias}.match_id = :mid{$suffix}";
            $params[":mid{$suffix}"] = $matchId;
        }
        if ($playerId > 0) {
            $where[] = "{$alias}.player_id = :pid{$suffix}";
            $params[":pid{$suffix}"] = $playerId;
        }
        return empty($where) ? '' : ' WHERE ' . implode(' AND ', $where);
    };
    if ($hasWagers && $kind !== 'ticket') {
        $parts[] = "SELECT 'wager' AS kind, w.match_id, w.player_id, COALESCE(p.character_name, '') AS name, w.team,
                           w.amount, w.payout, w.state, COALESCE(m.status, '') AS match_status, COALESCE(m.mode, 0) AS mode,
                           w.created_at, w.settled_at
                      FROM arena_wagers w
                      LEFT JOIN players p ON p.id = w.player_id
                      LEFT JOIN arena_matches m ON m.match_id = w.match_id" . $filter('w', 'w');
    }
    if ($hasTickets && $kind !== 'wager') {
        $parts[] = "SELECT 'ticket' AS kind, t.match_id, t.player_id, COALESCE(p.character_name, '') AS name, 0 AS team,
                           t.price AS amount, IF(t.state = 'refunded', t.price, 0) AS payout, t.state,
                           COALESCE(m.status, '') AS match_status, COALESCE(m.mode, 0) AS mode,
                           t.created_at, t.settled_at
                      FROM arena_tickets t
                      LEFT JOIN players p ON p.id = t.player_id
                      LEFT JOIN arena_matches m ON m.match_id = t.match_id" . $filter('t', 't');
    }
    $rows = [];
    if (!empty($parts)) {
        $stmt = $pdo->prepare('SELECT x.kind, x.match_id, x.player_id, x.name, x.team, x.amount, x.payout, x.state,
                                      x.match_status, x.mode, x.created_at, x.settled_at
                                 FROM (' . implode(' UNION ALL ', $parts) . ') x
                                ORDER BY x.created_at DESC, x.match_id DESC LIMIT ' . $limit);
        $stmt->execute($params);
        $rows = $stmt->fetchAll(PDO::FETCH_ASSOC);
        foreach ($rows as &$r) {
            foreach (['match_id', 'player_id', 'team', 'amount', 'payout', 'mode'] as $k) {
                $r[$k] = (int)$r[$k];
            }
            $r['settled_at'] = (string)($r['settled_at'] ?? '');
        }
        unset($r);
    }
    echo json_encode(['success' => true, 'has_wagers' => $hasWagers, 'has_tickets' => $hasTickets, 'rows' => $rows],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_arena_wagers] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
