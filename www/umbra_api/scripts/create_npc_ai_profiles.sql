-- create_npc_ai_profiles.sql — perfis de IA dos mobs (cérebro novo, E5), como os perfis dos bots da arena.
-- Cada template com ai_brain = 1 escolhe um perfil em npc_templates.ai_profile_id (0 = padrão pelo papel:
-- chefe = intervalo de skill 2000 ms e sem recuo; os outros = 3000 ms e recuo em rajadas).
-- Todos os campos são editados no Manager: NPCs -> Perfis de IA. Guia: docs_main/GUIA_IA_MOBS_UE561.md.
-- Idempotente: cria a tabela e a coluna se faltarem e só insere os 4 perfis iniciais se ainda não existem.
-- Depois de aplicar: reiniciar a zone (colunas detectadas uma vez) ou, com ela de pé, reload_npc_ai.
SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS npc_ai_profiles (
  profile_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  name VARCHAR(64) NOT NULL,
  skill_gcd_ms INT UNSIGNED NOT NULL DEFAULT 3000 COMMENT 'Intervalo mínimo entre duas skills (o básico tem o próprio: attack_cooldown_ms)',
  threat_melee_pct SMALLINT UNSIGNED NOT NULL DEFAULT 110 COMMENT 'Ameaça (% do alvo) para tomar o alvo estando no corpo a corpo do mob',
  threat_ranged_pct SMALLINT UNSIGNED NOT NULL DEFAULT 130 COMMENT 'Ameaça (% do alvo) para tomar o alvo estando longe',
  heal_threat_pct SMALLINT UNSIGNED NOT NULL DEFAULT 50 COMMENT 'Cura efetiva que vira ameaça (%, dividida entre os mobs)',
  aggro_los TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1 = aggro de proximidade só com linha de visão pela navmesh',
  aggro_max_dz SMALLINT UNSIGNED NOT NULL DEFAULT 400 COMMENT 'Diferença máxima de altura (cm) no aggro de proximidade',
  pack_link_radius INT UNSIGNED NOT NULL DEFAULT 3000 COMMENT 'Até quantos cm de quem chamou o pack vem junto',
  kite_mode TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '0 = nunca recua; 1 = recua em rajadas',
  kite_burst_ms INT UNSIGNED NOT NULL DEFAULT 1500 COMMENT 'Duração máxima de uma rajada de recuo',
  kite_cooldown_ms INT UNSIGNED NOT NULL DEFAULT 4000 COMMENT 'Intervalo entre duas rajadas de recuo',
  kite_max_leash_pct SMALLINT UNSIGNED NOT NULL DEFAULT 50 COMMENT 'Só recua até esta % do leash, longe do spawn',
  area_mult_1 SMALLINT UNSIGNED NOT NULL DEFAULT 30 COMMENT 'Peso (%) da skill de área com 1 jogador dentro',
  area_mult_2 SMALLINT UNSIGNED NOT NULL DEFAULT 200 COMMENT 'Peso (%) da skill de área com 2 jogadores dentro',
  area_mult_3 SMALLINT UNSIGNED NOT NULL DEFAULT 250 COMMENT 'Peso (%) da skill de área com 3 ou mais',
  lead_ground_aim TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1 = círculo no chão mira onde o alvo vai estar no fim do cast',
  lead_cap_pct SMALLINT UNSIGNED NOT NULL DEFAULT 75 COMMENT 'Avanço máximo da mira prevista (% do raio)',
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (profile_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Perfis de IA dos mobs (E5)';

INSERT IGNORE INTO npc_ai_profiles (profile_id, name, skill_gcd_ms, kite_mode, kite_burst_ms, kite_cooldown_ms)
VALUES (1, 'Corpo a corpo', 3000, 1, 1500, 4000),
       (2, 'À distância', 3000, 1, 1500, 4000),
       (3, 'Elite', 2500, 1, 1200, 5000),
       (4, 'Chefe', 2000, 0, 1500, 4000);

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'ai_profile_id'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE npc_templates ADD COLUMN ai_profile_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Perfil de IA (npc_ai_profiles); 0 = padrão pelo papel''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
