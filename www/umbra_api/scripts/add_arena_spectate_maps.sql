-- =============================================================================
-- Arena, fases F1-F3: espectador em partida normal, regras na sala e no treino, aposta na sala e mapas.
-- Guia: docs_main/GUIA_ARENA_MAPAS_ESPECTADOR_UE561.md. Rodar DEPOIS de add_arena_spectators.sql.
--
-- arena_settings      spectate_open (1 = partidas normais aceitam espectadores) e spectate_ticket
--                     (ingresso padrão dessas partidas; 0 = grátis).
-- arena_matches       spectate_open (a partida aceita espectadores), custom_target e custom_time
--                     (regras escolhidas no treino; 0 = padrão do modo).
-- arena_queue         req_win_mode (0 = padrão, 1 = Rodadas, 2 = Pontos), req_target, req_time e map_id
--                     (treino contra bots com regras e mapa escolhidos).
-- arena_rooms         map_id, wager_per_player, ticket_price e spectate_open (escolhidos pelo dono).
-- arena_room_players  client_ip (anticonluio da aposta na sala; gravado pelo canal de quem entrou).
-- arena_challenges    map_id (mapa escolhido por quem desafiou).
-- instance_templates  arena_display_name, arena_thumb_path (/Game/...) e arena_in_rotation
--                     (1 = o mapa entra no sorteio da fila).
--
-- map_id = instance_templates.instance_template_id; 0 = aleatório entre os mapas do rodízio.
-- Idempotente: colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- =============================================================================

SET NAMES utf8mb4;

-- ---------------------------------------------------------------- arena_settings
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'spectate_open');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings
     ADD COLUMN spectate_open TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT ''1 = partidas normais (fila/treino) aceitam espectadores'',
     ADD COLUMN spectate_ticket BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Ingresso das partidas normais (0 = grátis)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_matches
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_matches' AND COLUMN_NAME = 'spectate_open');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_matches
     ADD COLUMN spectate_open TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''1 = aceita espectadores (grátis ou com ingresso)'',
     ADD COLUMN custom_target SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Treino: rodadas/pontos para vencer (0 = padrão)'',
     ADD COLUMN custom_time SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Treino: segundos da rodada/partida (0 = padrão)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_queue (treino)
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_queue' AND COLUMN_NAME = 'map_id');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_queue
     ADD COLUMN req_win_mode TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Treino: 0 = padrão, 1 = Rodadas, 2 = Pontos'',
     ADD COLUMN req_target SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Treino: meta (0 = padrão)'',
     ADD COLUMN req_time SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Treino: segundos (0 = padrão)'',
     ADD COLUMN map_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Mapa pedido (0 = aleatório)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_rooms
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_rooms' AND COLUMN_NAME = 'map_id');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_rooms
     ADD COLUMN map_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Mapa escolhido (0 = aleatório)'',
     ADD COLUMN wager_per_player BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Aposta por jogador (0 = sem aposta)'',
     ADD COLUMN ticket_price BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Ingresso dos espectadores (0 = grátis)'',
     ADD COLUMN spectate_open TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT ''1 = permite espectadores''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_room_players' AND COLUMN_NAME = 'client_ip');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_room_players
     ADD COLUMN client_ip VARCHAR(45) NOT NULL DEFAULT '''' COMMENT ''IP de quem entrou (anticonluio da aposta)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_challenges
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_challenges' AND COLUMN_NAME = 'map_id');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_challenges
     ADD COLUMN map_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Mapa escolhido por quem desafiou (0 = aleatório)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- instance_templates (catálogo de mapas)
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'arena_in_rotation');
SET @sql = IF(@c = 0,
  'ALTER TABLE instance_templates
     ADD COLUMN arena_display_name VARCHAR(64) NOT NULL DEFAULT '''' COMMENT ''Nome do mapa na arena (vazio = nome do molde)'',
     ADD COLUMN arena_thumb_path VARCHAR(255) NOT NULL DEFAULT '''' COMMENT ''Imagem do mapa (/Game/...Asset.Asset)'',
     ADD COLUMN arena_in_rotation TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT ''1 = entra no sorteio da fila''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
