<?php
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');
if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Method Not Allowed']);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
try {
    $data = json_decode(file_get_contents('php://input'), true) ?? [];
    // A9 (auditoria 2026-12-09): só token do Manager (escopo umbra_manager), com papel e auditoria.
    require_once __DIR__ . '/../admin/require_admin_auth.php';
    requireAdminAuth($data, ['super', 'content']);
    $templateId = (int)($data['npc_template_id'] ?? 0);
    if ($templateId <= 0) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => 'npc_template_id é obrigatório']);
        exit;
    }
    $allowed = [
        'npc_name', 'level', 'max_health', 'max_mana',
        'strength', 'dexterity', 'vitality', 'intelligence', 'luck',
        'physical_attack', 'magic_attack', 'physical_defense', 'magic_defense',
        'accuracy', 'dodge', 'critical', 'critical_resistance',
        'double_attack_rate', 'double_attack_resistance',
        'skeletal_mesh_path', 'anim_blueprint_path', 'anim_states_json', 'mesh_scale', 'is_editable',
        'right_hand_mesh_path', 'left_hand_mesh_path',
        'right_hand_rel_x', 'right_hand_rel_y', 'right_hand_rel_z',
        'right_hand_rel_pitch', 'right_hand_rel_yaw', 'right_hand_rel_roll', 'right_hand_rel_scale',
        'left_hand_rel_x', 'left_hand_rel_y', 'left_hand_rel_z',
        'left_hand_rel_pitch', 'left_hand_rel_yaw', 'left_hand_rel_roll', 'left_hand_rel_scale',
        'kill_exp',
    ];
    $sets = [];
    $params = [':id' => $templateId];
    foreach ($allowed as $field) {
        if (array_key_exists($field, $data)) {
            $key = ':' . $field;
            $sets[] = "$field = $key";
            $params[$key] = $data[$field];
        }
    }
    if (empty($sets)) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => 'Nenhum campo para atualizar']);
        exit;
    }
    $pdo = getConnection();
    $sql = "UPDATE npc_templates SET " . implode(', ', $sets) . " WHERE npc_template_id = :id";
    $stmt = $pdo->prepare($sql);
    $stmt->execute($params);
    auditAdminWrite('update_npc_template', 'npc_template_id=' . $templateId, 'npc_templates', $templateId, $params);
    echo json_encode([
        'success' => true,
        'message' => 'Template NPC atualizado',
        'data' => ['npc_template_id' => $templateId],
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[update_npc_template] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno']);
}