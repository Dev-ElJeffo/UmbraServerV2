<?php
ob_start();
error_reporting(E_ALL);
ini_set('display_errors', 0);
ini_set('log_errors', 1);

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
    ob_clean();
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Method Not Allowed']);
    ob_end_flush();
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
require_once __DIR__ . '/instance_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

$templateId = (int)($data['npc_template_id'] ?? 0);
$zoneId = (int)($data['zone_id'] ?? 1);
$x = (float)($data['pos_x'] ?? 0);
$y = (float)($data['pos_y'] ?? 0);
$z = (float)($data['pos_z'] ?? 200);
$yaw = (float)($data['yaw'] ?? 0);

if ($templateId <= 0) {
    ob_clean();
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'npc_template_id é obrigatório']);
    ob_end_flush();
    exit;
}

try {
    $pdo = getConnection();
    if (!$pdo) {
        ob_clean();
        http_response_code(500);
        echo json_encode(['success' => false, 'message' => 'Falha na conexão com MySQL (getConnection retornou null)']);
        ob_end_flush();
        exit;
    }

    $stmtTpl = $pdo->prepare('SELECT max_health, max_mana FROM npc_templates WHERE npc_template_id = :id LIMIT 1');
    $stmtTpl->execute([':id' => $templateId]);
    $tpl = $stmtTpl->fetch(PDO::FETCH_ASSOC);
    if (!$tpl) {
        ob_clean();
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Template NPC não encontrado']);
        ob_end_flush();
        exit;
    }

    // PDO com ATTR_EMULATE_PREPARES=false não permite reutilizar o mesmo named param.
    $stmt = $pdo->prepare(
        'INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead)
         VALUES (:template_id, :zone_id, :pos_x, :pos_y, :pos_z, :yaw, :home_x, :home_y, :home_z, :hp, :mp, 0)'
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

    $instanceId = (int)$pdo->lastInsertId();
    if ($instanceId <= 0) {
        ob_clean();
        http_response_code(500);
        echo json_encode(['success' => false, 'message' => 'INSERT em npc_instances não retornou ID']);
        ob_end_flush();
        exit;
    }

    // Etapa 4: NPC do molde de instância (posição LOCAL do level) e/ou NPC portal.
    $instanceTemplateRef = npc_instance_template_ref($data['instance_template_id'] ?? 0);
    $portalTemplateRef = npc_instance_template_ref($data['portal_instance_template_id'] ?? 0);
    if (($instanceTemplateRef !== null || $portalTemplateRef !== null) && npc_instance_has_instance_columns($pdo)) {
        $pdo->prepare(
            'UPDATE npc_instances SET instance_template_id = :inst, portal_instance_template_id = :portal
             WHERE npc_instance_id = :id LIMIT 1'
        )->execute([':inst' => $instanceTemplateRef, ':portal' => $portalTemplateRef, ':id' => $instanceId]);
    }
    // Etapa 5: papel na dungeon (só NPC de molde).
    if ($instanceTemplateRef !== null && array_key_exists('dungeon_role', $data) && npc_instance_has_dungeon_role($pdo)) {
        try {
            $role = npc_instance_dungeon_role($data['dungeon_role']);
        } catch (InvalidArgumentException $e) {
            $role = null;
        }
        $pdo->prepare('UPDATE npc_instances SET dungeon_role = :role WHERE npc_instance_id = :id LIMIT 1')
            ->execute([':role' => $role, ':id' => $instanceId]);
    }

    // E5: grupo do pack (mobs do mesmo grupo entram juntos na luta).
    if (array_key_exists('pack_group', $data) && npc_instance_has_pack_group($pdo)) {
        try {
            $pack = npc_instance_pack_group($data['pack_group']);
        } catch (InvalidArgumentException $e) {
            $pack = null;
        }
        $pdo->prepare('UPDATE npc_instances SET pack_group = :pack WHERE npc_instance_id = :id LIMIT 1')
            ->execute([':pack' => $pack, ':id' => $instanceId]);
    }

    // Arena (etapa C): Mestre da Arena (só mundo aberto).
    $arenaMaster = $instanceTemplateRef === null && ((int)($data['is_arena_master'] ?? 0)) !== 0 ? 1 : 0;
    if ($arenaMaster === 1 && npc_instance_has_arena_master($pdo)) {
        $pdo->prepare('UPDATE npc_instances SET is_arena_master = 1 WHERE npc_instance_id = :id LIMIT 1')
            ->execute([':id' => $instanceId]);
    }

    ob_clean();
    echo json_encode([
        'success' => true,
        'message' => 'NPC spawnado com sucesso',
        'npc_instance_id' => $instanceId,
        'npc_template_id' => $templateId,
        'zone_id' => $zoneId,
        'pos_x' => $x,
        'pos_y' => $y,
        'pos_z' => $z,
        'yaw' => $yaw,
        'instance_template_id' => $instanceTemplateRef ?? 0,
        'portal_instance_template_id' => $portalTemplateRef ?? 0,
        'is_arena_master' => $arenaMaster,
    ], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
} catch (Throwable $e) {
    error_log('[admin/spawn_npc] ' . $e->getMessage());
    ob_clean();
    http_response_code(500);
    echo json_encode([
        'success' => false,
        'message' => 'Erro ao spawnar NPC',
    ], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
}
