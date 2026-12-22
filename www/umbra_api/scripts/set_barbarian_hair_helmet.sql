-- set_barbarian_hair_helmet.sql — 5 cabelos novos da Barbarian (substituem os 8 antigos) e o elmo com chifres
-- dos 4 conjuntos nível 50.
--
-- Assets (umbra_gear_rig.py etapa "extras" em modo in_place + import_class_gear.py, 2026-12-21):
--   /Game/Characters/Umbra/BarbarianV2/Hair/SK_UmbraF_Barbarian_Hair1..5   (material M_Umbra_Hair; cor = players.hair_color)
--   /Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Helmet           (+ MI_Barb_F_Helmet_<Cor> e ICO_Barb_F_Helmet_<Cor>)
--
-- 1) Catálogo: APAGA os cabelos antigos da classe 1 (barbarianhair01..08 em /Game/Characters/CharacterMeshes/Hair/
--    BarbarianHair) e cadastra hair part_id 1..5 com as malhas novas.
-- 2) Personagens com hair > 5 (cabelos 6..8 que deixam de existir) voltam para o 1. Quem usa 1..5 passa a ver a malha nova.
-- 3) Elmos 380/390/400/410: malha + cor do conjunto + ícone. hide_hair = false; esconder o cabelo é decisão
--    caso a caso no Manager (Itens > visual).
-- 4) Bots Barbarian sem cabelo (hair = 0) recebem um dos 5, fixo pelo id.
--
-- Idempotente. Desfazer: archive/db_backups/barbarian_hair_helmet_antes_20261221.sql (catálogo, elmos e players).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_barbarian_hair_helmet.sql
SET NAMES utf8mb4;
START TRANSACTION;

DELETE FROM player_appearance_parts
WHERE part_type = 'hair' AND class_id = 1;

INSERT INTO player_appearance_parts (part_type, part_id, class_id, mesh_path, attach_socket, is_enabled)
VALUES
  ('hair', 1, 1, '/Game/Characters/Umbra/BarbarianV2/Hair/SK_UmbraF_Barbarian_Hair1.SK_UmbraF_Barbarian_Hair1', 'head', 1),
  ('hair', 2, 1, '/Game/Characters/Umbra/BarbarianV2/Hair/SK_UmbraF_Barbarian_Hair2.SK_UmbraF_Barbarian_Hair2', 'head', 1),
  ('hair', 3, 1, '/Game/Characters/Umbra/BarbarianV2/Hair/SK_UmbraF_Barbarian_Hair3.SK_UmbraF_Barbarian_Hair3', 'head', 1),
  ('hair', 4, 1, '/Game/Characters/Umbra/BarbarianV2/Hair/SK_UmbraF_Barbarian_Hair4.SK_UmbraF_Barbarian_Hair4', 'head', 1),
  ('hair', 5, 1, '/Game/Characters/Umbra/BarbarianV2/Hair/SK_UmbraF_Barbarian_Hair5.SK_UmbraF_Barbarian_Hair5', 'head', 1);

UPDATE players
SET hair = 1
WHERE class_id = 1 AND hair > 5;

UPDATE item_templates t
JOIN (
  SELECT 'offense' AS chave, 'Black' AS cor UNION ALL
  SELECT 'defense', 'Blue' UNION ALL
  SELECT 'pvp', 'Purple' UNION ALL
  SELECT 'pve', 'Green'
) c ON t.item_description LIKE CONCAT('%[conjunto:', c.chave, '\_barbarian\_armadura]')
SET t.visual_meshes_json = JSON_OBJECT(
      'default', JSON_ARRAY(JSON_OBJECT(
        'slot', 'head',
        'part', 'Elmo',
        'path', '/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Helmet.SK_UmbraF_Barbarian_Helmet',
        'material', CONCAT('/Game/Characters/Umbra/BarbarianV2/Materials/Variants/MI_Barb_F_Helmet_', c.cor,
                           '.MI_Barb_F_Helmet_', c.cor))),
      'by_class', JSON_OBJECT()),
    t.icon_path = CONCAT('/Game/Characters/Umbra/BarbarianV2/ICO_Barb_F_Helmet_', c.cor)
WHERE t.required_level = 50
  AND t.equipment_slot = 'head';

UPDATE players p
JOIN arena_bots b ON b.bot_player_id = p.id
SET p.hair = 1 + (p.id % 5)
WHERE p.class_id = 1 AND p.hair = 0;

COMMIT;

-- Conferência: 5 cabelos, 4 elmos, 30 bots
SELECT part_id, mesh_path FROM player_appearance_parts WHERE part_type = 'hair' AND class_id = 1 ORDER BY part_id;
SELECT item_id, icon_path FROM item_templates
WHERE required_level = 50 AND equipment_slot = 'head' AND item_description LIKE '%\_barbarian\_armadura]%';
SELECT COUNT(*) AS bots_barbarian_com_cabelo FROM players p JOIN arena_bots b ON b.bot_player_id = p.id
WHERE p.class_id = 1 AND p.hair > 0;
