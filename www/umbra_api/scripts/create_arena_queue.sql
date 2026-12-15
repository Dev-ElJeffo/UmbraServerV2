-- =============================================================================
-- Arena (etapa C): fila global, ready check, rating (Elo por modo e temporada) e honra.
-- Plano: docs_main/PLANO_ARENA_BOTS_UE561.md (§3, §4 e §8). Guia: docs_main/GUIA_ARENA_FILA_UE561.md.
-- Rodar DEPOIS de create_arena.sql.
--
-- arena_settings        + fila, rating e honra por modo
-- arena_matches         + status ready_check, is_ranked, season_id, ready_deadline
-- arena_match_players   + origem, aceite, transferência, rating antes/depois e honra
-- arena_seasons         temporadas (uma ativa)
-- arena_ratings         rating por jogador, modo e temporada
-- arena_queue           uma linha por entrada na fila (solo ou grupo)
-- arena_queue_players   jogadores de cada entrada (um jogador só fica numa entrada)
-- arena_queue_penalties quem recusou ou não respondeu o ready check fica fora da fila até "until_at"
-- arena_honor_daily     honra da arena por dia (teto diário)
--
-- Idempotente: CREATE ... IF NOT EXISTS, colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- =============================================================================

SET NAMES utf8mb4;

-- ---------------------------------------------------------------- arena_settings
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'queue_enabled');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings
     ADD COLUMN queue_enabled TINYINT(1) NOT NULL DEFAULT 1 COMMENT ''Fila aberta pelo Mestre da Arena'',
     ADD COLUMN ready_check_seconds INT UNSIGNED NOT NULL DEFAULT 20 COMMENT ''Tempo para aceitar a partida encontrada'',
     ADD COLUMN decline_penalty_seconds INT UNSIGNED NOT NULL DEFAULT 120 COMMENT ''Fora da fila depois de recusar ou não responder'',
     ADD COLUMN rating_initial INT UNSIGNED NOT NULL DEFAULT 1500 COMMENT ''Rating de quem nunca jogou o modo na temporada'',
     ADD COLUMN k_factor INT UNSIGNED NOT NULL DEFAULT 32 COMMENT ''Elo: variação máxima por partida'',
     ADD COLUMN rating_window INT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Diferença de rating aceita no início da fila'',
     ADD COLUMN rating_window_growth INT UNSIGNED NOT NULL DEFAULT 50 COMMENT ''Quanto a janela abre a cada passo'',
     ADD COLUMN rating_window_growth_seconds INT UNSIGNED NOT NULL DEFAULT 30 COMMENT ''Segundos de fila por passo'',
     ADD COLUMN honor_win INT UNSIGNED NOT NULL DEFAULT 20 COMMENT ''Honra por vitória'',
     ADD COLUMN honor_loss INT UNSIGNED NOT NULL DEFAULT 5 COMMENT ''Honra por derrota ou empate'',
     ADD COLUMN honor_per_kill INT UNSIGNED NOT NULL DEFAULT 2 COMMENT ''Honra por abate'',
     ADD COLUMN honor_daily_cap INT UNSIGNED NOT NULL DEFAULT 500 COMMENT ''Teto de honra da arena por dia (0 = sem teto)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_matches
ALTER TABLE arena_matches
  MODIFY COLUMN status ENUM('ready_check','waiting','running','finished','aborted') NOT NULL DEFAULT 'waiting';

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_matches' AND COLUMN_NAME = 'is_ranked');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_matches
     ADD COLUMN is_ranked TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''Partida da fila que mexe no rating'',
     ADD COLUMN season_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''arena_seasons da partida (0 = sem temporada)'',
     ADD COLUMN ready_deadline DATETIME NULL DEFAULT NULL COMMENT ''Fim do ready check''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_match_players
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_match_players' AND COLUMN_NAME = 'origin_server_id');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_match_players
     ADD COLUMN origin_server_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Canal de onde entrou na fila (0 = teste)'',
     ADD COLUMN queue_id BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''arena_queue de origem (grupo)'',
     ADD COLUMN accept_state TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Ready check: 0 pendente, 1 aceitou, 2 recusou'',
     ADD COLUMN transfer_state TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''0 = aguardando, 1 = viagem pedida pela origem'',
     ADD COLUMN rating_before INT NOT NULL DEFAULT 0,
     ADD COLUMN rating_after INT NOT NULL DEFAULT 0,
     ADD COLUMN honor INT NOT NULL DEFAULT 0 COMMENT ''Honra concedida na partida'',
     ADD KEY idx_arena_match_players_origin (origin_server_id, transfer_state)',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- temporadas e rating
CREATE TABLE IF NOT EXISTS arena_seasons (
  season_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  name VARCHAR(64) NOT NULL,
  starts_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  ends_at DATETIME NULL DEFAULT NULL,
  is_active TINYINT(1) NOT NULL DEFAULT 0 COMMENT 'Só uma ativa: a do rating atual',
  soft_reset_percent TINYINT UNSIGNED NOT NULL DEFAULT 50 COMMENT 'Ao começar: rating = inicial + (anterior - inicial) * % / 100',
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (season_id),
  KEY idx_arena_seasons_active (is_active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO arena_seasons (name, is_active)
SELECT 'Temporada 1', 1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM arena_seasons);

CREATE TABLE IF NOT EXISTS arena_ratings (
  player_id INT UNSIGNED NOT NULL,
  mode TINYINT UNSIGNED NOT NULL,
  season_id INT UNSIGNED NOT NULL,
  rating INT NOT NULL DEFAULT 1500,
  wins INT UNSIGNED NOT NULL DEFAULT 0,
  losses INT UNSIGNED NOT NULL DEFAULT 0,
  draws INT UNSIGNED NOT NULL DEFAULT 0,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (player_id, mode, season_id),
  KEY idx_arena_ratings_rank (mode, season_id, rating)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ---------------------------------------------------------------- fila
CREATE TABLE IF NOT EXISTS arena_queue (
  queue_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  mode TINYINT UNSIGNED NOT NULL,
  leader_id INT UNSIGNED NOT NULL COMMENT 'Quem entrou (líder do grupo ou solo)',
  member_count TINYINT UNSIGNED NOT NULL DEFAULT 1,
  avg_rating INT NOT NULL DEFAULT 1500,
  wager BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Aposta por jogador (etapa E; 0 = sem aposta)',
  state ENUM('waiting','matched') NOT NULL DEFAULT 'waiting',
  match_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Partida do ready check (state = matched)',
  created_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3) COMMENT 'Volta à fila mantém o horário (prioridade)',
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (queue_id),
  KEY idx_arena_queue_mode (mode, state, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS arena_queue_players (
  player_id INT UNSIGNED NOT NULL,
  queue_id BIGINT UNSIGNED NOT NULL,
  origin_server_id INT UNSIGNED NOT NULL COMMENT 'Canal que mostra o estado (152) e faz a viagem',
  rating INT NOT NULL DEFAULT 1500,
  PRIMARY KEY (player_id),
  KEY idx_arena_queue_players_queue (queue_id),
  KEY idx_arena_queue_players_origin (origin_server_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS arena_queue_penalties (
  player_id INT UNSIGNED NOT NULL,
  until_at DATETIME NOT NULL,
  PRIMARY KEY (player_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS arena_honor_daily (
  player_id INT UNSIGNED NOT NULL,
  day DATE NOT NULL,
  honor INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (player_id, day)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
