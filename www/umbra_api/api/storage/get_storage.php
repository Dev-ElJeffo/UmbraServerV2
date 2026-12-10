<?php
/**
 * POST /api/storage/get_storage.php
 * Obtém todos os itens do storage do jogador
 * 
 * Body (JSON):
 * {
 *   "token": "jwt_token"
 * }
 * 
 * Retorna:
 * - Array de itens no storage (índices 1000-1099)
 */

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
require_once __DIR__ . '/../../helpers/inventory_slots_helper.php';
require_once __DIR__ . '/../../helpers/item_weapon_class_helper.php';
require_once __DIR__ . '/../../helpers/enchant_helper.php';

// Obter dados do POST
$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

// Validar JWT e obter player_id
$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado']);
    exit;
}

// ✅ STORAGE COMPARTILHADO: Usar account_id em vez de player_id
// O storage deve ser compartilhado entre todos os personagens da conta
$account_id = $validation['payload']['account_id'] ?? null;
if (!$account_id) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Account ID não encontrado no token']);
    exit;
}

try {
    $pdo = getConnection();
    
    // ✅ BUSCAR STORAGE POR ACCOUNT_ID (compartilhado entre todos os personagens da conta)
    // Apenas itens realmente no storage (INNER JOIN) e ordenados para facilitar dedupe
    $hasAllowedClasses = item_templates_has_allowed_class_ids($pdo);
    $allowedSelect = $hasAllowedClasses ? ",\n                t.allowed_class_ids" : "";
    // Mesmos campos do get_inventory.php: o UE usa o mesmo parser para bolsa e armazém
    $lockSelect = umbraInventoryHasLockColumn($pdo) ? 'i.is_locked,' : '0 AS is_locked,';

    $query = "SELECT 
                s.storage_id,
                s.slot_index,
                i.inventory_id,
                i.player_id,
                i.item_template_id,
                i.quantity,
                i.is_equipped,
                i.durability,
                i.custom_properties,
                i.acquired_at,
                {$lockSelect}
                i.refinement_level,
                i.refinement_bonus_stats,
                i.enchantments_json,
                t.item_name,
                t.item_description,
                t.item_type,
                t.item_subtype,
                t.icon_path,
                t.max_stack_size,
                t.equipment_slot,
                t.required_level,
                t.rarity,
                t.value,
                t.weight,
                t.stats_json,
                t.can_be_refined,
                t.tradeable,
                t.item_category{$allowedSelect}
              FROM player_storage s
              INNER JOIN player_inventory i ON s.inventory_id = i.inventory_id
              INNER JOIN item_templates t ON i.item_template_id = t.item_id
              INNER JOIN players p ON i.player_id = p.id
              WHERE p.account_id = :account_id
                AND s.slot_index >= 1000
                AND s.slot_index < 1100
              ORDER BY s.slot_index ASC, s.storage_id DESC";
    
    $stmt = $pdo->prepare($query);
    $stmt->execute(['account_id' => $account_id]);
    $storage_items = $stmt->fetchAll(PDO::FETCH_ASSOC);

    // ✅ Filtrar qualquer índice fora de 1000-1099 (defensivo)
    $filtered = [];
    $skipped_out_of_range = 0;
    foreach ($storage_items as $item) {
        $slotIdx = (int)$item['slot_index'];
        if (!umbraIsStorageSlot($slotIdx)) {
            $skipped_out_of_range++;
            continue;
        }
        $filtered[] = $item;
    }

    // ✅ DEDUPLICAÇÃO POR SLOT (caso histórico de duplicados por conta)
    $deduped = [];
    $skipped = 0;
    foreach ($filtered as $item) {
        $slotIdx = (int)$item['slot_index'];
        if (array_key_exists($slotIdx, $deduped)) {
            $skipped++;
            continue;
        }
        $deduped[$slotIdx] = $item;
    }
    
    
    // Formatar resposta
    $formatted_items = [];
    foreach ($deduped as $item) {
        // Decodificar stats_json
        $stats = [];
        if (!empty($item['stats_json'])) {
            $stats = json_decode($item['stats_json'], true) ?: [];
        }
        
        // Decodificar custom_properties
        $custom_properties = [];
        if (!empty($item['custom_properties'])) {
            $custom_properties = json_decode($item['custom_properties'], true) ?: [];
        }
        
        $refinementBonus = [];
        if (!empty($item['refinement_bonus_stats'])) {
            $refinementBonus = json_decode($item['refinement_bonus_stats'], true) ?: [];
        }
        $refinementLevel = (int)($item['refinement_level'] ?? 0);

        $row = [
            'storage_id' => (int)$item['storage_id'],
            'inventory_id' => (int)$item['inventory_id'],
            'player_id' => (int)$item['player_id'],
            'item_template_id' => (int)$item['item_template_id'],
            'quantity' => (int)$item['quantity'],
            'slot_index' => (int)$item['slot_index'],
            'is_equipped' => (bool)$item['is_equipped'],
            'durability' => (float)$item['durability'],
            'custom_properties' => $custom_properties,
            'acquired_at' => $item['acquired_at'],
            'item_name' => $item['item_name'],
            'item_description' => $item['item_description'],
            'item_type' => $item['item_type'],
            'item_subtype' => $item['item_subtype'],
            'icon_path' => $item['icon_path'],
            'max_stack_size' => (int)$item['max_stack_size'],
            'equipment_slot' => $item['equipment_slot'],
            'required_level' => (int)$item['required_level'],
            'rarity' => $item['rarity'],
            'value' => (int)$item['value'],
            'weight' => (float)$item['weight'],
            'stats' => $stats,
            'is_locked' => (bool)$item['is_locked'],
            'refinement_level' => $refinementLevel,
            'refinement_bonus_stats' => $refinementBonus,
            'enchantments' => enchant_parse_list($item['enchantments_json'] ?? null),
            'can_be_refined' => (bool)$item['can_be_refined'],
            'tradeable' => (bool)$item['tradeable'],
            'item_category' => $item['item_category'],
            'display_name' => $refinementLevel > 0
                ? $item['item_name'] . ' +' . $refinementLevel
                : $item['item_name']
        ];

        if (array_key_exists('allowed_class_ids', $item)) {
            $parsedAllowed = parse_allowed_class_ids($item['allowed_class_ids'] ?? null);
            $row['allowed_class_ids'] = $parsedAllowed;
            $row['allow_all_classes'] = ($parsedAllowed === null);
        }

        $formatted_items[] = $row;
    }
    
    http_response_code(200);
    echo json_encode([
        'success' => true,
        'message' => 'Storage carregado com sucesso',
        'account' => [
            'account_id' => (int)$account_id
        ],
        'storage' => $formatted_items,
        'total_items' => count($formatted_items)
    ], JSON_UNESCAPED_UNICODE);
    
} catch (PDOException $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[storage/get_storage] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
?>

