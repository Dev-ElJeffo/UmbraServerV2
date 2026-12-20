-- =============================================================================
-- Arena: bots Elite 50 com os conjuntos nível 50. Guia: docs_main/GUIA_ARENA_BOTS_UE561.md §3.4.
-- Rodar DEPOIS de seed_arena_bots_elite50.sql e dos SQL de conjuntos (seed_item_sets_level50.sql).
--
-- Por classe, 4 perfis no grupo 'elite':
--   Fúria, Bastião e Gladiador  armadura + arma + acessórios do mesmo tema;
--   Misto                       armadura e arma Gladiador + acessórios Fúria.
-- O perfil "<Classe> Elite 50" vira "<Classe> Elite Fúria"; os outros três copiam o cérebro dele.
-- Os bots Elite que já existem são divididos entre os 4 perfis (nenhum personagem novo).
-- Caçador fica de fora: os bônus dele são contra monstros.
--
-- Idempotente: kit que já tem peça de conjunto não é tocado (vale o que você editar no Manager) e
-- os bots só são divididos enquanto os três perfis novos da classe estiverem sem bots.
-- Depois: reload_arena (ou reiniciar a zone de arena).
-- =============================================================================

SET NAMES utf8mb4;
SET @refino = 7;  -- refino do kit novo (todas as peças)

