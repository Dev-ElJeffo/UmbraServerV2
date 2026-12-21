-- VFX das skills do Barbarian (class_id 1): sistemas NS_Barb_* em /Game/VFX/Barbarian/ (paleta brasa/carmesim/poeira).
-- Sufixo _Trail = rastro na lâmina (com _Reach irmão = arco que voa até o alvo distante).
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
-- Rastro curto e discreto na lâmina (golpe repetido) + impacto pequeno no contato real.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Basic_Trail.NS_Barb_Basic_Trail'),
  hit_vfx_path = CONCAT(@p, 'NS_Barb_Basic_Impact.NS_Barb_Basic_Impact'), buff_vfx_path = NULL
WHERE skill_id = 91 AND class_id = 1;

-- 1 Golpe da Ruína (ct 500): rastro na lâmina durante o cast (sufixo _Trail = preso na arma principal)
-- + impacto virado na direção do golpe (faíscas, poeira e flash curto).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_RuinStrike_Trail.NS_Barb_RuinStrike_Trail'),
  hit_vfx_path = CONCAT(@p, 'NS_Barb_RuinStrike_Impact.NS_Barb_RuinStrike_Impact'), buff_vfx_path = NULL
WHERE skill_id = 1 AND class_id = 1;

-- 2 Pele Endurecida / 4 Sangue Quente / 12 Resistência Brutal / 14 Caçada Implacável: passivas, sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (2, 4, 12, 14) AND class_id = 1;

-- 3 Investida Selvagem (dash, ct 0): rastro na lâmina no uppercut (janela padrão de 0,5 s, início aos 25%).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_WildCharge_Trail.NS_Barb_WildCharge_Trail'), hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id = 3 AND class_id = 1;

-- 5 Rugido de Guerra (ct 1000): onda de poeira rente ao chão + torrões no grito (f30, Spawn Time 1,0 s).
-- Durante os 60 s: aura bem discreta de brasas soltando do corpo.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_WarCry_Shout_Ground.NS_Barb_WarCry_Shout_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Barb_WarCry_Embers.NS_Barb_WarCry_Embers')
WHERE skill_id = 5 AND class_id = 1;

-- 6 Pisotear (instantânea): poeira em anel rente ao chão até ~3,8 m + torrões, aos 0,3 s (pisão do f9;
-- o atraso é o Spawn Time dentro do Niagara).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Stomp_Shock_Ground.NS_Barb_Stomp_Shock_Ground'), hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id = 6 AND class_id = 1;

-- 7 Corte Dilacerante (ct 300): rastro carmesim na lâmina + faíscas carmesim e névoa vermelho-escura no contato.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_RendingCut_Trail.NS_Barb_RendingCut_Trail'),
  hit_vfx_path = CONCAT(@p, 'NS_Barb_RendingCut_Impact.NS_Barb_RendingCut_Impact'), buff_vfx_path = NULL
WHERE skill_id = 7 AND class_id = 1;

-- 8 Arremesso de Corrente (aim_mode 6, opcode 148): linha de aço do ponto do arremesso até a ponta
-- + brilho curto na ponta. Sem hit: num skill shot o alvo pode ser 0 e o hit sairia no próprio Barbarian.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL,
  projectile_vfx_path = CONCAT(@p, 'NS_Barb_ChainThrow_Chain.NS_Barb_ChainThrow_Chain')
WHERE skill_id = 8 AND class_id = 1;

-- 9 Recuperação Instintiva (ct 1500): no fim do cast (expiração do f45), brasas subindo do corpo + brilho brasa.
UPDATE skills SET vfx_path = NULL,
  hit_vfx_path = CONCAT(@p, 'NS_Barb_Recovery_Pulse.NS_Barb_Recovery_Pulse'), buff_vfx_path = NULL
WHERE skill_id = 9 AND class_id = 1;

-- 10 Retaliação Primitiva (ct 0): empurrão com o cabo (f9) — poeira e torrões para a frente, rente ao chão, aos 0,3 s.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Retaliation_Shove_Ground.NS_Barb_Retaliation_Shove_Ground'), hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id = 10 AND class_id = 1;

-- 11 Frenesi Carmesim (ct 500): névoa e faíscas carmesim ao bater no peito + brasas carmesim soltando do corpo nos 12 s.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Barb_Frenzy_Rage.NS_Barb_Frenzy_Rage'),
  buff_vfx_path = CONCAT(@p, 'NS_Barb_Frenzy_Embers.NS_Barb_Frenzy_Embers')
WHERE skill_id = 11 AND class_id = 1;

-- 13 Impacto Esmagador (salto, ct 800): rastro na descida do machado + poeira em anel (~3 m), torrões e
-- clarão brasa no ponto do pouso.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_CrushingImpact_Trail.NS_Barb_CrushingImpact_Trail'),
  hit_vfx_path = CONCAT(@p, 'NS_Barb_CrushingImpact_Shock_Ground.NS_Barb_CrushingImpact_Shock_Ground'), buff_vfx_path = NULL
WHERE skill_id = 13 AND class_id = 1;

-- 15 Avatar da Ruína (ct 2000): brasas subindo de um anel nos pés durante o cast; no grito, anel grande de
-- poeira (~4 m) + torrões + faíscas + clarão brasa; brasas soltando do corpo nos 20 s.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Barb_Avatar_Rise_Ground.NS_Barb_Avatar_Rise_Ground'),
  hit_vfx_path = CONCAT(@p, 'NS_Barb_Avatar_Blast_Ground.NS_Barb_Avatar_Blast_Ground'),
  buff_vfx_path = CONCAT(@p, 'NS_Barb_Avatar_Embers.NS_Barb_Avatar_Embers')
WHERE skill_id = 15 AND class_id = 1;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, vfx_path, hit_vfx_path, buff_vfx_path
FROM skills WHERE class_id = 1 ORDER BY skill_id;
