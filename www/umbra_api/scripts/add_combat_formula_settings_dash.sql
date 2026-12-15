-- =============================================================================
-- Dash universal (opcodes 149/150): ajustes editáveis no Manager (aba Fórmulas de combate).
--
-- combat_formula_settings (linha id = 1) ganha 4 colunas. A zone lê no boot e no
-- reload_combat_formulas (o Manager envia ao salvar). Ordem: banco > server.json combat.dash.* > padrão.
--
-- dash_distance     distância do dash (uu), 100-1500
-- dash_duration_ms  duração do deslize e do estado Dodge do ABP, 80-1000
-- dash_cooldown_ms  cooldown, 500-120000
-- dash_dodge_ms     invulnerabilidade contra skill shot (formas e projéteis), 0-1000
--
-- Pré-requisito: add_combat_formula_settings.sql. Idempotente (INFORMATION_SCHEMA + PREPARE).
-- =============================================================================

SET NAMES utf8mb4;

SET @t := 'combat_formula_settings';

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = @t AND COLUMN_NAME = 'dash_distance');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN dash_distance INT UNSIGNED NOT NULL DEFAULT 450 COMMENT ''Dash: distância (uu)'' AFTER damage_variance_pct',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = @t AND COLUMN_NAME = 'dash_duration_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN dash_duration_ms INT UNSIGNED NOT NULL DEFAULT 200 COMMENT ''Dash: duração do deslize (ms)'' AFTER dash_distance',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = @t AND COLUMN_NAME = 'dash_cooldown_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN dash_cooldown_ms INT UNSIGNED NOT NULL DEFAULT 5000 COMMENT ''Dash: cooldown (ms)'' AFTER dash_duration_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = @t AND COLUMN_NAME = 'dash_dodge_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN dash_dodge_ms INT UNSIGNED NOT NULL DEFAULT 200 COMMENT ''Dash: invulnerabilidade contra skill shot (ms)'' AFTER dash_cooldown_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

INSERT IGNORE INTO combat_formula_settings (id) VALUES (1);
