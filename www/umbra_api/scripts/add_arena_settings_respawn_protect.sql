-- =============================================================================
-- Arena: proteção ao renascer (modo Pontos). Guia: docs_main/GUIA_ARENA_UE561.md.
-- Rodar DEPOIS de create_arena.sql.
--
-- arena_settings.respawn_protect_seconds  invulnerável por X s ao renascer (0 = desligado, máx. 30).
--                                         Atacar (básico em alvo ou skill ofensiva) encerra antes.
--
-- Idempotente: coluna via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- Depois: reload_arena (o Manager faz sozinho ao salvar os modos) ou reiniciar a zone de arena.
-- =============================================================================

SET NAMES utf8mb4;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'respawn_protect_seconds');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings ADD COLUMN respawn_protect_seconds TINYINT UNSIGNED NOT NULL DEFAULT 3
     COMMENT ''Pontos: invulnerável por X s ao renascer (0 = desligado); atacar encerra antes''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SELECT mode, respawn_protect_seconds FROM arena_settings ORDER BY mode;
