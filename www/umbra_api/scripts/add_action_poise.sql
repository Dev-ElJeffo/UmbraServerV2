-- =============================================================================
-- A7 do PLANO_MIGRACAO_ACTION_UE561: equilíbrio (poise), cambaleio e derrubada.
--
-- classes: equilíbrio do player e quanto o básico da classe tira (Manager → Classes → "Equilíbrio").
-- skills / npc_skills: quanto a skill tira e se derruba (Manager → Skills / Skills de mob).
-- npc_ai_profiles: equilíbrio do mob, quanto o golpe dele tira e a chance de derrubar
--   (Manager → NPCs → Perfis de IA).
-- combat_formula_settings: recuperação, durações, i-frames ao levantar, dano no chão e o
--   liga/desliga no PvP (Manager → Fórmulas de combate → Equilíbrio).
-- A zone lê no reload_combat_formulas, no reload_skills e no reload_npc_ai (sem reiniciar).
-- Chefes imunes a CC e skills com super armor ignoram o equilíbrio.
-- Pré-requisitos: add_combat_formula_settings.sql e create_npc_ai_profiles.sql. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

-- ---- classes -----------------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'poise_max');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE classes ADD COLUMN poise_max SMALLINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Equilíbrio (A7): equilíbrio máximo do player da classe (0 = nunca cambaleia)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'basic_poise_damage');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE classes ADD COLUMN basic_poise_damage SMALLINT UNSIGNED NOT NULL DEFAULT 10 COMMENT ''Equilíbrio (A7): quanto o básico desta classe tira do alvo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- skills ------------------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'poise_damage');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE skills ADD COLUMN poise_damage SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Equilíbrio (A7): quanto a skill tira do alvo (0 = padrão das Fórmulas)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'knockdown');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE skills ADD COLUMN knockdown TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Equilíbrio (A7): 1 = derruba quando quebra o equilíbrio (senão só cambaleia)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- npc_skills --------------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'poise_damage');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_skills ADD COLUMN poise_damage SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Equilíbrio (A7): quanto a skill do mob tira do alvo (0 = padrão das Fórmulas)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'knockdown');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_skills ADD COLUMN knockdown TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Equilíbrio (A7): 1 = derruba quando quebra o equilíbrio''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- npc_ai_profiles ---------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'poise_max');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_ai_profiles ADD COLUMN poise_max SMALLINT UNSIGNED NOT NULL DEFAULT 60 COMMENT ''Equilíbrio (A7): equilíbrio do mob (0 = nunca cambaleia)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'basic_poise_damage');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_ai_profiles ADD COLUMN basic_poise_damage SMALLINT UNSIGNED NOT NULL DEFAULT 15 COMMENT ''Equilíbrio (A7): quanto o golpe básico do mob tira do player''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'knockdown_pct');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_ai_profiles ADD COLUMN knockdown_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Equilíbrio (A7): chance (%) de o básico do mob derrubar quando quebra o equilíbrio''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- combat_formula_settings -------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_regen_per_sec');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_regen_per_sec SMALLINT UNSIGNED NOT NULL DEFAULT 25 COMMENT ''Equilíbrio (A7): recuperação por segundo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_regen_delay_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_regen_delay_ms SMALLINT UNSIGNED NOT NULL DEFAULT 3000 COMMENT ''Equilíbrio (A7): sem apanhar por este tempo, começa a recuperar (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_skill_default');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_skill_default SMALLINT UNSIGNED NOT NULL DEFAULT 20 COMMENT ''Equilíbrio (A7): dano de equilíbrio das skills com poise_damage 0''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_stagger_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_stagger_ms SMALLINT UNSIGNED NOT NULL DEFAULT 500 COMMENT ''Equilíbrio (A7): duração do cambaleio (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_knockdown_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_knockdown_ms SMALLINT UNSIGNED NOT NULL DEFAULT 1500 COMMENT ''Equilíbrio (A7): tempo no chão (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_getup_iframes_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_getup_iframes_ms SMALLINT UNSIGNED NOT NULL DEFAULT 600 COMMENT ''Equilíbrio (A7): invulnerável ao levantar (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_downed_damage_pct');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_downed_damage_pct SMALLINT UNSIGNED NOT NULL DEFAULT 70 COMMENT ''Equilíbrio (A7): dano recebido no chão (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_break_immunity_ms');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_break_immunity_ms SMALLINT UNSIGNED NOT NULL DEFAULT 1500 COMMENT ''Equilíbrio (A7): depois de quebrar, não quebra de novo por este tempo (ms)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings' AND COLUMN_NAME = 'poise_pvp');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'combat_formula_settings');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE combat_formula_settings ADD COLUMN poise_pvp TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT ''Equilíbrio (A7): 1 = cambaleio/derrubada também entre players (duelo/arena)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
