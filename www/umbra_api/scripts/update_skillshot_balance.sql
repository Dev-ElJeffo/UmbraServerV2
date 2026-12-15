-- ============================================================================
-- update_skillshot_balance.sql — balanço de distância + modos de mira (skill shot)
-- ----------------------------------------------------------------------------
-- Pré-requisito: add_skills_aim_shape.sql (colunas aim_mode/shape_*/travel_speed).
-- Idempotente: UPDATE por skill_key; skills de mob por INSERT ... ON DUPLICATE KEY.
-- Guia: docs_main/GUIA_SKILL_SHOT_UE561.md (seção "Configuração aplicada").
-- aim_mode: 0 alvo, 1 círculo mirado, 2 círculo no caster, 3 linha, 4 investida,
--           5 cone, 6 projétil, 7 salto. Distâncias em uu (100 = 1 m).
-- Depois de rodar: Manager → Skills → "Recarregar no Zone"; relogar o client.
-- ============================================================================

SET NAMES utf8mb4;

-- ---------------------------------------------------------------------------
-- 1) Skills de player
-- ---------------------------------------------------------------------------

-- Bárbaro
UPDATE skills SET aim_mode = 5, range_max = 350, area_radius = 0, shape_length = 350, shape_width = 0,
  shape_angle_deg = 100, travel_speed = 0, aim_flags = 0, requires_target = 0
  WHERE skill_key = 'BARB_RUIN_STRIKE';
UPDATE skills SET aim_mode = 4, range_max = 800, shape_length = 800, shape_width = 150,
  shape_angle_deg = 0, requires_target = 0
  WHERE skill_key = 'BARB_WILD_CHARGE';
UPDATE skills SET aim_mode = 2, range_max = 0, area_radius = 350, shape_length = 0, shape_width = 0,
  shape_angle_deg = 0, requires_target = 0
  WHERE skill_key = 'BARB_STOMP';
UPDATE skills SET aim_mode = 5, range_max = 350, shape_length = 350, shape_width = 0,
  shape_angle_deg = 90, requires_target = 0
  WHERE skill_key = 'BARB_RENDING_CUT';
UPDATE skills SET aim_mode = 6, range_max = 900, shape_length = 900, shape_width = 120,
  shape_angle_deg = 0, travel_speed = 2500, aim_flags = 0, requires_target = 0
  WHERE skill_key = 'BARB_CHAIN_THROW';
UPDATE skills SET aim_mode = 7, range_max = 700, area_radius = 300, shape_length = 700, shape_width = 0,
  shape_angle_deg = 0, requires_target = 0
  WHERE skill_key = 'BARB_CRUSHING_IMPACT';

-- Templário
UPDATE skills SET aim_mode = 1, range_max = 900, area_radius = 350, shape_length = 0, shape_width = 0,
  requires_target = 0
  WHERE skill_key = 'TEMP_ASH_LIGHT';
UPDATE skills SET range_max = 600 WHERE skill_key = 'TEMP_VOW_MARK';
UPDATE skills SET range_max = 700 WHERE skill_key = 'TEMP_FIELD_PRAYER';
UPDATE skills SET range_max = 600 WHERE skill_key = 'TEMP_INTERPOSITION';

-- Mago Sombrio
UPDATE skills SET aim_mode = 6, range_max = 1200, shape_length = 1200, shape_width = 120,
  travel_speed = 1800, aim_flags = 0, requires_target = 0
  WHERE skill_key = 'DMAGE_CRIMSON_MIST';
UPDATE skills SET aim_mode = 6, range_max = 1100, shape_length = 1100, shape_width = 120,
  travel_speed = 2000, aim_flags = 0, requires_target = 0
  WHERE skill_key = 'DMAGE_SHADOW_CHAINS';
UPDATE skills SET range_max = 1200 WHERE skill_key = 'DMAGE_DIMENSIONAL_MARK';
UPDATE skills SET range_max = 1200 WHERE skill_key = 'DMAGE_ARCANE_COLLAPSE';
UPDATE skills SET range_max = 900 WHERE skill_key = 'DMAGE_RUPTURE_SEAL';
UPDATE skills SET range_max = 800 WHERE skill_key = 'DMAGE_CRIMSON_DRAIN';
UPDATE skills SET range_max = 900 WHERE skill_key = 'DMAGE_REALITY_TWIST';
UPDATE skills SET aim_mode = 1, range_max = 1200, area_radius = 400, shape_length = 0, requires_target = 0
  WHERE skill_key = 'DMAGE_CORRUPTION_ORB';
