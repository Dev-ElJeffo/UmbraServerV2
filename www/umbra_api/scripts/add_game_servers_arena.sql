-- Arena, etapa A (docs_main/PLANO_ARENA_BOTS_UE561.md): viagem entre mapas.
--
-- game_servers (por mapa; o Manager grava o mesmo valor em todos os canais do mapa):
--   level_path    level que o cliente abre ao chegar (/Game/Maps/X/Lvl_X.Lvl_X). Vazio = o mapa
--                 não recebe nem envia viagem entre mapas (só troca de canal).
--   arrival_x/y/z/yaw  ponto de chegada de quem vem de outro mapa (0,0,0 = posição gravada).
--   is_arena_host 1 = servidor de arena: não grava posição nem current_zone (o banco guarda a
--                 origem) e só aceita entrada com ticket de viagem.
-- arena_travel: de onde o jogador saiu para a arena (o retorno vai para esse canal ou para
--   outro canal vivo do mesmo mapa).
--
-- Idempotente (INFORMATION_SCHEMA + PREPARE/EXECUTE).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_game_servers_arena.sql

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_servers' AND COLUMN_NAME = 'level_path'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE game_servers ADD COLUMN level_path VARCHAR(256) NOT NULL DEFAULT '''' COMMENT ''Level aberto pelo cliente na viagem entre mapas (/Game/...); vazio = sem viagem'' AFTER build_version',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_servers' AND COLUMN_NAME = 'arrival_x'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE game_servers
     ADD COLUMN arrival_x FLOAT NOT NULL DEFAULT 0 COMMENT ''Chegada de outro mapa (uu); 0,0,0 = posição gravada'' AFTER level_path,
     ADD COLUMN arrival_y FLOAT NOT NULL DEFAULT 0 AFTER arrival_x,
     ADD COLUMN arrival_z FLOAT NOT NULL DEFAULT 0 AFTER arrival_y,
     ADD COLUMN arrival_yaw FLOAT NOT NULL DEFAULT 0 AFTER arrival_z',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_servers' AND COLUMN_NAME = 'is_arena_host'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE game_servers ADD COLUMN is_arena_host TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''1 = servidor de arena (só entra com ticket; não grava posição)'' AFTER arrival_yaw',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

CREATE TABLE IF NOT EXISTS arena_travel (
  player_id INT UNSIGNED NOT NULL,
  origin_server_id INT UNSIGNED NOT NULL COMMENT 'Canal de onde saiu (retorno preferido)',
  origin_map_id INT UNSIGNED NOT NULL COMMENT 'Mapa de origem (retorno para outro canal se o de origem caiu)',
  arena_server_id INT UNSIGNED NOT NULL,
  created_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  PRIMARY KEY (player_id),
  KEY idx_arena_travel_arena (arena_server_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
  COMMENT='Arena etapa A: origem de quem viajou para o servidor de arena';
