-- =============================================================================
-- A9 (combate action): skills de alvo único viram mira (PLANO_MIGRACAO_ACTION_UE561 §A9).
--
-- aim_mode: 1 círculo no chão, 3 linha, 4 investida, 5 cone, 6 projétil.
-- Aprovado pelo usuário em 2026-12-24 (tabela A9.2 como está; teleporte na direção da mira).
-- Precisa de add_skill_max_targets.sql antes. Idempotente (UPDATE por skill_key).
-- Depois: reload_skills pelo Manager, ou reiniciar a zone.
-- =============================================================================

SET NAMES utf8mb4;

-- Ataques básicos à distância: projétil (o golpe action dispara pelo 148).
UPDATE skills SET aim_mode = 6, shape_length = 1100, shape_width = 100, travel_speed = 2200, aim_flags = 0, max_targets = 0
 WHERE skill_id = 93 AND is_basic_attack = 1;
UPDATE skills SET aim_mode = 6, shape_length = 800, shape_width = 100, travel_speed = 2000, aim_flags = 0, max_targets = 0
 WHERE skill_id = 94 AND is_basic_attack = 1;

-- Barbarian
UPDATE skills SET aim_mode = 5, shape_length = 320, shape_angle_deg = 70, max_targets = 1 WHERE skill_id = 1;
-- Templar
UPDATE skills SET aim_mode = 6, shape_length = 800, shape_width = 120, travel_speed = 2200, aim_flags = 0, max_targets = 0 WHERE skill_id = 55;
-- DarkMage
UPDATE skills SET aim_mode = 6, shape_length = 1500, shape_width = 100, travel_speed = 2400, aim_flags = 0, max_targets = 0 WHERE skill_id = 17;
UPDATE skills SET aim_mode = 6, shape_length = 1200, shape_width = 100, travel_speed = 2200, aim_flags = 0, max_targets = 0 WHERE skill_id = 20;
UPDATE skills SET aim_mode = 6, shape_length = 1000, shape_width = 120, travel_speed = 2000, aim_flags = 0, max_targets = 0 WHERE skill_id = 24;
UPDATE skills SET aim_mode = 1, area_radius = 250, max_targets = 3 WHERE skill_id = 26;
UPDATE skills SET aim_mode = 1, area_radius = 250, max_targets = 1 WHERE skill_id = 28;
-- Assassin
UPDATE skills SET aim_mode = 5, shape_length = 290, shape_angle_deg = 60, max_targets = 1 WHERE skill_id = 79;
UPDATE skills SET aim_mode = 5, shape_length = 290, shape_angle_deg = 60, max_targets = 1 WHERE skill_id = 81;
UPDATE skills SET aim_mode = 5, shape_length = 290, shape_angle_deg = 45, max_targets = 1 WHERE skill_id = 86;
UPDATE skills SET aim_mode = 4, shape_length = 600, shape_width = 120, travel_speed = 2400, max_targets = 1 WHERE skill_id = 90;
-- Martial
UPDATE skills SET aim_mode = 5, shape_length = 310, shape_angle_deg = 70, max_targets = 1 WHERE skill_id = 31;
UPDATE skills SET aim_mode = 3, shape_length = 400, shape_width = 150, max_targets = 1 WHERE skill_id = 42;

-- Alcance mínimo para a mira: o range_max acompanha o comprimento da forma.
UPDATE skills SET range_max = GREATEST(range_max, shape_length)
 WHERE skill_id IN (1, 55, 17, 20, 24, 79, 81, 86, 90, 31, 42) AND shape_length > 0;
