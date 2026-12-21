-- VFX das skills da DarkMage (class_id 3): sistemas em /Game/VFX/DarkMage/ (carmesim e roxo do vazio).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/DarkMage/';

-- Básico: o path antigo (/Game/VFX/Combat/...) não existe; o overlay ignora vazio, então limpa basic_attacks.
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 3;

-- 93 Ataque Básico (hit aos 300 ms)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_DMage_BasicHit.NS_DMage_BasicHit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 93 AND class_id = 3;

-- 16 Rajada de Névoa Carmesim: carga na mão esquerda + projétil carmesim
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Charge_HandL.NS_DMage_Charge_HandL'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_DMage_CrimsonMist_Proj.NS_DMage_CrimsonMist_Proj')
WHERE skill_id = 16 AND class_id = 3;

-- 17 Marca Dimensional: faísca roxa + marca no alvo
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_DMage_Mark_Hit.NS_DMage_Mark_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Mark_Debuff.NS_DMage_Mark_Debuff'), projectile_vfx_path = NULL
WHERE skill_id = 17 AND class_id = 3;

-- 18 Correntes Sombrias: projétil roxo
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_DMage_Chains_Proj.NS_DMage_Chains_Proj')
WHERE skill_id = 18 AND class_id = 3;

-- 20 Selo de Ruptura: corte carmesim + marca carmesim
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_DMage_Seal_Hit.NS_DMage_Seal_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Seal_Debuff.NS_DMage_Seal_Debuff'), projectile_vfx_path = NULL
WHERE skill_id = 20 AND class_id = 3;

-- 22 Orbe da Corrupção: carga na mão + impacto roxo no ponto mirado (ct 1200)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Charge_HandL.NS_DMage_Charge_HandL'), hit_vfx_path = CONCAT(@p, 'NS_DMage_CorruptionOrb_Ground.NS_DMage_CorruptionOrb_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 22 AND class_id = 3;

-- 24 Dreno Carmesim: estouro carmesim no alvo
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_DMage_Drain_Hit.NS_DMage_Drain_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 24 AND class_id = 3;

-- 25 Convergência Rubicina: lascas carmesim + aura
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_DMage_Convergence_Hit.NS_DMage_Convergence_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Convergence_Aura.NS_DMage_Convergence_Aura'), projectile_vfx_path = NULL
WHERE skill_id = 25 AND class_id = 3;

-- 26 Torção da Realidade: vórtice roxo + marca dupla
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_DMage_Twist_Hit.NS_DMage_Twist_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Twist_Debuff.NS_DMage_Twist_Debuff'), projectile_vfx_path = NULL
WHERE skill_id = 26 AND class_id = 3;

-- 27 Passo Entre Fendas: estouro de fumaça roxa na saída
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_RiftStep.NS_DMage_RiftStep'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 27 AND class_id = 3;

-- 28 Colapso Arcano: carga na mão + explosão roxa no alvo (ct 1500)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Charge_HandL.NS_DMage_Charge_HandL'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Collapse_Ground.NS_DMage_Collapse_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 28 AND class_id = 3;

-- 29 Onda do Vazio: rachadura + onda roxa aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_VoidWave_Ground.NS_DMage_VoidWave_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 29 AND class_id = 3;

-- 30 Abertura do Portal Menor: carga nos pés + explosão no ponto mirado (ct 2500)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Portal_Charge_Ground.NS_DMage_Portal_Charge_Ground'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Portal_Burst_Ground.NS_DMage_Portal_Burst_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 30 AND class_id = 3;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (19, 21, 23) AND class_id = 3;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 3 ORDER BY skill_id;
