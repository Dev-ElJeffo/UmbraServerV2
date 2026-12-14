<?php
/**
 * GET|POST /api/arena/get_ranking.php — ranking da arena para o jogador (etapa C).
 * Entrada: token (JWT), mode (1|3|5, padrão 1), limit (1-100, padrão 50).
 * Resposta: season{season_id, name}, mode, top[{position, player_id, name, rating, wins, losses, draws}],
 *           me{position, rating, wins, losses, draws} (position 0 = sem partidas na temporada).
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: GET, POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/arena_bootstrap.php';
$data = arena_request_data();
$mode = (int)($data['mode'] ?? 1);
if (!in_array($mode, [1, 3, 5], true)) {
    $mode = 1;
}
$limit = (int)($data['limit'] ?? 50);
$limit = $limit <= 0 ? 50 : min(100, $limit);

try {
    $pdo = getConnection();
    $playerId = arena_require_player($pdo, $data);
    $season = arena_active_season($pdo);
    $empty = ['position' => 0, 'rating' => 0, 'wins' => 0, 'losses' => 0, 'draws' => 0];
    if ($season['season_id'] === 0) {
        echo json_encode(['success' => true, 'season' => $season, 'mode' => $mode, 'top' => [], 'me' => $empty],
            JSON_UNESCAPED_UNICODE);
        exit;
    }
    $stmt = $pdo->prepare(
        'SELECT r.player_id, p.character_name AS name, r.rating, r.wins, r.losses, r.draws
           FROM arena_ratings r
           LEFT JOIN players p ON p.id = r.player_id
          WHERE r.mode = :mode AND r.season_id = :season
          ORDER BY r.rating DESC, r.wins DESC, r.player_id ASC
          LIMIT ' . $limit
    );
    $stmt->execute([':mode' => $mode, ':season' => $season['season_id']]);
    $top = [];
    $pos = 0;
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $top[] = [
            'position' => ++$pos,
            'player_id' => (int)$r['player_id'],
            'name' => (string)($r['name'] ?? ''),
            'rating' => (int)$r['rating'],
            'wins' => (int)$r['wins'],
            'losses' => (int)$r['losses'],
            'draws' => (int)$r['draws'],
        ];
    }
    $me = $empty;
    $mine = $pdo->prepare(
        'SELECT rating, wins, losses, draws FROM arena_ratings WHERE player_id = :pid AND mode = :mode AND season_id = :season'
    );
    $mine->execute([':pid' => $playerId, ':mode' => $mode, ':season' => $season['season_id']]);
    $row = $mine->fetch(PDO::FETCH_ASSOC);
    if ($row) {
        // Posição = quantos estão acima (mesmo desempate do ORDER BY) + 1.
        $above = $pdo->prepare(
            'SELECT COUNT(*) FROM arena_ratings
              WHERE mode = :mode AND season_id = :season
                AND (rating > :r1 OR (rating = :r2 AND wins > :w1) OR (rating = :r3 AND wins = :w2 AND player_id < :pid))'
        );
        $above->execute([':mode' => $mode, ':season' => $season['season_id'], ':r1' => (int)$row['rating'],
            ':r2' => (int)$row['rating'], ':w1' => (int)$row['wins'], ':r3' => (int)$row['rating'],
            ':w2' => (int)$row['wins'], ':pid' => $playerId]);
        $me = [
            'position' => (int)$above->fetchColumn() + 1,
            'rating' => (int)$row['rating'],
            'wins' => (int)$row['wins'],
            'losses' => (int)$row['losses'],
            'draws' => (int)$row['draws'],
        ];
    }
    echo json_encode(['success' => true, 'season' => $season, 'mode' => $mode, 'top' => $top, 'me' => $me],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[arena/get_ranking] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
