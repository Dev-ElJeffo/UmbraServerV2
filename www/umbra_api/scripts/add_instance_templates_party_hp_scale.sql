-- add_instance_templates_party_hp_scale.sql — vida dos mobs pelo tamanho do grupo (E5, item 3).
-- Curva "1 jogador, 2 jogadores, ..." de multiplicadores da vida dos NPCs da cópia, aplicada quando a cópia
-- abre (pelo número de jogadores do lobby), por cima da dificuldade. Ex.: '1.0,1.7,2.3,2.8,3.2'.
-- Vazio = sem escala (como antes). Editado no Manager: Instâncias -> "Vida por grupo".
-- Idempotente. Depois de aplicar: reiniciar a zone ou reload_instances.

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'party_hp_scale'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE instance_templates ADD COLUMN party_hp_scale VARCHAR(64) NOT NULL DEFAULT '''' COMMENT ''Vida dos NPCs por nº de jogadores (1,2,...); vazio = sem escala''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
