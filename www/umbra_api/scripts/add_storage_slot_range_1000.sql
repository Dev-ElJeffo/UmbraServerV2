-- =============================================================================
-- Armazém: move slot_index de 50..149 para 1000..1099 (player_inventory e player_storage).
--
-- Motivo: a bolsa passa a ter 4 abas de 25 slots (0..99). As abas 3-4 usam 50..99,
-- faixa que antes era do armazém. Ver helpers/inventory_slots_helper.php.
--
-- Rodar JUNTO com o deploy do PHP novo (sync_umbra_api_to_wamp.bat) e o cliente UE novo:
-- o PHP antigo não enxerga o armazém em 1000+.
--
-- Idempotente: roda uma vez só, marcada em schema_version ('inv_storage_1000').
-- NÃO usa "WHERE slot_index BETWEEN 50 AND 149" sozinho porque, depois da migração,
-- essa faixa é bolsa (abas 3-4) e rodar de novo levaria itens da bolsa para o armazém.
-- =============================================================================

SET NAMES utf8mb4;

SET @storage_1000_done := (
  SELECT COUNT(*) FROM schema_version WHERE version = 'inv_storage_1000'
);

START TRANSACTION;

-- Offset +950: 50 -> 1000, 149 -> 1099. A faixa 1000..1099 está vazia antes da migração,
-- então o UNIQUE (player_id, slot_index) não colide.
UPDATE player_inventory
SET slot_index = slot_index + 950
WHERE @storage_1000_done = 0
  AND slot_index BETWEEN 50 AND 149;

UPDATE player_storage
SET slot_index = slot_index + 950
WHERE @storage_1000_done = 0
  AND slot_index BETWEEN 50 AND 149;

INSERT IGNORE INTO schema_version (version) VALUES ('inv_storage_1000');

COMMIT;

ALTER TABLE player_inventory
  MODIFY COLUMN slot_index INT NOT NULL
  COMMENT 'Slot: 0-99 bolsa (4 abas de 25), 1000-1099 armazém, <0 equipado/leilão';

ALTER TABLE player_storage
  MODIFY COLUMN slot_index INT NOT NULL
  COMMENT 'Slot do armazém (1000-1099)';

-- Conferência: deve listar só faixas 0-99 (bolsa), 1000-1099 (armazém) e negativos.
SELECT
  CASE
    WHEN slot_index < 0 THEN 'reservado (<0)'
    WHEN slot_index < 100 THEN 'bolsa (0-99)'
    WHEN slot_index BETWEEN 1000 AND 1099 THEN 'armazem (1000-1099)'
    ELSE 'FORA DA FAIXA'
  END AS faixa,
  COUNT(*) AS itens
FROM player_inventory
GROUP BY faixa;
