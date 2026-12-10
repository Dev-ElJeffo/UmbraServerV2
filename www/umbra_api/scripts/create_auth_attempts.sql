-- Tentativas de login e cadastro, para limitar força bruta e criação de contas em massa
-- (E05/E06 em docs_main/PLANO_CANAIS_WORLD.md §8.1). Usado por helpers/rate_limit_helper.php.
-- Linhas com mais de 1 dia são apagadas pelo próprio helper (limpeza ocasional).
-- Idempotente (CREATE TABLE IF NOT EXISTS).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_auth_attempts.sql

CREATE TABLE IF NOT EXISTS auth_attempts (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  kind ENUM('login', 'register') NOT NULL COMMENT 'Tipo de tentativa',
  ip VARCHAR(45) NOT NULL COMMENT 'IP do cliente (REMOTE_ADDR)',
  username VARCHAR(64) NULL DEFAULT NULL COMMENT 'Usuário informado (minúsculo); NULL no cadastro sem nome',
  success TINYINT(1) NOT NULL DEFAULT 0,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (id),
  KEY idx_auth_attempts_ip (kind, ip, created_at),
  KEY idx_auth_attempts_user (kind, username, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
