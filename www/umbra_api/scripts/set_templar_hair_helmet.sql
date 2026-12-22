-- set_templar_hair_helmet.sql — 5 cabelos da Templar e o elmo (tiara alada) dos 4 conjuntos nível 50.
--
-- Assets (umbra_gear_rig.py etapa "extras" + import_class_gear.py, 2026-12-21):
--   /Game/Characters/Umbra/TemplarV2/Hair/SK_UmbraF_Templar_Hair1..5   (material M_Umbra_Hair; cor = players.hair_color)
--   /Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Helmet           (+ MI_Temp_F_Helmet_<Cor> e ICO_Temp_F_Helmet_<Cor>)
--
-- 1) Catálogo: hair part_id 1..5 da classe 2 (aparecem nas setas de Cabelo da criação).
-- 2) Elmos 420/430/440/450: malha + cor do conjunto + ícone. A tiara fica na testa: NÃO esconde o cabelo.
-- 3) Bots Templar sem cabelo (hair = 0) recebem um dos 5, fixo pelo id. Personagens de jogadores não mudam.
--
-- Idempotente. Desfazer: DELETE dos hair da classe 2; visual_meshes_json/icon_path NULL nos 4 elmos;
-- bots: archive/db_backups/players_bots_antes_cores_20261221.sql (hair era 0 em todos).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_templar_hair_helmet.sql
SET NAMES utf8mb4;
START TRANSACTION;

INSERT INTO player_appearance_parts (part_type, part_id, class_id, mesh_path, attach_socket, is_enabled)
VALUES
  ('hair', 1, 2, '/Game/Characters/Umbra/TemplarV2/Hair/SK_UmbraF_Templar_Hair1.SK_UmbraF_Templar_Hair1', 'head', 1),
  ('hair', 2, 2, '/Game/Characters/Umbra/TemplarV2/Hair/SK_UmbraF_Templar_Hair2.SK_UmbraF_Templar_Hair2', 'head', 1),
  ('hair', 3, 2, '/Game/Characters/Umbra/TemplarV2/Hair/SK_UmbraF_Templar_Hair3.SK_UmbraF_Templar_Hair3', 'head', 1),
  ('hair', 4, 2, '/Game/Characters/Umbra/TemplarV2/Hair/SK_UmbraF_Templar_Hair4.SK_UmbraF_Templar_Hair4', 'head', 1),
  ('hair', 5, 2, '/Game/Characters/Umbra/TemplarV2/Hair/SK_UmbraF_Templar_Hair5.SK_UmbraF_Templar_Hair5', 'head', 1)
ON DUPLICATE KEY UPDATE
  mesh_path = VALUES(mesh_path),
  attach_socket = VALUES(attach_socket),
  is_enabled = VALUES(is_enabled);

UPDATE item_templates t
JOIN (
  SELECT 'offense' AS chave, 'Black' AS cor UNION ALL
  SELECT 'defense', 'Blue' UNION ALL
  SELECT 'pvp', 'Purple' UNION ALL
  SELECT 'pve', 'Green'
) c ON t.item_description LIKE CONCAT('%[conjunto:', c.chave, '\_templar\_armadura]')
SET t.visual_meshes_json = JSON_OBJECT(
      'default', JSON_ARRAY(JSON_OBJECT(
        'slot', 'head',
        'part', 'Tiara',
        'path', '/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Helmet.SK_UmbraF_Templar_Helmet',
        'material', CONCAT('/Game/Characters/Umbra/TemplarV2/Materials/Variants/MI_Temp_F_Helmet_', c.cor,
                           '.MI_Temp_F_Helmet_', c.cor))),
      'by_class', JSON_OBJECT()),
    t.icon_path = CONCAT('/Game/Characters/Umbra/TemplarV2/ICO_Temp_F_Helmet_', c.cor)
WHERE t.required_level = 50
  AND t.equipment_slot = 'head';

UPDATE players p
JOIN arena_bots b ON b.bot_player_id = p.id
SET p.hair = 1 + (p.id % 5)
WHERE p.class_id = 2 AND p.hair = 0;

COMMIT;

-- Conferência: 5 cabelos, 4 elmos, 30 bots
SELECT COUNT(*) AS cabelos_templar FROM player_appearance_parts WHERE part_type = 'hair' AND class_id = 2;
SELECT item_id, icon_path FROM item_templates
WHERE required_level = 50 AND equipment_slot = 'head' AND item_description LIKE '%\_templar\_armadura]%';
SELECT COUNT(*) AS bots_templar_com_cabelo FROM players p JOIN arena_bots b ON b.bot_player_id = p.id
WHERE p.class_id = 2 AND p.hair > 0;
