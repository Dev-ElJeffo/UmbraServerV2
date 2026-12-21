-- VFX das skills da Templar (class_id 2): sistemas em /Game/VFX/Templar/ (dourado e brasa).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Templar/';

-- Básico: o path antigo (/Game/VFX/Combat/...) não existe; o overlay ignora vazio, então limpa basic_attacks.
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 2;

-- 92 Ataque Básico (hit aos 300 ms)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_BasicHit.NS_Tmpl_BasicHit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 92 AND class_id = 2;

-- 46 Golpe Consagrado: faíscas douradas no golpe (ct 500)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_HolyStrike_Hit.NS_Tmpl_HolyStrike_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 46 AND class_id = 2;

-- 47 Escudo de Voto: lascas douradas + brasas enquanto dura
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_VowShield_Hit.NS_Tmpl_VowShield_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_VowShield_Buff.NS_Tmpl_VowShield_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 47 AND class_id = 2;

-- 48 Desafio: anel de brasa nos pés aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Challenge_Ground.NS_Tmpl_Challenge_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 48 AND class_id = 2;

-- 49 Luz das Cinzas: rachadura + onda dourada no ponto mirado (ct 800)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_AshLight_Ground.NS_Tmpl_AshLight_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 49 AND class_id = 2;

-- 50 Aura do Guardião: anel dourado aos 1,0 s + aura clara
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_GuardianAura_Ground.NS_Tmpl_GuardianAura_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_GuardianAura_Buff.NS_Tmpl_GuardianAura_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 50 AND class_id = 2;

-- 51 Passo Guardião: poeira nos pés
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_GuardianStep_Ground.NS_Tmpl_GuardianStep_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 51 AND class_id = 2;

-- 52 Julgamento: explosão dourada contida na linha (ct 700)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Judgment_Ground.NS_Tmpl_Judgment_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 52 AND class_id = 2;

-- 53 Barreira Rúnica: lascas + aura dupla discreta
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_RunicBarrier_Hit.NS_Tmpl_RunicBarrier_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_RunicBarrier_Buff.NS_Tmpl_RunicBarrier_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 53 AND class_id = 2;

-- 54 Oração de Campo: brasas no cast + clarão no aliado (ct 1200)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Prayer_Cast.NS_Tmpl_Prayer_Cast'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Prayer_Hit.NS_Tmpl_Prayer_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 54 AND class_id = 2;

-- 55 Marca do Juramento: faísca + marca no alvo
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_VowMark_Hit.NS_Tmpl_VowMark_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_VowMark_Debuff.NS_Tmpl_VowMark_Debuff'), projectile_vfx_path = NULL
WHERE skill_id = 55 AND class_id = 2;

-- 57 Interposição: faíscas + clarão aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Interpose.NS_Tmpl_Interpose'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 57 AND class_id = 2;

-- 58 Chama do Voto: anel de brasa aos 1,0 s + aura de brasa
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_VowFlame_Ground.NS_Tmpl_VowFlame_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_VowFlame_Buff.NS_Tmpl_VowFlame_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 58 AND class_id = 2;

-- 60 Milagre das Cinzas: carga nos pés + explosão dourada (ct 2500)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Miracle_Charge_Ground.NS_Tmpl_Miracle_Charge_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Miracle_Burst_Ground.NS_Tmpl_Miracle_Burst_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 60 AND class_id = 2;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (56, 59) AND class_id = 2;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 2 ORDER BY skill_id;
