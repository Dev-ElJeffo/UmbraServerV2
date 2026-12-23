-- =============================================================================
-- Salto de verdade (GUIA_FLUIDEZ_COMBATE_UE561 §11): skill de salto (aim_mode 7 = LEAP) com cast time.
--
-- Antes: o servidor aplicava o dano no fim do cast e só então mandava o deslocamento (opcode 147
-- kind 3), então a personagem batia no chão parada e voava depois.
-- Agora: o salto decola no meio do cast e voa até o fim dele; o dano sai no pouso, no ponto de chegada.
--
-- skills ganha:
--   leap_takeoff_ms — ms do início do cast em que os pés saem do chão. NULL/0 = 1/4 do cast.
--                     A zone sempre deixa pelo menos 150 ms de voo.
--
-- No fim: Impacto Esmagador da Barbarian (cast 800 ms) decola no f6 do clipe (200 ms).
-- Idempotente (INFORMATION_SCHEMA + PREPARE). Reiniciar a zone depois (as skills são lidas na subida).
-- =============================================================================

SET NAMES utf8mb4;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'leap_takeoff_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN leap_takeoff_ms SMALLINT UNSIGNED NULL DEFAULT NULL COMMENT ''Salto: ms do cast em que decola (NULL = 1/4 do cast); o dano sai no pouso'' AFTER super_armor',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Impacto Esmagador (Barbarian): agacha até o f6 e decola; pousa no f24 (800 ms) junto com o dano.
UPDATE skills SET leap_takeoff_ms = 200 WHERE skill_key = 'BARB_CRUSHING_IMPACT';
