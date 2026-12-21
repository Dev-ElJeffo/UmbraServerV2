-- VFX das skills do Martial (class_id 6): sistemas em /Game/VFX/Martial/ (chi azul-claro e impacto dourado).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Martial/';

-- Básico: o path antigo (/Game/VFX/Combat/...) não existe; o overlay ignora vazio, então limpa basic_attacks.
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 6;

-- 96 Ataque Básico (hit aos 300 ms)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_BasicHit.NS_Mart_BasicHit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 96 AND class_id = 6;

-- 31 Corte Técnico: corte de chi (ct 400)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_TechCut_Hit.NS_Mart_TechCut_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 31 AND class_id = 6;

-- 32 Guarda Alta: lascas de chi + aura
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_HighGuard_Hit.NS_Mart_HighGuard_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Mart_HighGuard_Buff.NS_Mart_HighGuard_Buff'), projectile_vfx_path = NULL
WHERE skill_id = 32 AND class_id = 6;

-- 33 Sequência Disciplinada: faíscas de chi + clarão dourado no cone
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_Sequence_Hit.NS_Mart_Sequence_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 33 AND class_id = 6;

-- 34 Passo Tático: poeira clara nos pés
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_TacticalStep_Ground.NS_Mart_TacticalStep_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 34 AND class_id = 6;

-- 37 Golpe Quebrador: rachadura + onda de chi na linha (ct 600)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_Breaker_Ground.NS_Mart_Breaker_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 37 AND class_id = 6;

-- 38 Ripostar: faíscas de chi + clarão dourado aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Riposte.NS_Mart_Riposte'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 38 AND class_id = 6;

-- 39 Respiração de Combate: chi no cast + clarão (ct 1000)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Breath_Cast.NS_Mart_Breath_Cast'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Breath_Hit.NS_Mart_Breath_Hit'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 39 AND class_id = 6;

-- 40 Chute Giratório: onda de chi aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_SpinKick_Ground.NS_Mart_SpinKick_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 40 AND class_id = 6;

-- 41 Varredura: poeira clara aos 0,3 s
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Sweep_Ground.NS_Mart_Sweep_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 41 AND class_id = 6;

-- 42 Execução Marcial: explosão dourada contida no alvo (ct 800)
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_Execution_Ground.NS_Mart_Execution_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 42 AND class_id = 6;

-- 43 Ritmo de Guerra: estouro dourado + aura
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Mart_Rhythm_Hit.NS_Mart_Rhythm_Hit'),
  buff_vfx_path = CONCAT(@p, 'NS_Mart_Rhythm_Aura.NS_Mart_Rhythm_Aura'), projectile_vfx_path = NULL
WHERE skill_id = 43 AND class_id = 6;

-- 45 Forma do Veterano: carga + explosão + aura chi/dourado (ct 1500)
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Mart_Veteran_Charge_Ground.NS_Mart_Veteran_Charge_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Mart_Veteran_Burst_Ground.NS_Mart_Veteran_Burst_Ground'),
  buff_vfx_path = CONCAT(@p, 'NS_Mart_Veteran_Aura.NS_Mart_Veteran_Aura'), projectile_vfx_path = NULL
WHERE skill_id = 45 AND class_id = 6;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL
WHERE skill_id IN (35, 36, 44) AND class_id = 6;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 6 ORDER BY skill_id;
