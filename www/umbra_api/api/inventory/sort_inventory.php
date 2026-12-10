<?php
/**
 * POST /api/inventory/sort_inventory.php
 * Botão "Organizar" do inventário: junta pilhas e reordena a bolsa inteira (abas liberadas).
 *
 * Body (JSON):
 * {
 *   "mode": "type"   // type | rarity | value | level | name
 * }
 *
 * Regras:
 * - Só itens da bolsa (slots 0-99), não equipados e fora do leilão.
 * - Ficam PARADOS no slot onde estão: itens travados (is_locked), itens listados na loja
 *   pessoal aberta e itens oferecidos numa troca ativa.
 * - Pilhas do mesmo item comum (sem refino, encanto ou bônus) são juntadas até max_stack_size.
 * - Os demais ocupam os slots livres a partir do 0, na ordem do modo escolhido.
 *
 * Retorna: { success, message, moved, merged, inventory_capacity }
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
require_once __DIR__ . '/../../helpers/economy_lock_helper.php';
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
if ($player_id <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Player ID não encontrado no token'], JSON_UNESCAPED_UNICODE);
    exit;
}

$allowedModes = ['type', 'rarity', 'value', 'level', 'name'];
$mode = isset($data['mode']) ? strtolower(trim((string)$data['mode'])) : 'type';
if (!in_array($mode, $allowedModes, true)) {
    $mode = 'type';
}

/** Ordem de tipo: equipamento primeiro, depois uso, materiais, missão e o resto. */
function sortTypeRank(string $type): int
{
    $order = ['weapon' => 0, 'armor' => 1, 'consumable' => 2, 'material' => 3, 'quest' => 4, 'misc' => 5];
    return $order[$type] ?? 9;
}

function sortRarityRank(string $rarity): int
{
    $order = ['legendary' => 0, 'epic' => 1, 'rare' => 2, 'uncommon' => 3, 'common' => 4];
    return $order[$rarity] ?? 9;
}

/** true se a pilha pode juntar com outra do mesmo template (sem atributos de instância). */
function sortIsPlainStack(array $r): bool
{
    if ((int)$r['max_stack_size'] <= 1 || (int)$r['refinement_level'] > 0) {
        return false;
    }
    foreach (['enchantments_json', 'refinement_bonus_stats'] as $col) {
        $v = $r[$col] ?? null;
        if ($v !== null && $v !== '' && $v !== '[]' && $v !== '{}' && $v !== 'null') {
            return false;
        }
    }
    return true;
}

