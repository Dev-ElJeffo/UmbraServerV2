-- =============================================================================
-- Arena (etapa C): NPC "Mestre da Arena" (abre a janela da fila; mesmo padrão do NPC portal).
-- Plano: docs_main/PLANO_ARENA_BOTS_UE561.md (§3 e §8). Guia: docs_main/GUIA_ARENA_FILA_UE561.md.
--
-- npc_instances + is_arena_master   1 = clicar no NPC abre a fila da arena (só no mundo aberto)
--
-- Idempotente: coluna via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- =============================================================================

SET NAMES utf8mb4;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'npc_instances' AND COLUMN_NAME = 'is_arena_master');
SET @sql = IF(@c = 0,
  'ALTER TABLE npc_instances
     ADD COLUMN is_arena_master TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''Mestre da Arena: abre a fila (perto do NPC)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
