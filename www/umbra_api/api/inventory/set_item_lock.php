<?php
/**
 * POST /api/inventory/set_item_lock.php
 * Trava ou destrava uma instância de item do jogador (cadeado no slot do inventário).
 * Item travado não pode ser vendido, deletado, trocado, enviado por correio, anunciado,
 * guardado pelo "Guardar tudo" nem reordenado pelo "Organizar".
 *
 * Body (JSON):
 * {
 *   "inventory_id": 123,
 *   "locked": true
 * }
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
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Method Not Allowed']);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
require_once __DIR__ . '/../../helpers/inventory_slots_helper.php';

$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado'], JSON_UNESCAPED_UNICODE);
    exit;
}
$player_id = (int)($validation['payload']['player_id'] ?? 0);
$inventory_id = isset($data['inventory_id']) ? (int)$data['inventory_id'] : 0;
$locked = !empty($data['locked']);
if ($player_id <= 0 || $inventory_id <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'inventory_id é obrigatório'], JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();
    if (!umbraInventoryHasLockColumn($pdo)) {
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Trava de item indisponível (rode add_inventory_tabs_and_lock.sql).'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    // Só a dona do item: bolsa (0-99) ou equipado (<0, exceto leilão)
    $st = $pdo->prepare('
        UPDATE player_inventory SET is_locked = ?
        WHERE inventory_id = ? AND player_id = ? AND auction_listing_id IS NULL AND slot_index < 100
    ');
    $st->execute([$locked ? 1 : 0, $inventory_id, $player_id]);

    $chk = $pdo->prepare('SELECT is_locked FROM player_inventory WHERE inventory_id = ? AND player_id = ? LIMIT 1');
    $chk->execute([$inventory_id, $player_id]);
    $row = $chk->fetch(PDO::FETCH_ASSOC);
    if (!$row) {
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Item não encontrado'], JSON_UNESCAPED_UNICODE);
        exit;
    }

    echo json_encode([
        'success' => true,
        'message' => $locked ? 'Item travado' : 'Item destravado',
        'inventory_id' => $inventory_id,
        'locked' => (int)$row['is_locked'] === 1,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[inventory/set_item_lock] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
