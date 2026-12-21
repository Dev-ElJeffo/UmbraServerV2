-- VFX das skills do Alchemist (class_id 4): sistemas NS_Alch_* em /Game/VFX/Alchemist/.
-- Kit refeito no padrão da Barbarian/Templar/DarkMage. Paleta: ofensivas em verde ácido, Bomba Incendiária em
-- laranja-fogo. VERDE COM CRUZES SÓ NAS CURAS (63, 67, 75). Cada buff tem cor e forma próprias pelo propósito:
-- ofensivo vermelho, defensivo azul-aço, revestimento âmbar, estimulante amarelo, neutralizador branco,
-- escudo ciano, mana azul (rastro/arco/frasco _Trail/_Reach/_Bolt + estouro + aura da mesma cor).
-- A maça "arremessa" os frascos: _Trail = rastro na arma; o irmão _Reach leva um arco até o alvo ou o ponto
-- mirado e o irmão _Bolt (frasco/orbe) voa junto com o arco. Nos buffs de aliado o arco leva o elixir ao aliado.
-- Projétil (61) usa Throw_Trail (sem _Reach): o arco seria redundante com o projétil.
-- Tamanho no porte do personagem/área real e emissores sem uso DESLIGADOS (custo de CPU mínimo).
-- Idempotente: só UPDATE com valores fixos; pode rodar de novo sem efeito colateral.
-- vfx_path = no conjurador na hora do cast (_Ground = pés; _HandL/_HandR/_Weapon = preso ao socket).
-- hit_vfx_path = após cast_time_ms: no alvo; em área no chão/salto, no ponto mirado; em cone/linha sem alvo, à frente.
-- buff_vfx_path = aura presa a quem tem o buff/debuff. projectile_vfx_path = loop no projétil (aim_mode 6, opcode 148).
-- Depois de rodar: Manager → reload_skills. Guia: docs_main/GUIA_VFX_SKILLS_UE561.md

SET NAMES utf8mb4;

SET @p := '/Game/VFX/Alchemist/';

-- Básico: o overlay ignora vazio, então limpa basic_attacks (o VFX vem da skill 94).
UPDATE basic_attacks SET vfx_path = NULL WHERE class_id = 4;

-- 94 Ataque Básico (alcance 800): rastro ácido na maça + arco até o alvo + frasco ácido (Acid_Bolt)
-- voando junto + respingo ácido pequeno na chegada.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Acid_Trail.NS_Alch_Acid_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Acid_Splash.NS_Alch_Acid_Splash'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 94 AND class_id = 4;

-- 61 Frasco Ácido (projétil): giro da maça + frasco ácido voando + respingo ácido.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Throw_Trail.NS_Alch_Throw_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Acid_Splash.NS_Alch_Acid_Splash'),
  buff_vfx_path = NULL, projectile_vfx_path = CONCAT(@p, 'NS_Alch_Acid_Bolt.NS_Alch_Acid_Bolt')
WHERE skill_id = 61 AND class_id = 4;

-- 62 Elixir Ofensivo (aliado, 60 s; força/int/crítico): arco VERMELHO + estouro vermelho + faíscas vermelhas subindo.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Off_Trail.NS_Alch_Off_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_OffElixir_Burst.NS_Alch_OffElixir_Burst'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_OffElixir_Motes.NS_Alch_OffElixir_Motes'), projectile_vfx_path = NULL
WHERE skill_id = 62 AND class_id = 4;

-- 63 Tônico de Campo (cura, área 500 em volta do Alchemist): onda verde com cruzes.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = CONCAT(@p, 'NS_Alch_Tonic_Wave_Ground.NS_Alch_Tonic_Wave_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 63 AND class_id = 4;

-- 64 Elixir Defensivo (aliado, 60 s; vitalidade/vida/defesa): arco AZUL-AÇO + anel azul-aço + guarda giratória azul-aço.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Def_Trail.NS_Alch_Def_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_DefElixir_Burst.NS_Alch_DefElixir_Burst'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_DefElixir_Ward.NS_Alch_DefElixir_Ward'), projectile_vfx_path = NULL
WHERE skill_id = 64 AND class_id = 4;

