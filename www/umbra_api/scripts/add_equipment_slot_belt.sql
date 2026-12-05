-- =============================================================================
-- Slot de equipamento "belt" (cinto) em item_templates.equipment_slot.
--
-- Acrescenta 'belt' no FIM do ENUM (os valores existentes não mudam de posição).
-- No UE vira EUmbraEquipmentSlot::Belt; no Manager aparece na lista de slots do item.
-- Idempotente: só altera se o ENUM ainda não tiver 'belt'.
-- =============================================================================

SET NAMES utf8mb4;

SET @has_belt := (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_templates'
    AND COLUMN_NAME = 'equipment_slot' AND COLUMN_TYPE LIKE '%''belt''%'
);
SET @sql := IF(@has_belt = 0,
  'ALTER TABLE item_templates MODIFY COLUMN equipment_slot ENUM(''none'',''head'',''chest'',''legs'',''feet'',''hands'',''main_hand'',''off_hand'',''ring'',''amulet'',''necklace'',''earring'',''bracelet'',''mount'',''belt'') DEFAULT ''none'' COMMENT ''Slot de equipamento''',
  'SELECT ''equipment_slot já tem belt'' AS info');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
