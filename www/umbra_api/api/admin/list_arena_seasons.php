<?php
/**
 * POST /api/admin/list_arena_seasons.php — temporadas da arena (etapa C, Manager → Arena → Ranking).
 * Resposta: has_table, seasons[{season_id, name, starts_at, ends_at, is_active, soft_reset_percent, players}]
 * (mais nova primeiro; players = personagens com rating na temporada, todos os modos).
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

try {
    $pdo = getConnection();
    if (!arena_has_queue_tables($pdo)) {
        echo json_encode(['success' => true, 'has_table' => false, 'seasons' => []], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $stmt = $pdo->query(
        'SELECT s.season_id, s.name, s.starts_at, s.ends_at, s.is_active, s.soft_reset_percent,
                (SELECT COUNT(DISTINCT r.player_id) FROM arena_ratings r WHERE r.season_id = s.season_id) AS players
           FROM arena_seasons s
          ORDER BY s.season_id DESC
          LIMIT 100'
    );
    $out = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $out[] = [
            'season_id' => (int)$r['season_id'],
            'name' => (string)$r['name'],
            'starts_at' => (string)$r['starts_at'],
            'ends_at' => $r['ends_at'] === null ? '' : (string)$r['ends_at'],
            'is_active' => (int)$r['is_active'],
            'soft_reset_percent' => (int)$r['soft_reset_percent'],
            'players' => (int)$r['players'],
        ];
    }
    echo json_encode(['success' => true, 'has_table' => true, 'seasons' => $out], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_arena_seasons] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
