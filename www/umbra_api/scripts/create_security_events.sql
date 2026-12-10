-- Log anti-cheat (Fase 1 de docs_main/PLANO_CANAIS_WORLD.md, §9.5): troca negada, ticket inválido
-- ou reusado, presença em disputa, lockout de chefe, velocidade etc. Lido pela aba Segurança do Manager.
-- Linhas com mais de 90 dias podem ser apagadas (a zone faz uma limpeza ocasional).
-- Idempotente (CREATE TABLE IF NOT EXISTS).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_security_events.sql

CREATE TABLE IF NOT EXISTS security_events (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  account_id INT UNSIGNED NOT NULL DEFAULT 0,
  player_id INT UNSIGNED NOT NULL DEFAULT 0,
  server_id INT UNSIGNED NOT NULL DEFAULT 0,
  kind VARCHAR(48) NOT NULL COMMENT 'ex.: ticket_invalid, switch_denied, presence_busy, boss_lockout',
  detail VARCHAR(512) NOT NULL DEFAULT '',
  ip VARCHAR(45) NOT NULL DEFAULT '',
  created_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  PRIMARY KEY (id),
  KEY idx_security_events_created (created_at),
  KEY idx_security_events_account (account_id, created_at),
  KEY idx_security_events_kind (kind, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
