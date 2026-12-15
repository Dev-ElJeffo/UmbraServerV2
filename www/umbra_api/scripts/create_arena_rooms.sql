-- =============================================================================
-- Arena: salas personalizadas (151 ações 8-14, 156 lista, 157 estado da sala).
-- Guia: docs_main/GUIA_ARENA_SALAS_UE561.md. Rodar DEPOIS de create_arena_queue.sql.
--
-- arena_rooms          uma linha por sala: nome, dono, regras escolhidas e estado.
--                      state: open (aceita entradas) | starting (dono iniciou; o servidor de arena
--                      monta a partida) | playing (partida em andamento; volta a open no fim).
--                      Senha: só o hash SHA-256 (password_hash vazio = sala aberta).
-- arena_room_players   quem está em cada sala (PK em player_id: um jogador, uma sala).
-- arena_settings       rooms_enabled, room_max_minutes e room_max_score (limites por modo).
--
-- Partida de sala NUNCA vale rating nem honra (arena_matches.is_ranked = 0).
-- Idempotente: CREATE TABLE IF NOT EXISTS + colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- Depois: reload_arena (o Manager faz sozinho ao salvar os modos) ou reiniciar as zones.
-- =============================================================================

SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS arena_rooms (
  room_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  name VARCHAR(64) NOT NULL,
  owner_id INT UNSIGNED NOT NULL COMMENT 'Dono: inicia, expulsa; sai = passa para o mais antigo',
  mode TINYINT UNSIGNED NOT NULL COMMENT 'Tamanho do time: 1, 3 ou 5',
  win_mode ENUM('rounds', 'points') NOT NULL DEFAULT 'rounds',
  target SMALLINT UNSIGNED NOT NULL DEFAULT 2 COMMENT 'Rodadas para vencer (rounds) ou pontos para vencer (points)',
  time_seconds SMALLINT UNSIGNED NOT NULL DEFAULT 120 COMMENT 'Tempo da rodada (rounds) ou da partida (points)',
  bots_fill TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = bots completam as vagas ao iniciar',
  bot_group TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 = bots normais, 1 = elite',
  password_hash CHAR(64) NOT NULL DEFAULT '' COMMENT 'SHA-256 da senha; vazio = sem senha',
  state ENUM('open', 'starting', 'playing') NOT NULL DEFAULT 'open',
  match_id INT UNSIGNED NOT NULL DEFAULT 0,
  last_message VARCHAR(128) NOT NULL DEFAULT '' COMMENT 'Aviso para os membros (ex.: partida não abriu)',
  revision INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Sobe a cada mudança: o canal reenvia o 157',
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (room_id),
  KEY idx_arena_rooms_state (state),
  KEY idx_arena_rooms_match (match_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS arena_room_players (
  player_id INT UNSIGNED NOT NULL,
  room_id INT UNSIGNED NOT NULL,
  team TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1 = time A, 2 = time B',
  origin_server_id INT UNSIGNED NOT NULL COMMENT 'Canal que manda o 157 e faz a viagem',
  joined_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  PRIMARY KEY (player_id),
  KEY idx_arena_room_players_room (room_id),
  KEY idx_arena_room_players_origin (origin_server_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'rooms_enabled');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings ADD COLUMN rooms_enabled TINYINT UNSIGNED NOT NULL DEFAULT 1
     COMMENT ''1 = jogadores podem abrir salas personalizadas neste modo''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'room_max_minutes');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings ADD COLUMN room_max_minutes SMALLINT UNSIGNED NOT NULL DEFAULT 30
     COMMENT ''Sala: tempo máximo que o dono pode escolher (rodada ou partida), em minutos''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'room_max_score');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings ADD COLUMN room_max_score SMALLINT UNSIGNED NOT NULL DEFAULT 50
     COMMENT ''Sala: máximo de pontos para vencer (Pontos); rodadas ficam em 1-10''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SELECT mode, rooms_enabled, room_max_minutes, room_max_score FROM arena_settings ORDER BY mode;
