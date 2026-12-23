-- =============================================================================
-- F1 do PLANO_FLUIDEZ_COMBATE_UE561: sensação de impacto (tremor de câmera, hit-stop, intensidade dos VFX).
--
-- skills / npc_skills ganham impact_shake e hit_stop_ms (NULL = automático pelo tipo da skill:
-- área 1,2 / 60 ms, alvo único 0,8 / 45 ms, ataque básico 0,4 / 35 ms, sem dano 0).
-- skills.hit_window_ms já existe desde add_basic_attack_skills.sql (INT NOT NULL DEFAULT 300); o bloco
-- abaixo só a cria em banco antigo. Usado no ataque básico: momento do contato do clipe (0 = 300 ms).
--
-- combat_formula_settings (id = 1) ganha os valores globais feel_* (Manager → Fórmulas de combate).
-- A zone lê no boot e no reload_combat_formulas e envia ao cliente pelo opcode 163.
--
-- Pré-requisito: add_combat_formula_settings.sql. Idempotente (INFORMATION_SCHEMA + PREPARE).
-- =============================================================================

SET NAMES utf8mb4;

-- ---- combat_formula_settings ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_shake_scale_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_shake_scale_pct SMALLINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Sensação: multiplicador global do tremor (%)'' AFTER dash_dodge_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_nearby_radius');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_nearby_radius SMALLINT UNSIGNED NOT NULL DEFAULT 1500 COMMENT ''Sensação: raio em que quem está perto também treme (uu)'' AFTER feel_shake_scale_pct',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_nearby_scale_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_nearby_scale_pct SMALLINT UNSIGNED NOT NULL DEFAULT 35 COMMENT ''Sensação: força do tremor para quem está perto (%)'' AFTER feel_nearby_radius',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_hit_stop_scale_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_hit_stop_scale_pct SMALLINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Sensação: multiplicador global do hit-stop (%)'' AFTER feel_nearby_scale_pct',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_crit_bonus_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_crit_bonus_pct SMALLINT UNSIGNED NOT NULL DEFAULT 50 COMMENT ''Sensação: tremor extra no crítico (%)'' AFTER feel_hit_stop_scale_pct',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_vfx_intensity_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_vfx_intensity_pct SMALLINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Sensação: intensidade global dos VFX (%)'' AFTER feel_crit_bonus_pct',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_npc_basic_shake');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_npc_basic_shake DECIMAL(3,1) NOT NULL DEFAULT 0.3 COMMENT ''Sensação: tremor do ataque básico de NPC (0-5)'' AFTER feel_vfx_intensity_pct',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_npc_basic_hit_stop_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_npc_basic_hit_stop_ms SMALLINT UNSIGNED NOT NULL DEFAULT 30 COMMENT ''Sensação: hit-stop do ataque básico de NPC (ms)'' AFTER feel_npc_basic_shake',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

INSERT IGNORE INTO combat_formula_settings (id) VALUES (1);

-- ---- skills ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'impact_shake');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN impact_shake DECIMAL(3,1) NULL DEFAULT NULL COMMENT ''Tremor ao acertar (0-5; NULL = automático pelo tipo)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'hit_stop_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN hit_stop_ms SMALLINT UNSIGNED NULL DEFAULT NULL COMMENT ''Hit-stop no acerto (0-200 ms; NULL = automático)'' AFTER impact_shake',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'hit_window_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN hit_window_ms SMALLINT UNSIGNED NULL DEFAULT NULL COMMENT ''Só ataque básico: momento do contato (ms; NULL = 300)'' AFTER hit_stop_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- npc_skills ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'impact_shake');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_skills ADD COLUMN impact_shake DECIMAL(3,1) NULL DEFAULT NULL COMMENT ''Tremor ao acertar (0-5; NULL = automático pelo tipo)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'hit_stop_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_skills ADD COLUMN hit_stop_ms SMALLINT UNSIGNED NULL DEFAULT NULL COMMENT ''Hit-stop no acerto (0-200 ms; NULL = automático)'' AFTER impact_shake',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
