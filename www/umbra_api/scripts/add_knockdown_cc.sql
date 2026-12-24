-- =============================================================================
-- Derrubada como efeito de controle próprio (KNOCKDOWN), separada do equilíbrio.
--
-- Antes: a derrubada era uma flag (skills.knockdown / npc_skills.knockdown / npc_ai_profiles.knockdown_pct)
--   que só valia quando o golpe quebrava o equilíbrio. Agora o equilíbrio só faz cambalear, e a derrubada
--   é o efeito "KNOCKDOWN" no effects_json, como STUN/ROOT/KNOCKBACK:
--   {"type":"KNOCKDOWN","chance_percent":100,"duration_ms":1500,"resist_penetration":0}
--   duration_ms = tempo no chão (0 = padrão das Fórmulas → Derrubada). Resistência: knockdown_resist
--   (itens, encantamentos, buffs e npc_templates); chance extra do atacante: knockdown_chance.
--
-- npc_templates.knockdown_resist: resistência do mob à derrubada (0-100).
-- As colunas antigas (knockdown / knockdown_pct) ficam no banco, mas a zone não lê mais.
-- Skill 13 (Impacto Esmagador): troca a flag pelo efeito KNOCKDOWN (100%, 1500 ms) e volta o
--   poise_damage ao padrão.
-- Depois: reload_skills / reload_npc_templates pelo Manager, ou reiniciar a zone. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

-- ---- npc_templates.knockdown_resist --------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'knockdown_resist');
SET @t := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates');
SET @sql := IF(@c = 0 AND @t = 1,
  'ALTER TABLE npc_templates ADD COLUMN knockdown_resist TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Resistência à derrubada (KNOCKDOWN), 0-100''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- Skill 13 (BARB_CRUSHING_IMPACT): flag antiga -> efeito KNOCKDOWN ------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'knockdown');
SET @sql := IF(@c = 1,
  'UPDATE skills SET knockdown = 0, poise_damage = 0 WHERE skill_key = ''BARB_CRUSHING_IMPACT''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

UPDATE skills
SET effects_json = JSON_ARRAY_APPEND(COALESCE(effects_json, JSON_ARRAY()), '$',
      JSON_OBJECT('type', 'KNOCKDOWN', 'value_flat', 0, 'duration_ms', 1500, 'target_stat', '',
                  'value_percent', 0, 'chance_percent', 100, 'tick_interval_ms', 1000, 'resist_penetration', 0))
WHERE skill_key = 'BARB_CRUSHING_IMPACT'
  AND JSON_SEARCH(COALESCE(effects_json, JSON_ARRAY()), 'one', 'KNOCKDOWN', NULL, '$[*].type') IS NULL;

SELECT skill_id, skill_key, JSON_EXTRACT(effects_json, '$[*].type') AS efeitos
FROM skills WHERE skill_key = 'BARB_CRUSHING_IMPACT';
