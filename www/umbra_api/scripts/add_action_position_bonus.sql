-- =============================================================================
-- A6 do PLANO_MIGRACAO_ACTION_UE561: golpe pelas costas e pelos flancos.
--
-- classes ganha o bônus por classe (Manager → Classes → "Posicionamento").
-- combat_formula_settings ganha os cones de frente e de costas (Manager → Fórmulas de combate);
-- o que sobra entre os dois é flanco.
-- npc_ai_profiles ganha back_protected (Manager → NPCs → Perfis de IA → "Costas protegidas").
-- A zone lê no reload_combat_formulas, no reload_skills e no reload_npc_ai (sem reiniciar).
--
-- Valores iniciais: Assassin 150% / +20% pelas costas e 115% / +5% pelo flanco; as outras classes
-- 110% / +0% pelas costas e 100% / +0% pelo flanco. Só preenche na criação da coluna.
-- Pré-requisitos: add_combat_formula_settings.sql e create_npc_ai_profiles.sql. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

-- ---- classes ----------------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'back_damage_pct');
SET @seed := (@c = 0);
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN back_damage_pct SMALLINT UNSIGNED NOT NULL DEFAULT 110 COMMENT ''Posicionamento (A6): dano pelas costas (%, 100 = sem bônus)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'back_crit_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN back_crit_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Posicionamento (A6): crítico extra pelas costas (pontos de %)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'flank_damage_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN flank_damage_pct SMALLINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Posicionamento (A6): dano pelo flanco (%, 100 = sem bônus)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'flank_crit_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN flank_crit_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Posicionamento (A6): crítico extra pelo flanco (pontos de %)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Valores iniciais do Assassin, só quando as colunas acabaram de nascer (não pisa no Manager).
SET @sql := IF(@seed,
  'UPDATE classes SET back_damage_pct = 150, back_crit_pct = 20, flank_damage_pct = 115, flank_crit_pct = 5 WHERE class_name = ''Assassin''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- combat_formula_settings ------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'position_front_arc_deg');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN position_front_arc_deg SMALLINT UNSIGNED NOT NULL DEFAULT 120 COMMENT ''Posicionamento (A6): cone da frente do alvo (graus); sem bônus''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'position_back_arc_deg');
SET @sql := IF(@c = 0,
  'ALTER TABLE combat_formula_settings ADD COLUMN position_back_arc_deg SMALLINT UNSIGNED NOT NULL DEFAULT 90 COMMENT ''Posicionamento (A6): cone das costas do alvo (graus); entre os dois cones = flanco''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- npc_ai_profiles --------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'back_protected');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN back_protected TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Posicionamento (A6): 1 = golpe pelas costas/flanco não dá bônus (chefe)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
