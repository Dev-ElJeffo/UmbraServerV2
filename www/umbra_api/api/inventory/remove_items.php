<?php
/**
 * POST /api/inventory/remove_items.php
 * Destrói até 10 itens da bolsa de uma vez (janela de exclusão do inventário).
 *
 * Headers requeridos:
 * - Authorization: Bearer {jwt_token}
 *
 * Body (JSON):
 * {
 *   "inventory_ids": [123, 456, ...]   // 1..10 ids distintos, todos da bolsa (slots 0-99)
 * }
 *
 * Tudo ou nada: se um item falhar nas checagens (dono, mercado, travado, equipado, fora da bolsa),
 * nenhum é apagado e a resposta diz qual item barrou.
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
require_once __DIR__ . '/../../helpers/auction_helper.php';
require_once __DIR__ . '/../../helpers/inventory_slots_helper.php';

const UMBRA_REMOVE_ITEMS_MAX = 10;

function removeItemsFail(int $code, string $message, ?int $inventoryId = null): void
{
    http_response_code($code);
    $out = ['success' => false, 'message' => $message];
    if ($inventoryId !== null) {
        $out['failed_inventory_id'] = $inventoryId;
    }
    echo json_encode($out, JSON_UNESCAPED_UNICODE);
    exit;
}

$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    removeItemsFail(401, $validation['error'] ?? 'Token inválido ou expirado');
}

$player_id = (int)($validation['payload']['player_id'] ?? 0);
if ($player_id <= 0) {
    removeItemsFail(400, 'Player ID não encontrado no token');
}

// Normaliza a lista: inteiros positivos, sem repetição, no máximo 10
$rawIds = $data['inventory_ids'] ?? null;
if (!is_array($rawIds)) {
    removeItemsFail(400, 'inventory_ids é obrigatório');
}
$ids = [];
foreach ($rawIds as $raw) {
    $id = (int)$raw;
    if ($id > 0) {
        $ids[$id] = $id;
    }
}
$ids = array_values($ids);
if (count($ids) === 0) {
    removeItemsFail(400, 'Nenhum item selecionado');
}
if (count($ids) > UMBRA_REMOVE_ITEMS_MAX) {
    removeItemsFail(400, 'No máximo ' . UMBRA_REMOVE_ITEMS_MAX . ' itens por vez');
}

$pdo = null;
try {
    $pdo = getConnection();
    $pdo->beginTransaction();
    // E07: serializa a economia deste personagem (requisições paralelas = dupe).
    umbra_lock_players($pdo, (int)$player_id);

    $lockSelect = umbraInventoryHasLockColumn($pdo) ? 'is_locked' : '0 AS is_locked';
    $placeholders = implode(',', array_fill(0, count($ids), '?'));
    // FOR UPDATE: segura as linhas até o DELETE (evita mover/vender no meio)
    $st = $pdo->prepare(
        "SELECT inventory_id, slot_index, quantity, is_equipped, auction_listing_id, {$lockSelect}
         FROM player_inventory
         WHERE player_id = ? AND inventory_id IN ({$placeholders})
         FOR UPDATE"
    );
    $st->execute(array_merge([$player_id], $ids));
    $rows = [];
    foreach ($st->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $rows[(int)$row['inventory_id']] = $row;
    }

    $removed = [];
    foreach ($ids as $id) {
        $row = $rows[$id] ?? null;
        if ($row === null) {
            $pdo->rollBack();
            removeItemsFail(404, 'Item não encontrado ou não pertence a este jogador', $id);
        }
        if (playerInventoryRowHeldForAuction($row)) {
            $pdo->rollBack();
            removeItemsFail(400, 'Um dos itens está anunciado no mercado.', $id);
        }
        if (umbraInventoryItemIsLocked($pdo, $id, $row)) {
            $pdo->rollBack();
            removeItemsFail(400, UMBRA_ITEM_LOCKED_MESSAGE, $id);
        }
        if ((bool)$row['is_equipped']) {
            $pdo->rollBack();
            removeItemsFail(400, 'Não é possível destruir um item equipado. Desequipe-o primeiro.', $id);
        }
        if (!umbraIsInventorySlot((int)$row['slot_index'])) {
            $pdo->rollBack();
            removeItemsFail(400, 'Só é possível destruir itens da bolsa.', $id);
        }
        $removed[] = [
            'inventory_id' => $id,
            'slot_index' => (int)$row['slot_index'],
            'removed_quantity' => (int)$row['quantity'],
        ];
    }

    $del = $pdo->prepare("DELETE FROM player_inventory WHERE player_id = ? AND inventory_id IN ({$placeholders})");
    $del->execute(array_merge([$player_id], $ids));
    if ($del->rowCount() !== count($ids)) {
        $pdo->rollBack();
        removeItemsFail(409, 'O inventário mudou durante a exclusão. Tente de novo.');
    }

    $pdo->commit();

    http_response_code(200);
    echo json_encode([
        'success' => true,
        'message' => count($removed) === 1 ? 'Item destruído' : count($removed) . ' itens destruídos',
        'removed' => $removed,
        'removed_count' => count($removed),
    ], JSON_UNESCAPED_UNICODE);
} catch (PDOException $e) {
    if ($pdo !== null && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[inventory/remove_items] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
