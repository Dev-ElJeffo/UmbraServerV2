-- set_martial_hair_helmet.sql — 6 cabelos do Martial e a faixa com joia (elmo) dos 4 conjuntos nível 50.
--
-- Assets (umbra_gear_rig.py etapa "extras", ref = cabeça, + import_class_gear.py, 2026-12-21):
--   /Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair1..6   (material M_Umbra_Hair; cor = players.hair_color)
--   /Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Helmet           (+ MI_Mart_M_Helmet_<Cor> e ICO_Mart_M_Helmet_<Cor>)
--   Cabelos: 1 curto, 2 curto + barba, 3 longo, 4 longo + barba, 5 careca + barba, 6 careca com costeleta.
--   A barba faz parte da malha do cabelo e usa a mesma cor (hair_color).
--
-- 1) Catálogo: hair part_id 1..6 da classe 6 (antes não havia nenhum).
-- 2) Personagens com hair > 6 voltam para o 1 (hoje: nenhum). Quem já tinha 1..6 passa a ver a malha nova.
-- 3) Elmos 580/590/600/610: malha + cor do conjunto + ícone. hide_hair = false; esconder o cabelo é decisão
--    caso a caso no Manager (Itens > visual).
-- 4) Bots Martial sem cabelo (hair = 0) recebem um dos 6, fixo pelo id.
--
-- Idempotente. Desfazer: archive/db_backups/martial_hair_helmet_antes_20261221.sql (elmos e players).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_martial_hair_helmet.sql
SET NAMES utf8mb4;
START TRANSACTION;

DELETE FROM player_appearance_parts
WHERE part_type = 'hair' AND class_id = 6;

INSERT INTO player_appearance_parts (part_type, part_id, class_id, mesh_path, attach_socket, is_enabled)
VALUES
  ('hair', 1, 6, '/Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair1.SK_UmbraM_Martial_Hair1', 'head', 1),
  ('hair', 2, 6, '/Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair2.SK_UmbraM_Martial_Hair2', 'head', 1),
  ('hair', 3, 6, '/Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair3.SK_UmbraM_Martial_Hair3', 'head', 1),
  ('hair', 4, 6, '/Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair4.SK_UmbraM_Martial_Hair4', 'head', 1),
  ('hair', 5, 6, '/Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair5.SK_UmbraM_Martial_Hair5', 'head', 1),
  ('hair', 6, 6, '/Game/Characters/Umbra/MartialV2/Hair/SK_UmbraM_Martial_Hair6.SK_UmbraM_Martial_Hair6', 'head', 1);

UPDATE players
SET hair = 1
WHERE class_id = 6 AND hair > 6;

UPDATE item_templates t
JOIN (
  SELECT 'offense' AS chave, 'Black' AS cor UNION ALL
  SELECT 'defense', 'Blue' UNION ALL
  SELECT 'pvp', 'Purple' UNION ALL
  SELECT 'pve', 'Green'
) c ON t.item_description LIKE CONCAT('%[conjunto:', c.chave, '\_martial\_armadura]')
SET t.visual_meshes_json = JSON_OBJECT(
      'default', JSON_ARRAY(JSON_OBJECT(
        'slot', 'head',
        'part', 'Faixa',
        'path', '/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Helmet.SK_UmbraM_Martial_Helmet',
        'material', CONCAT('/Game/Characters/Umbra/MartialV2/Materials/Variants/MI_Mart_M_Helmet_', c.cor,
                           '.MI_Mart_M_Helmet_', c.cor))),
      'by_class', JSON_OBJECT()),
    t.icon_path = CONCAT('/Game/Characters/Umbra/MartialV2/ICO_Mart_M_Helmet_', c.cor)
WHERE t.required_level = 50
  AND t.equipment_slot = 'head';

UPDATE players p
JOIN arena_bots b ON b.bot_player_id = p.id
SET p.hair = 1 + (p.id % 6)
WHERE p.class_id = 6 AND p.hair = 0;

COMMIT;

-- Conferência: 6 cabelos, 4 elmos, 20 bots
SELECT part_id, mesh_path FROM player_appearance_parts WHERE part_type = 'hair' AND class_id = 6 ORDER BY part_id;
SELECT item_id, icon_path FROM item_templates
WHERE required_level = 50 AND equipment_slot = 'head' AND item_description LIKE '%\_martial\_armadura]%';
SELECT COUNT(*) AS bots_martial_com_cabelo FROM players p JOIN arena_bots b ON b.bot_player_id = p.id
WHERE p.class_id = 6 AND p.hair > 0;
