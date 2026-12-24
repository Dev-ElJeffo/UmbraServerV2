-- =============================================================================
-- A1 do PLANO_COMBATE_ACTION_UE561: básico action com cápsulas de acerto e compensação de latência.
--
-- skills ganha:
--   hit_shapes_json — cápsulas de acerto por golpe do combo (só o ataque básico usa por enquanto), no
--                     espaço do atacante: x = frente, y = direita (uu). Exemplo de 2 golpes:
--                     [[{"a":[30,-60],"b":[170,40],"r":55,"h":160}],[{"a":[30,0],"b":[190,0],"r":60}]]
--                     Uma lista simples de cápsulas vale para todos os golpes.
--                     NULL = cápsula padrão gerada pelo range_max do básico.
--
-- combat_formula_settings (id = 1) ganha:
--   action_lagcomp_max_ms — teto da compensação de latência (ms): o golpe é testado contra o alvo onde
--                           o atacante o via, até este tanto no passado. 0 = desligada.
--   action_max_targets    — alvos por golpe action (1-10).
--   action_debug_shapes   — 1 = o 99 leva as cápsulas e o cliente desenha (umbra.ShowHitCapsules 1).
--
-- Pré-requisito: add_strike_phases.sql. Idempotente (INFORMATION_SCHEMA + PREPARE).
-- =============================================================================

SET NAMES utf8mb4;

-- ---- skills ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'hit_shapes_json');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN hit_shapes_json TEXT NULL DEFAULT NULL COMMENT ''Combate action: cápsulas de acerto por golpe (JSON; NULL = padrão pelo alcance)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- combat_formula_settings ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'action_lagcomp_max_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN action_lagcomp_max_ms SMALLINT UNSIGNED NOT NULL DEFAULT 200 COMMENT ''Combate action: teto da compensação de latência (ms; 0 = desligada)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'action_max_targets');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN action_max_targets TINYINT UNSIGNED NOT NULL DEFAULT 3 COMMENT ''Combate action: alvos por golpe (1-10)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'action_debug_shapes');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN action_debug_shapes TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''Combate action: manda as cápsulas ao cliente para desenhar (depuração)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
