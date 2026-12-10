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
    $zoneId = (int)($data['zone_id'] ?? 1);
    $x = (float)($data['pos_x'] ?? 0);
    $y = (float)($data['pos_y'] ?? 0);
    $z = (float)($data['pos_z'] ?? 200);
    $yaw = (float)($data['yaw'] ?? 0);
    if ($templateId <= 0) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => 'npc_template_id é obrigatório']);
        exit;
    }
    $pdo = getConnection();
    $stmtTpl = $pdo->prepare("SELECT max_health, max_mana FROM npc_templates WHERE npc_template_id = :id LIMIT 1");
    $stmtTpl->execute([':id' => $templateId]);
    $tpl = $stmtTpl->fetch(PDO::FETCH_ASSOC);
    if (!$tpl) {
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Template NPC não encontrado']);
        exit;
    }
    // PDO com ATTR_EMULATE_PREPARES=false não permite reutilizar o mesmo named param.
    $stmt = $pdo->prepare(
        "INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead)
         VALUES (:template_id, :zone_id, :pos_x, :pos_y, :pos_z, :yaw, :home_x, :home_y, :home_z, :hp, :mp, 0)"
    );
    $stmt->execute([
        ':template_id' => $templateId,
        ':zone_id' => $zoneId,
        ':pos_x' => $x,
        ':pos_y' => $y,
        ':pos_z' => $z,
        ':yaw' => $yaw,
        ':home_x' => $x,
        ':home_y' => $y,
        ':home_z' => $z,
        ':hp' => (int)$tpl['max_health'],
        ':mp' => (int)$tpl['max_mana'],
    ]);
    $newInstanceId = (int)$pdo->lastInsertId();
    auditAdminWrite('spawn_npc', "template={$templateId} zone={$zoneId}", 'npc_instances', $newInstanceId, null);
    echo json_encode([
        'success' => true,
        'message' => 'NPC spawnado com sucesso',
        'data' => [
            'npc_instance_id' => $newInstanceId,
            'npc_template_id' => $templateId,
            'zone_id' => $zoneId,
        ],
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[spawn_npc] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno']);
}