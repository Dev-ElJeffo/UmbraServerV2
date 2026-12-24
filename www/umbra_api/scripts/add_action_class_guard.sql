-- =============================================================================
-- A10 do PLANO_MIGRACAO_ACTION_UE561: guarda e parry próprios da classe (Templar e Martial).
--
-- classes ganha (Manager → Classes → "Guarda e parry da classe"):
--   guard_move_speed_pct       velocidade andando com a guarda (0 = Fórmulas)
--   block_reduction_bonus_pct  pontos de % a mais de redução no bloqueio
--   parry_window_bonus_ms      janela de parry a mais
--   parry_counter_ms           depois do parry, janela do contra-golpe (0 = sem)
--   parry_counter_crit_pct     crítico extra do próximo golpe dentro da janela
--   parry_combo_skip           o próximo básico dentro da janela vai para a última etapa do combo
-- A zone lê no reload_skills e no reload_combat_formulas (sem reiniciar).
--
-- Valores iniciais (só na criação das colunas):
--   Templar (2): anda a 80% com a guarda, bloqueio +15, parry +40 ms, contra-golpe 1500 ms com +50% de crítico
--   Martial (6): parry +60 ms, contra-golpe 1500 ms com +25% de crítico e pulo de combo
-- Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'guard_move_speed_pct');
SET @seed := (@c = 0);
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN guard_move_speed_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: velocidade andando com a guarda (%, 0 = Fórmulas)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'block_reduction_bonus_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN block_reduction_bonus_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: redução extra do bloqueio (pontos de %)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'parry_window_bonus_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN parry_window_bonus_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: janela de parry a mais (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'parry_counter_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN parry_counter_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: janela do contra-golpe depois do parry (ms, 0 = sem)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'parry_counter_crit_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN parry_counter_crit_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: crítico extra do contra-golpe (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'parry_combo_skip');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN parry_combo_skip TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''A10: depois do parry o próximo básico pula para a última etapa do combo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Valores iniciais (só na criação das colunas).
SET @sql := IF(@seed,
  'UPDATE classes SET guard_move_speed_pct = 80, block_reduction_bonus_pct = 15, parry_window_bonus_ms = 40,
     parry_counter_ms = 1500, parry_counter_crit_pct = 50, parry_combo_skip = 0 WHERE class_id = 2',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@seed,
  'UPDATE classes SET parry_window_bonus_ms = 60, parry_counter_ms = 1500, parry_counter_crit_pct = 25,
     parry_combo_skip = 1 WHERE class_id = 6',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
