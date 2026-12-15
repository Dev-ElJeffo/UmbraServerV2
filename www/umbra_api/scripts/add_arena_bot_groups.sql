-- =============================================================================
-- Arena: grupos de bots (normais / elite). Guia: docs_main/GUIA_ARENA_BOTS_UE561.md.
-- Rodar DEPOIS de create_arena_bots.sql e add_arena_queue_is_training.sql.
--
-- arena_bot_profiles.pool_tag  grupo do perfil: '' = normal (fila e treino padrão), 'elite' = Elite.
--                              A fila normal só usa perfis sem grupo.
-- arena_queue.bot_group        treino pedido pelo widget (151, campo botGroup): 0 = normais, 1 = elite.
--
-- Idempotente: colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- Depois: seed_arena_bots_elite50.sql (perfis Elite 50) e reiniciar a zone de arena.
-- =============================================================================

SET NAMES utf8mb4;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_bot_profiles' AND COLUMN_NAME = 'pool_tag');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_bot_profiles ADD COLUMN pool_tag VARCHAR(16) NOT NULL DEFAULT ''''
     COMMENT ''Grupo do perfil: vazio = normal (fila e treino padrão), elite = Elite''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_queue' AND COLUMN_NAME = 'bot_group');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_queue ADD COLUMN bot_group TINYINT UNSIGNED NOT NULL DEFAULT 0
     COMMENT ''Treino: 0 = bots normais, 1 = elite''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SELECT TABLE_NAME, COLUMN_NAME FROM INFORMATION_SCHEMA.COLUMNS
WHERE TABLE_SCHEMA = DATABASE()
  AND ((TABLE_NAME = 'arena_bot_profiles' AND COLUMN_NAME = 'pool_tag')
    OR (TABLE_NAME = 'arena_queue' AND COLUMN_NAME = 'bot_group'));
