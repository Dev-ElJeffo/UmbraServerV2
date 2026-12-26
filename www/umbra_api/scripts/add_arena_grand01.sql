-- add_arena_grand01.sql — Grande Arena (Lvl_Arena_Grand01) e origens separadas por mapa de arena.
-- Guia: docs_main/GUIA_INSTANCIA_CEU_ARENAS_UE561.md. Rodar DEPOIS de add_instance_templates_sky.sql
-- (e dos scripts da arena: add_instance_templates_arena.sql, add_arena_spectators.sql, add_arena_spectate_maps.sql).
--
-- As vagas das cópias são por molde: moldes com a mesma origem empilham cópias no mesmo lugar.
-- Cada mapa de arena ganha a sua faixa em X (Y vai de -900000 a +750000 com 12 cópias de 150000; tudo dentro
-- de ±1.000.000, o limite validado pelo Manager):
--   Ringue X 600000 (como estava) · Coliseu X -600000 · Grande Arena X -300000.
-- Idempotente. Depois de aplicar: reload_instances (ou reiniciar a zone de arena) e reload_navmesh.

UPDATE instance_templates SET origin_x = -600000, origin_y = -900000
WHERE code = 'ARENA_COLISEUM01' AND origin_x = 600000 AND origin_y = -900000;

INSERT INTO instance_templates
  (code, name, description, zone_id, map_path, origin_x, origin_y, origin_z, slot_spacing,
   entry_x, entry_y, entry_z, entry_yaw, min_level, max_players, party_required, time_limit_minutes,
   empty_close_seconds, max_copies, is_active, is_dungeon,
   is_arena, arena_modes, team_a_spawns_json, team_b_spawns_json, spawn_radius, floor_z, obstacles_json,
   spectator_spawns_json, spectator_radius, arena_display_name, arena_thumb_path, arena_in_rotation,
   sky_mesh_path, sky_material_path, sky_scale, sky_offset_z)
SELECT 'ARENA_GRAND01', 'Grande Arena', 'Arena redonda de ~110 m com pilares e ruínas baixas (3x3 e 5x5).', 0,
   '/Game/Maps/Arena/Lvl_Arena_Grand01.Lvl_Arena_Grand01', -300000, -900000, 0, 150000,
   0, 0, 150, 0, 1, 10, 0, 0,
   120, 12, 1, 0,
   1, '3,5', '[{"x":-4300,"y":0,"z":120,"yaw":0}]', '[{"x":4300,"y":0,"z":120,"yaw":180}]', 700, 0, NULL,
   '[{"x":5196,"y":3000,"z":750,"yaw":-150},{"x":3000,"y":5196,"z":750,"yaw":-120},{"x":-3000,"y":5196,"z":750,"yaw":-60},{"x":-5196,"y":3000,"z":750,"yaw":-30},{"x":-5196,"y":-3000,"z":750,"yaw":30},{"x":-3000,"y":-5196,"z":750,"yaw":60},{"x":3000,"y":-5196,"z":750,"yaw":120},{"x":5196,"y":-3000,"z":750,"yaw":150}]', 300, 'Grande Arena', '', 1,
   '/Game/Necropolis/Placeables/Scenery/SM_SkyDome.SM_SkyDome', '/Game/Necropolis/Materials/MasterMaterials/M_Sky.M_Sky', 100, 0
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM instance_templates WHERE code = 'ARENA_GRAND01');
