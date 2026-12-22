-- set_alchemist_hair.sql — 5 cabelos do Alchemist (o elmo dele continua sendo os óculos, Goggles).
--
-- Assets (umbra_gear_rig.py etapa "extras", ref = cabeça, + import_class_gear.py, 2026-12-22):
--   /Game/Characters/Umbra/AlchemistV2/Hair/SK_UmbraM_Alchemist_Hair1..5   (material M_Umbra_Hair; cor = players.hair_color)
--
-- 1) Catálogo: hair part_id 1..5 da classe 4 (antes não havia nenhum).
-- 2) Personagens com hair > 5 voltam para o 1 (hoje: nenhum). Quem já tinha 1..5 passa a ver a malha nova.
-- 3) Bots Alchemist sem cabelo (hair = 0) recebem um dos 5, fixo pelo id.
--
-- Idempotente. Desfazer: archive/db_backups/alchemist_hair_antes_20261222.sql (players).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_alchemist_hair.sql
SET NAMES utf8mb4;
START TRANSACTION;

DELETE FROM player_appearance_parts
WHERE part_type = 'hair' AND class_id = 4;

INSERT INTO player_appearance_parts (part_type, part_id, class_id, mesh_path, attach_socket, is_enabled)
VALUES
  ('hair', 1, 4, '/Game/Characters/Umbra/AlchemistV2/Hair/SK_UmbraM_Alchemist_Hair1.SK_UmbraM_Alchemist_Hair1', 'head', 1),
  ('hair', 2, 4, '/Game/Characters/Umbra/AlchemistV2/Hair/SK_UmbraM_Alchemist_Hair2.SK_UmbraM_Alchemist_Hair2', 'head', 1),
  ('hair', 3, 4, '/Game/Characters/Umbra/AlchemistV2/Hair/SK_UmbraM_Alchemist_Hair3.SK_UmbraM_Alchemist_Hair3', 'head', 1),
  ('hair', 4, 4, '/Game/Characters/Umbra/AlchemistV2/Hair/SK_UmbraM_Alchemist_Hair4.SK_UmbraM_Alchemist_Hair4', 'head', 1),
  ('hair', 5, 4, '/Game/Characters/Umbra/AlchemistV2/Hair/SK_UmbraM_Alchemist_Hair5.SK_UmbraM_Alchemist_Hair5', 'head', 1);

UPDATE players
SET hair = 1
WHERE class_id = 4 AND hair > 5;

UPDATE players p
JOIN arena_bots b ON b.bot_player_id = p.id
SET p.hair = 1 + (p.id % 5)
WHERE p.class_id = 4 AND p.hair = 0;

COMMIT;

-- Conferência: 5 cabelos, 30 bots
SELECT part_id, mesh_path FROM player_appearance_parts WHERE part_type = 'hair' AND class_id = 4 ORDER BY part_id;
SELECT COUNT(*) AS bots_alchemist_com_cabelo FROM players p JOIN arena_bots b ON b.bot_player_id = p.id
WHERE p.class_id = 4 AND p.hair > 0;
