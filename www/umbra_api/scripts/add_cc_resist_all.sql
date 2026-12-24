-- =============================================================================
-- Resistência própria para cada controle (CC).
--
-- Antes: knockback e puxão rolavam contra root_resist/root_chance, provocar contra stun_* e
--   interromper contra silence_*. Agora cada CC tem a sua resistência (alvo) e a sua chance extra
--   (atacante): stun, silence, root, slow, knockdown, knockback, pull, taunt e interrupt.
--   Puxão = efeito KNOCKBACK com value_flat negativo (usa pull_resist / pull_chance).
--
-- Itens, encantamentos e buffs usam as chaves novas direto no stats_json / target_stat:
--   knockback_resist, knockback_chance, pull_resist, pull_chance, taunt_resist, taunt_chance,
--   interrupt_resist, interrupt_chance (pontos percentuais, 0-100).
-- Aqui: as 4 resistências novas em npc_templates (0-100, padrão 0).
-- Depois: reload_npc_templates pelo Manager, ou reiniciar a zone. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates');

-- ---- npc_templates.knockback_resist --------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'knockback_resist');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_templates ADD COLUMN knockback_resist TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Resistência a empurrão (KNOCKBACK), 0-100''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- npc_templates.pull_resist -------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'pull_resist');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_templates ADD COLUMN pull_resist TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Resistência a puxão (KNOCKBACK com valor negativo), 0-100''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- npc_templates.taunt_resist ------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'taunt_resist');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_templates ADD COLUMN taunt_resist TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Resistência a provocar (TAUNT), 0-100''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- npc_templates.interrupt_resist --------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'interrupt_resist');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_templates ADD COLUMN interrupt_resist TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Resistência a interromper o cast (INTERRUPT), 0-100''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
