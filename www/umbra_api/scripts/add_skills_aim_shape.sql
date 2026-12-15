-- Skill shot: modo de mira e forma das skills (docs_main/PLANO_SKILL_SHOT.md §3).
-- Idempotente (MySQL 5.7+). Ao criar aim_mode, preenche a partir do que já existe, sem mudar
-- o comportamento: AREA (target_id = 4) com range_max = 0 vira 2 (SELF_CIRCLE), AREA com
-- range_max > 0 vira 1 (GROUND_CIRCLE) e o resto fica 0 (TARGET).
-- Rodar: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_skills_aim_shape.sql

-- skills.aim_mode (+ preenchimento só na criação) ---------------------------------
SET @aim_missing = (
  SELECT COUNT(*) = 0 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'aim_mode'
);
SET @sql = IF(@aim_missing,
  'ALTER TABLE skills ADD COLUMN aim_mode TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Mira: 0 alvo, 1 circulo no chao, 2 circulo no caster, 3 linha, 4 investida, 5 cone, 6 projetil, 7 salto''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql = IF(@aim_missing,
  'UPDATE skills SET aim_mode = CASE WHEN target_id = 4 AND COALESCE(range_max,0) = 0 THEN 2 WHEN target_id = 4 THEN 1 ELSE 0 END',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- skills: forma ----------------------------------------------------------------
SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'shape_length'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN shape_length SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''uu: linha/investida/projetil e raio do cone; 0 = range_max (min 600)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'shape_width'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN shape_width SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''uu: largura total da linha/investida/projetil; 0 = area_radius x 2 (min 150)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'shape_angle_deg'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN shape_angle_deg SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Abertura do cone em graus; 0 = 90''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'travel_speed'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN travel_speed SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''uu/s de investida/salto/projetil; 0 = 1500 (projetil 1800)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'aim_flags'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN aim_flags TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Bits: 1 = projetil atravessa os alvos''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'projectile_vfx_path'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN projectile_vfx_path VARCHAR(255) NULL DEFAULT NULL COMMENT ''Niagara do projetil em voo (/Game/...NS_X.NS_X)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- npc_skills: telegraph (modos 1, 2, 3 e 5) -----------------------------------------
SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'aim_mode'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE npc_skills ADD COLUMN aim_mode TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Telegraph: 0 alvo, 1 circulo no player, 2 circulo no NPC, 3 linha, 5 cone''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'shape_length'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE npc_skills ADD COLUMN shape_length SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''uu: linha e raio do cone; 0 = range_max (min 600)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'shape_width'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE npc_skills ADD COLUMN shape_width SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''uu: largura total da linha; 0 = area_radius x 2 (min 150)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'shape_angle_deg'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE npc_skills ADD COLUMN shape_angle_deg SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Abertura do cone em graus; 0 = 90''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
