<?php
/**
 * POST /api/inventory/add_item.php
 * Adiciona um item ao inventário do jogador
 * 
 * Headers requeridos:
 * - Authorization: Bearer {jwt_token}
 * 
 * Body (JSON):
 * {
 *   "item_template_id": 1,
 *   "quantity": 1,
 *   "slot_index": null (opcional, auto-atribui primeiro slot vazio se null)
 * }
 * 
 * Retorna:
 * - Informações do item adicionado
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
require_once __DIR__ . '/../../helpers/economy_lock_helper.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
require_once __DIR__ . '/../../helpers/stat_key_mapping.php';
require_once __DIR__ . '/../../helpers/enchant_helper.php';
require_once __DIR__ . '/../../helpers/inventory_slots_helper.php';

// Obter dados do POST
$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

// Segurança (E01, PLANO_CANAIS_WORLD.md §8.1): criar item do nada é só do UmbraManager.
// Antes qualquer JWT de jogador criava qualquer item. Item de jogo nasce no servidor
// (loot, quest, vendor, craft, correio). Jogador comum recebe 401/403.
require_once __DIR__ . '/../admin/require_admin_auth.php';
requireAdminAuth($data, ['super']);

// Alvo explícito no corpo (o token é do admin, não do jogador).
$player_id = (int)($data['player_id'] ?? 0);
if ($player_id <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'player_id é obrigatório'], JSON_UNESCAPED_UNICODE);
    exit;
}

// Obter parâmetros do POST
$item_template_id = (int)($data['item_template_id'] ?? 0);
$quantity = (int)($data['quantity'] ?? 1);
$slot_index = $data['slot_index'] ?? null;
if ($quantity <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'quantity deve ser maior que zero'], JSON_UNESCAPED_UNICODE);
    exit;
}
auditAdminWrite('add_item', "player_id={$player_id};item_template_id={$item_template_id};quantity={$quantity}", 'player', $player_id);

if (!$item_template_id) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'item_template_id é obrigatório']);
    exit;
}

try {
    $pdo = getConnection();
    $pdo->beginTransaction();
    // E07: serializa a economia deste personagem (requisições paralelas = dupe).
    umbra_lock_players($pdo, (int)$player_id);
    
    // Verificar se o template existe
    $template_query = "SELECT * FROM item_templates WHERE item_id = :item_id";
    $template_stmt = $pdo->prepare($template_query);
    $template_stmt->execute(['item_id' => $item_template_id]);
    $template = $template_stmt->fetch(PDO::FETCH_ASSOC);
    
    if (!$template) {
        $pdo->rollBack();
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Template de item não encontrado']);
        exit;
    }
    
    $max_stack_size = (int)$template['max_stack_size'];
    
    // Validar quantidade
    if ($quantity > $max_stack_size) {
        $pdo->rollBack();
        http_response_code(400);
        echo json_encode([
            'success' => false,
            'message' => "Quantidade excede o limite de empilhamento ($max_stack_size)"
        ]);
        exit;
    }
    
    // Se slot_index não foi especificado, encontrar o primeiro slot vazio
    if ($slot_index === null) {
        // Tentar empilhar em um slot existente se o item for empilhável
        if ($max_stack_size > 1) {
            $stack_query = "
                SELECT inventory_id, quantity, slot_index 
                FROM player_inventory 
                WHERE player_id = :player_id 
                AND item_template_id = :item_template_id 
                AND quantity < :max_stack_size
                AND is_equipped = FALSE
                AND slot_index >= 0 AND slot_index < 100
                AND auction_listing_id IS NULL
                LIMIT 1
            ";
            $stack_stmt = $pdo->prepare($stack_query);
            $stack_stmt->execute([
                'player_id' => $player_id,
                'item_template_id' => $item_template_id,
                'max_stack_size' => $max_stack_size
            ]);
            $existing_stack = $stack_stmt->fetch(PDO::FETCH_ASSOC);
            
            if ($existing_stack) {
                $new_quantity = (int)$existing_stack['quantity'] + $quantity;
                
                if ($new_quantity <= $max_stack_size) {
                    // Atualizar stack existente
                    $update_query = "UPDATE player_inventory SET quantity = :quantity WHERE inventory_id = :inventory_id";
                    $update_stmt = $pdo->prepare($update_query);
                    $update_stmt->execute([
                        'quantity' => $new_quantity,
                        'inventory_id' => $existing_stack['inventory_id']
                    ]);
                    
                    $pdo->commit();
                    
                    http_response_code(200);
                    echo json_encode([
                        'success' => true,
                        'message' => 'Item adicionado ao stack existente',
                        'inventory_id' => (int)$existing_stack['inventory_id'],
                        'slot_index' => (int)$existing_stack['slot_index'],
                        'quantity' => $new_quantity,
                        'stacked' => true
                    ]);
                    exit;
                }
            }
        }
        
        // Primeiro slot livre nas abas liberadas (inventory_slots_helper.php)
        $slot_index = umbraFindFreeInventorySlot($pdo, (int)$player_id);
        if ($slot_index === null) {
            $pdo->rollBack();
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => umbraInventoryFullMessage($pdo, (int)$player_id)], JSON_UNESCAPED_UNICODE);
            exit;
        }
    } else {
        $slot_index = (int)$slot_index;
        if (!umbraIsInventorySlotUnlocked($pdo, (int)$player_id, $slot_index)) {
            $pdo->rollBack();
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'Slot fora das abas liberadas'], JSON_UNESCAPED_UNICODE);
            exit;
        }
        // Verificar se o slot está ocupado
        $slot_check_query = "
            SELECT inventory_id FROM player_inventory
            WHERE player_id = :player_id AND slot_index = :slot_index
              AND auction_listing_id IS NULL
        ";
        $slot_check_stmt = $pdo->prepare($slot_check_query);
        $slot_check_stmt->execute(['player_id' => $player_id, 'slot_index' => $slot_index]);
        
        if ($slot_check_stmt->fetch()) {
            $pdo->rollBack();
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => 'Slot já está ocupado']);
            exit;
        }
    }
    
    // Inserir novo item
    $insert_query = "
        INSERT INTO player_inventory 
        (player_id, item_template_id, quantity, slot_index, is_equipped, durability) 
        VALUES 
        (:player_id, :item_template_id, :quantity, :slot_index, FALSE, 100.0)
    ";
    $insert_stmt = $pdo->prepare($insert_query);
    $insert_stmt->execute([
        'player_id' => $player_id,
        'item_template_id' => $item_template_id,
        'quantity' => $quantity,
        'slot_index' => $slot_index
    ]);
    
    $inventory_id = $pdo->lastInsertId();
    enchant_apply_roll_to_inventory_id($pdo, (int)$inventory_id, $template);
    
    $pdo->commit();
    
    http_response_code(201);
    echo json_encode([
        'success' => true,
        'message' => 'Item adicionado ao inventário',
        'inventory_id' => (int)$inventory_id,
        'item_template_id' => (int)$item_template_id,
        'slot_index' => (int)$slot_index,
        'quantity' => (int)$quantity,
        'item_name' => $template['item_name'],
        'stacked' => false
    ], JSON_UNESCAPED_UNICODE);
    
} catch (PDOException $e) {
    if ($pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[inventory/add_item] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
?>

