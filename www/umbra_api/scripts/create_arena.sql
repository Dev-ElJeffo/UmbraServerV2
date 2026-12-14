-- =============================================================================
-- Arena (etapa B): regras por modo, partidas e jogadores das partidas.
-- Plano: docs_main/PLANO_ARENA_BOTS_UE561.md (§4 e §8). Guia: docs_main/GUIA_ARENA_UE561.md.
--
-- arena_settings       uma linha por modo (1 = 1x1, 3 = 3x3, 5 = 5x5) com as regras da partida
-- arena_matches        partidas (teste pelo Manager agora; fila global na etapa C)
-- arena_match_players  time, K/D/A, dano, cura e resultado de cada jogador
--
-- Fila, rating, temporadas, bots e aposta entram nas próximas etapas, em scripts próprios.
-- Idempotente: CREATE ... IF NOT EXISTS e seeds com WHERE NOT EXISTS.
-- =============================================================================

SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS arena_settings (
  mode TINYINT UNSIGNED NOT NULL COMMENT '1 = 1x1, 3 = 3x3, 5 = 5x5',
  enabled TINYINT(1) NOT NULL DEFAULT 1,
  win_mode ENUM('rounds','points') NOT NULL DEFAULT 'rounds' COMMENT 'Rodadas (morto fica fora) ou Pontos (respawn)',
  min_level INT UNSIGNED NOT NULL DEFAULT 20 COMMENT 'Nível mínimo para entrar na fila',
  wait_players_seconds INT UNSIGNED NOT NULL DEFAULT 60 COMMENT 'Espera os jogadores chegarem; depois começa com quem veio',
  prep_seconds INT UNSIGNED NOT NULL DEFAULT 15 COMMENT 'Preparação: buffs liberados, dano bloqueado',
  countdown_seconds INT UNSIGNED NOT NULL DEFAULT 5 COMMENT 'Contagem antes de cada luta',
  rounds_to_win TINYINT UNSIGNED NOT NULL DEFAULT 2 COMMENT 'Rodadas: vence quem fizer N (melhor de 2N-1)',
  round_time_seconds INT UNSIGNED NOT NULL DEFAULT 120 COMMENT 'Rodadas: tempo de cada rodada',
  round_end_seconds INT UNSIGNED NOT NULL DEFAULT 4 COMMENT 'Rodadas: pausa entre o fim de uma rodada e a próxima contagem',
  timeout_rule ENUM('hp_percent','draw') NOT NULL DEFAULT 'hp_percent' COMMENT 'Rodadas: tempo esgotado = mais % de HP somado vence, ou empate',
  reset_cooldowns_each_round TINYINT(1) NOT NULL DEFAULT 1 COMMENT 'Zera cooldowns e efeitos a cada rodada',
  match_time_seconds INT UNSIGNED NOT NULL DEFAULT 600 COMMENT 'Pontos: tempo da partida',
  points_per_kill INT UNSIGNED NOT NULL DEFAULT 1,
  points_per_assist INT UNSIGNED NOT NULL DEFAULT 0,
  score_to_win INT UNSIGNED NOT NULL DEFAULT 10 COMMENT 'Pontos: placar que encerra a partida',
  respawn_seconds INT UNSIGNED NOT NULL DEFAULT 5 COMMENT 'Pontos: tempo morto antes de renascer no spawn do time',
  tie_rule ENUM('draw','sudden_death') NOT NULL DEFAULT 'sudden_death' COMMENT 'Pontos: placar empatado no fim do tempo',
  sudden_death_seconds INT UNSIGNED NOT NULL DEFAULT 60 COMMENT 'Pontos: morte súbita (primeiro ponto vence)',
  assist_window_seconds INT UNSIGNED NOT NULL DEFAULT 10 COMMENT 'Dano nos últimos N s antes da morte conta assistência',
  result_screen_seconds INT UNSIGNED NOT NULL DEFAULT 10 COMMENT 'Tela de resultado antes de voltar',
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (mode)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO arena_settings (mode, win_mode, rounds_to_win, score_to_win)
SELECT 1, 'rounds', 2, 5 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM arena_settings WHERE mode = 1);
INSERT INTO arena_settings (mode, win_mode, rounds_to_win, score_to_win)
SELECT 3, 'rounds', 2, 15 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM arena_settings WHERE mode = 3);
INSERT INTO arena_settings (mode, win_mode, rounds_to_win, score_to_win, match_time_seconds)
SELECT 5, 'points', 2, 30, 600 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM arena_settings WHERE mode = 5);

CREATE TABLE IF NOT EXISTS arena_matches (
  match_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  mode TINYINT UNSIGNED NOT NULL,
  win_mode ENUM('rounds','points') NOT NULL,
  instance_template_id INT UNSIGNED NOT NULL COMMENT 'Mapa da arena (instance_templates.is_arena)',
  server_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'game_servers do servidor de arena',
  status ENUM('waiting','running','finished','aborted') NOT NULL DEFAULT 'waiting',
  is_test TINYINT(1) NOT NULL DEFAULT 0 COMMENT 'Partida de teste criada pelo Manager',
  winner_team TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 = empate/sem vencedor, 1 = A, 2 = B',
  end_reason TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'ArenaEndReason (ver ArenaRules.hpp)',
  score_a INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Rodadas ganhas (rounds) ou pontos (points)',
  score_b INT UNSIGNED NOT NULL DEFAULT 0,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  ended_at DATETIME NULL DEFAULT NULL,
  duration_seconds INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (match_id),
  KEY idx_arena_matches_status (status),
  KEY idx_arena_matches_created (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS arena_match_players (
  match_id INT UNSIGNED NOT NULL,
  player_id INT UNSIGNED NOT NULL,
  team TINYINT UNSIGNED NOT NULL COMMENT '1 = A, 2 = B',
  is_bot TINYINT(1) NOT NULL DEFAULT 0,
  kills INT UNSIGNED NOT NULL DEFAULT 0,
  deaths INT UNSIGNED NOT NULL DEFAULT 0,
  assists INT UNSIGNED NOT NULL DEFAULT 0,
  damage_done BIGINT UNSIGNED NOT NULL DEFAULT 0,
  healing_done BIGINT UNSIGNED NOT NULL DEFAULT 0,
  result ENUM('pending','win','loss','draw','left') NOT NULL DEFAULT 'pending',
  PRIMARY KEY (match_id, player_id),
  KEY idx_arena_match_players_player (player_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
