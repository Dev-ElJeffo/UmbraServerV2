-- VFX das skills do Alchemist (class_id 4): sistemas em /Game/VFX/Alchemist/ (uma cor por frasco).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Alchemist/';

-- Básico: o path antigo (/Game/VFX/Combat/...) não existe; o overlay ignora vazio, então limpa basic_attacks.
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 4;

-- 94 Ataque Básico (hit aos 300 ms)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_BasicHit.NS_Alch_BasicHit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 94 AND class_id = 4;

-- 61 Frasco Ácido: projétil verde-ácido
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_Alch_Acid_Proj.NS_Alch_Acid_Proj')
WHERE skill_id = 61 AND class_id = 4;

-- 62 Elixir Ofensivo (laranja-vermelho)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_OffElixir_Hit.NS_Alch_OffElixir_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_OffElixir_Buff.NS_Alch_OffElixir_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 62 AND class_id = 4;

-- 63 Tônico de Campo (verde-água)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Tonic_Hit.NS_Alch_Tonic_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 63 AND class_id = 4;

-- 64 Elixir Defensivo (azul-aço)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_DefElixir_Hit.NS_Alch_DefElixir_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_DefElixir_Buff.NS_Alch_DefElixir_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 64 AND class_id = 4;

-- 65 Gás Paralisante: nuvem amarelo-esverdeada no ponto aos 0,35 s
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Gas_Ground.NS_Alch_Gas_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 65 AND class_id = 4;

-- 66 Bomba Incendiária: rachadura + onda de fogo no ponto aos 0,3 s
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Fire_Ground.NS_Alch_Fire_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 66 AND class_id = 4;

-- 67 Névoa Restauradora: anel verde-água aos 1,0 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Mist_Ground.NS_Alch_Mist_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 67 AND class_id = 4;

-- 68 Revestimento Protetor (âmbar)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Coat_Hit.NS_Alch_Coat_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Coat_Buff.NS_Alch_Coat_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 68 AND class_id = 4;

-- 69 Estimulante de Combate (rosa-vermelho)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Stim_Hit.NS_Alch_Stim_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Stim_Buff.NS_Alch_Stim_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 69 AND class_id = 4;

-- 70 Neutralizador (branco-ciano)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Neutralizer_Hit.NS_Alch_Neutralizer_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 70 AND class_id = 4;

-- 71 Ampola de Estabilização (amarelo claro)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Stab_Hit.NS_Alch_Stab_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Stab_Buff.NS_Alch_Stab_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 71 AND class_id = 4;

-- 72 Catalisador de Mana (azul)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Catalyst_Hit.NS_Alch_Catalyst_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Catalyst_Buff.NS_Alch_Catalyst_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 72 AND class_id = 4;

-- 73 Bomba Disruptiva: impacto magenta no ponto (ct 800) + marca
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Disrupt_Ground.NS_Alch_Disrupt_Ground'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Disrupt_Debuff.NS_Alch_Disrupt_Debuff'), projectile_vfx_path = NULL
WHERE skill_id = 73 AND class_id = 4;

-- 75 Protocolo de Sobrevivência: carga + explosão verde-água (ct 2000)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Protocol_Charge_Ground.NS_Alch_Protocol_Charge_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Protocol_Burst_Ground.NS_Alch_Protocol_Burst_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 75 AND class_id = 4;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (74) AND class_id = 4;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 4 ORDER BY skill_id;
