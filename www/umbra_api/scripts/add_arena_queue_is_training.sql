-- =============================================================================
-- Arena (etapa D4): treino contra bots pela fila (opcode 151, ação 7).
-- Guia: docs_main/GUIA_ARENA_BOTS_UE561.md. Rodar DEPOIS de create_arena_queue.sql.
--
-- arena_queue.is_training  1 = entrada de treino: o servidor de arena abre a partida na hora,
--                          com bots no resto das vagas, sem rating e sem honra.
--
-- Idempotente: coluna via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- =============================================================================

SET NAMES utf8mb4;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_queue' AND COLUMN_NAME = 'is_training');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_queue ADD COLUMN is_training TINYINT(1) NOT NULL DEFAULT 0
     COMMENT ''Treino contra bots (151 ação 7): abre na hora, sem rating e sem honra''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SELECT COUNT(*) AS coluna_is_training FROM INFORMATION_SCHEMA.COLUMNS
WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'arena_queue' AND COLUMN_NAME = 'is_training';
