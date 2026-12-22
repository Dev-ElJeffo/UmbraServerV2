<?php
ob_start();
error_reporting(E_ALL);
ini_set('display_errors', 0);
ini_set('log_errors', 1);

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, GET, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

if (!function_exists('admin_decode_json_body')) {
    require_once __DIR__ . '/require_admin_auth.php';
}
$data = admin_decode_json_body();
if ($_SERVER['REQUEST_METHOD'] === 'GET') {
    $data['admin_username'] = $_GET['admin_username'] ?? $data['admin_username'] ?? null;
    $data['token'] = $_GET['token'] ?? $data['token'] ?? null;
    $data['zone_id'] = $_GET['zone_id'] ?? $data['zone_id'] ?? null;
}

require_once __DIR__ . '/require_admin_auth.php';
require_once __DIR__ . '/instance_admin_helpers.php';
requireAdminAuth($data);

$zoneFilter = isset($data['zone_id']) && $data['zone_id'] !== '' && $data['zone_id'] !== null
    ? (int)$data['zone_id']
    : null;

try {
    $pdo = getConnection();
    if (!$pdo) {
        ob_clean();
        http_response_code(500);
        echo json_encode(['success' => false, 'message' => 'Falha na conexão com MySQL']);
        ob_end_flush();
        exit;
    }

    // Etapa 4: molde de instância e portal (0 = mundo aberto / não é portal).
    $instCols = npc_instance_has_instance_columns($pdo)
        ? 'COALESCE(ni.instance_template_id, 0) AS instance_template_id,
           COALESCE(ni.portal_instance_template_id, 0) AS portal_instance_template_id'
        : '0 AS instance_template_id, 0 AS portal_instance_template_id';
    // Etapa 5: papel na dungeon ('' = inimigo comum).
    $instCols .= npc_instance_has_dungeon_role($pdo)
        ? ", COALESCE(ni.dungeon_role, '') AS dungeon_role"
        : ", '' AS dungeon_role";
    // Arena (etapa C): Mestre da Arena (abre a fila no cliente).
    $instCols .= npc_instance_has_arena_master($pdo)
        ? ', COALESCE(ni.is_arena_master, 0) AS is_arena_master'
        : ', 0 AS is_arena_master';
    // E5: grupo do pack ('' = sem pack).
    $instCols .= npc_instance_has_pack_group($pdo)
        ? ", COALESCE(ni.pack_group, '') AS pack_group"
        : ", '' AS pack_group";
    $sql = 'SELECT ni.npc_instance_id, ni.npc_template_id, nt.npc_name,
                   ni.zone_id, ni.pos_x, ni.pos_y, ni.pos_z, ni.yaw,
                   ni.current_health, ni.current_mana, ni.is_dead, ni.created_at, ' . $instCols . '
            FROM npc_instances ni
            JOIN npc_templates nt ON nt.npc_template_id = ni.npc_template_id';
    $params = [];
    if ($zoneFilter !== null && $zoneFilter > 0) {
        $sql .= ' WHERE ni.zone_id = :zone_id';
        $params[':zone_id'] = $zoneFilter;
    }
    $sql .= ' ORDER BY ni.npc_instance_id DESC';

    $stmt = $pdo->prepare($sql);
    $stmt->execute($params);
    $rows = $stmt->fetchAll(PDO::FETCH_ASSOC);

    ob_clean();
    echo json_encode([
        'success' => true,
        'message' => 'Instâncias NPC carregadas',
        'instances' => $rows,
        'total' => count($rows),
    ], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
} catch (Throwable $e) {
    error_log('[admin/list_npc_instances] ' . $e->getMessage());
    ob_clean();
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro ao listar instâncias'], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
}
