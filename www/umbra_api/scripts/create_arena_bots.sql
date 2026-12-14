-- =============================================================================
-- Arena (etapa D): bots. Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §5 e §8.
-- Guia: docs_main/GUIA_ARENA_BOTS_UE561.md. Rodar DEPOIS de create_arena.sql e create_arena_queue.sql.
--
-- accounts.is_system      conta de sistema (sem login) que guarda os personagens bot
-- players.is_bot          personagem bot (fica fora de presença, ranking e listas de jogador)
-- arena_bot_profiles      perfil: classe, nível, distribuição de atributos, dificuldade e papel
-- arena_bot_kits          kit por faixa de nível: item e refino (o slot é o do item)
-- arena_bot_skill_rules   lista de prioridade de skills e condições (vazia = automática)
-- arena_bots              pool: personagem bot -> perfil
-- arena_settings          + bots_enabled, bots_fill_after_seconds, rating_with_bots, show_bot_tag,
--                           training_enabled
--
-- Também cria a conta de sistema, um perfil "Normal" por classe e 10 bots por classe.
-- Idempotente: CREATE ... IF NOT EXISTS, colunas via INFORMATION_SCHEMA + PREPARE/EXECUTE,
-- inserts com NOT EXISTS (rodar de novo não duplica nada).
-- =============================================================================

SET NAMES utf8mb4;

