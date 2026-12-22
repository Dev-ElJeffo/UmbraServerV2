-- seed_dungeon_vael_thorn_spawns.sql — spawns do molde VAEL_THORN e entrada da instância.
-- GERADO por tools/dungeon/dungeon_layout.py a partir de tools/dungeon/vael_thorn_layout.json.
-- Não editar à mão: mude a planta e gere de novo. Idempotente: apaga e recria os NPCs do molde.
-- Pré-requisito: seed_dungeon_vael_thorn.sql (templates 501..511 e o instance_template) e
-- add_npc_instances_pack_group.sql (E5: o group da planta vira o pack_group, que puxa o grupo junto).
-- Coordenadas LOCAIS do level (a zone soma a origem da cópia). Depois: reload_npcs/reload_instances.
SET NAMES utf8mb4;
SET @tpl := (SELECT instance_template_id FROM instance_templates WHERE code = 'VAEL_THORN');
UPDATE instance_templates SET entry_x = 0.0, entry_y = 0.0, entry_z = 150.0, entry_yaw = 0.0 WHERE instance_template_id = @tpl;
DELETE FROM npc_instances WHERE instance_template_id = @tpl AND @tpl IS NOT NULL;
-- sentinel (trash, grupo nave_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 501, 0, 2400.0, 0.0, -250.0, 180.0, 2400.0, 0.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'nave_sul' FROM npc_templates nt WHERE nt.npc_template_id = 501 AND @tpl IS NOT NULL;
-- archer (trash, grupo nave_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 502, 0, 2800.0, -400.0, -250.0, 180.0, 2800.0, -400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'nave_sul' FROM npc_templates nt WHERE nt.npc_template_id = 502 AND @tpl IS NOT NULL;
-- archer (trash, grupo nave_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 502, 0, 2800.0, 400.0, -250.0, 180.0, 2800.0, 400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'nave_sul' FROM npc_templates nt WHERE nt.npc_template_id = 502 AND @tpl IS NOT NULL;
-- sentinel (trash, grupo nave_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 501, 0, 4000.0, -400.0, -250.0, 180.0, 4000.0, -400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'nave_norte' FROM npc_templates nt WHERE nt.npc_template_id = 501 AND @tpl IS NOT NULL;
-- acolyte (trash, grupo nave_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 503, 0, 4000.0, 400.0, -250.0, 180.0, 4000.0, 400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'nave_norte' FROM npc_templates nt WHERE nt.npc_template_id = 503 AND @tpl IS NOT NULL;
-- ghoul (trash, grupo nave_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 504, 0, 3600.0, 0.0, -250.0, 180.0, 3600.0, 0.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'nave_norte' FROM npc_templates nt WHERE nt.npc_template_id = 504 AND @tpl IS NOT NULL;
-- stitched_carcass (trash, grupo circulo)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 508, 0, 6400.0, 0.0, -250.0, 180.0, 6400.0, 0.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'circulo' FROM npc_templates nt WHERE nt.npc_template_id = 508 AND @tpl IS NOT NULL;
-- fallen_knight (trash, grupo circulo)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 506, 0, 7200.0, -400.0, -250.0, 180.0, 7200.0, -400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'circulo' FROM npc_templates nt WHERE nt.npc_template_id = 506 AND @tpl IS NOT NULL;
-- bone_weaver (trash, grupo circulo)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 507, 0, 7200.0, 400.0, -250.0, 180.0, 7200.0, 400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'circulo' FROM npc_templates nt WHERE nt.npc_template_id = 507 AND @tpl IS NOT NULL;
-- bone_hound (trash, grupo circulo)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 505, 0, 5600.0, -1200.0, -250.0, 180.0, 5600.0, -1200.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'circulo' FROM npc_templates nt WHERE nt.npc_template_id = 505 AND @tpl IS NOT NULL;
-- bone_hound (trash, grupo circulo)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 505, 0, 5600.0, 1200.0, -250.0, 180.0, 5600.0, 1200.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'circulo' FROM npc_templates nt WHERE nt.npc_template_id = 505 AND @tpl IS NOT NULL;
-- bone_hound (trash, grupo catacumbas_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 505, 0, 8400.0, -5200.0, -250.0, 180.0, 8400.0, -5200.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'catacumbas_norte' FROM npc_templates nt WHERE nt.npc_template_id = 505 AND @tpl IS NOT NULL;
-- bone_hound (trash, grupo catacumbas_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 505, 0, 8400.0, -4400.0, -250.0, 180.0, 8400.0, -4400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'catacumbas_norte' FROM npc_templates nt WHERE nt.npc_template_id = 505 AND @tpl IS NOT NULL;
-- ghoul (trash, grupo catacumbas_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 504, 0, 7600.0, -4800.0, -250.0, 180.0, 7600.0, -4800.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'catacumbas_norte' FROM npc_templates nt WHERE nt.npc_template_id = 504 AND @tpl IS NOT NULL;
-- bone_hound (trash, grupo catacumbas_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 505, 0, 4400.0, -5200.0, -250.0, 0.0, 4400.0, -5200.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'catacumbas_sul' FROM npc_templates nt WHERE nt.npc_template_id = 505 AND @tpl IS NOT NULL;
-- bone_hound (trash, grupo catacumbas_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 505, 0, 4400.0, -4400.0, -250.0, 0.0, 4400.0, -4400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'catacumbas_sul' FROM npc_templates nt WHERE nt.npc_template_id = 505 AND @tpl IS NOT NULL;
-- ghoul (trash, grupo catacumbas_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 504, 0, 5200.0, -4800.0, -250.0, 0.0, 5200.0, -4800.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'catacumbas_sul' FROM npc_templates nt WHERE nt.npc_template_id = 504 AND @tpl IS NOT NULL;
-- grimfang (boss, grupo grimfang)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 510, 0, 6400.0, -4800.0, -250.0, 90.0, 6400.0, -4800.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'boss', 'grimfang' FROM npc_templates nt WHERE nt.npc_template_id = 510 AND @tpl IS NOT NULL;
-- sentinel (trash, grupo jaulas_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 501, 0, 8400.0, 4400.0, -250.0, 180.0, 8400.0, 4400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'jaulas_norte' FROM npc_templates nt WHERE nt.npc_template_id = 501 AND @tpl IS NOT NULL;
-- archer (trash, grupo jaulas_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 502, 0, 8400.0, 5200.0, -250.0, 180.0, 8400.0, 5200.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'jaulas_norte' FROM npc_templates nt WHERE nt.npc_template_id = 502 AND @tpl IS NOT NULL;
-- acolyte (trash, grupo jaulas_norte)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 503, 0, 7600.0, 4800.0, -250.0, 180.0, 7600.0, 4800.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'jaulas_norte' FROM npc_templates nt WHERE nt.npc_template_id = 503 AND @tpl IS NOT NULL;
-- sentinel (trash, grupo jaulas_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 501, 0, 4400.0, 5200.0, -250.0, 0.0, 4400.0, 5200.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'jaulas_sul' FROM npc_templates nt WHERE nt.npc_template_id = 501 AND @tpl IS NOT NULL;
-- archer (trash, grupo jaulas_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 502, 0, 4400.0, 4400.0, -250.0, 0.0, 4400.0, 4400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'jaulas_sul' FROM npc_templates nt WHERE nt.npc_template_id = 502 AND @tpl IS NOT NULL;
-- acolyte (trash, grupo jaulas_sul)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 503, 0, 5200.0, 4800.0, -250.0, 0.0, 5200.0, 4800.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'jaulas_sul' FROM npc_templates nt WHERE nt.npc_template_id = 503 AND @tpl IS NOT NULL;
-- mordrek (boss, grupo mordrek)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 509, 0, 6400.0, 4800.0, -250.0, 270.0, 6400.0, 4800.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'boss', 'mordrek' FROM npc_templates nt WHERE nt.npc_template_id = 509 AND @tpl IS NOT NULL;
-- sentinel (trash, grupo corredor_altar)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 501, 0, 8800.0, -400.0, -250.0, 180.0, 8800.0, -400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'corredor_altar' FROM npc_templates nt WHERE nt.npc_template_id = 501 AND @tpl IS NOT NULL;
-- sentinel (trash, grupo corredor_altar)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 501, 0, 8800.0, 400.0, -250.0, 180.0, 8800.0, 400.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'corredor_altar' FROM npc_templates nt WHERE nt.npc_template_id = 501 AND @tpl IS NOT NULL;
-- acolyte (trash, grupo altar)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 503, 0, 9600.0, -2000.0, -250.0, 90.0, 9600.0, -2000.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'altar' FROM npc_templates nt WHERE nt.npc_template_id = 503 AND @tpl IS NOT NULL;
-- acolyte (trash, grupo altar)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 503, 0, 9600.0, 2000.0, -250.0, 270.0, 9600.0, 2000.0, -250.0, nt.max_health, nt.max_mana, 0, @tpl, 'trash', 'altar' FROM npc_templates nt WHERE nt.npc_template_id = 503 AND @tpl IS NOT NULL;
-- vael_thorn (final_boss, grupo vael_thorn)
INSERT INTO npc_instances (npc_template_id, zone_id, pos_x, pos_y, pos_z, yaw, home_x, home_y, home_z, current_health, current_mana, is_dead, instance_template_id, dungeon_role, pack_group) SELECT 511, 0, 10800.0, 0.0, -100.0, 180.0, 10800.0, 0.0, -100.0, nt.max_health, nt.max_mana, 0, @tpl, 'final_boss', 'vael_thorn' FROM npc_templates nt WHERE nt.npc_template_id = 511 AND @tpl IS NOT NULL;
