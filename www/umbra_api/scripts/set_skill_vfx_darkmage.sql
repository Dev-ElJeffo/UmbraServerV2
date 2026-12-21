-- VFX das skills da DarkMage (class_id 3): sistemas NS_DMage_* em /Game/VFX/DarkMage/.
-- Kit refeito no padrão da Barbarian/Templar, no tom roxo da Foice da Ruína (base NS_Free_Magic_Area2):
-- a foice "arremessa" os feitiços: _Trail = rastro na lâmina (sockets TrailBase/TrailTip da foice) e o irmão
-- _Reach leva um arco grande até o alvo ou o ponto mirado. Dreno usa o rastro carmesim (Crimson_Trail).
-- Projéteis (16, 18) usam Throw_Trail (sem _Reach): o arco seria redundante com o projétil.
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/DarkMage/';

-- Básico: o overlay ignora vazio, então limpa basic_attacks (o VFX vem da skill 93).
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 3;

-- 93 Ataque Básico (alcance 1100): rastro roxo na foice + arco até o alvo + orbe roxo (NS_DMage_Basic_Bolt,
-- irmão "_Bolt" do rastro) voando junto com o arco + estouro roxo pequeno na chegada.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Basic_Trail.NS_DMage_Basic_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Ruin_Impact.NS_DMage_Ruin_Impact'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 93 AND class_id = 3;

-- 16 Rajada de Névoa Carmesim (projétil, ct 800): giro da foice + orbe carmesim + estouro carmesim.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Throw_Trail.NS_DMage_Throw_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_CrimsonMist_Burst.NS_DMage_CrimsonMist_Burst'),
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_DMage_CrimsonMist_Orb.NS_DMage_CrimsonMist_Orb')
WHERE skill_id = 16 AND class_id = 3;

-- 17 Marca Dimensional (ct 600): arco roxo + espiral no alvo + selo roxo enquanto dura o debuff.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Ruin_Trail.NS_DMage_Ruin_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Mark_Spiral.NS_DMage_Mark_Spiral'),
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Mark_Sigil.NS_DMage_Mark_Sigil'), projectile_vfx_path = NULL
WHERE skill_id = 17 AND class_id = 3;

-- 18 Correntes Sombrias (projétil, ct 0): giro da foice + corrente roxa.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Throw_Trail.NS_DMage_Throw_Trail'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_DMage_ShadowChain_Proj.NS_DMage_ShadowChain_Proj')
WHERE skill_id = 18 AND class_id = 3;

-- 20 Selo de Ruptura (ct 700): arco roxo + onda no alvo + pulso escuro enquanto dura o debuff.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Ruin_Trail.NS_DMage_Ruin_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Seal_Wave.NS_DMage_Seal_Wave'),
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Seal_Pulse.NS_DMage_Seal_Pulse'), projectile_vfx_path = NULL
WHERE skill_id = 20 AND class_id = 3;

-- 22 Orbe da Corrupção (área r400, ct 1200): arco até o ponto mirado + poço de corrupção no chão.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Ruin_Trail.NS_DMage_Ruin_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Corruption_Pool_Ground.NS_DMage_Corruption_Pool_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 22 AND class_id = 3;

-- 24 Dreno Carmesim (ct 500): giro vermelho curto na foice (sem arco de ida) + orbe vermelho que sai do alvo
-- e voa até quem lançou ("_ToCaster", segue o personagem).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Drain_Trail.NS_DMage_Drain_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Drain_ToCaster.NS_DMage_Drain_ToCaster'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 24 AND class_id = 3;

-- 25 Convergência Rubicina (self, buff 45 s): espiral subindo no corpo + brasas na lâmina da foice (_Weapon).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Convergence_Rise.NS_DMage_Convergence_Rise'), hit_vfx_path = NULL,
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Convergence_Weapon.NS_DMage_Convergence_Weapon'), projectile_vfx_path = NULL
WHERE skill_id = 25 AND class_id = 3;

-- 26 Torção da Realidade (ct 500): arco roxo + espiral no alvo + distorção pequena enquanto dura o debuff.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Ruin_Trail.NS_DMage_Ruin_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Twist_Spiral.NS_DMage_Twist_Spiral'),
  buff_vfx_path = CONCAT(@p, 'NS_DMage_Twist_Warp.NS_DMage_Twist_Warp'), projectile_vfx_path = NULL
WHERE skill_id = 26 AND class_id = 3;

-- 27 Passo Entre Fendas: fenda roxa nos pés na saída.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Rift_Ground.NS_DMage_Rift_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 27 AND class_id = 3;

-- 28 Colapso Arcano (ct 1500): arco roxo + implosão completa no alvo.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Ruin_Trail.NS_DMage_Ruin_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Collapse_Implode.NS_DMage_Collapse_Implode'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 28 AND class_id = 3;

-- 29 Onda do Vazio (r450, ct 0): anel roxo abrindo nos pés.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_VoidWave_Ring_Ground.NS_DMage_VoidWave_Ring_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 29 AND class_id = 3;

-- 30 Abertura do Portal Menor (r600, ct 2500): rastro roxo na foice + arco com brasas roxas (Portal_Reach)
-- voando até o ponto mirado (aim 1) + portal abrindo quando o arco chega.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_DMage_Portal_Trail.NS_DMage_Portal_Trail'), hit_vfx_path = CONCAT(@p, 'NS_DMage_Portal_Open_Ground.NS_DMage_Portal_Open_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 30 AND class_id = 3;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (19, 21, 23) AND class_id = 3;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 3 ORDER BY skill_id;
