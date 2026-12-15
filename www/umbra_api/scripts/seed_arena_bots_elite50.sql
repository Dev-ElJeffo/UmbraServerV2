-- =============================================================================
-- Arena: bots Elite 50 (testes de combate e de equipamento). Guia: docs_main/GUIA_ARENA_BOTS_UE561.md.
-- Rodar DEPOIS de create_arena_bots.sql e add_arena_bot_groups.sql.
--
-- Cria, por classe:
--   - perfil "<Classe> Elite 50" (pool_tag 'elite', nível fixo 50, cérebro de jogador bom);
--   - kit do nível 50: em cada slot, o melhor item que a classe pode usar até o nível 50
--     (maior required_level, depois a raridade mais alta), refino +5;
--   - 10 bots com nome de jogador (lista abaixo), na conta de sistema umbra_bots.
-- Skills: sem lista no perfil = todas as da classe com rank automático pelo nível (como um jogador
-- que aprendeu tudo). Atributos: os pontos de um jogador nível 50, pelo peso do perfil.
--
-- O kit é só um ponto de partida: troque as peças no Manager (Arena → Bots → Kit) para testar
-- conjuntos e acessórios. Rodar de novo não duplica nada (NOT EXISTS) nem mexe em kit já editado.
-- Depois: reload_arena (ou reiniciar a zone de arena).
-- =============================================================================

SET NAMES utf8mb4;

SET @bot_account = (SELECT id FROM accounts WHERE username = 'umbra_bots' LIMIT 1);

-- ---------------------------------------------------------------- perfis Elite 50
-- custom: os sliders ficam como estão aqui (o Manager não troca pela predefinição).
INSERT INTO arena_bot_profiles (
  name, class_id, enabled, name_pattern, difficulty, level_mode, fixed_level, level_offset,
  stat_str, stat_dex, stat_int, stat_vit, stat_luck,
  reaction_ms, aim_error_deg, aim_error_uu, dodge_chance, skill_usage_rate, focus_discipline,
  target_policy, role, preferred_range, heal_ally_below_pct, pool_tag)
SELECT CONCAT(c.class_name, ' Elite 50'), c.class_id, 1, '', 'custom', 'fixed', 50, 0,
       IF(c.class_id IN (1, 2), 60, 0),
       IF(c.class_id IN (5, 6), 60, 0),
       IF(c.class_id IN (3, 4), 60, 0),
       30, 10,
       250, 4.50, 30, 0.550, 0.920, 0.750,
       'lowest_hp', 'auto', 0, 55, 'elite'
FROM classes c
WHERE NOT EXISTS (SELECT 1 FROM arena_bot_profiles bp WHERE bp.class_id = c.class_id AND bp.pool_tag = 'elite');

-- ---------------------------------------------------------------- kit do nível 50
-- Arma (main_hand): só a da classe (allowed_class_ids com a classe ou, sem lista, o subtipo padrão
-- da classe). Demais slots: itens liberados para todas as classes ou para esta.
INSERT INTO arena_bot_kits (profile_id, level_min, level_max, item_template_id, refine_level)
SELECT ranked.profile_id, 1, 999, ranked.item_id, 5
FROM (
  SELECT bp.profile_id, it.item_id,
         ROW_NUMBER() OVER (
           PARTITION BY bp.profile_id, it.equipment_slot
           ORDER BY COALESCE(it.required_level, 1) DESC,
                    FIELD(it.rarity, 'common', 'uncommon', 'rare', 'epic', 'legendary') DESC,
                    it.item_id DESC) AS rn
  FROM arena_bot_profiles bp
  JOIN item_templates it
    ON it.equipment_slot NOT IN ('none', 'mount')
   AND COALESCE(it.required_level, 1) <= 50
   AND (
         (it.equipment_slot = 'main_hand' AND (
            JSON_CONTAINS(COALESCE(it.allowed_class_ids, JSON_ARRAY()), CAST(bp.class_id AS JSON))
            OR ((it.allowed_class_ids IS NULL OR JSON_LENGTH(it.allowed_class_ids) = 0)
                AND it.item_subtype = ELT(bp.class_id, 'axe', 'sword', 'scythe', 'staff', 'dagger', 'cestus'))))
      OR (it.equipment_slot <> 'main_hand' AND (
            it.allowed_class_ids IS NULL OR JSON_LENGTH(it.allowed_class_ids) = 0
            OR JSON_CONTAINS(it.allowed_class_ids, CAST(bp.class_id AS JSON))))
       )
  WHERE bp.pool_tag = 'elite'
    AND NOT EXISTS (SELECT 1 FROM arena_bot_kits k WHERE k.profile_id = bp.profile_id)
) ranked
WHERE ranked.rn = 1;

-- ---------------------------------------------------------------- 10 bots por classe
-- Nomes de jogador (até 20 caracteres, letras/números/_). Ordem: 10 por classe, pela ordem de class_id.
INSERT INTO players (
  account_id, character_name, level, experience, next_level_exp, pos_x, pos_y, pos_z, current_zone,
  health, max_health, mana, max_mana, stamina, max_stamina, strength, dexterity, intelligence, vitality,
  hair, head, class_id, faction_id, current_guild_id, equipped_title_id, selected_class, luck, pvp, chaos, honor,
  created_at, is_bot)