try {
    $pdo = getConnection();
    $pdo->beginTransaction();
    // E07: serializa a economia deste personagem (requisições paralelas = dupe).
    umbra_lock_players($pdo, (int)$player_id);

    $lockSelect = umbraInventoryHasLockColumn($pdo) ? 'pi.is_locked' : '0 AS is_locked';
    $stmt = $pdo->prepare("
        SELECT pi.inventory_id, pi.item_template_id, pi.quantity, pi.slot_index, pi.refinement_level,
               pi.enchantments_json, pi.refinement_bonus_stats, {$lockSelect},
               it.item_name, it.item_type, it.rarity, it.value, it.required_level, it.max_stack_size
        FROM player_inventory pi
        INNER JOIN item_templates it ON it.item_id = pi.item_template_id
        WHERE pi.player_id = ?
          AND pi.slot_index >= 0 AND pi.slot_index < 100
          AND pi.is_equipped = 0
          AND pi.auction_listing_id IS NULL
        ORDER BY pi.slot_index ASC
        FOR UPDATE
    ");
    $stmt->execute([$player_id]);
    $rows = $stmt->fetchAll(PDO::FETCH_ASSOC);

    // Itens presos a uma loja aberta ou a uma troca ativa: não mexer.
    $pinnedIds = [];
    $shop = $pdo->prepare("
        SELECT psl.inventory_id
        FROM personal_shop_listings psl
        INNER JOIN personal_shops ps ON ps.shop_id = psl.shop_id
        WHERE ps.seller_player_id = ? AND ps.status = 'open' AND psl.status = 'listed'
    ");
    $shop->execute([$player_id]);
    foreach ($shop->fetchAll(PDO::FETCH_COLUMN) as $id) {
        $pinnedIds[(int)$id] = true;
    }
    $trade = $pdo->prepare("
        SELECT ti.inventory_id
        FROM trade_items ti
        INNER JOIN trade_sessions ts ON ts.trade_session_id = ti.trade_session_id
        WHERE ti.player_id = ? AND ts.status = 'active'
    ");
    $trade->execute([$player_id]);
    foreach ($trade->fetchAll(PDO::FETCH_COLUMN) as $id) {
        $pinnedIds[(int)$id] = true;
    }

    $pinnedSlots = [];
    $movable = [];
    foreach ($rows as $r) {
        $id = (int)$r['inventory_id'];
        if ((int)$r['is_locked'] === 1 || isset($pinnedIds[$id])) {
            $pinnedSlots[(int)$r['slot_index']] = true;
        } else {
            $movable[] = $r;
        }
    }

    // 1) Juntar pilhas comuns do mesmo template.
    $merged = 0;
    $byTemplate = [];
    foreach ($movable as $idx => $r) {
        if (sortIsPlainStack($r)) {
            $byTemplate[(int)$r['item_template_id']][] = $idx;
        }
    }
    $upd = $pdo->prepare('UPDATE player_inventory SET quantity = ? WHERE inventory_id = ?');
    $del = $pdo->prepare('DELETE FROM player_inventory WHERE inventory_id = ?');
    foreach ($byTemplate as $indices) {
        if (count($indices) < 2) {
            continue;
        }
        $maxStack = max(1, (int)$movable[$indices[0]]['max_stack_size']);
        $total = 0;
        foreach ($indices as $i) {
            $total += (int)$movable[$i]['quantity'];
        }
        foreach ($indices as $i) {
            if ($total > 0) {
                $q = min($maxStack, $total);
                $total -= $q;
                if ($q !== (int)$movable[$i]['quantity']) {
                    $upd->execute([$q, (int)$movable[$i]['inventory_id']]);
                    $movable[$i]['quantity'] = $q;
                }
            } else {
                $del->execute([(int)$movable[$i]['inventory_id']]);
                unset($movable[$i]);
                $merged++;
            }
        }
    }
    $movable = array_values($movable);

    // 2) Ordenar conforme o modo (sempre com desempate estável por nome, template e id).
    usort($movable, function (array $a, array $b) use ($mode): int {
        $keys = [];
        switch ($mode) {
            case 'rarity':
                $keys = [
                    [sortRarityRank((string)$a['rarity']), sortRarityRank((string)$b['rarity'])],
                    [sortTypeRank((string)$a['item_type']), sortTypeRank((string)$b['item_type'])],
                ];
                break;
            case 'value':
                $keys = [[-(int)$a['value'], -(int)$b['value']]];
                break;
            case 'level':
                $keys = [[-(int)$a['required_level'], -(int)$b['required_level']]];
                break;
            case 'name':
                $keys = [];
                break;
            default:
                $keys = [
                    [sortTypeRank((string)$a['item_type']), sortTypeRank((string)$b['item_type'])],
                    [sortRarityRank((string)$a['rarity']), sortRarityRank((string)$b['rarity'])],
                ];
        }
        foreach ($keys as [$x, $y]) {
            if ($x !== $y) {
                return $x <=> $y;
            }
        }
        $c = strcasecmp((string)$a['item_name'], (string)$b['item_name']);
        if ($c !== 0) {
            return $c;
        }
        $c = (int)$a['item_template_id'] <=> (int)$b['item_template_id'];
        if ($c !== 0) {
            return $c;
        }
        $c = (int)$b['refinement_level'] <=> (int)$a['refinement_level'];
        return $c !== 0 ? $c : ((int)$a['inventory_id'] <=> (int)$b['inventory_id']);
    });

    // 3) Slots de destino: os liberados, pulando os presos. Item que estava numa aba bloqueada
    //    (abas reduzidas pelo admin) só entra se couber; senão fica onde está.
    $capacity = umbraInventoryCapacity($pdo, $player_id);
    $freeSlots = [];
    for ($s = 0; $s < $capacity; $s++) {
        if (!isset($pinnedSlots[$s])) {
            $freeSlots[] = $s;
        }
    }
    $plan = [];
    foreach ($movable as $i => $r) {
        $plan[(int)$r['inventory_id']] = $freeSlots[$i] ?? (int)$r['slot_index'];
    }

    // 4) Aplicar em duas fases para não bater no UNIQUE (player_id, slot_index):
    //    primeiro tudo para slots temporários negativos únicos, depois para o destino.
    $toTemp = $pdo->prepare('UPDATE player_inventory SET slot_index = ? WHERE inventory_id = ?');
    $moved = 0;
    foreach ($movable as $r) {
        $id = (int)$r['inventory_id'];
        if ($plan[$id] !== (int)$r['slot_index']) {
            $toTemp->execute([-(200000000 + $id), $id]);
        }
    }
    foreach ($movable as $r) {
        $id = (int)$r['inventory_id'];
        if ($plan[$id] !== (int)$r['slot_index']) {
            $toTemp->execute([$plan[$id], $id]);
            $moved++;
        }
    }

    $pdo->commit();

    echo json_encode([
        'success' => true,
        'message' => 'Inventário organizado',
        'mode' => $mode,
        'moved' => $moved,
        'merged' => $merged,
        'inventory_capacity' => $capacity,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[inventory/sort_inventory] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
