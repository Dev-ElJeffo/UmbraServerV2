-- Retrato do item oferecido na troca (auditoria rodada 20, T2).
-- Antes: a troca movia a pilha com a quantidade e os atributos do momento da conclusão. Quem
-- oferecia podia, depois do "pronto" do outro, dividir a pilha, usar no craft, refinar ou tirar
-- os encantos, e o parceiro recebia menos do que viu.
-- Agora: add_trade_item grava um SHA-256 do item (modelo, quantidade, refino, encantos,
-- propriedades) e set_trade_ready cancela a conclusão se o item mudou.
-- Usado por helpers/trade_helper.php (sem a coluna, só a quantidade é conferida).
-- Idempotente (INFORMATION_SCHEMA + PREPARE/EXECUTE).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_trade_items_snapshot.sql

SET @col_exists := (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'trade_items' AND COLUMN_NAME = 'item_snapshot'
);
SET @sql := IF(@col_exists = 0,
  'ALTER TABLE trade_items ADD COLUMN item_snapshot CHAR(64) NULL COMMENT ''SHA-256 do item ao entrar na troca (rodada 20)'' AFTER quantity',
  'SELECT ''item_snapshot já existe'' AS info');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
