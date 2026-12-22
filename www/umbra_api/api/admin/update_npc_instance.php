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

$instanceId = (int)($data['npc_instance_id'] ?? 0);
if ($instanceId <= 0) {
    ob_clean();
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'npc_instance_id é obrigatório'], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
    exit;
}

$hasPos = array_key_exists('pos_x', $data) || array_key_exists('pos_y', $data)
    || array_key_exists('pos_z', $data) || array_key_exists('yaw', $data)
    || array_key_exists('zone_id', $data);
// Etapa 4: molde de instância e portal (0 = NULL).
$hasInstanceFields = array_key_exists('instance_template_id', $data)
    || array_key_exists('portal_instance_template_id', $data)
    || array_key_exists('dungeon_role', $data)
    || array_key_exists('is_arena_master', $data)
    || array_key_exists('pack_group', $data);
if (!$hasPos && !$hasInstanceFields) {
    ob_clean();
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Informe ao menos pos_x/pos_y/pos_z/yaw/zone_id'], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
    exit;
}

try {
    $pdo = getConnection();
    if (!$pdo) {
        ob_clean();
        http_response_code(500);
        echo json_encode(['success' => false, 'message' => 'Falha na conexão com MySQL'], JSON_UNESCAPED_UNICODE);
        ob_end_flush();
        exit;
    }

    $check = $pdo->prepare('SELECT npc_instance_id, zone_id, pos_x, pos_y, pos_z, yaw FROM npc_instances WHERE npc_instance_id = :id LIMIT 1');
    $check->execute([':id' => $instanceId]);
    $current = $check->fetch(PDO::FETCH_ASSOC);
    if (!$current) {
        ob_clean();
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Instância NPC não encontrada'], JSON_UNESCAPED_UNICODE);
        ob_end_flush();
        exit;
    }

    $zoneId = array_key_exists('zone_id', $data) ? (int)$data['zone_id'] : (int)$current['zone_id'];
    $x = array_key_exists('pos_x', $data) ? (float)$data['pos_x'] : (float)$current['pos_x'];
    $y = array_key_exists('pos_y', $data) ? (float)$data['pos_y'] : (float)$current['pos_y'];
    $z = array_key_exists('pos_z', $data) ? (float)$data['pos_z'] : (float)$current['pos_z'];
    $yaw = array_key_exists('yaw', $data) ? (float)$data['yaw'] : (float)$current['yaw'];

    // PDO com ATTR_EMULATE_PREPARES=false não permite reutilizar o mesmo named param.
    $stmt = $pdo->prepare(
        'UPDATE npc_instances
         SET zone_id = :zone_id, pos_x = :pos_x, pos_y = :pos_y, pos_z = :pos_z, yaw = :yaw,
             home_x = :home_x, home_y = :home_y, home_z = :home_z
         WHERE npc_instance_id = :id
         LIMIT 1'
    );
    $stmt->execute([
        ':zone_id' => $zoneId,
        ':pos_x' => $x,
        ':pos_y' => $y,
        ':pos_z' => $z,
        ':yaw' => $yaw,
        ':home_x' => $x,
        ':home_y' => $y,
        ':home_z' => $z,
        ':id' => $instanceId,
    ]);

    if ($hasInstanceFields && npc_instance_has_instance_columns($pdo)) {
        $instSets = [];
        $instParams = [':id' => $instanceId];
        if (array_key_exists('instance_template_id', $data)) {
            $instSets[] = 'instance_template_id = :inst';
            $instParams[':inst'] = npc_instance_template_ref($data['instance_template_id']);
        }
        if (array_key_exists('portal_instance_template_id', $data)) {
            $instSets[] = 'portal_instance_template_id = :portal';
            $instParams[':portal'] = npc_instance_template_ref($data['portal_instance_template_id']);
        }
        // Etapa 5: papel na dungeon (NULL = inimigo comum).
        if (array_key_exists('dungeon_role', $data) && npc_instance_has_dungeon_role($pdo)) {
            try {
                $instParams[':role'] = npc_instance_dungeon_role($data['dungeon_role']);
            } catch (InvalidArgumentException $e) {
                ob_clean();
                http_response_code(400);
                echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
                ob_end_flush();
                exit;
            }
            $instSets[] = 'dungeon_role = :role';
        }
        if ($instSets) {
            $pdo->prepare('UPDATE npc_instances SET ' . implode(', ', $instSets) . ' WHERE npc_instance_id = :id LIMIT 1')
                ->execute($instParams);
        }
    }

    // E5: grupo do pack ('' = sem pack). Depois: reload_npcs / reload_instances.
    if (array_key_exists('pack_group', $data) && npc_instance_has_pack_group($pdo)) {
        try {
            $pack = npc_instance_pack_group($data['pack_group']);
        } catch (InvalidArgumentException $e) {
            ob_clean();
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
            ob_end_flush();
            exit;
        }
        $pdo->prepare('UPDATE npc_instances SET pack_group = :pack WHERE npc_instance_id = :id LIMIT 1')
            ->execute([':pack' => $pack, ':id' => $instanceId]);
    }

    // Arena (etapa C): Mestre da Arena (0/1). Depois: reload_npcs para o cliente ver o NPC de novo.
    if (array_key_exists('is_arena_master', $data) && npc_instance_has_arena_master($pdo)) {
        $pdo->prepare('UPDATE npc_instances SET is_arena_master = :am WHERE npc_instance_id = :id LIMIT 1')
            ->execute([':am' => ((int)$data['is_arena_master']) !== 0 ? 1 : 0, ':id' => $instanceId]);
    }

    ob_clean();
    echo json_encode([
        'success' => true,
        'message' => 'Posição da instância atualizada',
        'npc_instance_id' => $instanceId,
        'zone_id' => $zoneId,
        'pos_x' => $x,
        'pos_y' => $y,
        'pos_z' => $z,
        'yaw' => $yaw,
    ], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
} catch (Throwable $e) {
    error_log('[admin/update_npc_instance] ' . $e->getMessage());
    ob_clean();
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro ao atualizar'], JSON_UNESCAPED_UNICODE);
    ob_end_flush();
}
