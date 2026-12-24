-- =============================================================================
-- A10 do PLANO_MIGRACAO_ACTION_UE561: Assassin — esquiva perfeita mais longa e emboscada.
-- Requer add_action_class_guard.sql (a zone só lê estas colunas junto com as da guarda da classe).
--
-- classes ganha (Manager → Classes → "Guarda e parry da classe"):
--   perfect_dodge_bonus_ms  janela da esquiva perfeita a mais (por cima das Fórmulas)
--   ambush_ms               atacar quebrando a furtividade arma a emboscada por este tempo (0 = sem)
--   ambush_crit_pct         crítico extra dos golpes dentro da emboscada (100 = garantido)
--   ambush_back_damage_pct  dano a mais na emboscada pelas costas
-- A zone lê no reload_skills e no reload_combat_formulas (sem reiniciar).
--
-- Valores iniciais (só na criação das colunas): Assassin (5) com esquiva perfeita +80 ms e emboscada de
-- 1500 ms (cobre a ida do golpe), crítico garantido e +50% pelas costas. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'perfect_dodge_bonus_ms');
SET @seed := (@c = 0);
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN perfect_dodge_bonus_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: janela da esquiva perfeita a mais (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'ambush_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN ambush_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: janela da emboscada depois de atacar saindo da furtividade (ms, 0 = sem)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'ambush_crit_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN ambush_crit_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: crítico extra na emboscada (%, 100 = garantido)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'ambush_back_damage_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN ambush_back_damage_pct SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: dano a mais na emboscada pelas costas (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Valores iniciais (só na criação das colunas).
SET @sql := IF(@seed,
  'UPDATE classes SET perfect_dodge_bonus_ms = 80, ambush_ms = 1500, ambush_crit_pct = 100,
     ambush_back_damage_pct = 50 WHERE class_id = 5',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
