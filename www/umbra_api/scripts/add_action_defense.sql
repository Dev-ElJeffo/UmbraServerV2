-- =============================================================================
-- A8 do PLANO_MIGRACAO_ACTION_UE561: defesa expandida.
--
-- skills: guarda frontal por skill (frontal_guard_ms / frontal_guard_pct: reduz o dano que vem de frente
--   sem segurar RMB, ex.: escudo do Templar) e i-frames por skill (iframe_start_ms / iframe_end_ms,
--   contados do início do cast, ex.: rolamento, salto). Manager → Skills → "Defesa (A8)".
-- combat_formula_settings: esquiva perfeita (golpe que cai nos primeiros ms do dash devolve estamina e
--   dá crítico no próximo golpe). Manager → Fórmulas de combate → Estamina / Guarda.
-- A zone lê no reload_skills e no reload_combat_formulas (sem reiniciar).
-- Pré-requisitos: add_combat_formula_settings.sql e add_action_stamina_guard.sql. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;


-- ---- skills --------------------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'frontal_guard_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE skills ADD COLUMN frontal_guard_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Defesa (A8): guarda frontal da skill em ms, contada do início do cast (0 = sem)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'frontal_guard_pct');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE skills ADD COLUMN frontal_guard_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Defesa (A8): quanto a guarda da skill reduz do dano frontal (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'iframe_start_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE skills ADD COLUMN iframe_start_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Defesa (A8): início dos i-frames da skill (ms do início do cast)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'iframe_end_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE skills ADD COLUMN iframe_end_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Defesa (A8): fim dos i-frames da skill (ms; <= início = sem i-frames)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- combat_formula_settings ---------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'perfect_dodge_window_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN perfect_dodge_window_ms SMALLINT UNSIGNED NOT NULL DEFAULT 120 COMMENT ''Combate action (A8): golpe nos primeiros N ms do dash = esquiva perfeita (0 = desliga)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'perfect_dodge_stamina');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN perfect_dodge_stamina DECIMAL(7,1) NOT NULL DEFAULT 25.0 COMMENT ''Combate action (A8): estamina devolvida na esquiva perfeita''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'perfect_dodge_crit_pct');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN perfect_dodge_crit_pct TINYINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Combate action (A8): chance de crítico a mais no próximo golpe (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'perfect_dodge_bonus_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN perfect_dodge_bonus_ms SMALLINT UNSIGNED NOT NULL DEFAULT 2000 COMMENT ''Combate action (A8): tempo para usar o crítico da esquiva perfeita (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