UPDATE skills SET aim_mode = 1, range_max = 1500, area_radius = 600, shape_length = 0, requires_target = 0
  WHERE skill_key = 'DMAGE_MINOR_PORTAL';

-- Alquimista
UPDATE skills SET aim_mode = 6, range_max = 900, shape_length = 900, shape_width = 120,
  travel_speed = 1600, aim_flags = 0, requires_target = 0
  WHERE skill_key = 'ALCH_ACID_FLASK';
UPDATE skills SET aim_mode = 1, range_max = 900, area_radius = 400, requires_target = 0
  WHERE skill_key = 'ALCH_PARALYZING_GAS';
UPDATE skills SET aim_mode = 1, range_max = 900, area_radius = 300, requires_target = 0
  WHERE skill_key = 'ALCH_INCENDIARY_BOMB';
UPDATE skills SET aim_mode = 1, range_max = 900, area_radius = 350, requires_target = 0
  WHERE skill_key = 'ALCH_DISRUPTIVE_BOMB';
UPDATE skills SET range_max = 700
  WHERE skill_key IN ('ALCH_OFFENSIVE_ELIXIR', 'ALCH_DEFENSIVE_ELIXIR', 'ALCH_PROTECTIVE_COAT',
                      'ALCH_COMBAT_STIMULANT', 'ALCH_NEUTRALIZER', 'ALCH_STABILIZATION_VIAL',
                      'ALCH_MANA_CATALYST');

-- Monge (Martial)
UPDATE skills SET aim_mode = 5, range_max = 300, shape_length = 300, shape_width = 0,
  shape_angle_deg = 120, requires_target = 0
  WHERE skill_key = 'MONK_SWEEP';
UPDATE skills SET aim_mode = 2, area_radius = 300 WHERE skill_key = 'MONK_SPINNING_KICK';

-- ---------------------------------------------------------------------------
-- 2) Skills de mob com telegraph (aim_mode 1/2/3/5; cast_time = tempo para fugir)
-- ---------------------------------------------------------------------------

INSERT INTO npc_skills (skill_key, skill_name, type_id, target_id, element_id, scaling_stat_id, damage_type,
  str_scaling, dex_scaling, vit_scaling, int_scaling, lck_scaling, power_coef, secondary_coef,
  resource_type, resource_cost, resource_cost_percent, cooldown_ms, cast_time_ms, duration_ms,
  range_min, range_max, area_radius, can_crit, ignores_defense, requires_target, effects_json,
  description, is_enabled, aim_mode, shape_length, shape_width, shape_angle_deg)
