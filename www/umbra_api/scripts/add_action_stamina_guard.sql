-- =============================================================================
-- A2/A3 do PLANO_COMBATE_ACTION_UE561: estamina (dash e corrida) e guarda (bloqueio, parry, quebra).
--
-- combat_formula_settings (id = 1) ganha os ajustes do Manager → Fórmulas de combate → Estamina / Guarda.
-- A zone lê no reload_combat_formulas (sem reiniciar) e manda ao cliente pelo opcode 165 (kind 1).
-- O dash passa a gastar estamina; dash_cooldown_ms deixa de valer (fica só o dash_min_interval_ms).
--
-- Pré-requisito: add_action_combat.sql. Idempotente (INFORMATION_SCHEMA + PREPARE).
-- =============================================================================

SET NAMES utf8mb4;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'stamina_max');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN stamina_max DECIMAL(7,1) NOT NULL DEFAULT 100.0 COMMENT ''Combate action: Estamina máxima''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'stamina_regen_per_sec');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN stamina_regen_per_sec DECIMAL(7,1) NOT NULL DEFAULT 20.0 COMMENT ''Combate action: Estamina regenerada por segundo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'stamina_regen_delay_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN stamina_regen_delay_ms SMALLINT UNSIGNED NOT NULL DEFAULT 800 COMMENT ''Combate action: Pausa (ms) sem gastar antes da regeneração da estamina''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'stamina_dash_cost');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN stamina_dash_cost DECIMAL(7,1) NOT NULL DEFAULT 25.0 COMMENT ''Combate action: Estamina gasta por dash (cargas = máximo ÷ custo)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'dash_min_interval_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN dash_min_interval_ms SMALLINT UNSIGNED NOT NULL DEFAULT 350 COMMENT ''Combate action: Intervalo mínimo (ms) entre dois dashes''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'stamina_sprint_per_sec');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN stamina_sprint_per_sec DECIMAL(7,1) NOT NULL DEFAULT 12.0 COMMENT ''Combate action: Estamina gasta por segundo correndo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'sprint_min_stamina');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN sprint_min_stamina DECIMAL(7,1) NOT NULL DEFAULT 10.0 COMMENT ''Combate action: Estamina mínima para começar a correr''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'sprint_speed_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN sprint_speed_pct SMALLINT UNSIGNED NOT NULL DEFAULT 150 COMMENT ''Combate action: Velocidade da corrida (% da velocidade normal)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_max');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_max DECIMAL(7,1) NOT NULL DEFAULT 100.0 COMMENT ''Combate action: Guarda máxima''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_min_to_raise');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_min_to_raise DECIMAL(7,1) NOT NULL DEFAULT 20.0 COMMENT ''Combate action: Guarda mínima para erguer''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_hold_drain_per_sec');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_hold_drain_per_sec DECIMAL(7,1) NOT NULL DEFAULT 5.0 COMMENT ''Combate action: Guarda gasta por segundo enquanto erguida''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_block_reduction_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_block_reduction_pct TINYINT UNSIGNED NOT NULL DEFAULT 70 COMMENT ''Combate action: Redução do dano bloqueado (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_block_angle_deg');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_block_angle_deg SMALLINT UNSIGNED NOT NULL DEFAULT 120 COMMENT ''Combate action: Cone frontal do bloqueio (graus, total)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_damage_factor_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_damage_factor_pct SMALLINT UNSIGNED NOT NULL DEFAULT 50 COMMENT ''Combate action: Guarda gasta por dano segurado (% do dano segurado)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_regen_per_sec');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_regen_per_sec DECIMAL(7,1) NOT NULL DEFAULT 15.0 COMMENT ''Combate action: Guarda regenerada por segundo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_regen_delay_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_regen_delay_ms SMALLINT UNSIGNED NOT NULL DEFAULT 1500 COMMENT ''Combate action: Pausa (ms) sem bloquear antes da regeneração da guarda''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_break_stun_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_break_stun_ms SMALLINT UNSIGNED NOT NULL DEFAULT 1200 COMMENT ''Combate action: Atordoamento (ms) da quebra de guarda''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'parry_window_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN parry_window_ms SMALLINT UNSIGNED NOT NULL DEFAULT 150 COMMENT ''Combate action: Janela do parry (ms desde erguer a guarda)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'parry_stun_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN parry_stun_ms SMALLINT UNSIGNED NOT NULL DEFAULT 800 COMMENT ''Combate action: Atordoamento (ms) no atacante aparado''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'guard_move_speed_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN guard_move_speed_pct TINYINT UNSIGNED NOT NULL DEFAULT 50 COMMENT ''Combate action: Velocidade andando com a guarda erguida (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
