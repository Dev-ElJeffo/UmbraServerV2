-- set_darkmage_hair_helmet.sql — 5 cabelos da DarkMage e o chapéu de bruxa dos 4 conjuntos nível 50.
--
-- Assets (umbra_gear_rig.py etapa "extras", ref = cabeça, + import_class_gear.py, 2026-12-21):
--   /Game/Characters/Umbra/DarkMageV2/Hair/SK_UmbraF_DarkMage_Hair1..5   (material M_Umbra_Hair; cor = players.hair_color)
--   /Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Helmet           (+ MI_Dark_F_Helmet_<Cor> e ICO_Dark_F_Helmet_<Cor>)
--   Hair1 e Hair5 usam as mesmas malhas dos cabelos 1 e 5 da Templar, riggadas na cabeça da DarkMage.
--
-- 1) Catálogo: hair part_id 1..5 da classe 3 (antes não havia nenhum).
-- 2) Personagens com hair > 5 voltam para o 1 (hoje: nenhum). Quem já tinha 1..5 passa a ver a malha nova.
-- 3) Elmos 460/470/480/490: malha + cor do conjunto + ícone. hide_hair = false; esconder o cabelo é decisão
--    caso a caso no Manager (Itens > visual).
-- 4) Bots DarkMage sem cabelo (hair = 0) recebem um dos 5, fixo pelo id.
--
-- Idempotente. Desfazer: archive/db_backups/darkmage_hair_helmet_antes_20261221.sql (elmos e players).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_darkmage_hair_helmet.sql
SET NAMES utf8mb4;
START TRANSACTION;

DELETE FROM player_appearance_parts
WHERE part_type = 'hair' AND class_id = 3;

INSERT INTO player_appearance_parts (part_type, part_id, class_id, mesh_path, attach_socket, is_enabled)
VALUES
  ('hair', 1, 3, '/Game/Characters/Umbra/DarkMageV2/Hair/SK_UmbraF_DarkMage_Hair1.SK_UmbraF_DarkMage_Hair1', 'head', 1),
  ('hair', 2, 3, '/Game/Characters/Umbra/DarkMageV2/Hair/SK_UmbraF_DarkMage_Hair2.SK_UmbraF_DarkMage_Hair2', 'head', 1),
  ('hair', 3, 3, '/Game/Characters/Umbra/DarkMageV2/Hair/SK_UmbraF_DarkMage_Hair3.SK_UmbraF_DarkMage_Hair3', 'head', 1),
  ('hair', 4, 3, '/Game/Characters/Umbra/DarkMageV2/Hair/SK_UmbraF_DarkMage_Hair4.SK_UmbraF_DarkMage_Hair4', 'head', 1),
  ('hair', 5, 3, '/Game/Characters/Umbra/DarkMageV2/Hair/SK_UmbraF_DarkMage_Hair5.SK_UmbraF_DarkMage_Hair5', 'head', 1);

UPDATE players
SET hair = 1
WHERE class_id = 3 AND hair > 5;

UPDATE item_templates t
JOIN (
  SELECT 'offense' AS chave, 'Black' AS cor UNION ALL
  SELECT 'defense', 'Blue' UNION ALL
  SELECT 'pvp', 'Purple' UNION ALL
  SELECT 'pve', 'Green'
) c ON t.item_description LIKE CONCAT('%[conjunto:', c.chave, '\_darkmage\_armadura]')
SET t.visual_meshes_json = JSON_OBJECT(
      'default', JSON_ARRAY(JSON_OBJECT(
        'slot', 'head',
        'part', 'Chapéu',
        'path', '/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Helmet.SK_UmbraF_DarkMage_Helmet',
        'material', CONCAT('/Game/Characters/Umbra/DarkMageV2/Materials/Variants/MI_Dark_F_Helmet_', c.cor,
                           '.MI_Dark_F_Helmet_', c.cor))),
      'by_class', JSON_OBJECT()),
    t.icon_path = CONCAT('/Game/Characters/Umbra/DarkMageV2/ICO_Dark_F_Helmet_', c.cor)
WHERE t.required_level = 50
  AND t.equipment_slot = 'head';

UPDATE players p
JOIN arena_bots b ON b.bot_player_id = p.id
SET p.hair = 1 + (p.id % 5)
WHERE p.class_id = 3 AND p.hair = 0;

COMMIT;

-- Conferência: 5 cabelos, 4 elmos, 30 bots
SELECT part_id, mesh_path FROM player_appearance_parts WHERE part_type = 'hair' AND class_id = 3 ORDER BY part_id;
SELECT item_id, icon_path FROM item_templates
WHERE required_level = 50 AND equipment_slot = 'head' AND item_description LIKE '%\_darkmage\_armadura]%';
SELECT COUNT(*) AS bots_darkmage_com_cabelo FROM players p JOIN arena_bots b ON b.bot_player_id = p.id
WHERE p.class_id = 3 AND p.hair > 0;
