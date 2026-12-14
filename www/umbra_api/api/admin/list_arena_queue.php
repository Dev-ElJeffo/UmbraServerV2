<?php
/**
 * POST /api/admin/list_arena_queue.php — fila da arena agora (etapa C, Manager → Arena → Partidas).
 * Resposta: has_table, queue[{queue_id, mode, leader_id, leader_name, member_count, avg_rating, wager, state,
 *           match_id, waited_seconds, members[{player_id, name, rating, origin_server_id}]}],
 *           penalties[{player_id, name, seconds_left}].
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

try {
    $pdo = getConnection();
    if (!$pdo->query("SHOW TABLES LIKE 'arena_queue'")->fetch()) {
        echo json_encode(['success' => true, 'has_table' => false, 'queue' => [], 'penalties' => []],
            JSON_UNESCAPED_UNICODE);
        exit;
    }
    $stmt = $pdo->query(
        'SELECT q.queue_id, q.mode, q.leader_id, p.character_name AS leader_name, q.member_count, q.avg_rating,
                q.wager, q.state, q.match_id, TIMESTAMPDIFF(SECOND, q.created_at, NOW(3)) AS waited_seconds
           FROM arena_queue q
           LEFT JOIN players p ON p.id = q.leader_id
          ORDER BY q.mode, q.created_at
          LIMIT 500'
    );
    $queue = [];
    $byId = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $qid = (int)$r['queue_id'];
        $queue[] = [
            'queue_id' => $qid,
            'mode' => (int)$r['mode'],
            'leader_id' => (int)$r['leader_id'],
            'leader_name' => (string)($r['leader_name'] ?? ''),
            'member_count' => (int)$r['member_count'],
            'avg_rating' => (int)$r['avg_rating'],
            'wager' => (int)$r['wager'],
            'state' => (string)$r['state'],
            'match_id' => (int)$r['match_id'],
            'waited_seconds' => max(0, (int)$r['waited_seconds']),
            'members' => [],
        ];
        $byId[$qid] = count($queue) - 1;
    }
    if (!empty($byId)) {
        $ids = array_keys($byId);
        $in = implode(',', array_fill(0, count($ids), '?'));
        $ps = $pdo->prepare(
            "SELECT qp.queue_id, qp.player_id, p.character_name AS name, qp.rating, qp.origin_server_id
               FROM arena_queue_players qp
               LEFT JOIN players p ON p.id = qp.player_id
              WHERE qp.queue_id IN ({$in})
              ORDER BY qp.queue_id, qp.player_id"
        );
        $ps->execute($ids);
        foreach ($ps->fetchAll(PDO::FETCH_ASSOC) as $r) {
            $idx = $byId[(int)$r['queue_id']] ?? null;
            if ($idx === null) {
                continue;
            }
            $queue[$idx]['members'][] = [
                'player_id' => (int)$r['player_id'],
                'name' => (string)($r['name'] ?? ''),
                'rating' => (int)$r['rating'],
                'origin_server_id' => (int)$r['origin_server_id'],
            ];
        }
    }
    $penalties = [];
    if ($pdo->query("SHOW TABLES LIKE 'arena_queue_penalties'")->fetch()) {
        $pen = $pdo->query(
            'SELECT x.player_id, p.character_name AS name, TIMESTAMPDIFF(SECOND, NOW(), x.until_at) AS seconds_left
               FROM arena_queue_penalties x
               LEFT JOIN players p ON p.id = x.player_id
              WHERE x.until_at > NOW()
              ORDER BY x.until_at DESC
              LIMIT 200'
        );
        foreach ($pen->fetchAll(PDO::FETCH_ASSOC) as $r) {
            $penalties[] = [
                'player_id' => (int)$r['player_id'],
                'name' => (string)($r['name'] ?? ''),
                'seconds_left' => max(0, (int)$r['seconds_left']),
            ];
        }
    }
    echo json_encode(['success' => true, 'has_table' => true, 'queue' => $queue, 'penalties' => $penalties],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_arena_queue] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
