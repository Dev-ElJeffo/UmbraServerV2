-- VFX das skills do Assassin (class_id 5): sistemas NS_Assn_* em /Game/VFX/Assassin/.
-- Kit refeito no padrão das outras classes. Paleta: sombra (violeta fumê) nos golpes e na furtividade,
-- carmesim (sangue) em sangramento, execução, assassinato e olho do predador.
-- Duas adagas: sistemas "_Dual_Trail" põem um rastro comum também na adaga da mão secundária; o arco
-- "_Dual_Reach" (alvo longe da lâmina), o impacto e o projétil continuam saindo da adaga principal.
-- Lâmina arremessada (78) usa Throw_Trail (uma mão, sem arco) + projétil.
-- Tamanho no porte do personagem/área real e emissores sem uso DESLIGADOS (custo de CPU mínimo).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Assassin/';

-- Básico: o overlay ignora vazio, então limpa basic_attacks (o VFX vem da skill 95).
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 5;

-- 95 Ataque Básico (290): rastro violeta nas duas adagas + corte violeta pequeno.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Shadow_Dual_Trail.NS_Assn_Shadow_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Shadow_Slash.NS_Assn_Shadow_Slash'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 95 AND class_id = 5;

-- 76 Golpe nas Sombras (avanço em linha 600): rastro violeta + arco até o alvo + estouro violeta com fumaça.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Shadow_Dual_Trail.NS_Assn_Shadow_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Strike_Burst.NS_Assn_Strike_Burst'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 76 AND class_id = 5;

-- 77 Passo Invisível (furtividade 5 s): fumaça violeta pequena nos pés; sem aura (não revela quem some).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Vanish_Ground.NS_Assn_Vanish_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 77 AND class_id = 5;

-- 78 Lâmina Precisa (projétil 900): giro da adaga + lâmina de sombra voando + corte violeta.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Throw_Trail.NS_Assn_Throw_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Shadow_Slash.NS_Assn_Shadow_Slash'),
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_Assn_ShadowKnife_Proj.NS_Assn_ShadowKnife_Proj')
WHERE skill_id = 78 AND class_id = 5;

-- 79 Ataque Duplo: rastro violeta nas duas adagas + corte duplo (faíscas violeta, clarão carmesim).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Shadow_Dual_Trail.NS_Assn_Shadow_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Twin_Slash.NS_Assn_Twin_Slash'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 79 AND class_id = 5;

-- 80 Corte de Tendão (linha 400, lentidão 6 s): rastro violeta + arco na linha + corte carmesim.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Shadow_Dual_Trail.NS_Assn_Shadow_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Tendon_Cut.NS_Assn_Tendon_Cut'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 80 AND class_id = 5;

-- 81 Sangramento Profundo (DOT 10 s): rastro carmesim + respingo carmesim + gotas carmesim no alvo.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Blood_Dual_Trail.NS_Assn_Blood_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Bleed_Splash.NS_Assn_Bleed_Splash'),
  buff_vfx_path = CONCAT(@p, 'NS_Assn_Bleed_Drip.NS_Assn_Bleed_Drip'), projectile_vfx_path = NULL
WHERE skill_id = 81 AND class_id = 5;

-- 82 Reflexos Mortais (reação): clarão violeta-claro pequeno no Assassin.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Reflex_Flash.NS_Assn_Reflex_Flash'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 82 AND class_id = 5;

-- 85 Bomba de Fumaça (área 330 em volta): nuvem cinza-violeta nos pés.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Smoke_Cloud_Ground.NS_Assn_Smoke_Cloud_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 85 AND class_id = 5;

-- 86 Execução (ct 600): rastro carmesim + estouro carmesim com raios.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Blood_Dual_Trail.NS_Assn_Blood_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Execution_Burst.NS_Assn_Execution_Burst'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 86 AND class_id = 5;

-- 87 Olho do Predador (buff 10 s): pulso vermelho-âmbar no Assassin + faíscas vermelho-âmbar enquanto dura.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_Predator_Pulse.NS_Assn_Predator_Pulse'),
  buff_vfx_path = CONCAT(@p, 'NS_Assn_Predator_Motes.NS_Assn_Predator_Motes'), projectile_vfx_path = NULL
WHERE skill_id = 87 AND class_id = 5;

-- 88 Passo Entre Golpes (buff 8 s, velocidade): fumaça violeta nos pés + faíscas violeta rápidas.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Vanish_Ground.NS_Assn_Vanish_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Assn_Step_Wisps.NS_Assn_Step_Wisps'), projectile_vfx_path = NULL
WHERE skill_id = 88 AND class_id = 5;

-- 90 Assassinato Perfeito (ct 500, sempre crítico): rastro carmesim vivo + estouro carmesim com anel violeta.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Perfect_Dual_Trail.NS_Assn_Perfect_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Assn_Perfect_Burst.NS_Assn_Perfect_Burst'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 90 AND class_id = 5;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id IN (83, 84, 89) AND class_id = 5;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 5 ORDER BY skill_id;
