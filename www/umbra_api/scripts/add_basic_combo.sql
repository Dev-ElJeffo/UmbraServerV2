-- =============================================================================
-- F3 do PLANO_FLUIDEZ_COMBATE_UE561 (§7.5): combo de 5 golpes do ataque básico.
--
-- A zone decide a etapa do combo (opcode 99, byte no fim) e todos os clientes tocam o mesmo golpe.
-- Cada etapa é um path do skills.cast_anim_path do básico (separados por ';'), na ordem.
--
-- skills ganha:
--   combo_hit_ms — contato (ms do início do clipe) de cada etapa, separado por vírgula
--                  ("380,330,360,360,500"). Vazio/NULL = hit_window_ms em todas as etapas.
--
-- skills.cast_anim_path passa a VARCHAR(1024) (5 caminhos de clipe não cabem em 255).
--
-- combat_formula_settings (id = 1) ganha:
--   feel_combo_reset_ms — sem atacar por mais que isso (ms desde o último básico), o combo volta
--                         ao golpe 1. Vai ao cliente no opcode 163. A zone nunca usa menos que
--                         o cooldown do básico + 200 ms.
--
-- No fim: os 5 golpes da Barbarian (skill 91). Reexecutar regrava o cast_anim_path e o
-- combo_hit_ms dela com os valores daqui (os clipes saem de tools/blender/umbra_anim_barbarian.py).
--
-- Pré-requisito: add_strike_phases.sql. Idempotente (INFORMATION_SCHEMA + PREPARE).
-- =============================================================================

SET NAMES utf8mb4;

-- ---- skills ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'combo_hit_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN combo_hit_ms VARCHAR(64) NULL DEFAULT NULL COMMENT ''Combo do básico: contato por etapa (ms, separados por vírgula; NULL = hit_window_ms)'' AFTER super_armor',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- 5 caminhos completos passam de 255 caracteres: cast_anim_path vai a 1024 (o opcode 99 aceita 1024).
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'cast_anim_path'
             AND CHARACTER_MAXIMUM_LENGTH < 1024);
SET @sql := IF(@c = 1,
  'ALTER TABLE skills MODIFY COLUMN cast_anim_path VARCHAR(1024) NULL DEFAULT NULL',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- combat_formula_settings ----

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'feel_combo_reset_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN feel_combo_reset_ms SMALLINT UNSIGNED NOT NULL DEFAULT 1600 COMMENT ''Combo do básico: ms sem atacar até voltar ao golpe 1'' AFTER feel_basic_hit_at_contact',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- Barbarian (skill 91): os 5 golpes (contato f10, f8, f10, f10, f14 a 30 fps) ----
-- Clipes: tools/blender/umbra_anim_barbarian.py (Combo_1..5) importados por tools/ue/import_combo_anims.py.

UPDATE skills
SET cast_anim_path = CONCAT(
      '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_1.A_Barb_F_Combo_1;',
      '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_2.A_Barb_F_Combo_2;',
      '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_3.A_Barb_F_Combo_3;',
      '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_4.A_Barb_F_Combo_4;',
      '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_5.A_Barb_F_Combo_5'),
    combo_hit_ms = '267,333,333,333,367',
    hit_window_ms = 333
WHERE skill_id = 91 AND is_basic_attack = 1;
