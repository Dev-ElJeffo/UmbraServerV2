-- Presença do personagem (trava entre canais) e máquina de estados da troca de canal.
-- Fase 1 de docs_main/PLANO_CANAIS_WORLD.md (§3, §6). Só a zone escreve estes campos.
--   current_server_id     onde o personagem está carregado (NULL = em nenhum servidor)
--   presence_epoch        sobe a cada entrada; a liberação só limpa se o epoch for o mesmo
--                         (relog rápido no mesmo canal não é apagado pela saída anterior)
--   transfer_state        none -> saving -> released -> none
--   transfer_to_server_id destino da troca em andamento
--   transfer_started_at   prazo: saving/released preso além do limite volta a valer como none
--   last_channel_switch_at última troca concluída (painel e auditoria)
-- Compatível com MySQL 5.7+ (sem ADD COLUMN IF NOT EXISTS).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_players_presence_fields.sql

SET @dbname = DATABASE();

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'players' AND COLUMN_NAME = 'current_server_id'),
  'SELECT ''current_server_id já existe'' AS info',
  'ALTER TABLE players ADD COLUMN current_server_id INT UNSIGNED NULL DEFAULT NULL'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'players' AND COLUMN_NAME = 'presence_epoch'),
  'SELECT ''presence_epoch já existe'' AS info',
  'ALTER TABLE players ADD COLUMN presence_epoch INT UNSIGNED NOT NULL DEFAULT 0'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'players' AND COLUMN_NAME = 'transfer_state'),
  'SELECT ''transfer_state já existe'' AS info',
  'ALTER TABLE players ADD COLUMN transfer_state ENUM(''none'',''saving'',''released'') NOT NULL DEFAULT ''none'''));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'players' AND COLUMN_NAME = 'transfer_to_server_id'),
  'SELECT ''transfer_to_server_id já existe'' AS info',
  'ALTER TABLE players ADD COLUMN transfer_to_server_id INT UNSIGNED NULL DEFAULT NULL'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'players' AND COLUMN_NAME = 'transfer_started_at'),
  'SELECT ''transfer_started_at já existe'' AS info',
  'ALTER TABLE players ADD COLUMN transfer_started_at DATETIME(3) NULL DEFAULT NULL'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'players' AND COLUMN_NAME = 'last_channel_switch_at'),
  'SELECT ''last_channel_switch_at já existe'' AS info',
  'ALTER TABLE players ADD COLUMN last_channel_switch_at DATETIME(3) NULL DEFAULT NULL'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.STATISTICS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'players' AND INDEX_NAME = 'idx_players_current_server'),
  'SELECT ''idx_players_current_server já existe'' AS info',
  'ALTER TABLE players ADD INDEX idx_players_current_server (current_server_id)'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
