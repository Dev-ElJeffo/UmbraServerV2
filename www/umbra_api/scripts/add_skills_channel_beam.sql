-- =============================================================================
-- A10 (combate action): feixe canalizado do DarkMage (skills.aim_mode 9, opcode 169).
--
-- No fim do cast o feixe sai do caster na direção da cruz e acerta a linha à frente
-- (shape_length x shape_width) a cada channel_tick_ms, até channel_ms. O feixe inteiro
-- soma o power_coef uma vez (cada acerto leva tick/duração do poder). A mira do cliente
-- gira o feixe no máximo channel_turn_dps; quem canaliza anda a channel_move_pct.
-- Outra skill, básico, dash, guarda, CC ou morte cortam o feixe.
--   channel_ms        duração (0 = 2500)
--   channel_tick_ms   intervalo dos acertos (0 = 250)
--   channel_turn_dps  giro máximo em graus/s (0 = 360)
--   channel_move_pct  velocidade andando, % (0 = 40)
-- Dreno Carmesim (24) vira feixe: 2,5 s, 10 acertos, até 3 alvos, 40% de roubo de vida.
-- Depois: reload_skills pelo Manager, ou reiniciar a zone. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'channel_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN channel_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: duração do feixe canalizado em ms (0 = 2500)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'channel_tick_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN channel_tick_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: intervalo dos acertos do feixe em ms (0 = 250)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'channel_turn_dps');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN channel_turn_dps SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: giro máximo do feixe em graus/s (0 = 360)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'channel_move_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN channel_move_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: velocidade andando enquanto canaliza, % (0 = 40)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Dreno Carmesim: só converte se ainda estiver no modo antigo (não desfaz ajuste do Manager).
UPDATE skills
SET aim_mode = 9,
    shape_length = 1000,
    shape_width = 100,
    max_targets = 3,
    channel_ms = 2500,
    channel_tick_ms = 250,
    channel_turn_dps = 360,
    channel_move_pct = 40,
    projectile_vfx_path = '/Game/VFX/DarkMage/NS_DMage_Drain_Beam.NS_DMage_Drain_Beam',
    hit_vfx_path = '/Game/VFX/DarkMage/NS_DMage_Drain_Hit.NS_DMage_Drain_Hit'
WHERE skill_id = 24 AND class_id = 3 AND aim_mode IN (0, 3, 6);

SELECT skill_id, skill_name, aim_mode, shape_length, shape_width, max_targets, channel_ms, channel_tick_ms,
       channel_turn_dps, channel_move_pct, projectile_vfx_path, hit_vfx_path
FROM skills WHERE skill_id = 24;
