-- =============================================================================
-- Arena: kit do bot "Assassin Elite Fúria" com o conjunto nível 50 certo.
-- O seed_arena_bot_sets.sql pulou este perfil porque o kit antigo já tinha uma peça de conjunto
-- (Calça da Fúria) no meio dos itens de teste (Test Daggers, Botina X, acessórios do Mestre).
-- Troca o kit inteiro por armadura + arma + acessórios da Fúria, refino +7 como nas outras classes.
--
-- Idempotente: só age enquanto o kit ainda tiver as Test Daggers (item 87).
-- Depois: reload_arena (ou reiniciar a zone de arena).
-- =============================================================================

SET NAMES utf8mb4;
SET @refino = 7;

DROP TEMPORARY TABLE IF EXISTS tmp_assassin_kit;
CREATE TEMPORARY TABLE tmp_assassin_kit AS
SELECT DISTINCT bp.profile_id, si.item_template_id
FROM arena_bot_profiles bp
JOIN arena_bot_kits k ON k.profile_id = bp.profile_id AND k.item_template_id = 87
JOIN item_sets s ON s.class_id = bp.class_id AND s.is_active = 1
 AND s.set_kind IN ('armor', 'accessory') AND s.set_key LIKE 'offense\_%'
JOIN item_set_items si ON si.set_id = s.set_id
WHERE bp.pool_tag = 'elite' AND bp.class_id = 5;

START TRANSACTION;
DELETE FROM arena_bot_kits WHERE profile_id IN (SELECT profile_id FROM tmp_assassin_kit);
INSERT INTO arena_bot_kits (profile_id, level_min, level_max, item_template_id, refine_level)
SELECT profile_id, 1, 999, item_template_id, @refino FROM tmp_assassin_kit;
COMMIT;

DROP TEMPORARY TABLE IF EXISTS tmp_assassin_kit;