-- Arma no tema do kit; a armadura já inclui a arma como 6ª peça (item_set_items).
DROP TEMPORARY TABLE IF EXISTS tmp_bot_set;
CREATE TEMPORARY TABLE tmp_bot_set (
  ord TINYINT NOT NULL PRIMARY KEY,
  label VARCHAR(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL,
  armor_theme VARCHAR(20) CHARACTER SET utf8mb4 NOT NULL,
  acc_theme VARCHAR(20) CHARACTER SET utf8mb4 NOT NULL,
  w_main TINYINT UNSIGNED NOT NULL,
  w_vit TINYINT UNSIGNED NOT NULL,
  policy VARCHAR(16) CHARACTER SET utf8mb4 NOT NULL
);
INSERT INTO tmp_bot_set VALUES
  (0, 'Fúria',     'offense', 'offense', 60, 30, 'lowest_hp'),
  (1, 'Bastião',   'defense', 'defense', 45, 45, 'nearest'),
  (2, 'Gladiador', 'pvp',     'pvp',     55, 35, 'lowest_hp'),
  (3, 'Misto',     'pvp',     'offense', 60, 30, 'lowest_hp');

START TRANSACTION;

-- ---------------------------------------------------------------- perfis
UPDATE arena_bot_profiles bp
JOIN classes c ON c.class_id = bp.class_id
SET bp.name = CONCAT(c.class_name, ' Elite Fúria') COLLATE utf8mb4_0900_ai_ci
WHERE bp.pool_tag = 'elite' AND bp.name = CONCAT(c.class_name, ' Elite 50') COLLATE utf8mb4_0900_ai_ci;

INSERT INTO arena_bot_profiles (
  name, class_id, enabled, name_pattern, difficulty, level_mode, fixed_level, level_offset,
  stat_str, stat_dex, stat_int, stat_vit, stat_luck,
  reaction_ms, aim_error_deg, aim_error_uu, dodge_chance, skill_usage_rate, focus_discipline,
  target_policy, role, preferred_range, heal_ally_below_pct, pool_tag)
SELECT CONCAT(c.class_name, ' Elite ', s.label) COLLATE utf8mb4_0900_ai_ci, f.class_id, f.enabled, f.name_pattern, f.difficulty, f.level_mode,
       f.fixed_level, f.level_offset,
       IF(c.class_id IN (1, 2), s.w_main, 0),
       IF(c.class_id IN (5, 6), s.w_main, 0),
       IF(c.class_id IN (3, 4), s.w_main, 0),
       s.w_vit, 10,
       f.reaction_ms, f.aim_error_deg, f.aim_error_uu, f.dodge_chance, f.skill_usage_rate, f.focus_discipline,
       s.policy, f.role, f.preferred_range, f.heal_ally_below_pct, 'elite'
FROM arena_bot_profiles f
JOIN classes c ON c.class_id = f.class_id
JOIN tmp_bot_set s ON s.ord > 0
WHERE f.pool_tag = 'elite' AND f.name = CONCAT(c.class_name, ' Elite Fúria') COLLATE utf8mb4_0900_ai_ci
  AND NOT EXISTS (SELECT 1 FROM arena_bot_profiles x
                  WHERE x.pool_tag = 'elite' AND x.name = CONCAT(c.class_name, ' Elite ', s.label) COLLATE utf8mb4_0900_ai_ci)
ORDER BY f.class_id, s.ord;

DROP TEMPORARY TABLE IF EXISTS tmp_bot_profile;
CREATE TEMPORARY TABLE tmp_bot_profile AS
SELECT bp.profile_id, bp.class_id, s.ord, s.armor_theme, s.acc_theme
FROM arena_bot_profiles bp
JOIN classes c ON c.class_id = bp.class_id
JOIN tmp_bot_set s ON bp.name = CONCAT(c.class_name, ' Elite ', s.label) COLLATE utf8mb4_0900_ai_ci
WHERE bp.pool_tag = 'elite';

-- ---------------------------------------------------------------- kits
-- Só os perfis cujo kit ainda não tem peça de conjunto (itens de teste ou kit vazio).
DROP TEMPORARY TABLE IF EXISTS tmp_bot_kit_new;
CREATE TEMPORARY TABLE tmp_bot_kit_new AS
SELECT t.profile_id, si.item_template_id
FROM tmp_bot_profile t
JOIN item_sets s ON s.class_id = t.class_id AND s.is_active = 1
 AND ((s.set_kind = 'armor' AND s.set_key LIKE CONCAT(t.armor_theme, '\_%') COLLATE utf8mb4_0900_ai_ci)
   OR (s.set_kind = 'accessory' AND s.set_key LIKE CONCAT(t.acc_theme, '\_%') COLLATE utf8mb4_0900_ai_ci))
JOIN item_set_items si ON si.set_id = s.set_id
WHERE NOT EXISTS (SELECT 1 FROM arena_bot_kits k
                  JOIN item_set_items ks ON ks.item_template_id = k.item_template_id
                  WHERE k.profile_id = t.profile_id);

DELETE FROM arena_bot_kits WHERE profile_id IN (SELECT DISTINCT profile_id FROM tmp_bot_kit_new);

INSERT INTO arena_bot_kits (profile_id, level_min, level_max, item_template_id, refine_level)
SELECT profile_id, 1, 999, item_template_id, @refino FROM tmp_bot_kit_new;

-- ---------------------------------------------------------------- divisão dos bots
DROP TEMPORARY TABLE IF EXISTS tmp_bot_split;
CREATE TEMPORARY TABLE tmp_bot_split AS
SELECT ab.bot_player_id, t.class_id,
       (ROW_NUMBER() OVER (PARTITION BY t.class_id ORDER BY ab.bot_player_id) - 1) % 4 AS ord
FROM arena_bots ab
JOIN tmp_bot_profile t ON t.profile_id = ab.profile_id AND t.ord = 0
WHERE t.class_id NOT IN (
  SELECT bp.class_id FROM arena_bots ab2
  JOIN arena_bot_profiles bp ON bp.profile_id = ab2.profile_id
  JOIN classes c ON c.class_id = bp.class_id
  WHERE bp.pool_tag = 'elite' AND bp.name <> CONCAT(c.class_name, ' Elite Fúria') COLLATE utf8mb4_0900_ai_ci);

UPDATE arena_bots ab
JOIN tmp_bot_split sp ON sp.bot_player_id = ab.bot_player_id
JOIN tmp_bot_profile t ON t.class_id = sp.class_id AND t.ord = sp.ord
SET ab.profile_id = t.profile_id;

COMMIT;

DROP TEMPORARY TABLE IF EXISTS tmp_bot_set, tmp_bot_profile, tmp_bot_kit_new, tmp_bot_split;

-- Conferência: 24 perfis, 11 itens em cada kit e 2 ou 3 bots por perfil.
SELECT bp.profile_id, bp.name,
       (SELECT COUNT(*) FROM arena_bot_kits k WHERE k.profile_id = bp.profile_id) AS itens_no_kit,
       (SELECT COUNT(*) FROM arena_bots ab WHERE ab.profile_id = bp.profile_id) AS bots
FROM arena_bot_profiles bp
WHERE bp.pool_tag = 'elite'
ORDER BY bp.class_id, bp.profile_id;
