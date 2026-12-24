-- =============================================================================
-- Arena: guarda e parry dos bots no combate action (A12). Guia: docs_main/GUIA_BOTS_ACTION_UE561.md.
-- Rodar DEPOIS de create_arena_bots.sql.
--
-- arena_bot_profiles.guard_chance  chance (0-1) de erguer a guarda quando um inimigo prepara um golpe
--                                  contra o bot e ele não vai (ou não pode) dar o dash.
-- arena_bot_profiles.parry_chance  das guardas erguidas, chance (0-1) de acertar o tempo do parry
--                                  (erguer na janela combat.action.parry_window_ms antes do impacto).
--
-- Na primeira execução, os perfis existentes recebem valores pela dificuldade
-- (easy 0.15/0.05, normal 0.40/0.20, hard 0.75/0.45). Rodar de novo não muda nada.
-- Idempotente: colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- Depois: reload_arena no Manager (Arena → Bots → Recarregar) ou reiniciar a zone de arena.
-- =============================================================================

SET NAMES utf8mb4;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_bot_profiles' AND COLUMN_NAME = 'guard_chance');
SET @added = (@c = 0);
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_bot_profiles ADD COLUMN guard_chance DECIMAL(4,3) NOT NULL DEFAULT 0.400
     COMMENT ''A12: chance de erguer a guarda contra golpe preparado (0-1)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_bot_profiles' AND COLUMN_NAME = 'parry_chance');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_bot_profiles ADD COLUMN parry_chance DECIMAL(4,3) NOT NULL DEFAULT 0.200
     COMMENT ''A12: das guardas, chance de erguer na janela do parry (0-1)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Só na primeira execução (coluna recém-criada): valores pela dificuldade do perfil.
UPDATE arena_bot_profiles
   SET guard_chance = CASE difficulty WHEN 'easy' THEN 0.150 WHEN 'hard' THEN 0.750 ELSE 0.400 END,
       parry_chance = CASE difficulty WHEN 'easy' THEN 0.050 WHEN 'hard' THEN 0.450 ELSE 0.200 END
 WHERE @added = 1;
