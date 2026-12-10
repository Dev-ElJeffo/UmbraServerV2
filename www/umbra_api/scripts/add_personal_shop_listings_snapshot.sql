-- Retrato do item anunciado na loja pessoal (auditoria rodada 21, S1).
-- Antes: o item anunciado continua na bolsa do vendedor, e a compra levava o item como estava na
-- hora: dividir a pilha, usar no craft ou tirar os encantos depois de anunciar passava, e o
-- comprador pagava pelo que viu e recebia menos.
-- Agora: open_personal_shop grava um SHA-256 do item (modelo, quantidade, refino, encantos,
-- propriedades) e purchase_listing recusa a compra se o item mudou.
-- Usado por api/shop/open_personal_shop.php e purchase_listing.php (sem a coluna, nada muda).
-- Idempotente (INFORMATION_SCHEMA + PREPARE/EXECUTE).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_personal_shop_listings_snapshot.sql

SET @col_exists := (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'personal_shop_listings' AND COLUMN_NAME = 'item_snapshot'
);
SET @sql := IF(@col_exists = 0,
  'ALTER TABLE personal_shop_listings ADD COLUMN item_snapshot CHAR(64) NULL COMMENT ''SHA-256 do item ao anunciar (rodada 21)'' AFTER price_gold',
  'SELECT ''item_snapshot já existe'' AS info');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
