-- =============================================================================
-- F2 do PLANO_FLUIDEZ_COMBATE_UE561 (§7): fases do golpe (antecipação → contato → ligação → recuperação).
--
-- skills ganha:
--   link_ms     — início da janela de ligação (ms do início do clipe): o comando guardado na fila
--                 (próximo golpe, skill) sai daqui. NULL = marca UmbraLink do clipe ou contato + 90 ms.
--   cancel_ms   — início da recuperação (ms): daqui em diante andar corta o golpe.
--                 NULL = marca UmbraCancel do clipe ou 70% da duração.
--   super_armor — 1 = reação de dano leve ignorada na antecipação (skills pesadas).
-- O contato continua em hit_window_ms (básico e skill instantânea) ou cast_time_ms (skill com cast).
--
-- combat_formula_settings (id = 1) ganha:
--   feel_input_buffer_ms      — fila de comando do cliente (ms; vai no opcode 163).
--   feel_basic_hit_at_contact — 1 = dano do básico sai no contato (o dash na antecipação cancela);
--                               0 = volta ao dano no clique.
--
-- Pré-requisito: add_combat_impact_feel.sql. Idempotente (INFORMATION_SCHEMA + PREPARE).
-- =============================================================================

SET NAMES utf8mb4;

-- ---- skills ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'link_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN link_ms SMALLINT UNSIGNED NULL DEFAULT NULL COMMENT ''Fases do golpe: início da ligação (ms; NULL = automático)'' AFTER hit_stop_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'cancel_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN cancel_ms SMALLINT UNSIGNED NULL DEFAULT NULL COMMENT ''Fases do golpe: início da recuperação cancelável (ms; NULL = automático)'' AFTER link_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'super_armor');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN super_armor TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''Fases do golpe: ignora reação de dano leve na antecipação'' AFTER cancel_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- combat_formula_settings ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_input_buffer_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_input_buffer_ms SMALLINT UNSIGNED NOT NULL DEFAULT 450 COMMENT ''Fases do golpe: fila de comando do cliente (ms)'' AFTER feel_npc_basic_hit_stop_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_basic_hit_at_contact');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_basic_hit_at_contact TINYINT(1) NOT NULL DEFAULT 1 COMMENT ''Fases do golpe: dano do básico no contato (1) ou no clique (0)'' AFTER feel_input_buffer_ms',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