-- 65 Gás Paralisante (área 400 no ponto): arco ácido + nuvem verde no ponto.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Acid_Trail.NS_Alch_Acid_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Gas_Cloud_Ground.NS_Alch_Gas_Cloud_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 65 AND class_id = 4;

-- 66 Bomba Incendiária (área 300 no ponto): arco de fogo + explosão laranja no ponto.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Fire_Trail.NS_Alch_Fire_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Fire_Burst_Ground.NS_Alch_Fire_Burst_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 66 AND class_id = 4;

-- 67 Névoa Restauradora (cura, área 600, ct 1000): névoa verde com cruzes nos pés durante a canalização.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Mist_Heal_Ground.NS_Alch_Mist_Heal_Ground'), hit_vfx_path = NULL,
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 67 AND class_id = 4;

-- 68 Revestimento Protetor (aliado, 30 s; defesa física e mágica): arco ÂMBAR + anel âmbar + casca âmbar.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Coat_Trail.NS_Alch_Coat_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Coat_Burst.NS_Alch_Coat_Burst'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Coat_Shell.NS_Alch_Coat_Shell'), projectile_vfx_path = NULL
WHERE skill_id = 68 AND class_id = 4;

-- 69 Estimulante de Combate (aliado, 20 s; velocidade/ataque duplo): arco AMARELO + raios amarelos + faíscas rápidas.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Stim_Trail.NS_Alch_Stim_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Stim_Burst.NS_Alch_Stim_Burst'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Stim_Motes.NS_Alch_Stim_Motes'), projectile_vfx_path = NULL
WHERE skill_id = 69 AND class_id = 4;

-- 70 Neutralizador (aliado, instantâneo; remove veneno/maldição): arco BRANCO + clarão branco de limpeza.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Neutral_Trail.NS_Alch_Neutral_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Neutralizer_Flash.NS_Alch_Neutralizer_Flash'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 70 AND class_id = 4;

-- 71 Ampola de Estabilização (aliado, escudo 8 s): arco CIANO + anel e estrelas cianas + casca ciana.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Stab_Trail.NS_Alch_Stab_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Stab_Burst.NS_Alch_Stab_Burst'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Stab_Shell.NS_Alch_Stab_Shell'), projectile_vfx_path = NULL
WHERE skill_id = 71 AND class_id = 4;

-- 72 Catalisador de Mana (aliado, 10 s; mana aos poucos): arco AZUL + estouro azul + faíscas azuis.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Mana_Trail.NS_Alch_Mana_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Mana_Burst.NS_Alch_Mana_Burst'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Catalyst_Motes.NS_Alch_Catalyst_Motes'), projectile_vfx_path = NULL
WHERE skill_id = 72 AND class_id = 4;

-- 73 Bomba Disruptiva (área 350 no ponto, ct 800): arco ácido + estouro verde-amarelo + espiral de atordoamento
-- enquanto dura o debuff (8 s).
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Acid_Trail.NS_Alch_Acid_Trail'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Disrupt_Burst_Ground.NS_Alch_Disrupt_Burst_Ground'),
  buff_vfx_path = CONCAT(@p, 'NS_Alch_Disrupt_Daze.NS_Alch_Disrupt_Daze'), projectile_vfx_path = NULL
WHERE skill_id = 73 AND class_id = 4;

-- 75 Protocolo de Sobrevivência (área 1000, ct 2000; cura + defesa): anel dourado nos pés durante a carga
-- (sem cruzes) + onda verde de cura com cruzes.
UPDATE skills SET vfx_path = CONCAT(@p, 'NS_Alch_Protocol_Ring_Ground.NS_Alch_Protocol_Ring_Ground'), hit_vfx_path = CONCAT(@p, 'NS_Alch_Protocol_Wave_Ground.NS_Alch_Protocol_Wave_Ground'),
  buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id = 75 AND class_id = 4;

-- Passivas: sem VFX.
UPDATE skills SET vfx_path = NULL, hit_vfx_path = NULL, buff_vfx_path = NULL, projectile_vfx_path = NULL
WHERE skill_id IN (74) AND class_id = 4;

-- Conferência
SELECT skill_id, skill_key, cast_time_ms, aim_mode, vfx_path, hit_vfx_path, buff_vfx_path, projectile_vfx_path
FROM skills WHERE class_id = 4 ORDER BY skill_id;
