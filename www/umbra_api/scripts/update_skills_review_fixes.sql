-- ============================================================================
-- update_skills_review_fixes.sql — revisão completa das skills (2026-12-10)
-- ----------------------------------------------------------------------------
-- Pré-requisitos: add_skills_aim_shape.sql e update_skillshot_balance.sql.
-- Idempotente: só UPDATE por skill_key (rodar de novo dá o mesmo resultado).
-- Guia: docs_main/GUIA_SKILL_SHOT_UE561.md (seção "Revisão de skills").
-- Alcances: ranged ~+25%, melee ~+10% (pedido do design). 100 uu = 1 m.
-- Depois de rodar: reiniciar a zone_server e relogar o client.
-- ============================================================================

SET NAMES utf8mb4;

-- ---------------------------------------------------------------------------
-- 1) Custo de mana ignorado (resource_type NONE com custo preenchido)
-- ---------------------------------------------------------------------------
UPDATE skills SET resource_type = 'MANA'
  WHERE skill_key IN ('BARB_STOMP', 'BARB_CHAIN_THROW', 'DMAGE_VOID_WAVE');

-- ---------------------------------------------------------------------------
-- 2) Escala de atributo e tipo de dano
-- ---------------------------------------------------------------------------
UPDATE skills SET str_scaling = 40, dex_scaling = 0 WHERE skill_key = 'BARB_STOMP';
UPDATE skills SET str_scaling = 40, dex_scaling = 0 WHERE skill_key = 'BARB_CHAIN_THROW';
UPDATE skills SET int_scaling = 50, dex_scaling = 0 WHERE skill_key = 'DMAGE_SHADOW_CHAINS';
UPDATE skills SET int_scaling = 50 WHERE skill_key = 'ALCH_INCENDIARY_BOMB';
UPDATE skills SET int_scaling = 50, damage_type = 'MAGIC' WHERE skill_key = 'ALCH_DISRUPTIVE_BOMB';
UPDATE skills SET dex_scaling = 50 WHERE skill_key IN ('ASSN_SHADOW_STRIKE', 'ASSN_EXECUTION');
UPDATE skills SET str_scaling = 35, int_scaling = 35 WHERE skill_key = 'TEMP_JUDGMENT';

-- ---------------------------------------------------------------------------
-- 3) power_coef = % do 1º efeito DAMAGE (o dano usa o efeito; o tooltip usa power_coef)
-- ---------------------------------------------------------------------------
UPDATE skills SET power_coef = 145 WHERE skill_key = 'ALCH_PARALYZING_GAS';
UPDATE skills SET power_coef = 125 WHERE skill_key = 'ALCH_INCENDIARY_BOMB';
UPDATE skills SET power_coef = 175 WHERE skill_key = 'ALCH_DISRUPTIVE_BOMB';

-- ---------------------------------------------------------------------------
-- 4) Alcance MELEE (~+10%): básico e golpes de alvo único iguais ao básico da classe
-- ---------------------------------------------------------------------------
-- Bárbaro 275
UPDATE skills SET range_max = 275 WHERE skill_key IN ('BARB_BASIC_ATTACK', 'BARB_PRIMAL_RETALIATION');
-- Templário 275
UPDATE skills SET range_max = 275 WHERE skill_key IN ('TEMP_BASIC_ATTACK', 'TEMP_HOLY_STRIKE', 'TEMP_JUDGMENT');
-- Assassino 240
UPDATE skills SET range_max = 240
  WHERE skill_key IN ('ASSN_BASIC_ATTACK', 'ASSN_SHADOW_STRIKE', 'ASSN_PRECISE_BLADE', 'ASSN_DOUBLE_ATTACK',
                      'ASSN_TENDON_CUT', 'ASSN_DEEP_BLEED', 'ASSN_EXECUTION', 'ASSN_PERFECT_KILL');
