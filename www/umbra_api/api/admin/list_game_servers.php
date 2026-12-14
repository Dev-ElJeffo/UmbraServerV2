<?php
/**
 * POST /api/admin/list_game_servers.php — canais (game_servers) para a aba Canais do Manager.
 * Fase 1 de docs_main/PLANO_CANAIS_WORLD.md. Aqui o CCU exato aparece (só admin).
 * Resposta: servers[{server_id, map_id, channel_no, public_url, internal_host, ws_port, admin_port, state, enabled,
 *           ccu, soft_cap, hard_cap, build_version, last_heartbeat, alive,
 *           level_path, arrival_x, arrival_y, arrival_z, arrival_yaw, is_arena_host}].
 * As colunas da viagem entre mapas (arena, etapa A) só vêm com add_game_servers_arena.sql;
 * sem a migration voltam vazias/zero e has_travel_columns = false.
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
    if (!$pdo->query("SHOW TABLES LIKE 'game_servers'")->fetch()) {
        echo json_encode(['success' => true, 'servers' => [],
            'message' => 'Tabela game_servers ausente (rode create_game_servers.sql)'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $hasTravel = (bool)$pdo->query("SHOW COLUMNS FROM game_servers LIKE 'is_arena_host'")->fetch();
    $travelCols = $hasTravel
        ? 'level_path, arrival_x, arrival_y, arrival_z, arrival_yaw, is_arena_host'
        : "'' AS level_path, 0 AS arrival_x, 0 AS arrival_y, 0 AS arrival_z, 0 AS arrival_yaw, 0 AS is_arena_host";
    $stmt = $pdo->query(
        "SELECT server_id, map_id, channel_no, public_url, internal_host, ws_port, admin_port, state, enabled,
                ccu, soft_cap, hard_cap, build_version, last_heartbeat,
                (state IN ('online', 'draining') AND last_heartbeat IS NOT NULL
                 AND last_heartbeat > NOW(3) - INTERVAL 15 SECOND) AS alive, {$travelCols}
           FROM game_servers
          ORDER BY map_id, channel_no"
    );
    $servers = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $servers[] = [
            'server_id' => (int)$r['server_id'],
            'map_id' => (int)$r['map_id'],
            'channel_no' => (int)$r['channel_no'],
            'public_url' => (string)$r['public_url'],
            'internal_host' => (string)$r['internal_host'],
            'ws_port' => (int)$r['ws_port'],
            'admin_port' => (int)$r['admin_port'],
            'state' => (string)$r['state'],
            'enabled' => (int)$r['enabled'],
            'ccu' => (int)$r['ccu'],
            'soft_cap' => (int)$r['soft_cap'],
            'hard_cap' => (int)$r['hard_cap'],
            'build_version' => (string)$r['build_version'],
            'last_heartbeat' => $r['last_heartbeat'] !== null ? (string)$r['last_heartbeat'] : '',
            'alive' => (int)$r['alive'],
            'level_path' => (string)$r['level_path'],
            'arrival_x' => (float)$r['arrival_x'],
            'arrival_y' => (float)$r['arrival_y'],
            'arrival_z' => (float)$r['arrival_z'],
            'arrival_yaw' => (float)$r['arrival_yaw'],
            'is_arena_host' => (int)$r['is_arena_host'],
        ];
    }
    echo json_encode(['success' => true, 'servers' => $servers, 'has_travel_columns' => $hasTravel],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_game_servers] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
