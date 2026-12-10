-- Diretório de servidores de jogo (canais): uma linha por processo zone_server (mapa × canal).
-- Fase 1 de docs_main/PLANO_CANAIS_WORLD.md (§3). A zone faz o heartbeat a cada 5 s;
-- o PHP (api/zone/list_channels.php) e as outras zones só leem.
-- Servidor "vivo" = state online/draining e last_heartbeat nos últimos 15 s.
-- O Manager edita só soft_cap, hard_cap, state=draining e enabled.
-- Idempotente (CREATE TABLE IF NOT EXISTS).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_game_servers.sql

CREATE TABLE IF NOT EXISTS game_servers (
  server_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  map_id INT UNSIGNED NOT NULL COMMENT 'Mapa (o mesmo número que a zone usava como zoneId)',
  channel_no SMALLINT UNSIGNED NOT NULL DEFAULT 1 COMMENT 'Canal dentro do mapa (1..n)',
  public_url VARCHAR(256) NOT NULL DEFAULT '' COMMENT 'URL que o cliente usa (wss:// em produção)',
  internal_host VARCHAR(64) NOT NULL DEFAULT '127.0.0.1',
  ws_port SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  admin_port SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  state ENUM('starting', 'online', 'draining', 'offline') NOT NULL DEFAULT 'offline',
  enabled TINYINT(1) NOT NULL DEFAULT 1 COMMENT '0 = a zone não sobe com este canal',
  ccu INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Personagens no mundo (não vai para o cliente)',
  soft_cap INT UNSIGNED NOT NULL DEFAULT 60 COMMENT 'Acima disso só entra com motivo (grupo/guilda/amigo)',
  hard_cap INT UNSIGNED NOT NULL DEFAULT 80 COMMENT 'Acima disso ninguém entra',
  build_version VARCHAR(32) NOT NULL DEFAULT '' COMMENT 'Troca só entre canais do mesmo build',
  last_heartbeat DATETIME(3) NULL DEFAULT NULL,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (server_id),
  UNIQUE KEY uq_game_servers_map_channel (map_id, channel_no),
  KEY idx_game_servers_state (state, last_heartbeat)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