-- Monge 265
UPDATE skills SET range_max = 265
  WHERE skill_key IN ('MONK_BASIC_ATTACK', 'MONK_TECH_CUT', 'MONK_DISCIPLINE_SEQUENCE', 'MONK_BREAKER_STRIKE',
                      'MONK_RIPOSTE', 'MONK_MARTIAL_EXECUTION');

-- Formas melee (~+10%)
UPDATE skills SET range_max = 380, shape_length = 380 WHERE skill_key IN ('BARB_RUIN_STRIKE', 'BARB_RENDING_CUT');
UPDATE skills SET range_max = 330, shape_length = 330 WHERE skill_key = 'MONK_SWEEP';
UPDATE skills SET area_radius = 380 WHERE skill_key = 'BARB_STOMP';
UPDATE skills SET area_radius = 330 WHERE skill_key IN ('MONK_SPINNING_KICK', 'ASSN_SMOKE_BOMB');
UPDATE skills SET area_radius = 440 WHERE skill_key = 'TEMP_CHALLENGE';

-- Investida / salto / corrente: alcance (+~12%), velocidade e puxão
UPDATE skills SET range_max = 900, shape_length = 900, travel_speed = 1800 WHERE skill_key = 'BARB_WILD_CHARGE';
UPDATE skills SET range_max = 800, shape_length = 800, travel_speed = 1500 WHERE skill_key = 'BARB_CRUSHING_IMPACT';
UPDATE skills SET range_max = 1000, shape_length = 1000,
  effects_json = JSON_SET(effects_json, '$[1].value_flat', -1000)
  WHERE skill_key = 'BARB_CHAIN_THROW'
    AND JSON_UNQUOTE(JSON_EXTRACT(effects_json, '$[1].type')) = 'KNOCKBACK';

-- ---------------------------------------------------------------------------
-- 5) Alcance RANGED (~+25%)
-- ---------------------------------------------------------------------------
-- Mago Sombrio
UPDATE skills SET range_max = 1100 WHERE skill_key = 'DMAGE_BASIC_ATTACK';
UPDATE skills SET range_max = 1500, shape_length = 1500 WHERE skill_key = 'DMAGE_CRIMSON_MIST';
UPDATE skills SET range_max = 1400, shape_length = 1400 WHERE skill_key = 'DMAGE_SHADOW_CHAINS';
UPDATE skills SET range_max = 1500 WHERE skill_key IN ('DMAGE_DIMENSIONAL_MARK', 'DMAGE_ARCANE_COLLAPSE', 'DMAGE_CORRUPTION_ORB');
UPDATE skills SET range_max = 1200 WHERE skill_key IN ('DMAGE_RUPTURE_SEAL', 'DMAGE_REALITY_TWIST');
UPDATE skills SET range_max = 1000 WHERE skill_key = 'DMAGE_CRIMSON_DRAIN';
UPDATE skills SET range_max = 1800 WHERE skill_key = 'DMAGE_MINOR_PORTAL';
UPDATE skills SET area_radius = 450 WHERE skill_key = 'DMAGE_VOID_WAVE';
-- Alquimista (básico é "ranged" mágico)
UPDATE skills SET range_max = 700 WHERE skill_key = 'CLERIC_BASIC_ATTACK';
UPDATE skills SET range_max = 1200, shape_length = 1200 WHERE skill_key = 'ALCH_ACID_FLASK';
UPDATE skills SET range_max = 1100
  WHERE skill_key IN ('ALCH_PARALYZING_GAS', 'ALCH_INCENDIARY_BOMB', 'ALCH_DISRUPTIVE_BOMB');
UPDATE skills SET range_max = 900
  WHERE skill_key IN ('ALCH_OFFENSIVE_ELIXIR', 'ALCH_DEFENSIVE_ELIXIR', 'ALCH_PROTECTIVE_COAT',
                      'ALCH_COMBAT_STIMULANT', 'ALCH_NEUTRALIZER', 'ALCH_STABILIZATION_VIAL',
                      'ALCH_MANA_CATALYST');
