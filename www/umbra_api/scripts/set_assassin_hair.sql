-- set_assassin_hair.sql — 5 cabelos do Assassin; o capuz (elmo) dos 4 conjuntos nível 50 passa a esconder o cabelo.
--
-- Assets (umbra_gear_rig.py etapa "extras", ref = cabeça, + import_class_gear.py, 2026-12-22):
--   /Game/Characters/Umbra/AssassinV2/Hair/SK_UmbraM_Assassin_Hair1..5   (material M_Umbra_Hair; cor = players.hair_color)
--   1 topete, 2 penteado para trás, 3 ondulado, 4 repartido, 5 longo até os ombros.
--
-- 1) Catálogo: hair part_id 1..5 da classe 5 (antes não havia nenhum).
-- 2) Personagens com hair > 5 voltam para o 1 (hoje: nenhum). Quem já tinha 1..5 passa a ver a malha nova.
-- 3) Capuzes 540/550/560/570: hide_hair = true (decisão do usuário: o capuz cobre a cabeça, o cabelo não cabe).
-- 4) Bots Assassin sem cabelo (hair = 0) recebem um dos 5, fixo pelo id.
--
-- Idempotente. Desfazer: archive/db_backups/assassin_hair_antes_20261222.sql (capuzes e players).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_assassin_hair.sql
SET NAMES utf8mb4;
START TRANSACTION;

DELETE FROM player_appearance_parts
WHERE part_type = 'hair' AND class_id = 5;

INSERT INTO player_appearance_parts (part_type, part_id, class_id, mesh_path, attach_socket, is_enabled)
VALUES
  ('hair', 1, 5, '/Game/Characters/Umbra/AssassinV2/Hair/SK_UmbraM_Assassin_Hair1.SK_UmbraM_Assassin_Hair1', 'head', 1),
  ('hair', 2, 5, '/Game/Characters/Umbra/AssassinV2/Hair/SK_UmbraM_Assassin_Hair2.SK_UmbraM_Assassin_Hair2', 'head', 1),
  ('hair', 3, 5, '/Game/Characters/Umbra/AssassinV2/Hair/SK_UmbraM_Assassin_Hair3.SK_UmbraM_Assassin_Hair3', 'head', 1),
  ('hair', 4, 5, '/Game/Characters/Umbra/AssassinV2/Hair/SK_UmbraM_Assassin_Hair4.SK_UmbraM_Assassin_Hair4', 'head', 1),
  ('hair', 5, 5, '/Game/Characters/Umbra/AssassinV2/Hair/SK_UmbraM_Assassin_Hair5.SK_UmbraM_Assassin_Hair5', 'head', 1);

UPDATE players
SET hair = 1
WHERE class_id = 5 AND hair > 5;

-- Capuz: a entrada do slot head esconde o cabelo.
UPDATE item_templates
SET visual_meshes_json = JSON_SET(visual_meshes_json, '$.default[0].hide_hair', CAST('true' AS JSON))
WHERE required_level = 50
  AND equipment_slot = 'head'
  AND item_description LIKE '%\_assassin\_armadura]%'
  AND JSON_UNQUOTE(JSON_EXTRACT(visual_meshes_json, '$.default[0].slot')) = 'head';

UPDATE players p
JOIN arena_bots b ON b.bot_player_id = p.id
SET p.hair = 1 + (p.id % 5)
WHERE p.class_id = 5 AND p.hair = 0;

COMMIT;

-- Conferência: 5 cabelos, 4 capuzes com hide_hair = true, 20 bots
SELECT part_id, mesh_path FROM player_appearance_parts WHERE part_type = 'hair' AND class_id = 5 ORDER BY part_id;
SELECT item_id, JSON_EXTRACT(visual_meshes_json, '$.default[0].hide_hair') AS hide_hair FROM item_templates
WHERE required_level = 50 AND equipment_slot = 'head' AND item_description LIKE '%\_assassin\_armadura]%';
SELECT COUNT(*) AS bots_assassin_com_cabelo FROM players p JOIN arena_bots b ON b.bot_player_id = p.id
WHERE p.class_id = 5 AND p.hair > 0;
