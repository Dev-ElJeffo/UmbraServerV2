-- ============================================================================
-- update_skills_rotation_cooldowns.sql — rotação/cooldowns + skill shots por classe
-- ----------------------------------------------------------------------------
-- Pré-requisitos: update_skillshot_balance.sql e update_skills_review_fixes.sql.
-- Idempotente: só UPDATE por skill_key.
-- Guia: docs_main/GUIA_SKILL_SHOT_UE561.md (§7.3).
-- Faixas: preenchimento 4–5 s; núcleo 8–10 s; controle 12–16 s; mobilidade 10–12 s;
--         defesa/cura própria 30–45 s; buff ofensivo 30 s (grupo 90 s);
--         ultimate 150 s (dano puro 120 s).
-- Depois de rodar: reiniciar a zone_server e relogar o client.
-- ============================================================================

SET NAMES utf8mb4;

-- ---------------------------------------------------------------------------
-- 1) Skill shots: 4–5 por classe
-- ---------------------------------------------------------------------------
-- Bárbaro: Golpe da Ruína volta a alvo único (preenchimento; o cone fica com o Corte Dilacerante).
UPDATE skills SET aim_mode = 0, range_max = 275, area_radius = 0, shape_length = 0, shape_angle_deg = 0,
  requires_target = 1
  WHERE skill_key = 'BARB_RUIN_STRIKE';

-- Templário
UPDATE skills SET aim_mode = 5, range_max = 330, shape_length = 330, shape_width = 0, shape_angle_deg = 90,
  requires_target = 0,
  description = 'Golpe consagrado em leque à sua frente que fere e queima os inimigos com luz sagrada.'
  WHERE skill_key = 'TEMP_HOLY_STRIKE';
UPDATE skills SET aim_mode = 3, range_max = 450, shape_length = 450, shape_width = 150, shape_angle_deg = 0,
  requires_target = 0,
  description = 'Golpe de condenação que atravessa uma linha à sua frente, causando muito dano.'
  WHERE skill_key = 'TEMP_JUDGMENT';

-- Assassino
UPDATE skills SET aim_mode = 4, range_max = 600, shape_length = 600, shape_width = 120, travel_speed = 2200,
  requires_target = 0,
  description = 'Avança pelas sombras na direção mirada e golpeia quem estiver no caminho: crítico garantido saindo da furtividade.'
  WHERE skill_key = 'ASSN_SHADOW_STRIKE';
UPDATE skills SET aim_mode = 6, range_max = 900, shape_length = 900, shape_width = 100, travel_speed = 2500,
  aim_flags = 0, requires_target = 0,
  description = 'Arremessa uma lâmina precisa que fere o primeiro inimigo atingido e aumenta sua precisão.'
  WHERE skill_key = 'ASSN_PRECISE_BLADE';
UPDATE skills SET aim_mode = 3, range_max = 400, shape_length = 400, shape_width = 120, requires_target = 0,
  description = 'Estocada em linha que fere e deixa lentos os inimigos à sua frente.'
  WHERE skill_key = 'ASSN_TENDON_CUT';

-- Monge
UPDATE skills SET aim_mode = 3, range_max = 450, shape_length = 450, shape_width = 150, requires_target = 0,
  description = 'Golpe que libera uma onda de choque em linha: fere, reduz a defesa e atordoa.'
  WHERE skill_key = 'MONK_BREAKER_STRIKE';
UPDATE skills SET aim_mode = 5, range_max = 300, shape_length = 300, shape_width = 0, shape_angle_deg = 80,
  requires_target = 0,
  description = 'Sequência de golpes em leque à sua frente que fere e aumenta seus ataques duplos.'
  WHERE skill_key = 'MONK_DISCIPLINE_SEQUENCE';

-- Descrições de skills que já eram área mas diziam "fere o alvo"
UPDATE skills SET description = 'Corte profundo em leque que fere e deixa sangrando os inimigos à sua frente.'
  WHERE skill_key = 'BARB_RENDING_CUT';
UPDATE skills SET description = 'Salta até o ponto mirado e golpeia o chão: fere e quebra a postura de quem estiver na área, reduzindo a esquiva.'
  WHERE skill_key = 'BARB_CRUSHING_IMPACT';
UPDATE skills SET description = 'Rasteira em leque que fere e prende no lugar os inimigos à sua frente.'
  WHERE skill_key = 'MONK_SWEEP';

-- ---------------------------------------------------------------------------
-- 2) Cooldowns (ms)
-- ---------------------------------------------------------------------------
-- Bárbaro
UPDATE skills SET cooldown_ms = 4000   WHERE skill_key = 'BARB_RUIN_STRIKE';
UPDATE skills SET cooldown_ms = 8000   WHERE skill_key = 'BARB_RENDING_CUT';
UPDATE skills SET cooldown_ms = 10000  WHERE skill_key IN ('BARB_CRUSHING_IMPACT', 'BARB_WILD_CHARGE');
UPDATE skills SET cooldown_ms = 16000  WHERE skill_key = 'BARB_CHAIN_THROW';
UPDATE skills SET cooldown_ms = 30000  WHERE skill_key = 'BARB_CRIMSON_FRENZY';
UPDATE skills SET cooldown_ms = 40000  WHERE skill_key = 'BARB_INSTINCT_RECOVERY';
UPDATE skills SET cooldown_ms = 150000 WHERE skill_key = 'BARB_AVATAR_RUIN';

