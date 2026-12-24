-- =============================================================================
-- A9 (combate action): limite de alvos por skill (skills.max_targets).
--
-- Toda forma (cone, linha, círculo, investida, salto) acertava até 10 inimigos (fixo na zone).
-- Para um golpe de alvo único virar cone/linha sem virar golpe em área, a skill define o limite:
--   0 = padrão (10); 1 = só o primeiro acertado (o mais perto do caster); N = até N.
-- Projétil que não atravessa já para no primeiro alvo (o campo vale para o projétil que atravessa).
-- Depois: reload_skills pelo Manager, ou reiniciar a zone. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'max_targets');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN max_targets TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A9: limite de alvos da forma (0 = 10; 1 = só o primeiro)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
