-- =============================================================================
-- Arena, etapa E2: bilheteria e espectadores.
-- Guia: docs_main/GUIA_ARENA_APOSTA_UE561.md. Rodar DEPOIS de add_arena_wagers.sql.
--
-- arena_settings      ticket_min, ticket_max, ticket_tax_pct, spectator_max (por modo).
-- arena_challenges    ticket_price (preço do ingresso escolhido por quem desafiou; 0 = sem bilheteria).
-- arena_matches       ticket_price (copiado do desafio).
-- arena_tickets       um ingresso por espectador e partida. state:
--                     escrowed (ouro já saiu) -> paid (dividido entre os combatentes) | refunded (cancelada).
--                     placed = 1 quando o servidor de arena já colocou o espectador na arquibancada.
-- instance_templates  spectator_spawns_json ([{x,y,z,yaw}] locais do level) e spectator_radius
--                     (o espectador fica preso a este raio de algum ponto da arquibancada).
--
-- Regras: a bilheteria vale em qualquer desafio direto (com aposta ou amistoso); o total menos a taxa
-- é dividido igualmente entre os combatentes humanos que terminaram a partida (quem desconectou perde
-- a parte). Sair antes do fim não devolve o ingresso; partida cancelada devolve.
-- Idempotente: CREATE TABLE IF NOT EXISTS + colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- =============================================================================

SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS arena_tickets (
  match_id INT UNSIGNED NOT NULL,
  player_id INT UNSIGNED NOT NULL,
  account_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Conta (a mesma conta não luta e assiste)',
  price BIGINT UNSIGNED NOT NULL COMMENT 'Valor pago (já debitado de players.gold)',
  origin_server_id INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Canal de onde o espectador saiu',
  placed TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = já está na arquibancada da cópia',
  state ENUM('escrowed', 'paid', 'refunded') NOT NULL DEFAULT 'escrowed',
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  settled_at DATETIME NULL DEFAULT NULL,
  PRIMARY KEY (match_id, player_id),
  KEY idx_arena_tickets_player (player_id, created_at),
  KEY idx_arena_tickets_state (state)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ---------------------------------------------------------------- arena_settings
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'ticket_min');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings
     ADD COLUMN ticket_min BIGINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''Ingresso mínimo (desafio com bilheteria)'',
     ADD COLUMN ticket_max BIGINT UNSIGNED NOT NULL DEFAULT 10000000 COMMENT ''Ingresso máximo; 0 = bilheteria desligada no modo'',
     ADD COLUMN ticket_tax_pct TINYINT UNSIGNED NOT NULL DEFAULT 10 COMMENT ''Taxa da casa sobre a bilheteria (%)'',
     ADD COLUMN spectator_max INT UNSIGNED NOT NULL DEFAULT 20 COMMENT ''Espectadores por partida''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- desafio e partida
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_challenges' AND COLUMN_NAME = 'ticket_price');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_challenges
     ADD COLUMN ticket_price BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Ingresso dos espectadores (0 = sem bilheteria)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_matches' AND COLUMN_NAME = 'ticket_price');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_matches
     ADD COLUMN ticket_price BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Ingresso dos espectadores (0 = sem bilheteria)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arquibancada no molde
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'spectator_spawns_json');
SET @sql = IF(@c = 0,
  'ALTER TABLE instance_templates
     ADD COLUMN spectator_spawns_json TEXT NULL COMMENT ''Arquibancada: pontos locais [{x,y,z,yaw}] (vazio = sem espectadores no mapa)'',
     ADD COLUMN spectator_radius FLOAT NOT NULL DEFAULT 1200 COMMENT ''Espectador preso a este raio de algum ponto da arquibancada''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