-- ---------------------------------------------------------------- accounts.is_system
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'accounts' AND COLUMN_NAME = 'is_system');
SET @sql = IF(@c = 0,
  'ALTER TABLE accounts ADD COLUMN is_system TINYINT(1) NOT NULL DEFAULT 0
     COMMENT ''Conta de sistema sem login (bots da arena)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- players.is_bot
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'players' AND COLUMN_NAME = 'is_bot');
SET @sql = IF(@c = 0,
  'ALTER TABLE players ADD COLUMN is_bot TINYINT(1) NOT NULL DEFAULT 0
     COMMENT ''Personagem bot da arena (conta de sistema)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_settings (bots)
SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'arena_settings' AND COLUMN_NAME = 'bots_enabled');
SET @sql = IF(@c = 0,
  'ALTER TABLE arena_settings
     ADD COLUMN bots_enabled TINYINT(1) NOT NULL DEFAULT 1 COMMENT ''Bots podem entrar no modo (fila, treino e teste)'',
     ADD COLUMN bots_fill_after_seconds INT UNSIGNED NOT NULL DEFAULT 60 COMMENT ''Fila completa com bots depois de X s (0 = nunca)'',
     ADD COLUMN rating_with_bots TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''Partida com bot mexe no rating dos jogadores'',
     ADD COLUMN show_bot_tag TINYINT(1) NOT NULL DEFAULT 1 COMMENT ''Título [BOT] no nameplate do bot'',
     ADD COLUMN training_enabled TINYINT(1) NOT NULL DEFAULT 1 COMMENT ''Treino contra bots pelo Mestre da Arena''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- ---------------------------------------------------------------- arena_bot_profiles
CREATE TABLE IF NOT EXISTS arena_bot_profiles (
  profile_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  name VARCHAR(50) NOT NULL COMMENT 'Nome do perfil no Manager',
  class_id INT UNSIGNED NOT NULL COMMENT 'classes.class_id',
  enabled TINYINT(1) NOT NULL DEFAULT 1,
  name_pattern VARCHAR(24) NOT NULL DEFAULT '' COMMENT 'Prefixo do nome no Gerar bots (vazio = Bot<Classe>)',
  difficulty ENUM('easy', 'normal', 'hard', 'custom') NOT NULL DEFAULT 'normal' COMMENT 'Predefinição dos sliders',
  level_mode ENUM('mirror', 'fixed') NOT NULL DEFAULT 'mirror'
    COMMENT 'mirror = média dos jogadores da partida + level_offset; fixed = fixed_level',
  fixed_level SMALLINT UNSIGNED NOT NULL DEFAULT 20,
  level_offset SMALLINT NOT NULL DEFAULT 0 COMMENT 'Só no mirror (pode ser negativo)',
  stat_str TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Peso dos pontos de atributo (todos 0 = divisão igual)',
  stat_dex TINYINT UNSIGNED NOT NULL DEFAULT 0,
  stat_int TINYINT UNSIGNED NOT NULL DEFAULT 0,
  stat_vit TINYINT UNSIGNED NOT NULL DEFAULT 0,
  stat_luck TINYINT UNSIGNED NOT NULL DEFAULT 0,
  reaction_ms SMALLINT UNSIGNED NOT NULL DEFAULT 400 COMMENT 'Tempo entre perceber e agir (±30%)',
  aim_error_deg DECIMAL(5, 2) NOT NULL DEFAULT 9.00 COMMENT 'Erro de mira (graus, gaussiano)',
  aim_error_uu SMALLINT UNSIGNED NOT NULL DEFAULT 60 COMMENT 'Erro de mira no ponto do chão (uu)',
  dodge_chance DECIMAL(4, 3) NOT NULL DEFAULT 0.350 COMMENT 'Chance de dash ao ver um telegraph (0-1)',
  skill_usage_rate DECIMAL(4, 3) NOT NULL DEFAULT 0.800 COMMENT 'Chance de usar skill pronta em vez da básica (0-1)',
  focus_discipline DECIMAL(4, 3) NOT NULL DEFAULT 0.600 COMMENT 'Resistência a trocar de alvo (0-1)',
  target_policy ENUM('nearest', 'lowest_hp', 'healer_first', 'threat') NOT NULL DEFAULT 'nearest',
  role ENUM('auto', 'melee', 'ranged', 'support') NOT NULL DEFAULT 'auto' COMMENT 'auto = deduz pelas skills',
  preferred_range SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Distância de kite do ranged (0 = automática)',
  heal_ally_below_pct TINYINT UNSIGNED NOT NULL DEFAULT 50 COMMENT 'Support: cura aliado abaixo de X% de HP',
  created_at TIMESTAMP NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (profile_id),
  KEY idx_bot_profile_class (class_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Arena: perfis de bot (Manager → Arena → Bots)';

-- ---------------------------------------------------------------- arena_bot_kits
CREATE TABLE IF NOT EXISTS arena_bot_kits (
  kit_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  profile_id INT UNSIGNED NOT NULL,
  level_min SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  level_max SMALLINT UNSIGNED NOT NULL DEFAULT 999,
  item_template_id INT NOT NULL COMMENT 'item_templates.item_id (o slot é o equipment_slot do item)',
  refine_level TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (kit_id),
  UNIQUE KEY uq_bot_kit (profile_id, level_min, level_max, item_template_id),
  KEY idx_bot_kit_profile (profile_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Arena: equipamento do bot por faixa de nível';

-- ---------------------------------------------------------------- arena_bot_skill_rules
CREATE TABLE IF NOT EXISTS arena_bot_skill_rules (
  rule_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  profile_id INT UNSIGNED NOT NULL,
  priority SMALLINT UNSIGNED NOT NULL DEFAULT 100 COMMENT 'Menor = tenta primeiro',
  skill_id INT UNSIGNED NOT NULL,
  skill_rank TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 = rank automático pelo nível',
  min_level SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Só a partir deste nível do bot (0 = required_level da skill)',
  cond_target_hp_below TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '% (0 = ignora)',
  cond_self_hp_below TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '% (0 = ignora)',
  cond_ally_hp_below TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '% (0 = ignora)',
  cond_enemies_in_radius TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Mínimo de inimigos no raio (0 = ignora)',
  cond_radius SMALLINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Raio do cond_enemies_in_radius (0 = area_radius da skill)',
  cond_target_casting TINYINT(1) NOT NULL DEFAULT 0 COMMENT 'Só se o alvo estiver conjurando (interrupt/CC)',
  not_if_target_has_buff VARCHAR(50) NOT NULL DEFAULT '' COMMENT 'Não usar se o alvo já tem este efeito',
  enabled TINYINT(1) NOT NULL DEFAULT 1,
  PRIMARY KEY (rule_id),
  KEY idx_bot_rule_profile (profile_id, priority)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Arena: prioridade de skills do bot';

-- ---------------------------------------------------------------- arena_bots
CREATE TABLE IF NOT EXISTS arena_bots (
  bot_player_id BIGINT UNSIGNED NOT NULL COMMENT 'players.id (is_bot = 1)',
  profile_id INT UNSIGNED NOT NULL,
  created_at TIMESTAMP NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (bot_player_id),
  KEY idx_arena_bots_profile (profile_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Arena: pool de personagens bot';

-- ---------------------------------------------------------------- conta de sistema
-- Senha impossível ('!' não é hash válido) e banida: ninguém entra por ela.
INSERT INTO accounts (username, email, password_hash, salt, banned, isadmin, ban_reason, is_system)
SELECT 'umbra_bots', 'bots@umbra.invalid', '!', '', 1, 0, 'Conta de sistema (bots da arena)', 1
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM accounts WHERE username = 'umbra_bots');

UPDATE accounts SET is_system = 1, banned = 1 WHERE username = 'umbra_bots';
SET @bot_account = (SELECT id FROM accounts WHERE username = 'umbra_bots' LIMIT 1);

-- ---------------------------------------------------------------- perfis padrão (Normal)
-- Peso dos atributos: atributo principal da classe 60, vitalidade 30, sorte 10.
INSERT INTO arena_bot_profiles (name, class_id, difficulty, stat_str, stat_dex, stat_int, stat_vit, stat_luck)
SELECT CONCAT(c.class_name, ' Normal'), c.class_id, 'normal',
       IF(c.class_id IN (1, 2), 60, 0),
       IF(c.class_id IN (5, 6), 60, 0),
       IF(c.class_id IN (3, 4), 60, 0),
       30, 10
FROM classes c
WHERE NOT EXISTS (SELECT 1 FROM arena_bot_profiles bp WHERE bp.class_id = c.class_id);

-- ---------------------------------------------------------------- pool: 10 bots por classe
INSERT INTO players (
  account_id, character_name, level, experience, next_level_exp, pos_x, pos_y, pos_z, current_zone,
  health, max_health, mana, max_mana, stamina, max_stamina, strength, dexterity, intelligence, vitality,
  hair, head, class_id, faction_id, current_guild_id, equipped_title_id, selected_class, luck, pvp, chaos, honor,
  created_at, is_bot)
WITH RECURSIVE seq AS (SELECT 1 AS n UNION ALL SELECT n + 1 FROM seq WHERE n < 10)
SELECT @bot_account, CONCAT('Bot', c.class_name, LPAD(seq.n, 2, '0')), 1, 0, 1000, 0.0, 0.0, 0.0, 'Tutorial',
       c.base_health, c.base_health, c.base_mana, c.base_mana, c.base_stamina, c.base_stamina,
       c.base_strength, c.base_dexterity, c.base_intelligence, c.base_vitality,
       0, 0, c.class_id, NULL, NULL, NULL, c.class_id, c.base_luck, 0, 0, 0,
       NOW(), 1
FROM classes c
CROSS JOIN seq
WHERE @bot_account IS NOT NULL
  AND NOT EXISTS (SELECT 1 FROM players p WHERE p.character_name = CONCAT('Bot', c.class_name, LPAD(seq.n, 2, '0')));

UPDATE players SET is_bot = 1 WHERE account_id = @bot_account;

INSERT INTO player_stat_points (player_id, unspent_points)
SELECT p.id, 0 FROM players p
WHERE p.account_id = @bot_account
  AND NOT EXISTS (SELECT 1 FROM player_stat_points sp WHERE sp.player_id = p.id);

INSERT INTO arena_bots (bot_player_id, profile_id)
SELECT p.id, (SELECT MIN(bp.profile_id) FROM arena_bot_profiles bp WHERE bp.class_id = p.class_id)
FROM players p
WHERE p.account_id = @bot_account
  AND p.is_bot = 1
  AND EXISTS (SELECT 1 FROM arena_bot_profiles bp WHERE bp.class_id = p.class_id)
  AND NOT EXISTS (SELECT 1 FROM arena_bots ab WHERE ab.bot_player_id = p.id);

SELECT COUNT(*) AS bots_no_pool FROM arena_bots;
