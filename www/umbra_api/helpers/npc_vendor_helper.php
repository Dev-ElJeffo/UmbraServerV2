<?php
require_once __DIR__ . '/inventory_slots_helper.php';
/**
 * Helpers para NPC vendedor (catálogo, compra, venda)
 */

const NPC_VENDOR_PROXIMITY_MARGIN = 50.0;
/** Desvio máximo entre a posição do cliente e a última gravada pela zone: velocidade máx. (1200 uu/s)
 * x 1,5 (buffs) x 5 s (autosave da zone a cada 3 s, zone.position_autosave_sec, + 2 s de fila) = ~90 m.
 * Auditoria 2026-12-09: A12 tirou de 630 m para 216 m; a rodada 4 baixou o autosave para 3 s (só quem andou). */
const NPC_VENDOR_CLIENT_POS_MAX_DRIFT = 9000.0;

/**
 * Primeiro slot livre nas abas liberadas da bolsa (delegado a inventory_slots_helper.php).
 */
function npcVendorFindFreeSlot(PDO $pdo, int $player_id): ?int
{
    return umbraFindFreeInventorySlot($pdo, $player_id);
}

/**
 * Extrai posição opcional enviada pelo cliente (pos_x/y/z).
 *
 * @return array{pos_x:float,pos_y:float,pos_z:float}|null
 */
function npcVendorExtractClientPos(array $data): ?array
{
    if (!isset($data['pos_x'], $data['pos_y'], $data['pos_z'])) {
        return null;
    }
    if (!is_numeric($data['pos_x']) || !is_numeric($data['pos_y']) || !is_numeric($data['pos_z'])) {
        return null;
    }
    return [
        'pos_x' => (float)$data['pos_x'],
        'pos_y' => (float)$data['pos_y'],
        'pos_z' => (float)$data['pos_z'],
    ];
}

/**
 * Carrega instância + template + vendedor e valida proximidade do jogador.
 *
 * @param array{pos_x:float,pos_y:float,pos_z:float}|null $client_pos
 * @return array{ok:bool,message?:string,instance?:array,vendor?:array}
 */