-- Templário
UPDATE skills SET cooldown_ms = 5000   WHERE skill_key = 'TEMP_HOLY_STRIKE';
UPDATE skills SET cooldown_ms = 8000   WHERE skill_key = 'TEMP_ASH_LIGHT';
UPDATE skills SET cooldown_ms = 12000  WHERE skill_key = 'TEMP_VOW_MARK';
UPDATE skills SET cooldown_ms = 10000  WHERE skill_key = 'TEMP_FIELD_PRAYER';
UPDATE skills SET cooldown_ms = 14000  WHERE skill_key = 'TEMP_CHALLENGE';
UPDATE skills SET cooldown_ms = 18000  WHERE skill_key = 'TEMP_GUARDIAN_STEP';
UPDATE skills SET cooldown_ms = 45000  WHERE skill_key = 'TEMP_RUNIC_BARRIER';
UPDATE skills SET cooldown_ms = 150000 WHERE skill_key = 'TEMP_ASH_MIRACLE';

-- Mago Sombrio
UPDATE skills SET cooldown_ms = 10000  WHERE skill_key = 'DMAGE_RUPTURE_SEAL';
UPDATE skills SET cooldown_ms = 9000   WHERE skill_key = 'DMAGE_CORRUPTION_ORB';
UPDATE skills SET cooldown_ms = 14000  WHERE skill_key IN ('DMAGE_SHADOW_CHAINS', 'DMAGE_VOID_WAVE');
UPDATE skills SET cooldown_ms = 16000  WHERE skill_key = 'DMAGE_ARCANE_COLLAPSE';
UPDATE skills SET cooldown_ms = 12000  WHERE skill_key = 'DMAGE_RIFT_STEP';
UPDATE skills SET cooldown_ms = 75000  WHERE skill_key = 'DMAGE_RUBY_CONVERGENCE';
UPDATE skills SET cooldown_ms = 120000 WHERE skill_key = 'DMAGE_MINOR_PORTAL';

-- Alquimista
UPDATE skills SET cooldown_ms = 5000   WHERE skill_key = 'ALCH_ACID_FLASK';
UPDATE skills SET cooldown_ms = 8000   WHERE skill_key = 'ALCH_FIELD_TONIC';
UPDATE skills SET cooldown_ms = 10000  WHERE skill_key = 'ALCH_INCENDIARY_BOMB';
UPDATE skills SET cooldown_ms = 12000  WHERE skill_key IN ('ALCH_PARALYZING_GAS', 'ALCH_NEUTRALIZER');
UPDATE skills SET cooldown_ms = 16000  WHERE skill_key = 'ALCH_DISRUPTIVE_BOMB';
UPDATE skills SET cooldown_ms = 15000  WHERE skill_key = 'ALCH_RESTORING_MIST';
UPDATE skills SET cooldown_ms = 18000  WHERE skill_key = 'ALCH_STABILIZATION_VIAL';
UPDATE skills SET cooldown_ms = 20000  WHERE skill_key = 'ALCH_PROTECTIVE_COAT';
UPDATE skills SET cooldown_ms = 150000 WHERE skill_key = 'ALCH_SURVIVAL_PROTOCOL';

-- Assassino
UPDATE skills SET cooldown_ms = 4000   WHERE skill_key = 'ASSN_DOUBLE_ATTACK';
UPDATE skills SET cooldown_ms = 5000   WHERE skill_key = 'ASSN_PRECISE_BLADE';
UPDATE skills SET cooldown_ms = 8000   WHERE skill_key = 'ASSN_SHADOW_STRIKE';
UPDATE skills SET cooldown_ms = 10000  WHERE skill_key IN ('ASSN_DEEP_BLEED', 'ASSN_TENDON_CUT');
UPDATE skills SET cooldown_ms = 14000  WHERE skill_key = 'ASSN_EXECUTION';
UPDATE skills SET cooldown_ms = 20000  WHERE skill_key IN ('ASSN_INVISIBLE_STEP', 'ASSN_SMOKE_BOMB');
UPDATE skills SET cooldown_ms = 120000 WHERE skill_key = 'ASSN_PERFECT_KILL';

-- Monge
UPDATE skills SET cooldown_ms = 4000   WHERE skill_key = 'MONK_TECH_CUT';
UPDATE skills SET cooldown_ms = 7000   WHERE skill_key = 'MONK_DISCIPLINE_SEQUENCE';
UPDATE skills SET cooldown_ms = 12000  WHERE skill_key IN ('MONK_BREAKER_STRIKE', 'MONK_SPINNING_KICK');
UPDATE skills SET cooldown_ms = 10000  WHERE skill_key = 'MONK_TACTICAL_STEP';
UPDATE skills SET cooldown_ms = 35000  WHERE skill_key = 'MONK_COMBAT_BREATH';
UPDATE skills SET cooldown_ms = 150000 WHERE skill_key = 'MONK_VETERAN_FORM';
