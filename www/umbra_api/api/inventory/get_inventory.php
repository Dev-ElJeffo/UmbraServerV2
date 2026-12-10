<?php
/**
 * GET /api/inventory/get_inventory.php
 * Obtém o inventário completo de um jogador
 * 
 * Headers requeridos:
 * - Authorization: Bearer {jwt_token}
 * 
 * Retorna:
 * - Lista de itens do inventário com informações completas
 */

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: GET, POST');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
require_once __DIR__ . '/../../helpers/stat_key_mapping.php';
require_once __DIR__ . '/../../helpers/enchant_helper.php';
require_once __DIR__ . '/../../helpers/item_weapon_class_helper.php';
require_once __DIR__ . '/../../helpers/inventory_slots_helper.php';

// Obter dados da requisição (aceita GET ou POST)
$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

// Validar JWT e obter player_id
$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado']);
    exit;
}

$player_id = $validation['payload']['player_id'] ?? null;
if (!$player_id) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Player ID não encontrado no token']);
    exit;
}

try {
    $pdo = getConnection();
    
    // Query para obter inventário completo com informações dos templates
    // Só a bolsa (0-99, 4 abas); o armazém fica em 1000-1099 (inventory_slots_helper.php)
    $hasAllowedClasses = item_templates_has_allowed_class_ids($pdo);
    $allowedSelect = $hasAllowedClasses ? ",\n            it.allowed_class_ids" : "";
    $lockSelect = umbraInventoryHasLockColumn($pdo) ? 'pi.is_locked,' : '0 AS is_locked,';

    $query = "
        SELECT 
            pi.inventory_id,
            pi.player_id,
            pi.item_template_id,
            pi.quantity,
            pi.slot_index,
            pi.is_equipped,
            {$lockSelect}
            pi.durability,
            pi.custom_properties,
            pi.acquired_at,
            pi.refinement_level,
            pi.refinement_bonus_stats,
            pi.enchantments_json,
            it.item_name,
            it.item_description,
            it.item_type,
            it.item_subtype,
            it.icon_path,
            it.max_stack_size,
            it.equipment_slot,
            it.required_level,
            it.stats_json,
            it.rarity,
            it.value,
            it.weight,
            it.can_be_refined,
            it.tradeable,
            it.item_category{$allowedSelect}
        FROM player_inventory pi
        INNER JOIN item_templates it ON pi.item_template_id = it.item_id
    WHERE pi.player_id = :player_id
      AND pi.slot_index >= 0
      AND pi.slot_index < 100
      AND pi.is_equipped = FALSE
      AND pi.auction_listing_id IS NULL
    ORDER BY pi.slot_index ASC
    ";
    
    $stmt = $pdo->prepare($query);
    $stmt->execute(['player_id' => $player_id]);
    $inventory_items = $stmt->fetchAll(PDO::FETCH_ASSOC);
    
    // Processar JSON fields
    foreach ($inventory_items as &$item) {
        // Decodificar stats_json
        if ($item['stats_json']) {
            $item['stats'] = json_decode($item['stats_json'], true);
            unset($item['stats_json']);
        } else {
            $item['stats'] = [];
        }
        
        // Decodificar refinement_bonus_stats
        if ($item['refinement_bonus_stats']) {
            $item['refinement_bonus_stats'] = json_decode($item['refinement_bonus_stats'], true);
        } else {
            $item['refinement_bonus_stats'] = [];
        }

        $item['enchantments'] = enchant_parse_list($item['enchantments_json'] ?? null);
        unset($item['enchantments_json']);
        
        // Decodificar custom_properties
        if ($item['custom_properties']) {
            $item['custom_properties'] = json_decode($item['custom_properties'], true);
        } else {
            $item['custom_properties'] = [];
        }

        if (array_key_exists('allowed_class_ids', $item)) {
            $parsedAllowed = parse_allowed_class_ids($item['allowed_class_ids'] ?? null);
            $item['allowed_class_ids'] = $parsedAllowed;
            $item['allow_all_classes'] = ($parsedAllowed === null);
        }
        
        // Converter valores booleanos
        $item['is_equipped'] = (bool)$item['is_equipped'];
        $item['is_locked'] = (bool)$item['is_locked'];
        $item['can_be_refined'] = (bool)$item['can_be_refined'];
        $item['tradeable'] = (bool)$item['tradeable'];
        
        // Converter valores numéricos
        $item['inventory_id'] = (int)$item['inventory_id'];
        $item['player_id'] = (int)$item['player_id'];
        $item['item_template_id'] = (int)$item['item_template_id'];
        $item['quantity'] = (int)$item['quantity'];
        $item['slot_index'] = (int)$item['slot_index'];
        $item['durability'] = (float)$item['durability'];
        $item['max_stack_size'] = (int)$item['max_stack_size'];
        $item['required_level'] = (int)$item['required_level'];
        $item['value'] = (int)$item['value'];
        $item['weight'] = (float)$item['weight'];
        $item['refinement_level'] = (int)$item['refinement_level'];
        
        // Adicionar nome com refinação (se aplicável)
        if ($item['refinement_level'] > 0) {
            $item['display_name'] = $item['item_name'] . ' +' . $item['refinement_level'];
        } else {
            $item['display_name'] = $item['item_name'];
        }
    }
    
    // Obter informações do jogador
    $player_query = "SELECT character_name, level FROM players WHERE id = :player_id";
    $player_stmt = $pdo->prepare($player_query);
    $player_stmt->execute(['player_id' => $player_id]);
    $player_info = $player_stmt->fetch(PDO::FETCH_ASSOC);
    
    http_response_code(200);
    echo json_encode([
        'success' => true,
        'message' => 'Inventário carregado com sucesso',
        'player' => [
            'player_id' => (int)$player_id,
            'character_name' => $player_info['character_name'] ?? 'Unknown',
            'level' => (int)($player_info['level'] ?? 1)
        ],
        'inventory' => $inventory_items,
        'total_items' => count($inventory_items),
        // Abas: 25 slots cada; capacidade 50 (abas 1-2) + 25 por aba extra liberada
        'inventory_capacity' => umbraInventoryCapacity($pdo, (int)$player_id),
        'inventory_tab_size' => UMBRA_INV_TAB_SIZE,
        'inventory_max_tabs' => UMBRA_INV_MAX_TABS
    ], JSON_UNESCAPED_UNICODE | JSON_PRETTY_PRINT);
    
} catch (PDOException $e) {
    error_log('[inventory/get_inventory] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
?>