-- Templário (magias à distância)
UPDATE skills SET range_max = 1100 WHERE skill_key = 'TEMP_ASH_LIGHT';
UPDATE skills SET range_max = 800 WHERE skill_key IN ('TEMP_VOW_MARK', 'TEMP_INTERPOSITION');
UPDATE skills SET range_max = 900 WHERE skill_key = 'TEMP_FIELD_PRAYER';

-- ---------------------------------------------------------------------------
-- 6) Auras / ultimates de grupo: raio e custo
-- ---------------------------------------------------------------------------
UPDATE skills SET area_radius = 1000 WHERE skill_key IN ('TEMP_GUARDIAN_AURA', 'TEMP_ASH_MIRACLE', 'ALCH_SURVIVAL_PROTOCOL');
UPDATE skills SET area_radius = 800 WHERE skill_key IN ('BARB_WAR_CRY', 'TEMP_VOW_FLAME');
UPDATE skills SET area_radius = 600 WHERE skill_key = 'ALCH_RESTORING_MIST';
UPDATE skills SET range_max = 0, area_radius = 500 WHERE skill_key = 'ALCH_FIELD_TONIC';
UPDATE skills SET resource_cost = 60 WHERE skill_key = 'TEMP_VOW_FLAME';

-- ---------------------------------------------------------------------------
-- 7) server_tags coerentes com o que a skill faz
-- ---------------------------------------------------------------------------
UPDATE skills SET server_tags = '["aoe", "melee", "slow"]' WHERE skill_key = 'BARB_STOMP';
UPDATE skills SET server_tags = '["ranged", "pull", "control"]' WHERE skill_key = 'BARB_CHAIN_THROW';
UPDATE skills SET server_tags = '["ranged", "magic", "root"]' WHERE skill_key = 'DMAGE_SHADOW_CHAINS';
UPDATE skills SET server_tags = '["aoe", "magic", "knockback"]' WHERE skill_key = 'DMAGE_VOID_WAVE';
UPDATE skills SET server_tags = '["ranged", "poison", "dot"]' WHERE skill_key = 'ALCH_ACID_FLASK';
UPDATE skills SET server_tags = '["heal", "aoe_ally", "support"]' WHERE skill_key = 'ALCH_FIELD_TONIC';
UPDATE skills SET server_tags = '["aoe", "poison", "slow"]' WHERE skill_key = 'ALCH_PARALYZING_GAS';
UPDATE skills SET server_tags = '["aoe", "fire", "dot"]' WHERE skill_key = 'ALCH_INCENDIARY_BOMB';
UPDATE skills SET server_tags = '["aoe", "melee", "knockback"]' WHERE skill_key = 'MONK_SPINNING_KICK';
UPDATE skills SET server_tags = '["melee", "cone", "root"]' WHERE skill_key = 'MONK_SWEEP';
UPDATE skills SET server_tags = '["aoe", "taunt", "defensive"]' WHERE skill_key = 'TEMP_CHALLENGE';

-- ---------------------------------------------------------------------------
-- 8) Skills antigas de mob com tempo em unidade errada
-- ---------------------------------------------------------------------------
UPDATE npc_skills SET cast_time_ms = 600 WHERE skill_key = 'double_smash' AND cast_time_ms < 100;
UPDATE npc_skills SET cast_time_ms = 2000 WHERE skill_key = 'dragon_skill_01' AND cast_time_ms < 100;
UPDATE npc_skills SET cast_time_ms = 800 WHERE skill_key = 'mob_stun' AND cast_time_ms < 100;
UPDATE npc_skills SET cooldown_ms = 12000,
  effects_json = JSON_SET(effects_json, '$[0].duration_ms', 4000)
  WHERE skill_key = 'mob_magickatk'
    AND JSON_UNQUOTE(JSON_EXTRACT(effects_json, '$[0].type')) = 'DOT';
