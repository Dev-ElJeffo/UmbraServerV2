-- =============================================================================
-- A5 do PLANO_MIGRACAO_ACTION_UE561: NPCs legíveis (golpe em 2 tempos, arco no impacto, imbloqueável).
--
-- npc_ai_profiles ganha o ritmo do golpe do mob (Manager → NPCs → Perfis de IA → "Golpe legível").
-- npc_skills ganha guard_flags (Manager → Skills de mob → Imbloqueável / Inaparável).
-- A zone lê no reload_npc_ai e no reload_skills (sem reiniciar). Mob sem perfil usa os padrões abaixo.
--
-- Pré-requisito: create_npc_ai_profiles.sql. Idempotente (INFORMATION_SCHEMA + PREPARE).
-- =============================================================================

SET NAMES utf8mb4;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'strike_windup_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN strike_windup_ms SMALLINT UNSIGNED NOT NULL DEFAULT 450 COMMENT ''Golpe legível (A5): preparação (ms) entre o anúncio do golpe básico e o impacto; limitada a 80% do intervalo de ataque''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'strike_arc_deg');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN strike_arc_deg SMALLINT UNSIGNED NOT NULL DEFAULT 120 COMMENT ''Golpe legível (A5): arco (graus) na frente do mob, travado no início do golpe''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'strike_reach_slack');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN strike_reach_slack SMALLINT UNSIGNED NOT NULL DEFAULT 40 COMMENT ''Golpe legível (A5): folga (cm) somada ao alcance no impacto (cobre o atraso de rede)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'unblockable_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN unblockable_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Golpe legível (A5): chance (%) de o golpe básico ser imbloqueável''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'skill_end_range_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN skill_end_range_pct SMALLINT UNSIGNED NOT NULL DEFAULT 120 COMMENT ''Golpe legível (A5): no fim do cast, skill de alvo acerta até esta % do alcance''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'skill_melee_range');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN skill_melee_range SMALLINT UNSIGNED NOT NULL DEFAULT 400 COMMENT ''Golpe legível (A5): skill de alvo com alcance até isto (cm) é corpo a corpo e testa o arco''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'skill_melee_arc_deg');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN skill_melee_arc_deg SMALLINT UNSIGNED NOT NULL DEFAULT 120 COMMENT ''Golpe legível (A5): arco (graus) da skill de alvo corpo a corpo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_ai_profiles' AND COLUMN_NAME = 'instant_skill_windup');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_ai_profiles ADD COLUMN instant_skill_windup TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT ''Golpe legível (A5): 1 = skill instantânea de alvo ganha a preparação do golpe básico''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = 'guard_flags');
SET @sql := IF(@c = 0,
  'ALTER TABLE npc_skills ADD COLUMN guard_flags TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Golpe legível (A5): bit0 = imbloqueável (a guarda não segura), bit1 = inaparável (parry vira bloqueio)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
