-- =============================================================================
-- A10 (combate action): golpe carregado no básico de todas as classes.
-- Requer add_action_charge_fury.sql (colunas skills.charge_*).
-- Idempotente: só preenche o básico que ainda não carrega (charge_max_ms = 0),
-- para não desfazer o que já foi ajustado no Manager → Skills.
-- Valores iniciais (plano docs_main/PLANO_MIGRACAO_ACTION_UE561.md, A10):
--   Templar   1000 ms, 200% dano, 350% equilíbrio, super armor na carga cheia
--   Assassin   700 ms, 180% dano, 150% equilíbrio, sem super armor
--   Martial    900 ms, 200% dano, 250% equilíbrio, super armor na carga cheia
--   DarkMage  1100 ms, 230% dano, 150% equilíbrio, sem super armor (projétil)
--   Alchemist 1100 ms, 220% dano, 200% equilíbrio, sem super armor (projétil)
-- =============================================================================

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'charge_max_ms');
SET @sql := IF(@c = 0, 'SELECT ''rode add_action_charge_fury.sql antes'' AS aviso', 'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET charge_max_ms = 1000, charge_damage_pct = 200, charge_poise_pct = 350,
     charge_stamina_per_sec = 10.0, charge_move_speed_pct = 45, charge_super_armor_pct = 100
   WHERE is_basic_attack = 1 AND class_id = 2 AND charge_max_ms = 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET charge_max_ms = 700, charge_damage_pct = 180, charge_poise_pct = 150,
     charge_stamina_per_sec = 12.0, charge_move_speed_pct = 60, charge_super_armor_pct = 101
   WHERE is_basic_attack = 1 AND class_id = 5 AND charge_max_ms = 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET charge_max_ms = 900, charge_damage_pct = 200, charge_poise_pct = 250,
     charge_stamina_per_sec = 10.0, charge_move_speed_pct = 50, charge_super_armor_pct = 100
   WHERE is_basic_attack = 1 AND class_id = 6 AND charge_max_ms = 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET charge_max_ms = 1100, charge_damage_pct = 230, charge_poise_pct = 150,
     charge_stamina_per_sec = 8.0, charge_move_speed_pct = 50, charge_super_armor_pct = 101
   WHERE is_basic_attack = 1 AND class_id = 3 AND charge_max_ms = 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET charge_max_ms = 1100, charge_damage_pct = 220, charge_poise_pct = 200,
     charge_stamina_per_sec = 8.0, charge_move_speed_pct = 50, charge_super_armor_pct = 101
   WHERE is_basic_attack = 1 AND class_id = 4 AND charge_max_ms = 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
