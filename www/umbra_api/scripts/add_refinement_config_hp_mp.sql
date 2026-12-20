-- =============================================================================
-- Refino: HP % e MP % por nível. Guia: docs_main/GUIA_CONJUNTOS_EQUIPAMENTO_UE561.md.
--
-- refinement_config.hp_bonus_pct / mp_bonus_pct: cada item equipado soma a % do PRÓPRIO nível
-- (item +9 usa a linha 9) e o total incide no HP/MP máximo final do personagem.
-- Editável no Manager (Refino). Padrão: nada até +6; de 0,5% no +7 a 2,5% no +12 por item.
--
-- Idempotente: os valores padrão só entram quando a coluna é criada (não desfaz ajuste do Manager).
-- Depois: reload_item_sets (o Manager manda ao salvar) ou reiniciar as zones.
-- =============================================================================

SET NAMES utf8mb4;

SET @novo_hp = (SELECT COUNT(*) = 0 FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
                AND TABLE_NAME = 'refinement_config' AND COLUMN_NAME = 'hp_bonus_pct');
SET @sql = IF(@novo_hp,
  'ALTER TABLE refinement_config ADD COLUMN hp_bonus_pct DECIMAL(5,2) NOT NULL DEFAULT 0.00
     COMMENT ''% de HP máximo que cada item equipado neste nível soma''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @novo_mp = (SELECT COUNT(*) = 0 FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
                AND TABLE_NAME = 'refinement_config' AND COLUMN_NAME = 'mp_bonus_pct');
SET @sql = IF(@novo_mp,
  'ALTER TABLE refinement_config ADD COLUMN mp_bonus_pct DECIMAL(5,2) NOT NULL DEFAULT 0.00
     COMMENT ''% de MP máximo que cada item equipado neste nível soma''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

UPDATE refinement_config
SET hp_bonus_pct = ELT(refinement_level - 6, 0.50, 0.75, 1.00, 1.25, 1.75, 2.50)
WHERE @novo_hp AND refinement_level BETWEEN 7 AND 12;

UPDATE refinement_config
SET mp_bonus_pct = ELT(refinement_level - 6, 0.50, 0.75, 1.00, 1.25, 1.75, 2.50)
WHERE @novo_mp AND refinement_level BETWEEN 7 AND 12;

SELECT refinement_level, hp_bonus_pct, mp_bonus_pct FROM refinement_config ORDER BY refinement_level;