function npcVendorLoadContext(PDO $pdo, int $player_id, int $npc_instance_id, bool $require_vendor = false, ?array $client_pos = null): array
{
    if ($npc_instance_id <= 0 || $player_id <= 0) {
        return ['ok' => false, 'message' => 'Parâmetros inválidos.'];
    }

    $stmt = $pdo->prepare("
        SELECT
            ni.npc_instance_id,
            ni.zone_id,
            ni.pos_x,
            ni.pos_y,
            ni.pos_z,
            ni.is_dead,
            nt.npc_template_id,
            nt.npc_name,
            nt.is_attackable,
            nt.interaction_radius,
            nt.has_vendor,
            nt.has_quest_dialog,
            nt.dialog_title,
            nt.dialog_text,
            nv.vendor_id,
            nv.vendor_display_name,
            nv.sell_rate_percent
        FROM npc_instances ni
        INNER JOIN npc_templates nt ON nt.npc_template_id = ni.npc_template_id
        LEFT JOIN npc_vendors nv ON nv.npc_template_id = nt.npc_template_id
        WHERE ni.npc_instance_id = ?
        LIMIT 1
    ");
    $stmt->execute([$npc_instance_id]);
    $row = $stmt->fetch(PDO::FETCH_ASSOC);
    if (!$row) {
        return ['ok' => false, 'message' => 'NPC não encontrado.'];
    }
    if (!empty($row['is_dead'])) {
        return ['ok' => false, 'message' => 'NPC indisponível.'];
    }
    if ($require_vendor && empty($row['has_vendor'])) {
        return ['ok' => false, 'message' => 'Este NPC não é vendedor.'];
    }
    if ($require_vendor && empty($row['vendor_id'])) {
        return ['ok' => false, 'message' => 'Vendedor não configurado para este NPC.'];
    }

    $pstmt = $pdo->prepare("
        SELECT id, current_zone, pos_x, pos_y, pos_z
        FROM players
        WHERE id = ?
        LIMIT 1
    ");
    $pstmt->execute([$player_id]);
    $player = $pstmt->fetch(PDO::FETCH_ASSOC);
    if (!$player) {
        return ['ok' => false, 'message' => 'Jogador não encontrado.'];
    }

    // current_zone = "Zone_<n>" (gravado pela zone). (int)"Zone_1" dava 0 e a checagem nunca rodava.
    $playerZone = preg_match('/(\d+)$/', (string)($player['current_zone'] ?? ''), $zm) ? (int)$zm[1] : 0;
    $npcZone = (int)($row['zone_id'] ?? 0);
    if ($playerZone > 0 && $npcZone > 0 && $playerZone !== $npcZone) {
        return ['ok' => false, 'message' => 'NPC está em outra zona.'];
    }

    $playerPosX = (float)$player['pos_x'];
    $playerPosY = (float)$player['pos_y'];
    $playerPosZ = (float)$player['pos_z'];
    // E04 (PLANO_CANAIS_WORLD.md §8.1): a posição do cliente só vale se for plausível perto da
    // última posição gravada pela zone (a cada 30 s). Antes qualquer posição era aceita e dava
    // para vender/comprar de qualquer lugar do mapa. Correção completa: Fase 1 (posição da zone).
    // Rodada 12 (A12): posição ao vivo da zone (canal admin local). Com ela, a posição do cliente
    // e a folga de 90 m deixam de valer. Fora do mundo (sem presença ou a zone diz que não está
    // lá): recusa. Sem como saber (zone sem resposta, banco sem canais): regra antiga abaixo.
    require_once __DIR__ . '/zone_admin_client.php';
    $presence = umbra_zone_player_presence($pdo, $player_id);
    if ($presence['state'] === 'absent') {
        return ['ok' => false, 'message' => 'Entre no mundo para falar com o NPC.'];
    }
    if ($presence['state'] === 'live') {
        $playerPosX = $presence['x'];
        $playerPosY = $presence['y'];
        $playerPosZ = $presence['z'];
        $client_pos = null;
    }
    if ($client_pos !== null) {
        $driftX = $client_pos['pos_x'] - $playerPosX;
        $driftY = $client_pos['pos_y'] - $playerPosY;
        $driftZ = $client_pos['pos_z'] - $playerPosZ;
        $drift = sqrt($driftX * $driftX + $driftY * $driftY + $driftZ * $driftZ);
        if ($drift <= NPC_VENDOR_CLIENT_POS_MAX_DRIFT) {
            $playerPosX = $client_pos['pos_x'];
            $playerPosY = $client_pos['pos_y'];
            $playerPosZ = $client_pos['pos_z'];
        } else {
            error_log("[npc_vendor] posição do cliente implausível (player_id={$player_id}, desvio={$drift})");
        }
    }

    $dx = $playerPosX - (float)$row['pos_x'];
    $dy = $playerPosY - (float)$row['pos_y'];
    $dz = $playerPosZ - (float)$row['pos_z'];
    $dist = sqrt($dx * $dx + $dy * $dy + $dz * $dz);
    $maxDist = (float)$row['interaction_radius'] + NPC_VENDOR_PROXIMITY_MARGIN;
    if ($dist > $maxDist) {
        return ['ok' => false, 'message' => 'Você está longe demais do NPC.'];
    }

    return [
        'ok' => true,
        'instance' => $row,
        'vendor' => [
            'vendor_id' => (int)($row['vendor_id'] ?? 0),
            'vendor_display_name' => $row['vendor_display_name'] ?? $row['npc_name'],
            'sell_rate_percent' => (int)($row['sell_rate_percent'] ?? 50),
        ],
        'distance' => $dist,
    ];
}

/**
 * Preço de venda ao NPC (% do value do template).
 */
/** Rodada 21 (V1): menor preço de compra ativo do item em qualquer vendedor; null = nenhum vende. */
function npcVendorMinBuyPrice(PDO $pdo, int $itemTemplateId): ?int
{
    $st = $pdo->prepare('SELECT MIN(buy_price_gold) FROM npc_vendor_stock WHERE item_template_id = ? AND is_active = 1');
    $st->execute([$itemTemplateId]);
    $v = $st->fetchColumn();
    return ($v === null || $v === false) ? null : max(0, (int)$v);
}

function npcVendorCalcSellUnitPrice(int $item_value, int $sell_rate_percent): int
{
    if ($item_value <= 0) {
        return 0;
    }
    $rate = max(0, min(100, $sell_rate_percent));
    $price = (int)floor($item_value * $rate / 100);
    return max(1, $price);
}

/**
 * Monta entrada de stock para JSON da API.
 */
function npcVendorFormatStockRow(array $stockRow, array $templateRow): array
{
    $stats = [];
    if (!empty($templateRow['stats_json'])) {
        $decoded = json_decode($templateRow['stats_json'], true);
        $stats = is_array($decoded) ? $decoded : [];
    } elseif (!empty($templateRow['stats']) && is_array($templateRow['stats'])) {
        $stats = $templateRow['stats'];
    }

    $out = [
        'stock_id' => (int)$stockRow['stock_id'],
        'item_template_id' => (int)$stockRow['item_template_id'],
        'item_name' => $templateRow['item_name'] ?? '',
        'item_description' => $templateRow['item_description'] ?? '',
        'icon_path' => $templateRow['icon_path'] ?? '',
        'item_type' => $templateRow['item_type'] ?? '',
        'item_subtype' => $templateRow['item_subtype'] ?? '',
        'equipment_slot' => $templateRow['equipment_slot'] ?? 'none',
        'required_level' => (int)($templateRow['required_level'] ?? 0),
        'rarity' => isset($templateRow['rarity']) && $templateRow['rarity'] !== '' && $templateRow['rarity'] !== null
            ? (is_numeric($templateRow['rarity'])
                ? (int)$templateRow['rarity']
                : strtolower(trim((string)$templateRow['rarity'])))
            : 'common',
        'max_stack_size' => (int)($templateRow['max_stack_size'] ?? 1),
        'buy_price_gold' => (int)$stockRow['buy_price_gold'],
        'stock_qty' => (int)$stockRow['stock_qty'],
        'max_buy_per_tx' => (int)$stockRow['max_buy_per_tx'],
        'sort_order' => (int)$stockRow['sort_order'],
        'value' => (int)($templateRow['value'] ?? 0),
        'weight' => isset($templateRow['weight']) ? (float)$templateRow['weight'] : 0.0,
        'can_be_refined' => ((int)($templateRow['can_be_refined'] ?? 0)) === 1,
        'tradeable' => !isset($templateRow['tradeable']) ? true : (((int)$templateRow['tradeable']) === 1),
        'stats' => $stats,
    ];

    if (function_exists('append_allowed_class_fields')) {
        append_allowed_class_fields($out, $templateRow['allowed_class_ids'] ?? null);
    }

    return $out;
}
