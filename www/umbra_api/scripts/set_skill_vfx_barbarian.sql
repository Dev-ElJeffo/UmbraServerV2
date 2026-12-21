-- VFX das skills do Barbarian (class_id 1): os 17 sistemas novos em /Game/VFX/Barbarian/ (paleta brasa/carmesim/poeira).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path      = nasce no conjurador assim que o cast começa (sufixo _Ground = nos pés).
-- hit_vfx_path  = nasce no alvo após cast_time_ms (alvo 0 = no próprio conjurador). No básico, após 300 ms.
-- buff_vfx_path = aura presa ao personagem enquanto o buff dura.
-- O atraso das skills instantâneas (ct = 0) vive dentro do Niagara (Spawn Time do SpawnBurst).
-- Depois de rodar: Manager → reload_skills (recarrega skills, cache de paths e basic_attacks).
-- Guia: docs_main/GUIA_VFX_BARBARIAN_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Barbarian/';

-- Básico: o path antigo (/Game/VFX/Combat/VFX_BasicHit_Physical) não existe no projeto.
-- O overlay da zone ignora vfx_path vazio em skills, então limpa também basic_attacks.
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 1;
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Barb_BasicHit.NS_Barb_BasicHit'), buff_vfx_path = NULL
WHERE skill_id = 91 AND class_id = 1;

-- 1 Golpe da Ruína: só o impacto no alvo (ct 500).
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Barb_RuinStrike_Hit.NS_Barb_RuinStrike_Hit'), buff_vfx_path = NULL
WHERE skill_id = 1 AND class_id = 1;

-- 2 Pele Endurecida / 4 Sangue Quente / 12 Resistência Brutal / 14 Caçada Implacável: passivas, sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (2, 4, 12, 14) AND class_id = 1;

-- 3 Investida Selvagem: poeira nos pés na arrancada.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_WildCharge_Ground.NS_Barb_WildCharge_Ground'), hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id = 3 AND class_id = 1;

-- 5 Rugido de Guerra: anel no chão aos 1,0 s (Spawn Time) + brasas enquanto o buff dura.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_WarCry_Ground.NS_Barb_WarCry_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Barb_WarCry_Buff.NS_Barb_WarCry_Buff')
WHERE skill_id = 5 AND class_id = 1;

-- 6 Pisotear: rachadura + onda aos 0,3 s.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Stomp_Ground.NS_Barb_Stomp_Ground'), hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id = 6 AND class_id = 1;

-- 7 Corte Dilacerante: faíscas carmesim no alvo (ct 300).
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Barb_RendingCut_Hit.NS_Barb_RendingCut_Hit'), buff_vfx_path = NULL
WHERE skill_id = 7 AND class_id = 1;

-- 8 Arremesso de Corrente (aim_mode 6): projétil metálico (opcode 148). Sem hit: num skill shot o
-- alvo pode ser 0 e o hit sairia no próprio Barbarian. NS_Barb_ChainThrow_Hit fica de reserva.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL,
  projectile_vfx_path = CONCAT(@p, 'NS_Barb_ChainThrow_Proj.NS_Barb_ChainThrow_Proj')
WHERE skill_id = 8 AND class_id = 1;

-- 9 Recuperação Instintiva: brasas durante o cast (1,5 s) + clarão de cura no fim.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Recovery_Cast.NS_Barb_Recovery_Cast'),
  hit_vfx_path = CONCAT(@p, 'NS_Barb_Recovery_Hit.NS_Barb_Recovery_Hit'), buff_vfx_path = NULL
WHERE skill_id = 9 AND class_id = 1;

-- 10 Retaliação Primitiva: faíscas + clarão no próprio corpo aos 0,3 s.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Retaliation.NS_Barb_Retaliation'), hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id = 10 AND class_id = 1;

-- 11 Frenesi Carmesim: explosão carmesim no fim do cast + aura enquanto dura.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Barb_Frenzy_Burst.NS_Barb_Frenzy_Burst'),
  buff_vfx_path = CONCAT(@p, 'NS_Barb_Frenzy_Aura.NS_Barb_Frenzy_Aura')
WHERE skill_id = 11 AND class_id = 1;

-- 13 Impacto Esmagador: rachadura + onda + faíscas no ponto do impacto (ct 800).
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Barb_CrushingImpact_Ground.NS_Barb_CrushingImpact_Ground'), buff_vfx_path = NULL
WHERE skill_id = 13 AND class_id = 1;

-- 15 Avatar da Ruína: carga de brasas nos pés (2 s) + explosão + aura enquanto dura.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Avatar_Charge_Ground.NS_Barb_Avatar_Charge_Ground'),
  hit_vfx_path = CONCAT(@p, 'NS_Barb_Avatar_Burst_Ground.NS_Barb_Avatar_Burst_Ground'),
  buff_vfx_path = CONCAT(@p, 'NS_Barb_Avatar_Aura.NS_Barb_Avatar_Aura')
WHERE skill_id = 15 AND class_id = 1;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, vfx_path, hit_vfx_path, buff_vfx_path
FROM skills WHERE class_id = 1 ORDER BY skill_id;
