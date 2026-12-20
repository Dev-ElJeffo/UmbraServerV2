-- add_item_sets.sql — conjuntos de equipamento com bônus por quantidade de peças.
-- Guia: docs_main/GUIA_CONJUNTOS_EQUIPAMENTO_UE561.md
--
--   item_sets        : o conjunto (nome, classe, tipo).
--   item_set_items   : peças. Um item pode estar em mais de um conjunto (a arma está no conjunto do tema
--                      e no dela mesma, de 1 peça).
--   item_set_bonuses : um bônus por linha. Pode ter atributos (stats_json = soma fixa; stats_percent_json =
--                      % no valor final) e/ou um efeito ativado (gatilho + chance + recarga + efeito + visual).
--
-- Idempotente (CREATE TABLE IF NOT EXISTS). Depois de alterar dados: comando admin reload_item_sets
-- (o Manager manda sozinho ao salvar).
SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS item_sets (
  set_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  set_key VARCHAR(80) NOT NULL COMMENT 'Chave estável (usada pelos seeds)',
  set_name VARCHAR(100) NOT NULL COMMENT 'Nome no tooltip e no texto do efeito',
  class_id INT NULL COMMENT 'NULL = qualquer classe (informativo; a trava de classe é do item)',
  set_kind ENUM('armor','accessory','weapon','other') NOT NULL DEFAULT 'armor',
  icon_path VARCHAR(255) NULL COMMENT 'Ícone do buff/debuff do efeito (vazio = padrão do cliente)',
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (set_id),
  UNIQUE KEY uq_item_sets_key (set_key)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Conjuntos de equipamento';

CREATE TABLE IF NOT EXISTS item_set_items (
  set_id INT UNSIGNED NOT NULL,
  item_template_id INT NOT NULL,
  PRIMARY KEY (set_id, item_template_id),
  KEY idx_item_set_items_item (item_template_id),
  CONSTRAINT fk_item_set_items_set FOREIGN KEY (set_id) REFERENCES item_sets (set_id) ON DELETE CASCADE,
  CONSTRAINT fk_item_set_items_item FOREIGN KEY (item_template_id) REFERENCES item_templates (item_id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Peças de cada conjunto';

CREATE TABLE IF NOT EXISTS item_set_bonuses (
  bonus_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  set_id INT UNSIGNED NOT NULL,
  pieces_required TINYINT UNSIGNED NOT NULL COMMENT 'Peças diferentes equipadas para ativar',
  stats_json JSON NULL COMMENT 'Soma fixa: {"critical": 60}',
  stats_percent_json JSON NULL COMMENT '% no valor final: {"attack": 6}',
  description VARCHAR(255) NOT NULL DEFAULT '' COMMENT 'Texto do tooltip (pt-BR)',
  trigger_type ENUM('NONE','ON_HIT','ON_CRIT','ON_HIT_TAKEN','ON_LOW_HEALTH','ON_CC_TAKEN') NOT NULL DEFAULT 'NONE',
  chance_percent TINYINT UNSIGNED NOT NULL DEFAULT 0,
  cooldown_ms INT UNSIGNED NOT NULL DEFAULT 0,
  health_threshold_percent TINYINT UNSIGNED NOT NULL DEFAULT 35 COMMENT 'Só ON_LOW_HEALTH',
  effect_type ENUM('NONE','DAMAGE','DOT','STUN','SILENCE','ROOT','SLOW','HEAL','RESTORE','SHIELD','BUFF_STAT',
                   'DEBUFF_STAT','CLEANSE','KNOCKBACK') NOT NULL DEFAULT 'NONE',
  effect_target ENUM('SELF','TARGET','AREA','PARTY') NOT NULL DEFAULT 'TARGET',
  only_vs ENUM('ANY','PLAYER','NPC') NOT NULL DEFAULT 'ANY' COMMENT 'Contra quem dispara e quem a área acerta',
  effect_stat VARCHAR(40) NULL COMMENT 'Atributo de BUFF_STAT/DEBUFF_STAT',
  value_flat INT NOT NULL DEFAULT 0,
  value_percent INT NOT NULL DEFAULT 0 COMMENT 'DAMAGE/DOT: % do ataque; HEAL/RESTORE/SHIELD: % da vida máxima',
  radius SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'uu (AREA/PARTY)',
  duration_ms INT UNSIGNED NOT NULL DEFAULT 0,
  tick_interval_ms INT UNSIGNED NOT NULL DEFAULT 1000 COMMENT 'Só DOT',
  element_id TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1 físico, 2 sombra, 3 fogo, 4 sagrado, 5 veneno, 6 gelo, 7 raio, 8 arcano',
  vfx_path VARCHAR(255) NULL COMMENT 'Niagara /Game/... tocado quando o efeito ativa (opcode 161)',
  vfx_scale_percent SMALLINT UNSIGNED NOT NULL DEFAULT 100,
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (bonus_id),
  KEY idx_item_set_bonuses_set (set_id, pieces_required),
  CONSTRAINT fk_item_set_bonuses_set FOREIGN KEY (set_id) REFERENCES item_sets (set_id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Bônus por peças de cada conjunto';
