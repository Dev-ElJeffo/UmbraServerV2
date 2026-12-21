-- VFX das skills da Templar (class_id 2): sistemas NS_Tmpl_* em /Game/VFX/Templar/ (dourado, brasa e cinza).
-- Lote 1 (92, 46, 48, 52, 53, 55) refeito no padrão da Barbarian: _Trail = rastro na lâmina da espada.
-- Rastros (_Trail/_Reach) em azul, no tom dos relâmpagos da Espada do Juízo, para diferenciar da Barbarian.
-- Relâmpagos azuis da Espada do Juízo como base: 52 e 46 ganham arco _Reach até o alcance; lote 2 (47, 50, 51,
-- 54, 57, 58, 60) refeito no mesmo estilo. Todas as skills da Templar usam sistemas novos.
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Templar/';

-- Básico: o path antigo (/Game/VFX/Combat/...) não existe; o overlay ignora vazio, então limpa basic_attacks.
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 2;

-- 92 Ataque Básico (janela 320 ms): rastro azul curto na espada + faíscas pequenas no contato real.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Basic_Trail.NS_Tmpl_Basic_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Basic_Impact.NS_Tmpl_Basic_Impact'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 92 AND class_id = 2;

-- 46 Golpe Consagrado (cone, ct 500): rastro azul na descida da espada + faíscas douradas e cinza no contato.
-- NS_Tmpl_HolyStrike_Reach (irmão do _Trail) leva um arco DOURADO e largo até 90% do cone quando não há alvo;
-- o impacto abre uma onda de luz dourada (o Julgamento fica com o azul e o relâmpago, para não se confundirem).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_HolyStrike_Trail.NS_Tmpl_HolyStrike_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_HolyStrike_Impact.NS_Tmpl_HolyStrike_Impact'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 46 AND class_id = 2;

-- 47 Escudo de Voto: pulso dourado no escudo (_HandL) + casca defensiva de pontos dourados em volta do corpo,
-- com relâmpagos azuis curtos e onda fraca nos pés enquanto dura.
-- Cast: runas azuis rápidas e onda fraca nos pés.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_VowShield_Cast_Ground.NS_Tmpl_VowShield_Cast_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_RunicBarrier_Pulse_HandL.NS_Tmpl_RunicBarrier_Pulse_HandL'),
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_VowShield_Ward.NS_Tmpl_VowShield_Ward'), projectile_vfx_path = NULL
WHERE skill_id = 47 AND class_id = 2;

-- 48 Desafio (ct 0): faíscas douradas no escudo na batida do f9 (_HandL, Spawn Time 0,3 s)
-- + anel de poeira dourada rente ao chão aos 0,3 s.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Challenge_Shout_Ground.NS_Tmpl_Challenge_Shout_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Challenge_Clang_HandL.NS_Tmpl_Challenge_Clang_HandL'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 48 AND class_id = 2;

-- 49 Luz das Cinzas (ct 800): coluna de luz dourada com relâmpagos azuis e onda no ponto mirado
-- (variação da Espada do Juízo, mais alta e curta, para a arma continuar única).
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Tmpl_AshLight_Strike_Ground.NS_Tmpl_AshLight_Strike_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 49 AND class_id = 2;

-- 50 Aura do Guardião (grupo, ct 1000): ondas douradas se abrindo com anel de relâmpagos azuis;
-- nos aliados, poucos pontos dourados e azuis enquanto a aura dura.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_GuardianAura_Ring_Ground.NS_Tmpl_GuardianAura_Ring_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_GuardianAura_Motes.NS_Tmpl_GuardianAura_Motes'), projectile_vfx_path = NULL
WHERE skill_id = 50 AND class_id = 2;

-- 51 Passo Guardião (ct 300, 6 s): pisada com poeira e onda dourada curta; anel baixo de brilhos azuis nos pés.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_GuardianStep_Stomp_Ground.NS_Tmpl_GuardianStep_Stomp_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_GuardianStep_Ward.NS_Tmpl_GuardianStep_Ward'), projectile_vfx_path = NULL
WHERE skill_id = 51 AND class_id = 2;

-- 52 Julgamento (linha 450, ct 700): rastro na descida da lâmina; NS_Tmpl_Judgment_Reach leva o arco azul até o fim
-- da linha; lá caem relâmpagos azuis curtos com feixe dourado, poeira e torrões.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Judgment_Trail.NS_Tmpl_Judgment_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Judgment_Smite_Ground.NS_Tmpl_Judgment_Smite_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 52 AND class_id = 2;

-- 53 Barreira Rúnica (ct 800): o rastro desenha o círculo traçado com a espada; no empurrão, pulso dourado
-- no escudo (_HandL); aura fraca de partículas douradas enquanto o escudo de dano existe.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_RunicBarrier_Trail.NS_Tmpl_RunicBarrier_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_RunicBarrier_Pulse_HandL.NS_Tmpl_RunicBarrier_Pulse_HandL'),
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_RunicBarrier_Aura.NS_Tmpl_RunicBarrier_Aura'), projectile_vfx_path = NULL
WHERE skill_id = 53 AND class_id = 2;

-- 54 Oração de Campo (cura no aliado, ct 1200): pontos dourados subindo em volta do conjurador; no aliado,
-- coluna de luz dourada com faíscas e pontos de cura (sem relâmpago: é cura).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Prayer_Rise.NS_Tmpl_Prayer_Rise'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Prayer_Light_Ground.NS_Tmpl_Prayer_Light_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 54 AND class_id = 2;

-- 55 Marca do Juramento (ct 600): rastro riscando a marca + brasas no alvo; nos 10 s do debuff, selo nos pés
-- com relâmpagos azuis estalando, faíscas douradas e cinza caindo de cima.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_OathMark_Trail.NS_Tmpl_OathMark_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_OathMark_Impact.NS_Tmpl_OathMark_Impact'),
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_OathMark_Brand.NS_Tmpl_OathMark_Brand'), projectile_vfx_path = NULL
WHERE skill_id = 55 AND class_id = 2;

-- 57 Interposição (reação): estalo curto de relâmpago azul e faíscas douradas em quem se interpõe.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Interpose_Flash.NS_Tmpl_Interpose_Flash'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 57 AND class_id = 2;

-- 58 Chama do Voto (grupo, ct 1000): onda dourada se abrindo com brasas subindo + chama dourada com faíscas azuis na lâmina
-- enquanto dura (_Weapon: o C++ prende na espada e passa User.WeaponBoxCenter/WeaponBoxSize).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_VowFlame_Wave_Ground.NS_Tmpl_VowFlame_Wave_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Tmpl_VowFlame_Weapon.NS_Tmpl_VowFlame_Weapon'), projectile_vfx_path = NULL
WHERE skill_id = 58 AND class_id = 2;

-- 60 Milagre das Cinzas (ct 2500): na carga, pontos dourados subindo e relâmpagos azuis nos pés; no fim, coluna
-- dourada, onda grande, relâmpagos e cinza caindo (assets do kit antigo reaproveitados, emissores velhos desligados).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Tmpl_Miracle_Charge_Ground.NS_Tmpl_Miracle_Charge_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Tmpl_Miracle_Burst_Ground.NS_Tmpl_Miracle_Burst_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 60 AND class_id = 2;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (56, 59) AND class_id = 2;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 2 ORDER BY skill_id;
