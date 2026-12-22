-- add_npc_templates_ai_brain.sql — E5 da dungeon: liga o "cérebro" novo por template de NPC.
-- 0 = IA antiga (padrão, mundo aberto continua igual); 1 = tabela de ameaça, aggro com linha de visão,
-- pack, skill por situação e mira prevista. Guia: docs_main/GUIA_IA_MOBS_UE561.md.
-- Idempotente. Depois de aplicar: reiniciar a zone (a coluna é detectada uma vez) e reload_npcs.

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'ai_brain'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE npc_templates ADD COLUMN ai_brain TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''IA do mob: 0 = antiga, 1 = cérebro novo (E5)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
