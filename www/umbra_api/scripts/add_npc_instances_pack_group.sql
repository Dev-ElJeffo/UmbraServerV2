-- add_npc_instances_pack_group.sql — E5 da dungeon: grupo do pack por instância de NPC.
-- Mobs com o mesmo pack_group (na mesma camada) entram juntos na luta quando um deles é puxado.
-- NULL/vazio = sem pack. Só vale em template com ai_brain = 1. Guia: docs_main/GUIA_IA_MOBS_UE561.md.
-- Idempotente. Depois de aplicar: reiniciar a zone (a coluna é detectada uma vez), reload_npcs e reload_instances.

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_instances' AND COLUMN_NAME = 'pack_group'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE npc_instances ADD COLUMN pack_group VARCHAR(32) NULL DEFAULT NULL COMMENT ''Grupo do pack (E5); NULL = sem pack''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
