<?php
/**
 * POST /api/admin/set_player_inventory_tabs.php
 * Define quantas abas extras da bolsa o personagem tem liberadas (0-2; +25 slots cada).
 * Uso: Manager > Inspetor de jogador (teste do item de expansão, que ainda não existe).
 *
 * Body: { "player_id": 12, "inventory_extra_tabs": 2 }
 * Reduzir abas não move itens: os que ficarem nas abas bloqueadas continuam visíveis e só podem sair.
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(204);
    exit;
}
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Método não permitido. Use POST'], JSON_UNESCAPED_UNICODE);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
require_once __DIR__ . '/../../helpers/inventory_slots_helper.php';

$data = admin_decode_json_body();
requireAdminAuth($data);

$playerId = (int)($data['player_id'] ?? 0);
$maxExtra = UMBRA_INV_MAX_TABS - UMBRA_INV_BASE_TABS;
$tabs = isset($data['inventory_extra_tabs']) ? (int)$data['inventory_extra_tabs'] : -1;
if ($playerId <= 0 || $tabs < 0 || $tabs > $maxExtra) {
    http_response_code(400);
    echo json_encode([
        'success' => false,
        'message' => "player_id e inventory_extra_tabs (0-{$maxExtra}) são obrigatórios",
    ], JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();
    if (!umbraPlayersHasExtraTabsColumn($pdo)) {
        http_response_code(409);
        echo json_encode([
            'success' => false,
            'message' => 'Rode scripts/add_inventory_tabs_and_lock.sql antes.',
        ], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $st = $pdo->prepare('UPDATE players SET inventory_extra_tabs = ? WHERE id = ?');
    $st->execute([$tabs, $playerId]);
    if ($st->rowCount() === 0) {
        $chk = $pdo->prepare('SELECT id FROM players WHERE id = ? LIMIT 1');
        $chk->execute([$playerId]);
        if (!$chk->fetch()) {
            http_response_code(404);
            echo json_encode(['success' => false, 'message' => 'Player não encontrado'], JSON_UNESCAPED_UNICODE);
            exit;
        }
    }
    auditAdminWrite('set_player_inventory_tabs', "player={$playerId};extra_tabs={$tabs}", 'player', $playerId, ['inventory_extra_tabs' => $tabs]);

    echo json_encode([
        'success' => true,
        'message' => 'Abas do inventário atualizadas',
        'player_id' => $playerId,
        'inventory_extra_tabs' => $tabs,
        'inventory_capacity' => umbraInventoryCapacity($pdo, $playerId),
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/set_player_inventory_tabs] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
