-- =============================================================================
-- Inventário em abas + trava de item.
--
-- players.inventory_extra_tabs   0..2. A bolsa tem 4 abas de 25 slots; as abas 1-2 (50 slots)
--                                são de todos. Cada aba extra libera +25 (aba 3 = slots 50-74,
--                                aba 4 = 75-99). Será incrementado por um item futuro; por
--                                enquanto o Manager (Inspetor de jogador) edita o valor.
-- player_inventory.is_locked     1 = travado pelo jogador: não pode vender, deletar, trocar,
--                                enviar por correio, anunciar nem ser reordenado pelo "Organizar".
--
-- Depende de add_storage_slot_range_1000.sql (armazém fora de 50..99).
-- Idempotente: colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- =============================================================================

SET NAMES utf8mb4;

SET @col_exists := (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'players' AND COLUMN_NAME = 'inventory_extra_tabs'
);
SET @sql := IF(@col_exists = 0,
  'ALTER TABLE players ADD COLUMN inventory_extra_tabs TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Abas extras da bolsa liberadas (0-2; +25 slots cada)''',
  'SELECT ''players.inventory_extra_tabs já existe'' AS info');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @col_exists := (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'player_inventory' AND COLUMN_NAME = 'is_locked'
);
SET @sql := IF(@col_exists = 0,
  'ALTER TABLE player_inventory ADD COLUMN is_locked TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''1 = travado pelo jogador (sem vender/deletar/trocar/organizar)'' AFTER is_equipped',
  'SELECT ''player_inventory.is_locked já existe'' AS info');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
