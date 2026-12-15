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

require_once __DIR__ . '/require_admin_auth.php';
$data = admin_decode_json_body();
require_once __DIR__ . '/../../helpers/item_visual_helper.php';
require_once __DIR__ . '/../../helpers/item_weapon_class_helper.php';
requireAdminAuth($data);

$itemId = (int)($data['item_id'] ?? 0);
if ($itemId <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'item_id é obrigatório'], JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();

    $stmt = $pdo->prepare('SELECT item_id FROM item_templates WHERE item_id = :id LIMIT 1');
    $stmt->execute([':id' => $itemId]);
    if (!$stmt->fetch(PDO::FETCH_ASSOC)) {
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Item não encontrado'], JSON_UNESCAPED_UNICODE);
        exit;
    }

    $validItemTypes = ['weapon', 'armor', 'consumable', 'material', 'quest', 'misc'];
    $validRarities = ['common', 'uncommon', 'rare', 'epic', 'legendary'];
    $validEquipmentSlots = ['none', 'head', 'chest', 'legs', 'feet', 'hands', 'main_hand', 'off_hand', 'ring', 'amulet', 'necklace', 'earring', 'bracelet', 'mount', 'belt'];
    $validItemCategories = ['equipment', 'consumable', 'material', 'upgrade', 'quest', 'misc'];

    $sets = [];
    $params = [':item_id' => $itemId];

    $fieldMap = [
        'item_name' => 'item_name',
        'item_description' => 'item_description',
        'item_type' => 'item_type',
        'item_subtype' => 'item_subtype',
        'icon_path' => 'icon_path',
        'skeletal_mesh_path' => 'skeletal_mesh_path',
        'max_stack_size' => 'max_stack_size',
        'equipment_slot' => 'equipment_slot',
        'required_level' => 'required_level',
        'rarity' => 'rarity',
        'value' => 'value',
        'weight' => 'weight',
        'use_cooldown_ms' => 'use_cooldown_ms',
        'can_be_refined' => 'can_be_refined',
        'tradeable' => 'tradeable',
        'item_category' => 'item_category',
    ];

    foreach ($fieldMap as $payloadField => $dbField) {
        if (!array_key_exists($payloadField, $data)) {
            continue;
        }

        $value = $data[$payloadField];
        if ($payloadField === 'item_type' && !in_array($value, $validItemTypes, true)) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'item_type inválido'], JSON_UNESCAPED_UNICODE);
            exit;
        }
        if ($payloadField === 'rarity' && !in_array($value, $validRarities, true)) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'rarity inválido'], JSON_UNESCAPED_UNICODE);
            exit;
        }
        if ($payloadField === 'equipment_slot' && !in_array($value, $validEquipmentSlots, true)) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'equipment_slot inválido'], JSON_UNESCAPED_UNICODE);
            exit;
        }
        if ($payloadField === 'item_category' && !in_array($value, $validItemCategories, true)) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'item_category inválido'], JSON_UNESCAPED_UNICODE);
            exit;
        }

        if (in_array($payloadField, ['max_stack_size', 'required_level', 'value', 'use_cooldown_ms'], true)) {
            $value = max(0, (int)$value);
        } elseif ($payloadField === 'weight') {
            $value = max(0, (float)$value);
        } elseif (in_array($payloadField, ['can_be_refined', 'tradeable'], true)) {
            $value = $value ? 1 : 0;
        } elseif ($payloadField === 'item_name') {
            $value = trim((string)$value);
        } elseif (is_string($value)) {
            $value = trim($value);
        }

        $param = ':' . $payloadField;
        $sets[] = "{$dbField} = {$param}";
        $params[$param] = $value;
    }

    if (array_key_exists('stats', $data)) {
        require_once __DIR__ . '/item_schema_helpers.php';
        try {
            $statsClean = item_canonicalize_stats($data['stats']);
        } catch (InvalidArgumentException $e) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
            exit;
        }

        $sets[] = 'stats_json = :stats_json';
        $params[':stats_json'] = $statsClean !== []
            ? json_encode($statsClean, JSON_UNESCAPED_UNICODE)
            : null;
    }

    if (array_key_exists('visual_meshes_json', $data) && item_templates_has_visual_meshes_json($pdo)) {
        $visualValidation = validate_item_visual_meshes_for_storage($data['visual_meshes_json']);
        if (!$visualValidation['ok']) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => $visualValidation['error'] ?? 'visual_meshes_json inválido'], JSON_UNESCAPED_UNICODE);
            exit;
        }
        $sets[] = 'visual_meshes_json = :visual_meshes_json';
        $params[':visual_meshes_json'] = $visualValidation['json'];
    }

    if (array_key_exists('allowed_class_ids', $data) && item_templates_has_allowed_class_ids($pdo)) {
        $allowedNorm = normalize_allowed_class_ids_for_storage($data['allowed_class_ids']);
        if (!$allowedNorm['ok']) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => $allowedNorm['error'] ?? 'allowed_class_ids inválido'], JSON_UNESCAPED_UNICODE);
            exit;
        }
        $sets[] = 'allowed_class_ids = :allowed_class_ids';
        $params[':allowed_class_ids'] = $allowedNorm['json'];
    }

    if (empty($sets)) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => 'Nenhum campo para atualizar'], JSON_UNESCAPED_UNICODE);
        exit;
    }

    $sql = 'UPDATE item_templates SET ' . implode(', ', $sets) . ' WHERE item_id = :item_id';
    $upd = $pdo->prepare($sql);
    $upd->execute($params);

    // O refino grava o bônus calculado sobre os stats base do momento (refine_item.php). Se os stats
    // do modelo mudaram, recalcula o bônus dos itens já refinados com a mesma fórmula, para o ajuste
    // feito aqui valer de fato (ex.: movement das peças +12 continuava com o valor antigo).
    $refinedUpdated = 0;
    if (array_key_exists('stats', $data)) {
        $baseStats = isset($statsClean) && is_array($statsClean) ? $statsClean : [];
        $mulStmt = $pdo->prepare('SELECT refinement_level, stat_bonus_multiplier FROM refinement_config');
        $mulStmt->execute();
        $multipliers = [];
        foreach ($mulStmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
            $multipliers[(int)$row['refinement_level']] = (float)$row['stat_bonus_multiplier'];
        }
        $invStmt = $pdo->prepare(
            'SELECT inventory_id, refinement_level FROM player_inventory '
            . 'WHERE item_template_id = :item_id AND refinement_level > 0'
        );
        $invStmt->execute([':item_id' => $itemId]);
        $bonusUpd = $pdo->prepare(
            'UPDATE player_inventory SET refinement_bonus_stats = :bonus WHERE inventory_id = :inventory_id'
        );
        foreach ($invStmt->fetchAll(PDO::FETCH_ASSOC) as $inv) {
            // O nível N foi alcançado com o multiplicador da linha N-1 (igual ao refine_item.php).
            $cfgLevel = (int)$inv['refinement_level'] - 1;
            if (!array_key_exists($cfgLevel, $multipliers)) {
                continue;
            }
            $mul = $multipliers[$cfgLevel];
            $bonus = [];
            foreach ($baseStats as $statName => $statValue) {
                if (!is_numeric($statValue)) {
                    continue;
                }
                $bonusValue = round(((float)$statValue * $mul) - (float)$statValue);
                if ($bonusValue > 0) {
                    $bonus[$statName] = (int)$bonusValue;
                }
            }
            $bonusUpd->execute([
                ':bonus' => json_encode($bonus, JSON_UNESCAPED_UNICODE),
                ':inventory_id' => (int)$inv['inventory_id'],
            ]);
            $refinedUpdated++;
        }
    }

    auditAdminWrite('update_item', "item_id={$itemId};refined_recalc={$refinedUpdated}", 'item_template', $itemId);

    echo json_encode([
        'success' => true,
        'message' => 'Item atualizado com sucesso',
        'item_id' => $itemId,
        'refined_items_recalculated' => $refinedUpdated,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/update_item] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
