-- Trava de loot de chefe por CONTA e período (anti channel-hopping, C08 em
-- docs_main/PLANO_CANAIS_WORLD.md §8.2). Cada canal tem o seu chefe; sem a trava, dava para
-- matar o mesmo chefe em todos os canais e multiplicar o drop.
--   npc_templates.loot_lockout_hours      0 = sem trava; N = janela de N horas (período fixo)
--   npc_templates.loot_lockout_max_kills  quantos loots por conta dentro da janela (padrão 1)
-- Acima do limite o chefe ainda dá EXP, mas não abre corpo de loot (security_events: boss_lockout).
-- Idempotente (CREATE TABLE IF NOT EXISTS + INFORMATION_SCHEMA). MySQL 5.7+.
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_loot_lockouts.sql

CREATE TABLE IF NOT EXISTS loot_lockouts (
  account_id INT UNSIGNED NOT NULL,
  npc_template_id INT UNSIGNED NOT NULL,
  period_key INT UNSIGNED NOT NULL COMMENT 'floor(epoch_s / (loot_lockout_hours * 3600))',
  kills INT UNSIGNED NOT NULL DEFAULT 0,
  updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (account_id, npc_template_id, period_key),
  KEY idx_loot_lockouts_updated (updated_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

SET @dbname = DATABASE();

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'loot_lockout_hours'),
  'SELECT ''loot_lockout_hours já existe'' AS info',
  'ALTER TABLE npc_templates ADD COLUMN loot_lockout_hours SMALLINT UNSIGNED NOT NULL DEFAULT 0'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = (SELECT IF(EXISTS(SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = @dbname AND TABLE_NAME = 'npc_templates' AND COLUMN_NAME = 'loot_lockout_max_kills'),
  'SELECT ''loot_lockout_max_kills já existe'' AS info',
  'ALTER TABLE npc_templates ADD COLUMN loot_lockout_max_kills TINYINT UNSIGNED NOT NULL DEFAULT 1'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
