-- Tickets de troca de canal (uso único, 30 s). Fase 1 de docs_main/PLANO_CANAIS_WORLD.md (§6.2, C04/C05).
-- Só o SHA-256 do ticket fica no banco; o ticket em si (32 bytes aleatórios em hex) vai
-- só para o cliente, pelo WebSocket. O consumo é atômico:
--   UPDATE ... SET consumed_at = NOW(3) WHERE ticket_hash = ? AND consumed_at IS NULL AND expires_at > NOW(3)
-- Também serve de histórico para o cooldown (60 s) e o limite por hora (10) por conta.
-- Idempotente (CREATE TABLE IF NOT EXISTS).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_transfer_tickets.sql

CREATE TABLE IF NOT EXISTS transfer_tickets (
  ticket_hash CHAR(64) NOT NULL COMMENT 'SHA-256 (hex) do ticket',
  account_id INT UNSIGNED NOT NULL,
  player_id INT UNSIGNED NOT NULL,
  session_version INT UNSIGNED NOT NULL COMMENT 'Ticket morre se a conta logar de novo',
  from_server_id INT UNSIGNED NOT NULL,
  to_server_id INT UNSIGNED NOT NULL,
  reason TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 lista, 1 grupo, 2 guilda, 3 amigo',
  created_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  expires_at DATETIME(3) NOT NULL,
  consumed_at DATETIME(3) NULL DEFAULT NULL,
  created_ip VARCHAR(45) NOT NULL DEFAULT '',
  PRIMARY KEY (ticket_hash),
  KEY idx_transfer_tickets_account (account_id, created_at),
  KEY idx_transfer_tickets_player (player_id, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