VALUES
  ('tg_golem_seismic_slam', 'Golpe Sísmico', 1, 2, 1, 1, 'PHYSICAL', 0, 0, 0, 0, 0, 100, 0,
   'NONE', 0, 0, 12000, 1500, 0, 0, 400, 400, 1, 0, 1,
   '[{"type": "DAMAGE", "value_flat": 0, "duration_ms": 0, "target_stat": "health", "value_percent": 120, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}, {"type": "STUN", "value_flat": 0, "duration_ms": 1500, "target_stat": "", "value_percent": 0, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}]',
   'Teste de telegraph: círculo ao redor do golem; atordoa quem ficar dentro.', 1, 2, 0, 0, 0),
  ('tg_goblin_arcane_burst', 'Explosão Arcana', 1, 2, 8, 1, 'MAGIC', 0, 0, 0, 0, 0, 100, 0,
   'NONE', 0, 0, 9000, 1800, 0, 0, 1200, 300, 1, 0, 1,
   '[{"type": "DAMAGE", "value_flat": 0, "duration_ms": 0, "target_stat": "health", "value_percent": 150, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}, {"type": "DOT", "value_flat": 0, "duration_ms": 6000, "target_stat": "health", "value_percent": 20, "chance_percent": 100, "tick_interval_ms": 2000, "resist_penetration": 0}]',
   'Teste de telegraph: círculo sobre o player travado no início do cast.', 1, 1, 0, 0, 0),
  ('tg_goblin_piercing_volley', 'Rajada Perfurante', 1, 2, 1, 1, 'PHYSICAL', 0, 0, 0, 0, 0, 100, 0,
   'NONE', 0, 0, 10000, 1200, 0, 0, 900, 0, 1, 0, 1,
   '[{"type": "DAMAGE", "value_flat": 0, "duration_ms": 0, "target_stat": "health", "value_percent": 130, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}, {"type": "KNOCKBACK", "value_flat": 400, "duration_ms": 0, "target_stat": "", "value_percent": 0, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}]',
   'Teste de telegraph: linha na direção do player; empurra quem estiver nela.', 1, 3, 900, 200, 0),
  ('tg_dragon_flame_breath', 'Sopro Flamejante', 1, 2, 3, 1, 'MAGIC', 0, 0, 0, 0, 0, 100, 0,
   'NONE', 0, 0, 14000, 1500, 0, 0, 700, 0, 1, 0, 1,
   '[{"type": "DAMAGE", "value_flat": 0, "duration_ms": 0, "target_stat": "health", "value_percent": 140, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}, {"type": "DOT", "value_flat": 0, "duration_ms": 6000, "target_stat": "health", "value_percent": 25, "chance_percent": 100, "tick_interval_ms": 2000, "resist_penetration": 0}]',
   'Teste de telegraph: cone de fogo à frente do dragão.', 1, 5, 700, 0, 70),
  ('tg_griffon_wing_gust', 'Rajada de Asas', 1, 2, 1, 1, 'PHYSICAL', 0, 0, 0, 0, 0, 100, 0,
   'NONE', 0, 0, 10000, 1200, 0, 0, 500, 0, 1, 0, 1,
   '[{"type": "DAMAGE", "value_flat": 0, "duration_ms": 0, "target_stat": "health", "value_percent": 110, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}, {"type": "KNOCKBACK", "value_flat": 500, "duration_ms": 0, "target_stat": "", "value_percent": 0, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}]',
   'Teste de telegraph: cone largo que empurra.', 1, 5, 500, 0, 100),
  ('tg_orc_whirl_cleave', 'Golpe Giratório', 1, 2, 1, 1, 'PHYSICAL', 0, 0, 0, 0, 0, 100, 0,
   'NONE', 0, 0, 8000, 900, 0, 0, 300, 0, 1, 0, 1,
   '[{"type": "DAMAGE", "value_flat": 0, "duration_ms": 0, "target_stat": "health", "value_percent": 120, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}, {"type": "SLOW", "value_flat": 0, "duration_ms": 3000, "target_stat": "", "value_percent": -30, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}]',
   'Teste de telegraph: cone curto e largo que desacelera.', 1, 5, 300, 0, 120),
  ('tg_goblin_ground_pound', 'Pancada no Chão', 1, 2, 1, 1, 'PHYSICAL', 0, 0, 0, 0, 0, 100, 0,
   'NONE', 0, 0, 9000, 1000, 0, 0, 250, 250, 1, 0, 1,
   '[{"type": "DAMAGE", "value_flat": 0, "duration_ms": 0, "target_stat": "health", "value_percent": 115, "chance_percent": 100, "tick_interval_ms": 1000, "resist_penetration": 0}]',
   'Teste de telegraph: círculo pequeno ao redor do goblin.', 1, 2, 0, 0, 0)
ON DUPLICATE KEY UPDATE
  skill_name = VALUES(skill_name), element_id = VALUES(element_id), damage_type = VALUES(damage_type),
  cooldown_ms = VALUES(cooldown_ms), cast_time_ms = VALUES(cast_time_ms), range_max = VALUES(range_max),
  area_radius = VALUES(area_radius), effects_json = VALUES(effects_json), description = VALUES(description),
  is_enabled = VALUES(is_enabled), aim_mode = VALUES(aim_mode), shape_length = VALUES(shape_length),
  shape_width = VALUES(shape_width), shape_angle_deg = VALUES(shape_angle_deg);

-- Vínculo mob → skill (peso 60: a IA ainda alterna com o ataque básico).
INSERT INTO npc_template_skills (npc_template_id, npc_skill_id, skill_rank, weight, cooldown_override_ms)
SELECT m.tpl, s.npc_skill_id, 1, 60, 0
FROM (
  SELECT 28 AS tpl, 'tg_golem_seismic_slam' AS k UNION ALL
  SELECT 23, 'tg_goblin_arcane_burst' UNION ALL
  SELECT 24, 'tg_goblin_piercing_volley' UNION ALL
  SELECT 18, 'tg_dragon_flame_breath' UNION ALL
  SELECT 17, 'tg_griffon_wing_gust' UNION ALL
  SELECT 22, 'tg_orc_whirl_cleave' UNION ALL
  SELECT 11, 'tg_goblin_ground_pound'
) m
JOIN npc_skills s ON s.skill_key = m.k
JOIN npc_templates t ON t.npc_template_id = m.tpl
ON DUPLICATE KEY UPDATE weight = VALUES(weight);