WITH names (idx, nm) AS (
  SELECT 1, 'Kaelthor' UNION ALL SELECT 2, 'Brunhart' UNION ALL SELECT 3, 'Rokvar' UNION ALL
  SELECT 4, 'Thorgrim_' UNION ALL SELECT 5, 'Valdrek' UNION ALL SELECT 6, 'Gorran' UNION ALL
  SELECT 7, 'Hroldan' UNION ALL SELECT 8, 'Skarn' UNION ALL SELECT 9, 'Ulfgar' UNION ALL
  SELECT 10, 'Dragmir' UNION ALL
  SELECT 11, 'Aldric' UNION ALL SELECT 12, 'Serafin' UNION ALL SELECT 13, 'Lucanor' UNION ALL
  SELECT 14, 'Ivellios' UNION ALL SELECT 15, 'Cassian' UNION ALL SELECT 16, 'Oriel' UNION ALL
  SELECT 17, 'Benedikt' UNION ALL SELECT 18, 'Galahor' UNION ALL SELECT 19, 'Theron_' UNION ALL
  SELECT 20, 'Marcellus' UNION ALL
  SELECT 21, 'Nyxara' UNION ALL SELECT 22, 'Morvhen' UNION ALL SELECT 23, 'Vesper' UNION ALL
  SELECT 24, 'Zarethis' UNION ALL SELECT 25, 'Lilith_Ash' UNION ALL SELECT 26, 'Corvane' UNION ALL
  SELECT 27, 'Ysolde' UNION ALL SELECT 28, 'Malachar' UNION ALL SELECT 29, 'Sorrowind' UNION ALL
  SELECT 30, 'Ebonveil' UNION ALL
  SELECT 31, 'Elowen' UNION ALL SELECT 32, 'Aurelia' UNION ALL SELECT 33, 'Mirabel' UNION ALL
  SELECT 34, 'Solenne' UNION ALL SELECT 35, 'Thessaly' UNION ALL SELECT 36, 'Ondine' UNION ALL
  SELECT 37, 'Celestin' UNION ALL SELECT 38, 'Paracel' UNION ALL SELECT 39, 'Ambrose_' UNION ALL
  SELECT 40, 'Liora' UNION ALL
  SELECT 41, 'Shadek' UNION ALL SELECT 42, 'Vexis' UNION ALL SELECT 43, 'Riven_' UNION ALL
  SELECT 44, 'Kestrel' UNION ALL SELECT 45, 'Sly_Nira' UNION ALL SELECT 46, 'Dusk' UNION ALL
  SELECT 47, 'Talon_X' UNION ALL SELECT 48, 'Zephra' UNION ALL SELECT 49, 'Nightjar' UNION ALL
  SELECT 50, 'Quillon' UNION ALL
  SELECT 51, 'Shen_Lao' UNION ALL SELECT 52, 'Ryuko' UNION ALL SELECT 53, 'Tavin' UNION ALL
  SELECT 54, 'Mei_Lun' UNION ALL SELECT 55, 'Kazuro' UNION ALL SELECT 56, 'Hanzo_' UNION ALL
  SELECT 57, 'Bao_Tien' UNION ALL SELECT 58, 'Jinwoo' UNION ALL SELECT 59, 'Tessai' UNION ALL
  SELECT 60, 'Kaito_Fist'
),
cls AS (
  SELECT c.*, ROW_NUMBER() OVER (ORDER BY c.class_id) AS ci FROM classes c
),
seq AS (
  SELECT 1 AS n UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4 UNION ALL SELECT 5 UNION ALL
  SELECT 6 UNION ALL SELECT 7 UNION ALL SELECT 8 UNION ALL SELECT 9 UNION ALL SELECT 10
)
SELECT @bot_account, nm.nm, 1, 0, 1000, 0.0, 0.0, 0.0, 'Tutorial',
       c.base_health, c.base_health, c.base_mana, c.base_mana, c.base_stamina, c.base_stamina,
       c.base_strength, c.base_dexterity, c.base_intelligence, c.base_vitality,
       0, 0, c.class_id, NULL, NULL, NULL, c.class_id, c.base_luck, 0, 0, 0,
       NOW(), 1
FROM cls c
JOIN seq ON 1 = 1
JOIN names nm ON nm.idx = (c.ci - 1) * 10 + seq.n
WHERE @bot_account IS NOT NULL
  AND EXISTS (SELECT 1 FROM arena_bot_profiles bp WHERE bp.class_id = c.class_id AND bp.pool_tag = 'elite')
  AND NOT EXISTS (SELECT 1 FROM players p WHERE p.character_name = nm.nm);

INSERT INTO player_stat_points (player_id, unspent_points)
SELECT p.id, 0 FROM players p
WHERE p.account_id = @bot_account
  AND NOT EXISTS (SELECT 1 FROM player_stat_points sp WHERE sp.player_id = p.id);

-- Pool: os bots novos (ainda fora de arena_bots) vão para o perfil Elite da classe.
INSERT INTO arena_bots (bot_player_id, profile_id)
SELECT p.id, (SELECT MIN(bp.profile_id) FROM arena_bot_profiles bp
              WHERE bp.class_id = p.class_id AND bp.pool_tag = 'elite')
FROM players p
WHERE p.account_id = @bot_account
  AND p.is_bot = 1
  AND EXISTS (SELECT 1 FROM arena_bot_profiles bp WHERE bp.class_id = p.class_id AND bp.pool_tag = 'elite')
  AND NOT EXISTS (SELECT 1 FROM arena_bots ab WHERE ab.bot_player_id = p.id);

-- Conferência: perfis, peças no kit e bots por perfil Elite.
SELECT bp.profile_id, bp.name,
       (SELECT COUNT(*) FROM arena_bot_kits k WHERE k.profile_id = bp.profile_id) AS itens_no_kit,
       (SELECT COUNT(*) FROM arena_bots ab WHERE ab.profile_id = bp.profile_id) AS bots
FROM arena_bot_profiles bp
WHERE bp.pool_tag = 'elite'
ORDER BY bp.class_id;
