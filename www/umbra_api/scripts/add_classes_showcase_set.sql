-- add_classes_showcase_set.sql — conjunto nível 50 que a classe veste na fila do palco da criação. Idempotente.
-- showcase_set: offense (Fúria) | defense (Bastião) | pvp (Gladiador) | pve (Caçador); NULL/vazio = sem armadura.
-- O get_classes.php monta o visual (armadura + arma) pela marca [conjunto:<set>_<classe>_armadura|arma] dos itens,
-- a mesma dos bots. Editável no Manager: Classes → "Conjunto na vitrine".
-- Valor inicial: só preenche classe que ainda está NULL (não sobrescreve ajuste do Manager).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_classes_showcase_set.sql
SET NAMES utf8mb4;

DELIMITER //

DROP PROCEDURE IF EXISTS ApplyClassShowcaseSetSchema //
CREATE PROCEDURE ApplyClassShowcaseSetSchema()
BEGIN
    IF NOT EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
        WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'showcase_set'
    ) THEN
        SET @sql = 'ALTER TABLE classes ADD COLUMN showcase_set VARCHAR(16) NULL COMMENT ''Conjunto nível 50 da fila da criação: offense|defense|pvp|pve''';
        PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
    END IF;
END //

DELIMITER ;

CALL ApplyClassShowcaseSetSchema();
DROP PROCEDURE IF EXISTS ApplyClassShowcaseSetSchema;

-- Fila variada: Barbarian Fúria, Templar Bastião, DarkMage Gladiador, Alchemist Caçador, Assassin Fúria, Martial Gladiador.
UPDATE classes
SET showcase_set = ELT(class_id, 'offense', 'defense', 'pvp', 'pve', 'offense', 'pvp')
WHERE showcase_set IS NULL AND class_id BETWEEN 1 AND 6;

SELECT class_id, class_name, showcase_set FROM classes ORDER BY class_id;
