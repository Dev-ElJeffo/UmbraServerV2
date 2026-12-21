-- VFX das skills do Assassin (class_id 5): sistemas em /Game/VFX/Assassin/ (fumaça roxa escura e sangue).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Assassin/';

-- Básico: o path antigo (/Game/VFX/Combat/...) não existe; o overlay ignora vazio, então limpa basic_attacks.
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 5;

-- 95 Ataque Básico (hit aos 300 ms)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_BasicHit.NS_Assn_BasicHit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 95 AND class_id = 5;

-- 76 Golpe nas Sombras: fumaça na arrancada + corte de sangue
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_ShadowStrike_Ground.NS_Assn_ShadowStrike_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Assn_ShadowStrike_Hit.NS_Assn_ShadowStrike_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 76 AND class_id = 5;

-- 77 Passo Invisível: estouro de fumaça roxa ao sumir
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Vanish.NS_Assn_Vanish'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 77 AND class_id = 5;

-- 78 Lâmina Precisa: projétil roxo fino
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_Assn_Blade_Proj.NS_Assn_Blade_Proj')
WHERE skill_id = 78 AND class_id = 5;

-- 79 Ataque Duplo: corte de sangue
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_DoubleAttack_Hit.NS_Assn_DoubleAttack_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 79 AND class_id = 5;

-- 80 Corte de Tendão: corte escuro na linha
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_TendonCut_Hit.NS_Assn_TendonCut_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 80 AND class_id = 5;

-- 81 Sangramento Profundo: faísca de sangue + marca
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_Bleed_Hit.NS_Assn_Bleed_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Assn_Bleed_Debuff.NS_Assn_Bleed_Debuff'), projectile_vfx_path = NULL
WHERE skill_id = 81 AND class_id = 5;

-- 82 Reflexos Mortais: faíscas roxas aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_Reflex.NS_Assn_Reflex'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 82 AND class_id = 5;

-- 85 Bomba de Fumaça: nuvem roxa escura aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_SmokeBomb_Ground.NS_Assn_SmokeBomb_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 85 AND class_id = 5;

-- 86 Execução: impacto de sangue + clarão roxo (ct 600)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_Execution_Hit.NS_Assn_Execution_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 86 AND class_id = 5;

-- 87 Olho do Predador: lascas roxas + aura
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_PredatorEye_Hit.NS_Assn_PredatorEye_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Assn_PredatorEye_Buff.NS_Assn_PredatorEye_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 87 AND class_id = 5;

-- 88 Passo Entre Golpes: estouro roxo + aura
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Assn_StepBetween.NS_Assn_StepBetween'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Assn_StepBetween_Buff.NS_Assn_StepBetween_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 88 AND class_id = 5;

-- 90 Assassinato Perfeito: explosão de sangue contida no alvo (ct 500)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Assn_PerfectKill_Ground.NS_Assn_PerfectKill_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 90 AND class_id = 5;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (83, 84, 89) AND class_id = 5;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 5 ORDER BY skill_id;
