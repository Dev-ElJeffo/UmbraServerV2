-- =============================================================================
-- A10 do PLANO_MIGRACAO_ACTION_UE561: golpe carregado (skills) e fúria (classes). Barbarian primeiro.
--
-- skills ganha a carga do ataque básico (Manager → Skills → básico → "Golpe carregado").
--   charge_max_ms 0 = o básico não carrega. Segurar o LMB começa a carga (164 kind 2); soltar desfere com
--   dano/equilíbrio de 100% até o máximo, linear no tempo segurado (relógio da zone).
-- classes ganha a fúria (Manager → Classes → "Fúria"): sobe ao bloquear (por 10 de guarda gasta), ao aparar
--   e ao apanhar; cai depois de um tempo sem subir; dá dano extra proporcional; o golpe carregado no máximo
--   consome a fúria inteira e soma o bônus dela.
-- A zone lê no reload_skills e no reload_combat_formulas (sem reiniciar).
--
-- Valores iniciais (só na criação das colunas): básico da Barbarian (class_id 1) carrega em 1200 ms; fúria
-- ligada só na Barbarian. Idempotente.
-- =============================================================================

SET NAMES utf8mb4;

-- ---- skills (golpe carregado) ---------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'charge_max_ms');
SET @seedCharge := (@c = 0);
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN charge_max_ms SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''A10: golpe carregado do básico, ms até a carga máxima (0 = não carrega)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'charge_damage_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN charge_damage_pct SMALLINT UNSIGNED NOT NULL DEFAULT 250 COMMENT ''A10: dano do golpe carregado no máximo (%, 100 = igual ao normal)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'charge_poise_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN charge_poise_pct SMALLINT UNSIGNED NOT NULL DEFAULT 300 COMMENT ''A10: dano ao equilíbrio do golpe carregado no máximo (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'charge_stamina_per_sec');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN charge_stamina_per_sec DECIMAL(6,1) NOT NULL DEFAULT 10.0 COMMENT ''A10: estamina gasta por segundo carregando (sem estamina a carga cai)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'charge_move_speed_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN charge_move_speed_pct TINYINT UNSIGNED NOT NULL DEFAULT 40 COMMENT ''A10: velocidade ao andar carregando (%, 0 = parado)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'charge_super_armor_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE skills ADD COLUMN charge_super_armor_pct TINYINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''A10: a partir de quanto da carga (%) não cambaleia; 101 = nunca''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Básico da Barbarian carrega (só na criação das colunas).
SET @sql := IF(@seedCharge,
  'UPDATE skills SET charge_max_ms = 1200 WHERE class_id = 1 AND is_basic_attack = 1',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---- classes (fúria) ------------------------------------------------------------
SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_enabled');
SET @seedFury := (@c = 0);
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_enabled TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''A10: a classe tem fúria (barra no HUD)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_max');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_max SMALLINT UNSIGNED NOT NULL DEFAULT 100 COMMENT ''A10: fúria máxima''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_per_block');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_per_block DECIMAL(6,1) NOT NULL DEFAULT 4.0 COMMENT ''A10: fúria por 10 pontos de guarda gastos no bloqueio''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_per_parry');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_per_parry DECIMAL(6,1) NOT NULL DEFAULT 20.0 COMMENT ''A10: fúria por parry''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_per_hit_taken');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_per_hit_taken DECIMAL(6,1) NOT NULL DEFAULT 2.0 COMMENT ''A10: fúria por golpe recebido''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_decay_per_sec');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_decay_per_sec DECIMAL(6,1) NOT NULL DEFAULT 8.0 COMMENT ''A10: fúria perdida por segundo depois do atraso''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_decay_delay_ms');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_decay_delay_ms SMALLINT UNSIGNED NOT NULL DEFAULT 4000 COMMENT ''A10: ms sem ganhar fúria até ela começar a cair''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_damage_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_damage_pct TINYINT UNSIGNED NOT NULL DEFAULT 15 COMMENT ''A10: dano extra com a fúria cheia (pontos de %, proporcional)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'classes' AND COLUMN_NAME = 'fury_charge_bonus_pct');
SET @sql := IF(@c = 0,
  'ALTER TABLE classes ADD COLUMN fury_charge_bonus_pct SMALLINT UNSIGNED NOT NULL DEFAULT 50 COMMENT ''A10: golpe carregado no máximo consome a fúria: dano extra com ela cheia (%)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Fúria ligada na Barbarian (só na criação das colunas).
SET @sql := IF(@seedFury,
  'UPDATE classes SET fury_enabled = 1 WHERE class_id = 1',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
