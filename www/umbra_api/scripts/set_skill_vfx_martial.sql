-- VFX das skills do Martial (class_id 6): sistemas NS_Mart_* em /Game/VFX/Martial/.
-- Kit refeito no padrão das outras classes. Paleta: ki âmbar-dourado nos golpes, branco-celeste nas
-- posturas defensivas e no vento, azul-trovão no Golpe Quebrador (Cestus do Trovão), dourado na
-- execução e na Forma do Veterano, verde só na cura (Respiração de Combate).
-- Dois cestus: sistemas "_Dual_Trail" põem um rastro comum também no cestus da mão secundária; o arco
-- "_Dual_Reach" (alvo longe da arma), o impacto e o projétil continuam saindo do cestus principal.
-- Impactos sem o Flash/estrela do pacote Free_Magic (rejeitado pelo usuário): base própria M_VFX_SoftDot.
-- Tamanho no porte do personagem/área real e emissores sem uso DESLIGADOS (custo de CPU mínimo).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Martial/';

-- Básico: o overlay ignora vazio, então limpa basic_attacks (o VFX vem da skill 96).
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 6;

-- 96 Ataque Básico (310): rastro âmbar nos dois cestus + estalo curto de soco (riscos claros + poeira, base do básico do Barbarian).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Ki_Dual_Trail.NS_Mart_Ki_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Punch_Impact.NS_Mart_Punch_Impact'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 96 AND class_id = 6;

-- 31 Corte Técnico (310): rastro âmbar + anel de choque âmbar pequeno no chão, sob o alvo (kit).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Ki_Dual_Trail.NS_Mart_Ki_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Tech_Ring_Ground.NS_Mart_Tech_Ring_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 31 AND class_id = 6;

-- 32 Guarda Alta (buff defensivo 8 s): pulso celeste + casca celeste enquanto durar.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_Guard_Pulse.NS_Mart_Guard_Pulse'),
  buff_vfx_path = CONCAT(@p, 'NS_Mart_Guard_Shell.NS_Mart_Guard_Shell'), projectile_vfx_path = NULL
WHERE skill_id = 32 AND class_id = 6;

-- 33 Sequência Disciplinada (cone 300): rastro âmbar + estalo de soco.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Ki_Dual_Trail.NS_Mart_Ki_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Punch_Impact.NS_Mart_Punch_Impact'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 33 AND class_id = 6;

-- 34 Passo Tático (4 s): poeira cinza nos pés + fiapos branco-celeste.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Dash_Dust_Ground.NS_Mart_Dash_Dust_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_Mart_Swift_Wisps.NS_Mart_Swift_Wisps'), projectile_vfx_path = NULL
WHERE skill_id = 34 AND class_id = 6;

-- 37 Golpe Quebrador (linha 450, atordoa): rastro azul-trovão + arco + choque azul no chão.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Break_Dual_Trail.NS_Mart_Break_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Break_Shock_Ground.NS_Mart_Break_Shock_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 37 AND class_id = 6;

-- 38 Ripostar (reação): estalo branco-celeste no conjurador.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Riposte_Impact.NS_Mart_Riposte_Impact'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 38 AND class_id = 6;

-- 39 Respiração de Combate (cura): névoa verde pequena com cruzes nos pés.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Breath_Ground.NS_Mart_Breath_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 39 AND class_id = 6;

-- 40 Chute Giratório (área 330): vento branco-celeste no chão.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Kick_Wind_Ground.NS_Mart_Kick_Wind_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 40 AND class_id = 6;

-- 41 Varredura (cone 330, enraíza): poeira marrom-âmbar larga.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Sweep_Dust_Ground.NS_Mart_Sweep_Dust_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 41 AND class_id = 6;

-- 42 Execução Marcial (310): rastro dourado + arco + estalo dourado mais forte.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Exec_Dual_Trail.NS_Mart_Exec_Dual_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Exec_Impact.NS_Mart_Exec_Impact'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 42 AND class_id = 6;

-- 43 Ritmo de Guerra (buff 15 s): pulso âmbar + partículas âmbar enquanto durar.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_Rhythm_Pulse.NS_Mart_Rhythm_Pulse'),
  buff_vfx_path = CONCAT(@p, 'NS_Mart_Rhythm_Motes.NS_Mart_Rhythm_Motes'), projectile_vfx_path = NULL
WHERE skill_id = 43 AND class_id = 6;

-- 45 Forma do Veterano (ultimate 20 s): anel dourado no cast + onda dourada + partículas douradas.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Veteran_Ring_Ground.NS_Mart_Veteran_Ring_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Veteran_Wave_Ground.NS_Mart_Veteran_Wave_Ground'),
  buff_vfx_path = CONCAT(@p, 'NS_Mart_Veteran_Motes.NS_Mart_Veteran_Motes'), projectile_vfx_path = NULL
WHERE skill_id = 45 AND class_id = 6;

-- 35, 36, 44 passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id IN (35, 36, 44) AND class_id = 6;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 6 ORDER BY skill_id;
