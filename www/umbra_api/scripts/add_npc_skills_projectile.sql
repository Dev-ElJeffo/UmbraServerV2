-- E6a (dungeon Vael Thorn): investida, salto e projétil de mob. Dá às skills de NPC as mesmas colunas de
-- viagem das skills de player (add_skills_aim_shape.sql): velocidade, atravessa e VFX do projétil.
-- Idempotente (MySQL 5.7+). Plano: docs_main/PLANO_DUNGEON_VAEL_THORN_UE561.md (E6a).
-- Rodar: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_npc_skills_projectile.sql
-- Depois: reload_skills (ou reiniciar a zone).

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'travel_speed'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE npc_skills ADD COLUMN travel_speed SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''uu/s de investida/salto/projetil; 0 = 1500 (projetil 1800)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'aim_flags'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE npc_skills ADD COLUMN aim_flags TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Bits: 1 = projetil atravessa os alvos''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'projectile_vfx_path'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE npc_skills ADD COLUMN projectile_vfx_path VARCHAR(255) NULL COMMENT ''Niagara do projetil (/Game/...NS.NS)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
