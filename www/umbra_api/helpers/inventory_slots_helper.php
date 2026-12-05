<?php
/**
 * Faixas de slot_index de player_inventory / player_storage e capacidade da bolsa.
 *
 * Layout (desde add_storage_slot_range_1000.sql):
 *   0..99      bolsa do personagem (4 abas de 25; abas 1-2 = 50 slots base,
 *              abas 3-4 liberadas por players.inventory_extra_tabs)
 *   1000..1099 armazém compartilhado da conta (100 slots)
 *   < 0        reservado: itens equipados (-inventory_id) e retidos no leilão (-(1e8+listing))
 *
 * Nas queries SQL as faixas aparecem como literais (0..99 / 1000..1099): manter em sincronia
 * com as constantes abaixo, com UmbraInventorySlots.h (UE) e com LootService (zone).
 */

const UMBRA_INV_TAB_SIZE = 25;
const UMBRA_INV_MAX_TABS = 4;
const UMBRA_INV_BASE_TABS = 2;
const UMBRA_INV_SLOT_END = 100;          // exclusivo
const UMBRA_INV_BASE_CAPACITY = 50;
const UMBRA_STORAGE_SLOT_START = 1000;
const UMBRA_STORAGE_SLOT_COUNT = 100;
const UMBRA_STORAGE_SLOT_END = 1100;     // exclusivo

function umbraIsInventorySlot(int $slot): bool
{
    return $slot >= 0 && $slot < UMBRA_INV_SLOT_END;
}

function umbraIsStorageSlot(int $slot): bool
{
    return $slot >= UMBRA_STORAGE_SLOT_START && $slot < UMBRA_STORAGE_SLOT_END;
}

/** Coluna players.inventory_extra_tabs existe? (cache por request) */
function umbraPlayersHasExtraTabsColumn(PDO $pdo): bool
{
    static $cached = null;
    if ($cached === null) {
        $st = $pdo->query("SHOW COLUMNS FROM players LIKE 'inventory_extra_tabs'");
        $cached = $st !== false && $st->fetch() !== false;
    }
    return $cached;
}

/** Coluna player_inventory.is_locked existe? (cache por request) */
function umbraInventoryHasLockColumn(PDO $pdo): bool
{
    static $cached = null;
    if ($cached === null) {
        $st = $pdo->query("SHOW COLUMNS FROM player_inventory LIKE 'is_locked'");
        $cached = $st !== false && $st->fetch() !== false;
    }
    return $cached;
}

/** Abas extras liberadas (0..2). */
function umbraInventoryExtraTabs(PDO $pdo, int $playerId): int
{
    if (!umbraPlayersHasExtraTabsColumn($pdo)) {
        return 0;
    }
    $st = $pdo->prepare('SELECT inventory_extra_tabs FROM players WHERE id = ? LIMIT 1');
    $st->execute([$playerId]);
    $v = $st->fetchColumn();
    $max = UMBRA_INV_MAX_TABS - UMBRA_INV_BASE_TABS;
    return max(0, min($max, (int)$v));
}

/** Slots utilizáveis da bolsa (50, 75 ou 100). Slots 0..capacidade-1. */
function umbraInventoryCapacity(PDO $pdo, int $playerId): int
{
    return UMBRA_INV_BASE_CAPACITY + UMBRA_INV_TAB_SIZE * umbraInventoryExtraTabs($pdo, $playerId);
}

/** true se o slot existe na bolsa e está numa aba liberada. */
function umbraIsInventorySlotUnlocked(PDO $pdo, int $playerId, int $slot): bool
{
    return $slot >= 0 && $slot < umbraInventoryCapacity($pdo, $playerId);
}

/**
 * Slots ocupados na bolsa (inclui itens fora da capacidade atual, que continuam ocupando).
 *
 * @return array<int,bool>
 */
function umbraOccupiedInventorySlots(PDO $pdo, int $playerId): array
{
    $st = $pdo->prepare(
        'SELECT slot_index FROM player_inventory
         WHERE player_id = ? AND slot_index >= 0 AND slot_index < 100 AND auction_listing_id IS NULL'
    );
    $st->execute([$playerId]);
    $used = [];
    foreach ($st->fetchAll(PDO::FETCH_COLUMN) as $s) {
        $used[(int)$s] = true;
    }
    return $used;
}

/**
 * Primeiro slot livre nas abas liberadas, ou null se a bolsa está cheia.
 *
 * @param array<int,bool> $alsoTaken slots já reservados nesta transação (ex.: vários itens de uma vez)
 */
function umbraFindFreeInventorySlot(PDO $pdo, int $playerId, array $alsoTaken = []): ?int
{
    $used = umbraOccupiedInventorySlots($pdo, $playerId) + $alsoTaken;
    $cap = umbraInventoryCapacity($pdo, $playerId);
    for ($s = 0; $s < $cap; $s++) {
        if (!isset($used[$s])) {
            return $s;
        }
    }
    return null;
}

/** Quantos slots livres há nas abas liberadas. */
function umbraCountFreeInventorySlots(PDO $pdo, int $playerId): int
{
    $used = umbraOccupiedInventorySlots($pdo, $playerId);
    $cap = umbraInventoryCapacity($pdo, $playerId);
    $free = 0;
    for ($s = 0; $s < $cap; $s++) {
        if (!isset($used[$s])) {
            $free++;
        }
    }
    return $free;
}

/** Mensagem padrão de bolsa cheia, com a capacidade atual. */
function umbraInventoryFullMessage(PDO $pdo, int $playerId): string
{
    return 'Inventário cheio (' . umbraInventoryCapacity($pdo, $playerId) . ' slots)';
}

/**
 * true se a instância está travada pelo jogador (não pode vender, deletar, trocar, anunciar nem ser
 * reordenada pelo "Organizar"). Aceita a linha já carregada ou consulta pelo inventory_id.
 */
function umbraInventoryItemIsLocked(PDO $pdo, int $inventoryId, ?array $row = null): bool
{
    if (!umbraInventoryHasLockColumn($pdo)) {
        return false;
    }
    if ($row !== null && array_key_exists('is_locked', $row)) {
        return (int)$row['is_locked'] === 1;
    }
    $st = $pdo->prepare('SELECT is_locked FROM player_inventory WHERE inventory_id = ? LIMIT 1');
    $st->execute([$inventoryId]);
    return (int)$st->fetchColumn() === 1;
}

const UMBRA_ITEM_LOCKED_MESSAGE = 'Item travado. Destrave no inventário antes.';
