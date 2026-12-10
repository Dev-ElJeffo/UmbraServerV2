-- Árvore de skills: pré-requisito e posição na árvore do livro de skills (UE).
-- prereq_skill_id: skill que precisa estar aprendida antes (NULL = sem pré-requisito).
-- prereq_rank: rank mínimo da skill pré-requisito (padrão 1).
-- tree_row / tree_column: posição do nó na árvore (NULL = automático pelo nível exigido).
-- O learn_skill.php valida o pré-requisito no servidor; a zone não usa estas colunas.
-- Idempotente MySQL 5.7+.
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_skills_tree_fields.sql

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'prereq_skill_id'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN prereq_skill_id INT NULL DEFAULT NULL COMMENT ''Skill pré-requisito (NULL = nenhuma)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'prereq_rank'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN prereq_rank INT NOT NULL DEFAULT 1 COMMENT ''Rank mínimo da skill pré-requisito''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'tree_row'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN tree_row INT NULL DEFAULT NULL COMMENT ''Linha na árvore (0 = topo; NULL = automático pelo nível)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'tree_column'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE skills ADD COLUMN tree_column INT NULL DEFAULT NULL COMMENT ''Coluna na árvore (0 = esquerda; NULL = automático)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Índice para achar dependentes de uma skill (Manager / validação).
SET @idx_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.STATISTICS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND INDEX_NAME = 'idx_skills_prereq'
);
SET @sql = IF(@idx_exists = 0,
  'ALTER TABLE skills ADD INDEX idx_skills_prereq (prereq_skill_id)',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
