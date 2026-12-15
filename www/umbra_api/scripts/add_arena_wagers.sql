-- =============================================================================
-- Arena, etapa E1: aposta em ouro (fila com aposta e desafio direto).
-- Guia: docs_main/GUIA_ARENA_APOSTA_UE561.md. Rodar DEPOIS de create_arena_queue.sql e create_arena_rooms.sql.
--
-- arena_settings      wager_enabled, wager_min_level, wager_min, wager_max, wager_tax_pct,
--                     wager_honor_mult_pct, wager_allow_bots, wager_block_same_ip.
-- arena_challenges    desafio direto (151 ação 5 / resposta 6): quem desafiou, quem foi desafiado,
--                     valor (0 = amistoso: sem rating e sem honra) e estado.
-- arena_wagers        uma linha por jogador apostando numa partida. state:
--                     escrowed (ouro já saiu de players.gold) -> paid (venceu) | lost | refunded.
-- arena_queue         challenge_id (entradas do mesmo desafio só pareiam entre si).
-- arena_queue_players client_ip (anticonluio: mesmo IP em times opostos não aposta).
-- arena_matches       wager_per_player, challenge_id, settled (acerto feito; idempotente), cancel_reason.
--
-- O ouro nunca é cacheado na zone: o débito (escrow) é UPDATE atômico com gold >= valor, numa
-- transação junto com as linhas de arena_wagers; o acerto (vitória, empate, cancelamento) é outra
-- transação que só roda uma vez por partida (arena_matches.settled).
-- Idempotente: CREATE TABLE IF NOT EXISTS + colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- Depois: reload_arena (o Manager faz sozinho ao salvar os modos) ou reiniciar as zones.
-- =============================================================================

SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS arena_challenges (
  challenge_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  mode TINYINT UNSIGNED NOT NULL COMMENT 'Tamanho do time: 1, 3 ou 5',
  challenger_id INT UNSIGNED NOT NULL COMMENT 'Quem desafiou (líder do grupo ou solo)',
  target_id INT UNSIGNED NOT NULL COMMENT 'Quem foi desafiado (líder do grupo ou solo)',
  wager BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Aposta por jogador; 0 = amistoso (sem rating e sem honra)',
  state ENUM('pending', 'accepted', 'declined', 'expired', 'cancelled') NOT NULL DEFAULT 'pending',
  delivered TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = o canal do desafiado já mandou o 152 ChallengeIn',
  message VARCHAR(128) NOT NULL DEFAULT '' COMMENT 'Motivo da recusa/expiração (para quem desafiou)',
  notified TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = quem desafiou já viu a resposta',
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  expires_at DATETIME NOT NULL,
  PRIMARY KEY (challenge_id),
  KEY idx_arena_challenges_target (target_id, state),
  KEY idx_arena_challenges_challenger (challenger_id, state)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS arena_wagers (
  match_id INT UNSIGNED NOT NULL,
  player_id INT UNSIGNED NOT NULL,
  team TINYINT UNSIGNED NOT NULL COMMENT '1 = A, 2 = B',
  amount BIGINT UNSIGNED NOT NULL COMMENT 'Valor apostado (já debitado de players.gold)',
  payout BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Quanto voltou ao jogador no acerto (prêmio ou devolução)',
  state ENUM('escrowed', 'paid', 'lost', 'refunded') NOT NULL DEFAULT 'escrowed',
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  settled_at DATETIME NULL DEFAULT NULL,
  PRIMARY KEY (match_id, player_id),
  KEY idx_arena_wagers_player (player_id, created_at),
  KEY idx_arena_wagers_state (state)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ---------------------------------------------------------------- arena_settings
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'wager_enabled');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings
     ADD COLUMN wager_enabled TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''1 = fila com aposta e desafio com aposta neste modo'',
     ADD COLUMN wager_min_level INT UNSIGNED NOT NULL DEFAULT 30 COMMENT ''Nível mínimo para apostar'',
     ADD COLUMN wager_min BIGINT UNSIGNED NOT NULL DEFAULT 1000 COMMENT ''Aposta mínima por jogador'',
     ADD COLUMN wager_max BIGINT UNSIGNED NOT NULL DEFAULT 1000000000 COMMENT ''Aposta máxima por jogador'',
     ADD COLUMN wager_tax_pct TINYINT UNSIGNED NOT NULL DEFAULT 5 COMMENT ''Taxa da casa sobre o pote (%)'',
     ADD COLUMN wager_honor_mult_pct INT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Honra da partida com aposta (% da normal)'',
     ADD COLUMN wager_allow_bots TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''1 = a fila com aposta completa com bots (bot não paga nem recebe)'',
     ADD COLUMN wager_block_same_ip TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT ''1 = mesmo IP em times opostos não aposta (0 só para teste local)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_queue
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_queue' AND COLUMN_NAME = 'challenge_id');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_queue
     ADD COLUMN challenge_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Desafio direto: as duas entradas só pareiam entre si (0 = fila normal)'',
     ADD KEY idx_arena_queue_challenge (challenge_id)',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_queue_players' AND COLUMN_NAME = 'client_ip');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_queue_players
     ADD COLUMN client_ip VARCHAR(45) NOT NULL DEFAULT '''' COMMENT ''IP visto pelo canal (anticonluio da aposta)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_matches
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_matches' AND COLUMN_NAME = 'wager_per_player');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_matches
     ADD COLUMN wager_per_player BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Aposta por jogador (0 = sem aposta)'',
     ADD COLUMN challenge_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Desafio direto que gerou a partida (0 = fila)'',
     ADD COLUMN settled TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''1 = aposta/bilheteria acertadas (não repete)'',
     ADD COLUMN cancel_reason VARCHAR(128) NOT NULL DEFAULT '''' COMMENT ''Motivo do cancelamento no ready check (ex.: ouro insuficiente)'',
     ADD KEY idx_arena_matches_settle (settled, status)',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
