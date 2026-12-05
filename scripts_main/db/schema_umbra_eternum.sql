-- MySQL dump 10.13  Distrib 8.0.43, for Win64 (x86_64)
--
-- Host: localhost    Database: umbra_eternum
-- ------------------------------------------------------
-- Server version	8.0.43

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!50503 SET NAMES utf8mb4 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Table structure for table `accounts`
--

DROP TABLE IF EXISTS `accounts`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `accounts` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `username` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL,
  `email` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL,
  `password_hash` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL,
  `salt` varchar(32) COLLATE utf8mb4_unicode_ci NOT NULL,
  `banned` tinyint(1) DEFAULT '0',
  `isadmin` tinyint(1) NOT NULL DEFAULT '0',
  `ban_reason` text COLLATE utf8mb4_unicode_ci,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `last_login_at` timestamp NULL DEFAULT NULL,
  `stored_gold` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'Quantidade de gold armazenada no banco (compartilhado entre personagens da conta)',
  `session_version` int unsigned NOT NULL DEFAULT '0',
  `admin_role` varchar(16) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'super',
  PRIMARY KEY (`id`),
  UNIQUE KEY `username` (`username`),
  UNIQUE KEY `email` (`email`),
  KEY `idx_username` (`username`),
  KEY `idx_email` (`email`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `active_buffs`
--

DROP TABLE IF EXISTS `active_buffs`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `active_buffs` (
  `buff_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `target_player_id` bigint unsigned NOT NULL,
  `source_player_id` bigint unsigned DEFAULT NULL,
  `skill_id` int unsigned NOT NULL,
  `effect_id` int unsigned DEFAULT NULL,
  `buff_type` enum('BUFF','DEBUFF','AURA','DOT','HOT','SHIELD') COLLATE utf8mb4_unicode_ci NOT NULL,
  `current_stacks` tinyint unsigned NOT NULL DEFAULT '1',
  `value_snapshot` int NOT NULL DEFAULT '0',
  `started_at` timestamp(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  `expires_at` timestamp(3) NOT NULL,
  `last_tick_at` timestamp(3) NULL DEFAULT NULL,
  `is_permanent` tinyint(1) NOT NULL DEFAULT '0',
  `snapshot_json` json DEFAULT NULL,
  PRIMARY KEY (`buff_id`),
  KEY `idx_target_buffs` (`target_player_id`,`expires_at`),
  KEY `idx_source_buffs` (`source_player_id`),
  KEY `idx_skill_buffs` (`skill_id`),
  KEY `idx_expires` (`expires_at`),
  CONSTRAINT `fk_buff_skill` FOREIGN KEY (`skill_id`) REFERENCES `skills` (`skill_id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_buff_source` FOREIGN KEY (`source_player_id`) REFERENCES `players` (`id`) ON DELETE SET NULL ON UPDATE CASCADE,
  CONSTRAINT `fk_buff_target` FOREIGN KEY (`target_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `active_dots`
--

DROP TABLE IF EXISTS `active_dots`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `active_dots` (
  `dot_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `target_player_id` bigint unsigned NOT NULL,
  `source_player_id` bigint unsigned DEFAULT NULL,
  `skill_id` int unsigned NOT NULL,
  `effect_id` int unsigned DEFAULT NULL,
  `dot_type` enum('DAMAGE','HEAL','MANA') COLLATE utf8mb4_unicode_ci NOT NULL,
  `target_resource` varchar(16) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'health',
  `element_id` tinyint unsigned NOT NULL DEFAULT '1',
  `tick_value` int NOT NULL DEFAULT '0',
  `tick_interval_ms` int unsigned NOT NULL DEFAULT '1000',
  `ticks_remaining` tinyint unsigned NOT NULL DEFAULT '0',
  `started_at` timestamp(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  `next_tick_at` timestamp(3) NOT NULL,
  `expires_at` timestamp(3) NOT NULL,
  `snapshot_json` json DEFAULT NULL,
  PRIMARY KEY (`dot_id`),
  KEY `idx_target_dots` (`target_player_id`,`next_tick_at`),
  KEY `idx_next_tick` (`next_tick_at`),
  KEY `fk_dot_source` (`source_player_id`),
  KEY `fk_dot_skill` (`skill_id`),
  CONSTRAINT `fk_dot_skill` FOREIGN KEY (`skill_id`) REFERENCES `skills` (`skill_id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_dot_source` FOREIGN KEY (`source_player_id`) REFERENCES `players` (`id`) ON DELETE SET NULL ON UPDATE CASCADE,
  CONSTRAINT `fk_dot_target` FOREIGN KEY (`target_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `admin_audit`
--

DROP TABLE IF EXISTS `admin_audit`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `admin_audit` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `operator_account_id` bigint unsigned DEFAULT NULL,
  `operator_name` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `action` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `target_type` varchar(32) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `target_id` bigint DEFAULT NULL,
  `details` text COLLATE utf8mb4_unicode_ci,
  `ip_address` varchar(45) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `payload_json` json DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_admin_audit_created` (`created_at`),
  KEY `idx_admin_audit_action` (`action`),
  KEY `idx_admin_audit_operator` (`operator_name`),
  KEY `idx_admin_audit_target` (`target_type`,`target_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `auction_listings`
--

DROP TABLE IF EXISTS `auction_listings`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `auction_listings` (
  `listing_id` int unsigned NOT NULL AUTO_INCREMENT,
  `seller_player_id` bigint unsigned NOT NULL,
  `inventory_id` int NOT NULL,
  `price_gold` bigint unsigned NOT NULL,
  `status` enum('active','sold','cancelled','expired') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'active',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `expires_at` timestamp NOT NULL,
  PRIMARY KEY (`listing_id`),
  KEY `idx_status_expires` (`status`,`expires_at`),
  KEY `idx_seller_status` (`seller_player_id`,`status`),
  KEY `idx_inv_status` (`inventory_id`,`status`),
  CONSTRAINT `auction_listings_ibfk_1` FOREIGN KEY (`seller_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `auction_listings_ibfk_2` FOREIGN KEY (`inventory_id`) REFERENCES `player_inventory` (`inventory_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `basic_attacks`
--

DROP TABLE IF EXISTS `basic_attacks`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `basic_attacks` (
  `class_id` bigint unsigned NOT NULL,
  `attack_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `power_coef` smallint unsigned NOT NULL DEFAULT '80',
  `damage_type` enum('PHYSICAL','MAGIC','TRUE') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'PHYSICAL',
  `element_id` tinyint unsigned NOT NULL DEFAULT '1',
  `cooldown_ms` int unsigned NOT NULL DEFAULT '800',
  `range_max` smallint unsigned NOT NULL DEFAULT '250',
  `cast_anim_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `vfx_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `sfx_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `hit_window_ms` int unsigned NOT NULL DEFAULT '300',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`class_id`),
  KEY `fk_basic_attacks_element` (`element_id`),
  CONSTRAINT `fk_basic_attacks_class` FOREIGN KEY (`class_id`) REFERENCES `classes` (`class_id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_basic_attacks_element` FOREIGN KEY (`element_id`) REFERENCES `skill_elements` (`element_id`) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `blocked_players`
--

DROP TABLE IF EXISTS `blocked_players`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `blocked_players` (
  `block_id` int unsigned NOT NULL AUTO_INCREMENT,
  `player_id` bigint unsigned NOT NULL COMMENT 'Jogador que bloqueou',
  `blocked_player_id` bigint unsigned NOT NULL COMMENT 'Jogador bloqueado',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`block_id`),
  UNIQUE KEY `unique_block` (`player_id`,`blocked_player_id`),
  KEY `idx_player` (`player_id`),
  KEY `idx_blocked` (`blocked_player_id`),
  CONSTRAINT `blocked_players_ibfk_1` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `blocked_players_ibfk_2` FOREIGN KEY (`blocked_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `classes`
--

DROP TABLE IF EXISTS `classes`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `classes` (
  `class_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `class_name` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL,
  `class_description` text COLLATE utf8mb4_unicode_ci,
  `anim_set_json` json DEFAULT NULL COMMENT 'Humanoid anim set: idle/walk/run dirs + attacks/casts/buffs',
  `base_strength` int unsigned DEFAULT '10',
  `base_dexterity` int unsigned DEFAULT '10',
  `base_intelligence` int unsigned DEFAULT '10',
  `base_vitality` int unsigned DEFAULT '10',
  `base_luck` int unsigned DEFAULT '10',
  `base_health` int unsigned DEFAULT '100',
  `base_mana` int unsigned DEFAULT '50',
  `base_stamina` int unsigned DEFAULT '100',
  `base_physical_attack` int DEFAULT '0',
  `base_magic_attack` int DEFAULT '0',
  `damage_type` enum('PHYSICAL','MAGIC','TRUE') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'PHYSICAL',
  `base_physical_defense` int DEFAULT '0',
  `base_magic_defense` int DEFAULT '0',
  `base_accuracy` int DEFAULT '0',
  `base_dodge` int DEFAULT '0',
  `base_critical` int DEFAULT '0',
  `base_movement` int DEFAULT '0',
  `base_critical_resistance` int DEFAULT '0',
  `base_double_attack_resistance` int DEFAULT '0',
  `base_double_attack_rate` int DEFAULT '0',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `skeletal_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `anim_blueprint_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `torso_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `legs_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `feet_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `main_hand_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `off_hand_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `arms_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `showcase_anim_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'F5: montage/sequence do palco (seleção e criação)',
  `selection_voice_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'F5: fala na seleção de personagem',
  `creation_voice_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'F5: fala na criação (escolha da classe)',
  PRIMARY KEY (`class_id`),
  UNIQUE KEY `class_name` (`class_name`),
  KEY `idx_class_name` (`class_name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `combat_formula_settings`
--

DROP TABLE IF EXISTS `combat_formula_settings`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `combat_formula_settings` (
  `id` tinyint unsigned NOT NULL DEFAULT '1',
  `crit_base_pct` float NOT NULL DEFAULT '5' COMMENT 'Crítico mínimo com 0 pontos',
  `crit_bonus_max_pct` float NOT NULL DEFAULT '70' COMMENT 'Quanto os pontos de crítico somam no máximo',
  `crit_k` float NOT NULL DEFAULT '400' COMMENT 'Pontos de crítico para metade do bônus',
  `crit_resist_k` float NOT NULL DEFAULT '400' COMMENT 'Pontos de resistência para cortar o crítico pela metade',
  `crit_cap_pct` float NOT NULL DEFAULT '75' COMMENT 'Teto da chance final de crítico',
  `double_max_pct` float NOT NULL DEFAULT '60',
  `double_k` float NOT NULL DEFAULT '400',
  `double_resist_k` float NOT NULL DEFAULT '400',
  `double_damage_pct` int unsigned NOT NULL DEFAULT '80' COMMENT 'Golpe extra do duplo (% do golpe)',
  `hit_base_pct` float NOT NULL DEFAULT '80',
  `hit_accuracy_bonus_pct` float NOT NULL DEFAULT '15',
  `hit_accuracy_k` float NOT NULL DEFAULT '300',
  `hit_dodge_max_pct` float NOT NULL DEFAULT '40',
  `hit_dodge_k` float NOT NULL DEFAULT '300',
  `hit_min_pct` float NOT NULL DEFAULT '5',
  `hit_max_pct` float NOT NULL DEFAULT '95',
  `defense_k_base` float NOT NULL DEFAULT '500',
  `defense_k_per_level` float NOT NULL DEFAULT '50' COMMENT 'K da defesa cresce com o nível do atacante',
  `defense_cap_pct` float NOT NULL DEFAULT '75',
  `attribute_scaling_k` float NOT NULL DEFAULT '300',
  `damage_variance_pct` float NOT NULL DEFAULT '7' COMMENT '0 = dano fixo',
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `combat_log`
--

DROP TABLE IF EXISTS `combat_log`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `combat_log` (
  `log_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `timestamp` timestamp(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  `source_player_id` bigint unsigned DEFAULT NULL,
  `target_player_id` bigint unsigned DEFAULT NULL,
  `skill_id` int unsigned DEFAULT NULL,
  `action_type` enum('DAMAGE','HEAL','BUFF','DEBUFF','DEATH','RESURRECT','MISS','DODGE','BLOCK','CRIT','DOUBLE','REACTION') COLLATE utf8mb4_unicode_ci NOT NULL,
  `value` int NOT NULL DEFAULT '0',
  `is_critical` tinyint(1) NOT NULL DEFAULT '0',
  `overkill` int NOT NULL DEFAULT '0',
  `zone_id` varchar(50) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `details_json` json DEFAULT NULL,
  PRIMARY KEY (`log_id`),
  KEY `idx_timestamp` (`timestamp`),
  KEY `idx_source` (`source_player_id`,`timestamp`),
  KEY `idx_target` (`target_player_id`,`timestamp`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `companion_templates`
--

DROP TABLE IF EXISTS `companion_templates`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `companion_templates` (
  `companion_id` int unsigned NOT NULL AUTO_INCREMENT,
  `companion_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT 'Chave única (ex.: PET_SPRITE)',
  `name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `companion_type` enum('pet','elemental') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'pet' COMMENT 'pet = coleta loot; elemental = consumíveis (etapa 2)',
  `icon_path` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT '/Game/... ícone da janela',
  `mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'SkeletalMesh ou StaticMesh (/Game/...Asset.Asset); vazio = esfera',
  `idle_anim_path` varchar(512) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'AnimSequence parado (só SkeletalMesh)',
  `move_anim_path` varchar(512) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'AnimSequence andando/voando (só SkeletalMesh)',
  `pickup_vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'NiagaraSystem tocado no corpo ao coletar (opcional)',
  `scale` float NOT NULL DEFAULT '1' COMMENT 'Escala do ator (0.1-5)',
  `follow_distance` float NOT NULL DEFAULT '150' COMMENT 'Distância atrás do dono (uu)',
  `hover_height` float NOT NULL DEFAULT '0' COMMENT 'Altura acima do chão (uu); >0 = flutua',
  `loot_radius_uu` float NOT NULL DEFAULT '1500' COMMENT 'Raio dono-corpo para o pet coletar (uu)',
  `loot_delay_ms` int unsigned NOT NULL DEFAULT '800' COMMENT 'Espera entre o kill e a coleta (ms)',
  `max_rules` tinyint unsigned NOT NULL DEFAULT '2' COMMENT 'Elemental: regras aceitas (1-4)',
  `auto_check_ms` int unsigned NOT NULL DEFAULT '500' COMMENT 'Elemental: intervalo de checagem das regras (ms, 250-5000)',
  `required_level` int NOT NULL DEFAULT '1',
  `is_active` tinyint(1) NOT NULL DEFAULT '1' COMMENT '0 = desativado (não invoca)',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`companion_id`),
  UNIQUE KEY `uq_companion_key` (`companion_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `craft_recipe_ingredients`
--

DROP TABLE IF EXISTS `craft_recipe_ingredients`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `craft_recipe_ingredients` (
  `ingredient_id` int unsigned NOT NULL AUTO_INCREMENT,
  `recipe_id` int unsigned NOT NULL,
  `slot_index` tinyint unsigned NOT NULL COMMENT '0-4 (até 5 slots no widget)',
  `item_template_id` int NOT NULL,
  `quantity` int NOT NULL DEFAULT '1',
  PRIMARY KEY (`ingredient_id`),
  UNIQUE KEY `uq_craft_recipe_slot` (`recipe_id`,`slot_index`),
  KEY `idx_craft_ing_item` (`item_template_id`),
  CONSTRAINT `fk_craft_ing_item` FOREIGN KEY (`item_template_id`) REFERENCES `item_templates` (`item_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_craft_ing_recipe` FOREIGN KEY (`recipe_id`) REFERENCES `craft_recipes` (`recipe_id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `chk_craft_ing_qty` CHECK ((`quantity` > 0)),
  CONSTRAINT `chk_craft_slot` CHECK ((`slot_index` <= 4))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `craft_recipes`
--

DROP TABLE IF EXISTS `craft_recipes`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `craft_recipes` (
  `recipe_id` int unsigned NOT NULL AUTO_INCREMENT,
  `recipe_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `display_name` varchar(128) COLLATE utf8mb4_unicode_ci NOT NULL,
  `craft_category` enum('material','consumable','equipment') COLLATE utf8mb4_unicode_ci NOT NULL,
  `result_item_template_id` int NOT NULL,
  `result_quantity` int NOT NULL DEFAULT '1',
  `gold_cost` int NOT NULL DEFAULT '0',
  `min_level` int NOT NULL DEFAULT '1',
  `recipe_item_template_id` int DEFAULT NULL COMMENT 'NULL = padrão; setado = exige item-receita',
  `allowed_class_ids` json DEFAULT NULL COMMENT 'NULL/[] = todas as classes',
  `is_active` tinyint(1) NOT NULL DEFAULT '1',
  `sort_order` int NOT NULL DEFAULT '0',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`recipe_id`),
  UNIQUE KEY `uq_craft_recipe_key` (`recipe_key`),
  KEY `idx_craft_category` (`craft_category`),
  KEY `idx_craft_result` (`result_item_template_id`),
  KEY `idx_craft_recipe_item` (`recipe_item_template_id`),
  CONSTRAINT `fk_craft_recipe_item` FOREIGN KEY (`recipe_item_template_id`) REFERENCES `item_templates` (`item_id`) ON DELETE SET NULL ON UPDATE CASCADE,
  CONSTRAINT `fk_craft_result_item` FOREIGN KEY (`result_item_template_id`) REFERENCES `item_templates` (`item_id`) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `duel_requests`
--

DROP TABLE IF EXISTS `duel_requests`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `duel_requests` (
  `request_id` int unsigned NOT NULL AUTO_INCREMENT,
  `challenger_id` bigint unsigned NOT NULL COMMENT 'Desafiante',
  `opponent_id` bigint unsigned NOT NULL COMMENT 'Oponente',
  `status` enum('pending','accepted','declined','expired','cancelled') COLLATE utf8mb4_unicode_ci DEFAULT 'pending',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `responded_at` timestamp NULL DEFAULT NULL,
  `expires_at` timestamp NULL DEFAULT NULL COMMENT 'Desafio expira após 1 minuto',
  PRIMARY KEY (`request_id`),
  KEY `idx_challenger` (`challenger_id`),
  KEY `idx_opponent` (`opponent_id`),
  KEY `idx_status` (`status`),
  CONSTRAINT `duel_requests_ibfk_1` FOREIGN KEY (`challenger_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `duel_requests_ibfk_2` FOREIGN KEY (`opponent_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `duel_results`
--

DROP TABLE IF EXISTS `duel_results`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `duel_results` (
  `duel_result_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `zone_id` int unsigned NOT NULL DEFAULT '0',
  `player1_id` int NOT NULL COMMENT 'Quem desafiou',
  `player2_id` int NOT NULL COMMENT 'Quem aceitou',
  `winner_id` int NOT NULL DEFAULT '0' COMMENT '0 = empate/interrompido',
  `reason` tinyint unsigned NOT NULL COMMENT '1 derrota, 2 fuga, 3 tempo, 4 desistência, 5 desconexão, 6 interrompido',
  `duration_sec` int unsigned NOT NULL DEFAULT '0',
  `ended_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`duel_result_id`),
  KEY `idx_duel_results_p1` (`player1_id`),
  KEY `idx_duel_results_p2` (`player2_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `dungeon_completions`
--

DROP TABLE IF EXISTS `dungeon_completions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `dungeon_completions` (
  `completion_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `player_id` int unsigned NOT NULL,
  `instance_template_id` int unsigned NOT NULL,
  `difficulty_key` varchar(32) COLLATE utf8mb4_unicode_ci NOT NULL,
  `period_key` date NOT NULL COMMENT 'Dia (daily), segunda-feira (weekly) ou 2000-01-01 (none)',
  `rewarded` tinyint(1) NOT NULL DEFAULT '1' COMMENT '0 = concluiu em lockout (sem recompensa)',
  `duration_seconds` int unsigned NOT NULL DEFAULT '0',
  `completed_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`completion_id`),
  KEY `idx_dungeon_lockout` (`player_id`,`instance_template_id`,`difficulty_key`,`period_key`,`rewarded`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `dungeon_difficulties`
--

DROP TABLE IF EXISTS `dungeon_difficulties`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `dungeon_difficulties` (
  `difficulty_id` int unsigned NOT NULL AUTO_INCREMENT,
  `instance_template_id` int unsigned NOT NULL,
  `difficulty_key` varchar(32) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT 'normal, heroic, ...',
  `name` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `sort_order` int NOT NULL DEFAULT '0',
  `min_level` int unsigned NOT NULL DEFAULT '1' COMMENT 'Sobrepõe o nível mínimo do molde se maior',
  `hp_mult` float NOT NULL DEFAULT '1',
  `damage_mult` float NOT NULL DEFAULT '1',
  `reward_mult` float NOT NULL DEFAULT '1' COMMENT 'Multiplica EXP e ouro de conclusão',
  `is_active` tinyint(1) NOT NULL DEFAULT '1',
  PRIMARY KEY (`difficulty_id`),
  UNIQUE KEY `uq_dungeon_difficulty` (`instance_template_id`,`difficulty_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `dungeon_reward_items`
--

DROP TABLE IF EXISTS `dungeon_reward_items`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `dungeon_reward_items` (
  `reward_id` int unsigned NOT NULL AUTO_INCREMENT,
  `instance_template_id` int unsigned NOT NULL,
  `difficulty_key` varchar(32) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'Vazio = todas as dificuldades',
  `item_template_id` int NOT NULL,
  `drop_chance` float NOT NULL DEFAULT '1' COMMENT '0..1, sorteado por jogador',
  `min_qty` int unsigned NOT NULL DEFAULT '1',
  `max_qty` int unsigned NOT NULL DEFAULT '1',
  `is_active` tinyint(1) NOT NULL DEFAULT '1',
  PRIMARY KEY (`reward_id`),
  KEY `idx_dungeon_reward_tpl` (`instance_template_id`,`difficulty_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `enchant_slot_chances`
--

DROP TABLE IF EXISTS `enchant_slot_chances`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `enchant_slot_chances` (
  `slot_count` tinyint unsigned NOT NULL COMMENT '0..3 afixos no spawn',
  `weight` int NOT NULL DEFAULT '1',
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`slot_count`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `enchant_stat_weights`
--

DROP TABLE IF EXISTS `enchant_stat_weights`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `enchant_stat_weights` (
  `stat_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `display_name` varchar(80) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `weight` int NOT NULL DEFAULT '1',
  `value_min` int NOT NULL DEFAULT '1',
  `value_max` int NOT NULL DEFAULT '1',
  `tier` tinyint unsigned NOT NULL DEFAULT '1' COMMENT '1 atributos, 2 atk/def, 3 secundarios, 4 CC',
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`stat_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `exp_zones`
--

DROP TABLE IF EXISTS `exp_zones`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `exp_zones` (
  `exp_zone_id` int unsigned NOT NULL AUTO_INCREMENT,
  `zone_id` int unsigned NOT NULL COMMENT 'ID da zona C++ (zone_0 = 0)',
  `name` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'exp_zone',
  `center_x` float NOT NULL DEFAULT '0',
  `center_y` float NOT NULL DEFAULT '0',
  `center_z` float NOT NULL DEFAULT '0',
  `radius` float NOT NULL DEFAULT '1000' COMMENT 'Raio horizontal (cilindro)',
  `exp_per_tick` int NOT NULL DEFAULT '50',
  `tick_interval_sec` float NOT NULL DEFAULT '5',
  `min_player_level` int NOT NULL DEFAULT '0' COMMENT '0 = sem mínimo',
  `max_player_level` int NOT NULL DEFAULT '0' COMMENT '0 = sem máximo',
  `enabled` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`exp_zone_id`),
  KEY `idx_zone_enabled` (`zone_id`,`enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `factions`
--

DROP TABLE IF EXISTS `factions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `factions` (
  `faction_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `faction_name` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL,
  `faction_description` text COLLATE utf8mb4_unicode_ci,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`faction_id`),
  UNIQUE KEY `faction_name` (`faction_name`),
  KEY `idx_faction_name` (`faction_name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `friend_requests`
--

DROP TABLE IF EXISTS `friend_requests`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `friend_requests` (
  `request_id` int unsigned NOT NULL AUTO_INCREMENT,
  `from_player_id` bigint unsigned NOT NULL,
  `to_player_id` bigint unsigned NOT NULL,
  `status` enum('pending','accepted','declined','expired') COLLATE utf8mb4_unicode_ci DEFAULT 'pending',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `responded_at` timestamp NULL DEFAULT NULL,
  `expires_at` timestamp NULL DEFAULT NULL COMMENT 'Solicitação expira após 7 dias',
  PRIMARY KEY (`request_id`),
  UNIQUE KEY `unique_friend_request` (`from_player_id`,`to_player_id`),
  KEY `idx_from_player` (`from_player_id`),
  KEY `idx_to_player` (`to_player_id`),
  KEY `idx_status` (`status`),
  CONSTRAINT `friend_requests_ibfk_1` FOREIGN KEY (`from_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `friend_requests_ibfk_2` FOREIGN KEY (`to_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `friends`
--

DROP TABLE IF EXISTS `friends`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `friends` (
  `friendship_id` int unsigned NOT NULL AUTO_INCREMENT,
  `player1_id` bigint unsigned NOT NULL COMMENT 'Jogador 1 (menor ID)',
  `player2_id` bigint unsigned NOT NULL COMMENT 'Jogador 2 (maior ID)',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `last_interaction` timestamp NULL DEFAULT NULL COMMENT 'Última vez que interagiram',
  PRIMARY KEY (`friendship_id`),
  UNIQUE KEY `unique_friendship` (`player1_id`,`player2_id`),
  KEY `idx_player1` (`player1_id`),
  KEY `idx_player2` (`player2_id`),
  CONSTRAINT `friends_ibfk_1` FOREIGN KEY (`player1_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `friends_ibfk_2` FOREIGN KEY (`player2_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `friends_chk_1` CHECK ((`player1_id` < `player2_id`))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `game_rates`
--

DROP TABLE IF EXISTS `game_rates`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `game_rates` (
  `rate_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `rate_value` double NOT NULL DEFAULT '1',
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`rate_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `guild_invites`
--

DROP TABLE IF EXISTS `guild_invites`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `guild_invites` (
  `invite_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `guild_id` bigint unsigned NOT NULL,
  `invited_by_player_id` bigint unsigned NOT NULL,
  `invited_player_id` bigint unsigned NOT NULL,
  `status` enum('pending','accepted','declined','expired','cancelled') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'pending',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `responded_at` timestamp NULL DEFAULT NULL,
  `expires_at` timestamp NULL DEFAULT NULL,
  PRIMARY KEY (`invite_id`),
  KEY `idx_guild_invited_player` (`invited_player_id`),
  KEY `idx_guild_invite_status` (`status`),
  KEY `guild_id` (`guild_id`),
  KEY `invited_by_player_id` (`invited_by_player_id`),
  CONSTRAINT `guild_invites_ibfk_1` FOREIGN KEY (`guild_id`) REFERENCES `guilds` (`guild_id`) ON DELETE CASCADE,
  CONSTRAINT `guild_invites_ibfk_2` FOREIGN KEY (`invited_by_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `guild_invites_ibfk_3` FOREIGN KEY (`invited_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `bi_guild_invites_no_dup_pending` BEFORE INSERT ON `guild_invites` FOR EACH ROW BEGIN
  IF NEW.status = 'pending' AND EXISTS (
    SELECT 1
    FROM guild_invites gi
    WHERE gi.guild_id = NEW.guild_id
      AND gi.invited_player_id = NEW.invited_player_id
      AND gi.status = 'pending'
  ) THEN
    SIGNAL SQLSTATE '45000'
      SET MESSAGE_TEXT = 'Ja existe convite pendente para este jogador nesta guild.';
  END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `bu_guild_invites_no_dup_pending` BEFORE UPDATE ON `guild_invites` FOR EACH ROW BEGIN
  IF NEW.status = 'pending' AND EXISTS (
    SELECT 1
    FROM guild_invites gi
    WHERE gi.guild_id = NEW.guild_id
      AND gi.invited_player_id = NEW.invited_player_id
      AND gi.status = 'pending'
      AND gi.invite_id <> OLD.invite_id
  ) THEN
    SIGNAL SQLSTATE '45000'
      SET MESSAGE_TEXT = 'Ja existe convite pendente para este jogador nesta guild.';
  END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;

--
-- Table structure for table `guild_members`
--

DROP TABLE IF EXISTS `guild_members`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `guild_members` (
  `guild_id` bigint unsigned NOT NULL,
  `player_id` bigint unsigned NOT NULL,
  `member_rank` tinyint unsigned NOT NULL DEFAULT '1' COMMENT '1=Comum, 2=Convida, 3=Convida+Remove',
  `contribution_xp` bigint unsigned NOT NULL DEFAULT '0',
  `joined_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`guild_id`,`player_id`),
  UNIQUE KEY `unique_player_guild` (`player_id`),
  KEY `idx_guild_rank` (`guild_id`,`member_rank`),
  CONSTRAINT `guild_members_ibfk_1` FOREIGN KEY (`guild_id`) REFERENCES `guilds` (`guild_id`) ON DELETE CASCADE,
  CONSTRAINT `guild_members_ibfk_2` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `guild_mission_contributions`
--

DROP TABLE IF EXISTS `guild_mission_contributions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `guild_mission_contributions` (
  `guild_mission_id` bigint unsigned NOT NULL,
  `player_id` bigint unsigned NOT NULL,
  `amount` int unsigned NOT NULL DEFAULT '0',
  `reward_claimed` tinyint(1) NOT NULL DEFAULT '0',
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`guild_mission_id`,`player_id`),
  KEY `fk_gmc_player` (`player_id`),
  CONSTRAINT `fk_gmc_mission` FOREIGN KEY (`guild_mission_id`) REFERENCES `guild_missions` (`guild_mission_id`) ON DELETE CASCADE,
  CONSTRAINT `fk_gmc_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `guild_mission_templates`
--

DROP TABLE IF EXISTS `guild_mission_templates`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `guild_mission_templates` (
  `mission_id` int unsigned NOT NULL AUTO_INCREMENT,
  `mission_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `title` varchar(120) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `period` enum('daily','weekly') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'daily',
  `objective_type` enum('kill','kill_any','earn_gold','use_consumable','use_skill','craft_item','refine_item','complete_dungeon') COLLATE utf8mb4_unicode_ci NOT NULL,
  `params_json` json DEFAULT NULL COMMENT 'Mesmo formato dos objetivos de quest (sem required_count)',
  `required_total` int unsigned NOT NULL DEFAULT '100' COMMENT 'Meta somada da guilda',
  `min_guild_level` int unsigned NOT NULL DEFAULT '1',
  `reward_guild_xp` int unsigned NOT NULL DEFAULT '0',
  `reward_gold` int unsigned NOT NULL DEFAULT '0' COMMENT 'Por membro que contribuiu o mínimo',
  `reward_item_id` int DEFAULT NULL,
  `reward_item_qty` int unsigned NOT NULL DEFAULT '1',
  `min_contribution` int unsigned NOT NULL DEFAULT '1' COMMENT 'Contribuição mínima para resgatar',
  `weight` int unsigned NOT NULL DEFAULT '10' COMMENT 'Peso no sorteio',
  `is_active` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`mission_id`),
  UNIQUE KEY `uq_guild_mission_key` (`mission_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `guild_missions`
--

DROP TABLE IF EXISTS `guild_missions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `guild_missions` (
  `guild_mission_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `guild_id` bigint unsigned NOT NULL,
  `mission_id` int unsigned NOT NULL,
  `period` enum('daily','weekly') COLLATE utf8mb4_unicode_ci NOT NULL,
  `period_key` date NOT NULL COMMENT 'daily = o dia; weekly = a segunda-feira da semana',
  `progress` int unsigned NOT NULL DEFAULT '0',
  `required_total` int unsigned NOT NULL DEFAULT '1' COMMENT 'Cópia da meta no sorteio',
  `status` enum('active','completed') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'active',
  `xp_awarded` tinyint(1) NOT NULL DEFAULT '0',
  `started_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `completed_at` timestamp NULL DEFAULT NULL,
  PRIMARY KEY (`guild_mission_id`),
  UNIQUE KEY `uq_guild_mission_period` (`guild_id`,`mission_id`,`period_key`),
  KEY `idx_guild_missions_guild` (`guild_id`,`period`,`period_key`),
  KEY `fk_guild_missions_tpl` (`mission_id`),
  CONSTRAINT `fk_guild_missions_guild` FOREIGN KEY (`guild_id`) REFERENCES `guilds` (`guild_id`) ON DELETE CASCADE,
  CONSTRAINT `fk_guild_missions_tpl` FOREIGN KEY (`mission_id`) REFERENCES `guild_mission_templates` (`mission_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `guilds`
--

DROP TABLE IF EXISTS `guilds`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `guilds` (
  `guild_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `guild_name` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL,
  `guild_tag` varchar(5) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `guild_description` text COLLATE utf8mb4_unicode_ci,
  `guild_icon` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `creation_cost_gold` bigint unsigned NOT NULL DEFAULT '0',
  `owner_player_id` bigint unsigned DEFAULT NULL,
  `guild_leader_id` bigint unsigned DEFAULT NULL,
  `guild_xp` bigint unsigned NOT NULL DEFAULT '0',
  `guild_level` int unsigned NOT NULL DEFAULT '1',
  `ranking_score` bigint unsigned NOT NULL DEFAULT '0',
  `member_limit` smallint unsigned NOT NULL DEFAULT '128',
  `member_count` smallint unsigned NOT NULL DEFAULT '1',
  `founded_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`guild_id`),
  UNIQUE KEY `guild_name` (`guild_name`),
  UNIQUE KEY `ux_guild_tag` (`guild_tag`),
  KEY `idx_guild_leader` (`guild_leader_id`),
  KEY `idx_guild_tag` (`guild_tag`),
  KEY `idx_guild_owner` (`owner_player_id`),
  KEY `idx_guild_ranking` (`ranking_score`),
  KEY `idx_guild_xp` (`guild_xp`),
  CONSTRAINT `fk_guild_owner_player` FOREIGN KEY (`owner_player_id`) REFERENCES `players` (`id`) ON DELETE SET NULL,
  CONSTRAINT `guilds_ibfk_1` FOREIGN KEY (`guild_leader_id`) REFERENCES `players` (`id`) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `bi_guilds_unique_tag` BEFORE INSERT ON `guilds` FOR EACH ROW BEGIN
  IF NEW.guild_tag IS NOT NULL AND TRIM(NEW.guild_tag) <> '' AND EXISTS (
    SELECT 1
    FROM guilds g
    WHERE UPPER(TRIM(g.guild_tag)) = UPPER(TRIM(NEW.guild_tag))
  ) THEN
    SIGNAL SQLSTATE '45000'
      SET MESSAGE_TEXT = 'guild_tag ja esta em uso.';
  END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `bu_guilds_unique_tag` BEFORE UPDATE ON `guilds` FOR EACH ROW BEGIN
  IF NEW.guild_tag IS NOT NULL AND TRIM(NEW.guild_tag) <> '' AND EXISTS (
    SELECT 1
    FROM guilds g
    WHERE UPPER(TRIM(g.guild_tag)) = UPPER(TRIM(NEW.guild_tag))
      AND g.guild_id <> OLD.guild_id
  ) THEN
    SIGNAL SQLSTATE '45000'
      SET MESSAGE_TEXT = 'guild_tag ja esta em uso.';
  END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;

--
-- Table structure for table `instance_templates`
--

DROP TABLE IF EXISTS `instance_templates`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `instance_templates` (
  `instance_template_id` int unsigned NOT NULL AUTO_INCREMENT,
  `code` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `name` varchar(120) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` varchar(500) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `zone_id` int unsigned NOT NULL DEFAULT '0' COMMENT '0 = qualquer zone',
  `map_path` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT 'Soft path do level: /Game/Maps/Instances/Lvl_X.Lvl_X',
  `origin_x` double NOT NULL DEFAULT '600000' COMMENT 'Origem da cópia 0 (onde o cliente carrega o level)',
  `origin_y` double NOT NULL DEFAULT '-900000',
  `origin_z` double NOT NULL DEFAULT '0',
  `slot_spacing` double NOT NULL DEFAULT '150000' COMMENT 'Distância entre cópias no eixo Y (> tamanho do level + 30000)',
  `entry_x` double NOT NULL DEFAULT '0' COMMENT 'Ponto de entrada LOCAL do level',
  `entry_y` double NOT NULL DEFAULT '0',
  `entry_z` double NOT NULL DEFAULT '100',
  `entry_yaw` float NOT NULL DEFAULT '0',
  `min_level` int unsigned NOT NULL DEFAULT '1',
  `max_players` int unsigned NOT NULL DEFAULT '5',
  `party_required` tinyint(1) NOT NULL DEFAULT '0',
  `time_limit_minutes` int unsigned NOT NULL DEFAULT '0' COMMENT '0 = sem limite',
  `empty_close_seconds` int unsigned NOT NULL DEFAULT '120' COMMENT 'Fecha a cópia vazia depois de N segundos',
  `max_copies` int unsigned NOT NULL DEFAULT '12' COMMENT 'Cópias simultâneas deste molde',
  `is_active` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `is_dungeon` tinyint(1) NOT NULL DEFAULT '0' COMMENT 'Regras de dungeon (chefes, conclusão, lockout)',
  `completion_mode` enum('final_boss','all_bosses') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'final_boss' COMMENT 'O que conclui a dungeon',
  `reward_exp` int unsigned NOT NULL DEFAULT '0' COMMENT 'EXP de conclusão (x multiplicador da dificuldade)',
  `reward_gold` int unsigned NOT NULL DEFAULT '0' COMMENT 'Ouro de conclusão (x multiplicador da dificuldade)',
  `lockout_reset` enum('none','daily','weekly') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'daily' COMMENT 'Recompensa de conclusão 1x por período',
  `completion_close_seconds` int unsigned NOT NULL DEFAULT '300' COMMENT 'Fecha a cópia N s após concluir',
  PRIMARY KEY (`instance_template_id`),
  UNIQUE KEY `uq_instance_template_code` (`code`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `item_templates`
--

DROP TABLE IF EXISTS `item_templates`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `item_templates` (
  `item_id` int NOT NULL AUTO_INCREMENT,
  `item_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `item_description` text COLLATE utf8mb4_unicode_ci,
  `item_type` enum('weapon','armor','consumable','material','quest','misc') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'misc',
  `item_subtype` varchar(50) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'Ex: sword, helmet, health_potion, ore, etc.',
  `allowed_class_ids` json DEFAULT NULL COMMENT 'null/[] = todas as classes; [1,2] = só essas class_id',
  `icon_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'Caminho para o ícone do item no Content Browser',
  `skeletal_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `visual_meshes_json` json DEFAULT NULL,
  `max_stack_size` int NOT NULL DEFAULT '1' COMMENT 'Quantidade máxima em um slot (1 = não empilhável)',
  `equipment_slot` enum('none','head','chest','legs','feet','hands','main_hand','off_hand','ring','amulet','necklace','earring','bracelet','mount','belt') COLLATE utf8mb4_unicode_ci DEFAULT 'none' COMMENT 'Slot de equipamento',
  `required_level` int DEFAULT '1' COMMENT 'Nível mínimo para usar o item',
  `stats_json` json DEFAULT NULL COMMENT 'Estatísticas do item: {"damage": 10, "defense": 5, "health_restore": 50, etc.}',
  `use_cooldown_ms` int unsigned NOT NULL DEFAULT '5000' COMMENT 'Cooldown em ms ao usar (por subtype)',
  `rarity` enum('common','uncommon','rare','epic','legendary') COLLATE utf8mb4_unicode_ci DEFAULT 'common',
  `value` int DEFAULT '0' COMMENT 'Valor em moeda do jogo para venda/compra',
  `weight` float DEFAULT '0' COMMENT 'Peso do item (para sistema de carga)',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `can_be_refined` tinyint(1) DEFAULT '0' COMMENT 'Se o item pode ser refinado de +0 a +12',
  `tradeable` tinyint(1) DEFAULT '1' COMMENT 'Se o item pode ser negociado (loja/leilão/trade)',
  `item_category` enum('equipment','consumable','material','upgrade','quest','misc') COLLATE utf8mb4_unicode_ci DEFAULT 'misc' COMMENT 'Categoria do item',
  PRIMARY KEY (`item_id`),
  KEY `idx_item_type` (`item_type`),
  KEY `idx_item_subtype` (`item_subtype`),
  KEY `idx_rarity` (`rarity`),
  KEY `idx_can_be_refined` (`can_be_refined`),
  KEY `idx_tradeable` (`tradeable`),
  KEY `idx_item_category` (`item_category`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `loot_corpse_items`
--

DROP TABLE IF EXISTS `loot_corpse_items`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `loot_corpse_items` (
  `corpse_item_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `corpse_id` bigint unsigned NOT NULL,
  `slot_index` tinyint unsigned NOT NULL,
  `entry_kind` tinyint unsigned NOT NULL DEFAULT '0',
  `item_template_id` int unsigned DEFAULT NULL,
  `quantity` int unsigned NOT NULL,
  `taken` tinyint(1) NOT NULL DEFAULT '0',
  PRIMARY KEY (`corpse_item_id`),
  UNIQUE KEY `uq_corpse_slot` (`corpse_id`,`slot_index`),
  CONSTRAINT `fk_corpse_items` FOREIGN KEY (`corpse_id`) REFERENCES `loot_corpses` (`corpse_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `loot_corpses`
--

DROP TABLE IF EXISTS `loot_corpses`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `loot_corpses` (
  `corpse_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `zone_id` int unsigned NOT NULL,
  `npc_instance_id` int unsigned NOT NULL,
  `npc_template_id` bigint unsigned NOT NULL,
  `killer_player_id` int unsigned NOT NULL,
  `pos_x` float DEFAULT NULL,
  `pos_y` float DEFAULT NULL,
  `pos_z` float DEFAULT NULL,
  `created_at` datetime NOT NULL,
  `expires_at` datetime NOT NULL,
  `closed` tinyint(1) NOT NULL DEFAULT '0',
  PRIMARY KEY (`corpse_id`),
  KEY `idx_corpse_killer` (`killer_player_id`),
  KEY `idx_corpse_expires` (`expires_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `mail_attachments`
--

DROP TABLE IF EXISTS `mail_attachments`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `mail_attachments` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `mail_id` bigint unsigned NOT NULL,
  `slot_index` tinyint unsigned NOT NULL COMMENT '0-4',
  `item_template_id` int NOT NULL,
  `quantity` int NOT NULL DEFAULT '1',
  `refinement_level` tinyint NOT NULL DEFAULT '0',
  `durability` float NOT NULL DEFAULT '100',
  `bonus_stats_json` json DEFAULT NULL,
  `claimed` tinyint(1) NOT NULL DEFAULT '0',
  `claimed_at` timestamp NULL DEFAULT NULL,
  `enchantments_json` json DEFAULT NULL COMMENT 'Cópia dos afixos do item anexado',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uq_mail_slot` (`mail_id`,`slot_index`),
  KEY `idx_mail_attach_mail` (`mail_id`,`claimed`),
  CONSTRAINT `fk_mail_attach_mail` FOREIGN KEY (`mail_id`) REFERENCES `mail_messages` (`id`) ON DELETE CASCADE,
  CONSTRAINT `chk_mail_qty` CHECK ((`quantity` >= 1)),
  CONSTRAINT `chk_mail_slot` CHECK ((`slot_index` <= 4))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `mail_messages`
--

DROP TABLE IF EXISTS `mail_messages`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `mail_messages` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `sender_player_id` bigint unsigned DEFAULT NULL COMMENT 'NULL = sistema/admin',
  `recipient_player_id` bigint unsigned NOT NULL,
  `subject` varchar(128) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `body` text COLLATE utf8mb4_unicode_ci NOT NULL,
  `is_read` tinyint(1) NOT NULL DEFAULT '0',
  `attachment_count` tinyint unsigned NOT NULL DEFAULT '0',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `expires_at` timestamp NULL DEFAULT NULL,
  `deleted_by_recipient` tinyint(1) NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`),
  KEY `idx_mail_recipient` (`recipient_player_id`,`deleted_by_recipient`,`created_at`),
  KEY `idx_mail_sender` (`sender_player_id`),
  CONSTRAINT `fk_mail_recipient` FOREIGN KEY (`recipient_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `fk_mail_sender` FOREIGN KEY (`sender_player_id`) REFERENCES `players` (`id`) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `mail_notify_queue`
--

DROP TABLE IF EXISTS `mail_notify_queue`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `mail_notify_queue` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `recipient_player_id` bigint unsigned NOT NULL,
  `mail_id` bigint unsigned NOT NULL,
  `from_name` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `subject` varchar(128) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `consumed` tinyint(1) NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`),
  KEY `idx_mail_notify_pending` (`consumed`,`recipient_player_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_boss_configs`
--

DROP TABLE IF EXISTS `npc_boss_configs`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_boss_configs` (
  `npc_template_id` int NOT NULL,
  `enrage_seconds` int unsigned NOT NULL DEFAULT '0' COMMENT '0 = sem enrage; conta desde a entrada em combate',
  `enrage_damage_mult` float NOT NULL DEFAULT '2',
  `enrage_text` varchar(200) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'Aviso ao enfurecer (vazio = padrão)',
  `reset_on_leash` tinyint(1) NOT NULL DEFAULT '1' COMMENT 'Ao perder o alvo e voltar ao home: fase 1, vida cheia, adds somem',
  `show_boss_bar` tinyint(1) NOT NULL DEFAULT '1' COMMENT 'Barra grande no topo da tela',
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`npc_template_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_boss_phase_adds`
--

DROP TABLE IF EXISTS `npc_boss_phase_adds`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_boss_phase_adds` (
  `phase_add_id` int unsigned NOT NULL AUTO_INCREMENT,
  `phase_id` int unsigned NOT NULL,
  `npc_template_id` int NOT NULL COMMENT 'Template do add',
  `count` tinyint unsigned NOT NULL DEFAULT '1',
  `radius` float NOT NULL DEFAULT '400' COMMENT 'Distância do chefe onde os adds nascem',
  PRIMARY KEY (`phase_add_id`),
  KEY `idx_boss_phase_adds` (`phase_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_boss_phase_skills`
--

DROP TABLE IF EXISTS `npc_boss_phase_skills`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_boss_phase_skills` (
  `phase_skill_id` int unsigned NOT NULL AUTO_INCREMENT,
  `phase_id` int unsigned NOT NULL,
  `npc_skill_id` int NOT NULL,
  `skill_rank` tinyint unsigned NOT NULL DEFAULT '1',
  `weight` int NOT NULL DEFAULT '100',
  `cooldown_override_ms` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`phase_skill_id`),
  KEY `idx_boss_phase_skills` (`phase_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_boss_phases`
--

DROP TABLE IF EXISTS `npc_boss_phases`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_boss_phases` (
  `phase_id` int unsigned NOT NULL AUTO_INCREMENT,
  `npc_template_id` int NOT NULL,
  `phase_order` tinyint unsigned NOT NULL DEFAULT '1',
  `name` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `hp_threshold_pct` tinyint unsigned NOT NULL DEFAULT '100' COMMENT 'Entra quando a vida <= X% (fase 1 = 100)',
  `damage_mult` float NOT NULL DEFAULT '1',
  `speed_mult` float NOT NULL DEFAULT '1',
  `attack_cooldown_mult` float NOT NULL DEFAULT '1' COMMENT '< 1 = ataca mais rápido',
  `invulnerable_ms` int unsigned NOT NULL DEFAULT '0' COMMENT 'Imune ao entrar na fase',
  `announce_text` varchar(200) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `transition_anim_path` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'Soft path da montage/sequence',
  `transition_vfx_path` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'Soft path do Niagara',
  PRIMARY KEY (`phase_id`),
  UNIQUE KEY `uq_boss_phase_order` (`npc_template_id`,`phase_order`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_instances`
--

DROP TABLE IF EXISTS `npc_instances`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_instances` (
  `npc_instance_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `npc_template_id` bigint unsigned NOT NULL,
  `zone_id` int unsigned NOT NULL DEFAULT '1',
  `pos_x` float NOT NULL DEFAULT '0',
  `pos_y` float NOT NULL DEFAULT '0',
  `pos_z` float NOT NULL DEFAULT '200',
  `yaw` float NOT NULL DEFAULT '0',
  `home_x` float DEFAULT NULL COMMENT 'Centro da área de roam; NULL = pos_x',
  `home_y` float DEFAULT NULL,
  `home_z` float DEFAULT NULL,
  `roam_radius` float DEFAULT NULL COMMENT 'Override; NULL = herda template',
  `aggro_radius` float DEFAULT NULL,
  `leash_radius` float DEFAULT NULL,
  `move_speed` float DEFAULT NULL,
  `combat_stop_range` float DEFAULT NULL COMMENT 'Override; NULL = herda template',
  `chase_speed_mult` float DEFAULT NULL COMMENT 'Override; NULL = herda template',
  `kite_speed_mult` float DEFAULT NULL COMMENT 'Override; NULL = herda template',
  `current_health` int NOT NULL DEFAULT '100',
  `current_mana` int NOT NULL DEFAULT '50',
  `is_dead` tinyint(1) NOT NULL DEFAULT '0',
  `respawn_at` timestamp NULL DEFAULT NULL,
  `last_combat_at` timestamp NULL DEFAULT NULL,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `instance_template_id` int unsigned DEFAULT NULL COMMENT 'NPC do molde de instância (posição LOCAL do level); NULL = mundo aberto',
  `portal_instance_template_id` int unsigned DEFAULT NULL COMMENT 'NPC portal: leva ao molde de instância; NULL = não é portal',
  `dungeon_role` enum('trash','boss','final_boss') COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'Papel do NPC de molde na dungeon; NULL = inimigo comum',
  PRIMARY KEY (`npc_instance_id`),
  KEY `idx_npc_instances_zone` (`zone_id`),
  KEY `idx_npc_instances_template` (`npc_template_id`),
  KEY `idx_npc_instances_instance_tpl` (`instance_template_id`),
  CONSTRAINT `fk_npc_instances_template` FOREIGN KEY (`npc_template_id`) REFERENCES `npc_templates` (`npc_template_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_loot_entries`
--

DROP TABLE IF EXISTS `npc_loot_entries`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_loot_entries` (
  `loot_entry_id` int unsigned NOT NULL AUTO_INCREMENT,
  `npc_template_id` bigint unsigned NOT NULL,
  `entry_kind` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0=item 1=gold',
  `item_template_id` int unsigned DEFAULT NULL,
  `drop_chance` decimal(8,4) NOT NULL,
  `min_qty` int unsigned NOT NULL DEFAULT '1',
  `max_qty` int unsigned NOT NULL DEFAULT '1',
  `enabled` tinyint(1) NOT NULL DEFAULT '1',
  `sort_order` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`loot_entry_id`),
  KEY `idx_loot_template` (`npc_template_id`),
  CONSTRAINT `fk_loot_npc` FOREIGN KEY (`npc_template_id`) REFERENCES `npc_templates` (`npc_template_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_quest_offers`
--

DROP TABLE IF EXISTS `npc_quest_offers`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_quest_offers` (
  `offer_id` int unsigned NOT NULL AUTO_INCREMENT,
  `npc_template_id` bigint unsigned NOT NULL,
  `quest_id` int unsigned NOT NULL,
  `sort_order` int NOT NULL DEFAULT '0',
  `is_quest_giver` tinyint(1) NOT NULL DEFAULT '1',
  PRIMARY KEY (`offer_id`),
  UNIQUE KEY `uk_npc_quest_offer` (`npc_template_id`,`quest_id`),
  KEY `idx_npc_quest_offers_quest` (`quest_id`),
  CONSTRAINT `fk_npc_quest_offers_quest` FOREIGN KEY (`quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_skills`
--

DROP TABLE IF EXISTS `npc_skills`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_skills` (
  `npc_skill_id` int unsigned NOT NULL AUTO_INCREMENT,
  `skill_key` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL,
  `skill_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `type_id` tinyint unsigned NOT NULL DEFAULT '1',
  `target_id` tinyint unsigned NOT NULL DEFAULT '2',
  `element_id` tinyint unsigned NOT NULL DEFAULT '1',
  `scaling_stat_id` tinyint unsigned NOT NULL DEFAULT '1',
  `damage_type` enum('PHYSICAL','MAGIC','TRUE') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'PHYSICAL',
  `str_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `dex_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `vit_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `int_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `lck_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `power_coef` smallint unsigned NOT NULL DEFAULT '100',
  `secondary_coef` smallint unsigned NOT NULL DEFAULT '0',
  `resource_type` enum('MANA','HEALTH','STAMINA','NONE') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'NONE',
  `resource_cost` smallint unsigned NOT NULL DEFAULT '0',
  `resource_cost_percent` tinyint unsigned NOT NULL DEFAULT '0',
  `cooldown_ms` int unsigned NOT NULL DEFAULT '4000',
  `cast_time_ms` int unsigned NOT NULL DEFAULT '0',
  `duration_ms` int unsigned NOT NULL DEFAULT '0',
  `range_min` smallint unsigned NOT NULL DEFAULT '0',
  `range_max` smallint unsigned NOT NULL DEFAULT '200',
  `area_radius` smallint unsigned NOT NULL DEFAULT '0',
  `can_crit` tinyint(1) NOT NULL DEFAULT '1',
  `ignores_defense` tinyint(1) NOT NULL DEFAULT '0',
  `requires_target` tinyint(1) NOT NULL DEFAULT '1',
  `effects_json` json DEFAULT NULL,
  `icon_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `cast_anim_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'Montage/Sequence UE no cast (como skills.cast_anim_path)',
  `vfx_key` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `hit_vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `sfx_key` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `description` text COLLATE utf8mb4_unicode_ci,
  `is_enabled` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`npc_skill_id`),
  UNIQUE KEY `uk_npc_skill_key` (`skill_key`),
  KEY `idx_npc_skill_enabled` (`is_enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_template_skills`
--

DROP TABLE IF EXISTS `npc_template_skills`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_template_skills` (
  `npc_template_id` int unsigned NOT NULL,
  `npc_skill_id` int unsigned NOT NULL,
  `skill_rank` tinyint unsigned NOT NULL DEFAULT '1',
  `weight` int NOT NULL DEFAULT '100',
  `cooldown_override_ms` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`npc_template_id`,`npc_skill_id`),
  KEY `idx_npc_tpl_skill` (`npc_skill_id`),
  CONSTRAINT `fk_nts_skill` FOREIGN KEY (`npc_skill_id`) REFERENCES `npc_skills` (`npc_skill_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_templates`
--

DROP TABLE IF EXISTS `npc_templates`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_templates` (
  `npc_template_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `npc_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `level` int unsigned NOT NULL DEFAULT '1',
  `max_health` int unsigned NOT NULL DEFAULT '100',
  `max_mana` int unsigned NOT NULL DEFAULT '50',
  `strength` int unsigned NOT NULL DEFAULT '10',
  `dexterity` int unsigned NOT NULL DEFAULT '10',
  `vitality` int unsigned NOT NULL DEFAULT '10',
  `intelligence` int unsigned NOT NULL DEFAULT '10',
  `luck` int unsigned NOT NULL DEFAULT '10',
  `physical_attack` int NOT NULL DEFAULT '0',
  `magic_attack` int NOT NULL DEFAULT '0',
  `damage_type` enum('PHYSICAL','MAGIC','TRUE') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'PHYSICAL',
  `basic_power_coef` smallint unsigned NOT NULL DEFAULT '100' COMMENT 'power_coef do auto-attack',
  `physical_defense` int NOT NULL DEFAULT '0',
  `magic_defense` int NOT NULL DEFAULT '0',
  `accuracy` int NOT NULL DEFAULT '0',
  `dodge` int NOT NULL DEFAULT '0',
  `critical` int NOT NULL DEFAULT '0',
  `critical_resistance` int NOT NULL DEFAULT '0',
  `double_attack_rate` int NOT NULL DEFAULT '0',
  `double_attack_resistance` int NOT NULL DEFAULT '0',
  `skeletal_mesh_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `anim_blueprint_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `right_hand_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'StaticMesh path HandGrip_R',
  `left_hand_mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'StaticMesh path HandGrip_L',
  `right_hand_rel_x` float NOT NULL DEFAULT '0',
  `right_hand_rel_y` float NOT NULL DEFAULT '0',
  `right_hand_rel_z` float NOT NULL DEFAULT '0',
  `right_hand_rel_pitch` float NOT NULL DEFAULT '0',
  `right_hand_rel_yaw` float NOT NULL DEFAULT '0',
  `right_hand_rel_roll` float NOT NULL DEFAULT '0',
  `right_hand_rel_scale` float NOT NULL DEFAULT '1',
  `left_hand_rel_x` float NOT NULL DEFAULT '0',
  `left_hand_rel_y` float NOT NULL DEFAULT '0',
  `left_hand_rel_z` float NOT NULL DEFAULT '0',
  `left_hand_rel_pitch` float NOT NULL DEFAULT '0',
  `left_hand_rel_yaw` float NOT NULL DEFAULT '0',
  `left_hand_rel_roll` float NOT NULL DEFAULT '0',
  `left_hand_rel_scale` float NOT NULL DEFAULT '1',
  `anim_states_json` json DEFAULT NULL COMMENT 'NPC anim states: attacks/hits arrays + death/skill/idle/walk/death_ms',
  `mesh_scale` float NOT NULL DEFAULT '1' COMMENT 'Escala uniforme do actor no cliente (1.0 = tamanho padrao)',
  `is_editable` tinyint(1) NOT NULL DEFAULT '1',
  `is_attackable` tinyint(1) NOT NULL DEFAULT '1',
  `interaction_radius` float NOT NULL DEFAULT '300',
  `collision_radius` float NOT NULL DEFAULT '45' COMMENT 'Raio de corpo XY (uu); nao reutilizar interaction_radius',
  `nameplate_radius` float NOT NULL DEFAULT '2000' COMMENT 'Raio XY (uu) do nameplate; nao reutilizar interaction_radius',
  `has_vendor` tinyint(1) NOT NULL DEFAULT '0',
  `has_quest_dialog` tinyint(1) NOT NULL DEFAULT '0',
  `dialog_title` varchar(120) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `dialog_text` text COLLATE utf8mb4_unicode_ci,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `respawn_seconds` int unsigned NOT NULL DEFAULT '30' COMMENT 'Segundos até respawn após morte',
  `kill_exp` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'EXP unica concedida ao killer na morte',
  `aggro_radius` float NOT NULL DEFAULT '0' COMMENT 'Raio de detecção; 0 = não inicia combate por proximidade',
  `leash_radius` float NOT NULL DEFAULT '0' COMMENT 'Distância máxima do home; 0 = aggro_radius*2',
  `attack_range` float NOT NULL DEFAULT '150' COMMENT 'Alcance do basic attack do mob',
  `combat_stop_range` float NOT NULL DEFAULT '0' COMMENT 'Distância 2D para parar de chase e atacar; 0 = usa attack_range',
  `attack_cooldown_ms` int unsigned NOT NULL DEFAULT '1500' COMMENT 'Cooldownown do basic attack do mob (ms)',
  `move_speed` float NOT NULL DEFAULT '200' COMMENT 'Velocidade de wander/chase (uu/s)',
  `chase_speed_mult` float NOT NULL DEFAULT '1.5' COMMENT 'Multiplicador de move_speed no Chase (aggro)',
  `kite_speed_mult` float NOT NULL DEFAULT '1' COMMENT 'Multiplicador de move_speed ao afastar do player (recuo); 1.0 = roam',
  `basic_vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'Niagara caster do basic attack',
  `basic_hit_vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'Niagara hit do basic attack',
  `roam_radius` float NOT NULL DEFAULT '0' COMMENT 'Raio de wander em torno do home; 0 = parado',
  `is_hostile` tinyint(1) NOT NULL DEFAULT '1' COMMENT '1 = pode aggro/atacar players; separado de is_attackable',
  `stun_resist` tinyint unsigned NOT NULL DEFAULT '0',
  `silence_resist` tinyint unsigned NOT NULL DEFAULT '0',
  `root_resist` tinyint unsigned NOT NULL DEFAULT '0',
  `slow_resist` tinyint unsigned NOT NULL DEFAULT '0',
  `cc_immune` tinyint(1) NOT NULL DEFAULT '0' COMMENT '1 = imune a STUN/SILENCE/ROOT/SLOW (chefe)',
  PRIMARY KEY (`npc_template_id`),
  KEY `idx_npc_templates_name` (`npc_name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_vendor_stock`
--

DROP TABLE IF EXISTS `npc_vendor_stock`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_vendor_stock` (
  `stock_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `vendor_id` bigint unsigned NOT NULL,
  `item_template_id` int NOT NULL,
  `buy_price_gold` int unsigned NOT NULL,
  `stock_qty` int NOT NULL DEFAULT '-1',
  `max_buy_per_tx` int unsigned NOT NULL DEFAULT '99',
  `sort_order` int NOT NULL DEFAULT '0',
  `is_active` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`stock_id`),
  UNIQUE KEY `uk_vendor_item` (`vendor_id`,`item_template_id`),
  KEY `idx_vendor_stock_vendor` (`vendor_id`),
  KEY `fk_vendor_stock_item` (`item_template_id`),
  CONSTRAINT `fk_vendor_stock_item` FOREIGN KEY (`item_template_id`) REFERENCES `item_templates` (`item_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_vendor_stock_vendor` FOREIGN KEY (`vendor_id`) REFERENCES `npc_vendors` (`vendor_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `npc_vendors`
--

DROP TABLE IF EXISTS `npc_vendors`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `npc_vendors` (
  `vendor_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `npc_template_id` bigint unsigned NOT NULL,
  `vendor_display_name` varchar(100) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `sell_rate_percent` tinyint unsigned NOT NULL DEFAULT '50',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`vendor_id`),
  UNIQUE KEY `uk_npc_vendor_template` (`npc_template_id`),
  CONSTRAINT `fk_npc_vendors_template` FOREIGN KEY (`npc_template_id`) REFERENCES `npc_templates` (`npc_template_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `parties`
--

DROP TABLE IF EXISTS `parties`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `parties` (
  `party_id` int unsigned NOT NULL AUTO_INCREMENT,
  `leader_id` bigint unsigned NOT NULL COMMENT 'Líder do grupo',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`party_id`),
  KEY `idx_leader` (`leader_id`),
  CONSTRAINT `parties_ibfk_1` FOREIGN KEY (`leader_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `party_invites`
--

DROP TABLE IF EXISTS `party_invites`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `party_invites` (
  `invite_id` int unsigned NOT NULL AUTO_INCREMENT,
  `party_id` int unsigned DEFAULT NULL COMMENT 'ID do grupo (NULL = convite pendente)',
  `from_player_id` bigint unsigned NOT NULL COMMENT 'Jogador que enviou o convite',
  `to_player_id` bigint unsigned NOT NULL COMMENT 'Jogador que recebeu o convite',
  `status` enum('pending','accepted','declined','expired') COLLATE utf8mb4_unicode_ci DEFAULT 'pending',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `responded_at` timestamp NULL DEFAULT NULL,
  `expires_at` timestamp NULL DEFAULT NULL COMMENT 'Convite expira após 5 minutos',
  PRIMARY KEY (`invite_id`),
  KEY `idx_from_player` (`from_player_id`),
  KEY `idx_to_player` (`to_player_id`),
  KEY `idx_party_id` (`party_id`),
  KEY `idx_status` (`status`),
  CONSTRAINT `party_invites_ibfk_1` FOREIGN KEY (`from_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `party_invites_ibfk_2` FOREIGN KEY (`to_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `party_members`
--

DROP TABLE IF EXISTS `party_members`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `party_members` (
  `party_id` int unsigned NOT NULL,
  `player_id` bigint unsigned NOT NULL,
  `joined_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`party_id`,`player_id`),
  KEY `idx_player` (`player_id`),
  CONSTRAINT `party_members_ibfk_1` FOREIGN KEY (`party_id`) REFERENCES `parties` (`party_id`) ON DELETE CASCADE,
  CONSTRAINT `party_members_ibfk_2` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `personal_shop_listings`
--

DROP TABLE IF EXISTS `personal_shop_listings`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `personal_shop_listings` (
  `listing_id` int unsigned NOT NULL AUTO_INCREMENT,
  `shop_id` int unsigned NOT NULL,
  `slot_index` tinyint unsigned NOT NULL COMMENT '0-9',
  `inventory_id` int NOT NULL,
  `price_gold` bigint unsigned NOT NULL,
  `status` enum('listed','sold','cancelled') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'listed',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`listing_id`),
  UNIQUE KEY `uk_shop_slot` (`shop_id`,`slot_index`),
  KEY `idx_shop_listing` (`shop_id`,`status`),
  KEY `idx_inventory` (`inventory_id`),
  CONSTRAINT `personal_shop_listings_ibfk_1` FOREIGN KEY (`shop_id`) REFERENCES `personal_shops` (`shop_id`) ON DELETE CASCADE,
  CONSTRAINT `personal_shop_listings_ibfk_2` FOREIGN KEY (`inventory_id`) REFERENCES `player_inventory` (`inventory_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `personal_shops`
--

DROP TABLE IF EXISTS `personal_shops`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `personal_shops` (
  `shop_id` int unsigned NOT NULL AUTO_INCREMENT,
  `seller_player_id` bigint unsigned NOT NULL,
  `shop_name` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `status` enum('open','closed') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'open',
  `opened_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `closed_at` timestamp NULL DEFAULT NULL,
  PRIMARY KEY (`shop_id`),
  KEY `idx_seller` (`seller_player_id`),
  KEY `idx_seller_open` (`seller_player_id`,`status`),
  CONSTRAINT `personal_shops_ibfk_1` FOREIGN KEY (`seller_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_appearance_parts`
--

DROP TABLE IF EXISTS `player_appearance_parts`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_appearance_parts` (
  `appearance_part_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `part_type` enum('body','hair','head') COLLATE utf8mb4_unicode_ci NOT NULL,
  `part_id` int unsigned NOT NULL DEFAULT '0',
  `class_id` int unsigned NOT NULL DEFAULT '0' COMMENT '0 = todas as classes; >0 = só essa class_id',
  `mesh_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `attach_socket` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'head',
  `is_enabled` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`appearance_part_id`),
  UNIQUE KEY `uq_part_type_id_class` (`part_type`,`part_id`,`class_id`),
  KEY `idx_part_type_enabled` (`part_type`,`is_enabled`),
  KEY `idx_class_type_enabled` (`class_id`,`part_type`,`is_enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_companions`
--

DROP TABLE IF EXISTS `player_companions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_companions` (
  `player_id` bigint unsigned NOT NULL,
  `companion_id` int unsigned NOT NULL,
  `is_active` tinyint(1) NOT NULL DEFAULT '0' COMMENT '1 = invocado (um ativo por tipo)',
  `loot_min_rarity` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0=comum 1=incomum 2=raro 3=épico 4=lendário',
  `loot_gold` tinyint(1) NOT NULL DEFAULT '1' COMMENT '1 = coleta ouro',
  `auto_rules_json` json DEFAULT NULL COMMENT 'Elemental: regras de uso automático (gravadas pela zone, opcode 129)',
  `acquired_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `expires_at` timestamp NULL DEFAULT NULL COMMENT 'NULL = permanente',
  PRIMARY KEY (`player_id`,`companion_id`),
  KEY `idx_player_companions_active` (`player_id`,`is_active`),
  KEY `fk_player_companions_tpl` (`companion_id`),
  CONSTRAINT `fk_player_companions_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `fk_player_companions_tpl` FOREIGN KEY (`companion_id`) REFERENCES `companion_templates` (`companion_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_consumable_cooldowns`
--

DROP TABLE IF EXISTS `player_consumable_cooldowns`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_consumable_cooldowns` (
  `player_id` bigint unsigned NOT NULL,
  `item_subtype` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `expires_at_ms` bigint unsigned NOT NULL,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`player_id`,`item_subtype`),
  CONSTRAINT `fk_pcc_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_cooldowns`
--

DROP TABLE IF EXISTS `player_cooldowns`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_cooldowns` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `player_id` bigint unsigned NOT NULL,
  `skill_id` int unsigned NOT NULL,
  `started_at` timestamp(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  `expires_at` timestamp(3) NOT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_player_cooldown` (`player_id`,`skill_id`),
  KEY `idx_expires` (`expires_at`),
  KEY `fk_cooldown_skill` (`skill_id`),
  CONSTRAINT `fk_cooldown_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_cooldown_skill` FOREIGN KEY (`skill_id`) REFERENCES `skills` (`skill_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_inventory`
--

DROP TABLE IF EXISTS `player_inventory`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_inventory` (
  `inventory_id` int NOT NULL AUTO_INCREMENT,
  `player_id` bigint unsigned NOT NULL,
  `item_template_id` int NOT NULL,
  `quantity` int NOT NULL DEFAULT '1' COMMENT 'Quantidade do item (para itens empilháveis)',
  `slot_index` int NOT NULL COMMENT 'Slot: 0-99 bolsa (4 abas de 25), 1000-1099 armazém, <0 equipado/leilão',
  `auction_listing_id` int unsigned DEFAULT NULL COMMENT 'Anúncio ativo do mercado; NULL = item visível na bolsa',
  `is_equipped` tinyint(1) DEFAULT '0' COMMENT 'Se o item está equipado',
  `is_locked` tinyint(1) NOT NULL DEFAULT '0' COMMENT '1 = travado pelo jogador (sem vender/deletar/trocar/organizar)',
  `durability` float DEFAULT '100' COMMENT 'Durabilidade do item (100 = novo, 0 = quebrado)',
  `custom_properties` json DEFAULT NULL COMMENT 'Propriedades únicas desta instância: {"enchantment": "fire", "bonus_stats": {}, etc.}',
  `acquired_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP COMMENT 'Quando o item foi adquirido',
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `refinement_level` tinyint unsigned DEFAULT '0' COMMENT 'Nível de refinação (+0 a +12)',
  `refinement_bonus_stats` json DEFAULT NULL COMMENT 'Stats bônus calculados da refinação',
  `enchantments_json` json DEFAULT NULL COMMENT 'Afixos da instância: [{slot,stat_key,value}]',
  PRIMARY KEY (`inventory_id`),
  UNIQUE KEY `unique_player_slot` (`player_id`,`slot_index`),
  KEY `item_template_id` (`item_template_id`),
  KEY `idx_player_inventory` (`player_id`),
  KEY `idx_slot_index` (`player_id`,`slot_index`),
  KEY `idx_equipped` (`player_id`,`is_equipped`),
  KEY `idx_player_inventory_auction` (`auction_listing_id`),
  KEY `idx_refinement_level` (`refinement_level`),
  CONSTRAINT `player_inventory_ibfk_1` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `player_inventory_ibfk_2` FOREIGN KEY (`item_template_id`) REFERENCES `item_templates` (`item_id`) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_item_buffs`
--

DROP TABLE IF EXISTS `player_item_buffs`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_item_buffs` (
  `player_id` bigint unsigned NOT NULL,
  `buff_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT 'Ex: strength_buff, attack_buff',
  `item_template_id` int NOT NULL,
  `item_subtype` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'buff_potion',
  `bonus_value` int NOT NULL DEFAULT '0',
  `duration_ms` int unsigned NOT NULL,
  `started_at_ms` bigint unsigned NOT NULL,
  `expires_at_ms` bigint unsigned NOT NULL,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`player_id`,`buff_key`),
  KEY `fk_pib_item_template` (`item_template_id`),
  KEY `idx_pib_expires` (`expires_at_ms`),
  CONSTRAINT `fk_pib_item_template` FOREIGN KEY (`item_template_id`) REFERENCES `item_templates` (`item_id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_pib_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_known_craft_recipes`
--

DROP TABLE IF EXISTS `player_known_craft_recipes`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_known_craft_recipes` (
  `player_id` bigint unsigned NOT NULL,
  `recipe_id` int unsigned NOT NULL,
  `learned_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`player_id`,`recipe_id`),
  KEY `idx_known_recipe` (`recipe_id`),
  CONSTRAINT `fk_known_craft_recipe` FOREIGN KEY (`recipe_id`) REFERENCES `craft_recipes` (`recipe_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_levels`
--

DROP TABLE IF EXISTS `player_levels`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_levels` (
  `level_id` int unsigned NOT NULL AUTO_INCREMENT,
  `level_number` int unsigned NOT NULL COMMENT 'Número do nível (1-50)',
  `exp_required` int unsigned NOT NULL COMMENT 'EXP necessário para alcançar este nível (EXP total acumulado)',
  `exp_for_next_level` int unsigned NOT NULL COMMENT 'EXP necessário para passar deste nível para o próximo',
  `stat_points_gained` int unsigned DEFAULT '10' COMMENT 'Pontos de atributos ganhos neste nível',
  `hp_gain` int unsigned DEFAULT '20' COMMENT 'HP máximo ganho neste nível',
  `mp_gain` int unsigned DEFAULT '20' COMMENT 'MP máximo ganho neste nível',
  `phys_atk_gain` int unsigned DEFAULT '5' COMMENT 'Ataque físico ganho neste nível',
  `mag_atk_gain` int unsigned DEFAULT '5' COMMENT 'Ataque mágico ganho neste nível',
  `phys_def_gain` int unsigned DEFAULT '3' COMMENT 'Defesa física ganha neste nível',
  `mag_def_gain` int unsigned DEFAULT '3' COMMENT 'Defesa mágica ganha neste nível',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`level_id`),
  UNIQUE KEY `level_number` (`level_number`),
  UNIQUE KEY `unique_level_number` (`level_number`),
  KEY `idx_level_number` (`level_number`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_quest_objectives`
--

DROP TABLE IF EXISTS `player_quest_objectives`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_quest_objectives` (
  `player_objective_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `player_quest_id` bigint unsigned NOT NULL,
  `objective_id` int unsigned NOT NULL,
  `current_count` int NOT NULL DEFAULT '0',
  `is_completed` tinyint(1) NOT NULL DEFAULT '0',
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`player_objective_id`),
  UNIQUE KEY `uk_player_quest_objective` (`player_quest_id`,`objective_id`),
  KEY `idx_pqo_objective` (`objective_id`),
  CONSTRAINT `fk_pqo_objective` FOREIGN KEY (`objective_id`) REFERENCES `quest_objectives` (`objective_id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_pqo_player_quest` FOREIGN KEY (`player_quest_id`) REFERENCES `player_quests` (`player_quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_quests`
--

DROP TABLE IF EXISTS `player_quests`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_quests` (
  `player_quest_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `player_id` int unsigned NOT NULL,
  `quest_id` int unsigned NOT NULL,
  `status` enum('active','ready','completed','failed') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'active',
  `accepted_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `completed_at` timestamp NULL DEFAULT NULL,
  `chosen_rewards_json` json DEFAULT NULL,
  PRIMARY KEY (`player_quest_id`),
  KEY `idx_player_quests_player` (`player_id`),
  KEY `idx_player_quests_quest` (`quest_id`),
  KEY `idx_player_quests_status` (`player_id`,`status`),
  CONSTRAINT `fk_player_quests_quest` FOREIGN KEY (`quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_reports`
--

DROP TABLE IF EXISTS `player_reports`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_reports` (
  `report_id` int unsigned NOT NULL AUTO_INCREMENT,
  `reporter_id` bigint unsigned NOT NULL COMMENT 'Jogador que denunciou',
  `reported_id` bigint unsigned NOT NULL COMMENT 'Jogador denunciado',
  `reason` text COLLATE utf8mb4_unicode_ci NOT NULL COMMENT 'Motivo da denúncia',
  `status` enum('pending','reviewed','resolved','dismissed') COLLATE utf8mb4_unicode_ci DEFAULT 'pending',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `reviewed_at` timestamp NULL DEFAULT NULL,
  `reviewed_by` bigint unsigned DEFAULT NULL COMMENT 'Admin que revisou',
  PRIMARY KEY (`report_id`),
  KEY `idx_reporter` (`reporter_id`),
  KEY `idx_reported` (`reported_id`),
  KEY `idx_status` (`status`),
  CONSTRAINT `player_reports_ibfk_1` FOREIGN KEY (`reporter_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `player_reports_ibfk_2` FOREIGN KEY (`reported_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_resistances`
--

DROP TABLE IF EXISTS `player_resistances`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_resistances` (
  `player_id` bigint unsigned NOT NULL,
  `physical_res` smallint NOT NULL DEFAULT '0',
  `shadow_res` smallint NOT NULL DEFAULT '0',
  `fire_res` smallint NOT NULL DEFAULT '0',
  `holy_res` smallint NOT NULL DEFAULT '0',
  `poison_res` smallint NOT NULL DEFAULT '0',
  `ice_res` smallint NOT NULL DEFAULT '0',
  `lightning_res` smallint NOT NULL DEFAULT '0',
  `arcane_res` smallint NOT NULL DEFAULT '0',
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`player_id`),
  CONSTRAINT `fk_resistances_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_sessions`
--

DROP TABLE IF EXISTS `player_sessions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_sessions` (
  `player_id` int unsigned NOT NULL COMMENT 'ID do jogador (players.id)',
  `last_seen` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT 'Última vez que reportou online',
  PRIMARY KEY (`player_id`),
  KEY `idx_last_seen` (`last_seen`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_skill_points`
--

DROP TABLE IF EXISTS `player_skill_points`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_skill_points` (
  `player_id` bigint unsigned NOT NULL,
  `total_points_earned` int unsigned NOT NULL DEFAULT '0',
  `points_spent` int unsigned NOT NULL DEFAULT '0',
  `points_available` int unsigned NOT NULL DEFAULT '0',
  `bonus_points` int unsigned NOT NULL DEFAULT '0' COMMENT 'Pontos de skill de quest (somam ao nível × 3)',
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`player_id`),
  CONSTRAINT `fk_skillpoints_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_skillbar`
--

DROP TABLE IF EXISTS `player_skillbar`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_skillbar` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `player_id` bigint unsigned NOT NULL,
  `slot_index` tinyint unsigned NOT NULL,
  `skill_id` int unsigned DEFAULT NULL,
  `item_template_id` int DEFAULT NULL COMMENT 'Consumível na barra (mutuamente exclusivo com skill_id)',
  `keybind` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_player_slot` (`player_id`,`slot_index`),
  KEY `idx_player_skillbar` (`player_id`),
  KEY `fk_skillbar_skill` (`skill_id`),
  KEY `fk_skillbar_item_template` (`item_template_id`),
  CONSTRAINT `fk_skillbar_item_template` FOREIGN KEY (`item_template_id`) REFERENCES `item_templates` (`item_id`) ON DELETE SET NULL ON UPDATE CASCADE,
  CONSTRAINT `fk_skillbar_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_skillbar_skill` FOREIGN KEY (`skill_id`) REFERENCES `skills` (`skill_id`) ON DELETE SET NULL ON UPDATE CASCADE,
  CONSTRAINT `chk_slot_index` CHECK (((`slot_index` >= 0) and (`slot_index` < 20)))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_skills`
--

DROP TABLE IF EXISTS `player_skills`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_skills` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `player_id` bigint unsigned NOT NULL,
  `skill_id` int unsigned NOT NULL,
  `current_rank` tinyint unsigned NOT NULL DEFAULT '1',
  `learned_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `last_used_at` timestamp NULL DEFAULT NULL,
  `total_uses` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_player_skill` (`player_id`,`skill_id`),
  KEY `idx_player_skills` (`player_id`),
  KEY `fk_pskills_skill` (`skill_id`),
  CONSTRAINT `fk_pskills_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_pskills_skill` FOREIGN KEY (`skill_id`) REFERENCES `skills` (`skill_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_stat_points`
--

DROP TABLE IF EXISTS `player_stat_points`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_stat_points` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `player_id` bigint unsigned NOT NULL,
  `unspent_points` int unsigned DEFAULT '0' COMMENT 'Pontos não distribuídos',
  `strength_points` int unsigned DEFAULT '0' COMMENT 'Pontos adicionais em Strength (além do base da classe)',
  `dexterity_points` int unsigned DEFAULT '0' COMMENT 'Pontos adicionais em Dexterity',
  `intelligence_points` int unsigned DEFAULT '0' COMMENT 'Pontos adicionais em Intelligence',
  `vitality_points` int unsigned DEFAULT '0' COMMENT 'Pontos adicionais em Vitality',
  `luck_points` int unsigned DEFAULT '0' COMMENT 'Pontos adicionais em Luck',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_player_stat_points` (`player_id`),
  KEY `idx_player_id` (`player_id`),
  CONSTRAINT `player_stat_points_ibfk_1` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_storage`
--

DROP TABLE IF EXISTS `player_storage`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_storage` (
  `storage_id` int NOT NULL AUTO_INCREMENT,
  `player_id` bigint unsigned NOT NULL,
  `inventory_id` int NOT NULL COMMENT 'Referência ao item em player_inventory',
  `slot_index` int NOT NULL COMMENT 'Slot do armazém (1000-1099)',
  `stored_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP COMMENT 'Quando o item foi armazenado',
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`storage_id`),
  UNIQUE KEY `unique_player_storage_slot` (`player_id`,`slot_index`),
  UNIQUE KEY `unique_inventory_storage` (`inventory_id`,`player_id`),
  KEY `idx_player_storage` (`player_id`),
  KEY `idx_slot_index` (`player_id`,`slot_index`),
  CONSTRAINT `player_storage_ibfk_1` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `player_storage_ibfk_2` FOREIGN KEY (`inventory_id`) REFERENCES `player_inventory` (`inventory_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `player_threat`
--

DROP TABLE IF EXISTS `player_threat`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `player_threat` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `mob_instance_id` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `player_id` bigint unsigned NOT NULL,
  `threat_value` int unsigned NOT NULL DEFAULT '0',
  `updated_at` timestamp(3) NULL DEFAULT CURRENT_TIMESTAMP(3) ON UPDATE CURRENT_TIMESTAMP(3),
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_mob_player` (`mob_instance_id`,`player_id`),
  KEY `idx_mob_threat` (`mob_instance_id`,`threat_value` DESC),
  KEY `fk_threat_player` (`player_id`),
  CONSTRAINT `fk_threat_player` FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `players`
--

DROP TABLE IF EXISTS `players`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `players` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `account_id` bigint unsigned NOT NULL,
  `character_name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL,
  `level` int unsigned DEFAULT '1',
  `experience` bigint unsigned DEFAULT '0',
  `next_level_exp` int unsigned DEFAULT '0' COMMENT 'EXP necessário para próximo nível (cache)',
  `pos_x` float DEFAULT '0',
  `pos_y` float DEFAULT '0',
  `pos_z` float DEFAULT '100',
  `current_zone` varchar(50) COLLATE utf8mb4_unicode_ci DEFAULT 'Zone_1',
  `health` int unsigned DEFAULT '100',
  `max_health` int unsigned DEFAULT '100',
  `mana` int unsigned DEFAULT '100',
  `is_dead` tinyint(1) NOT NULL DEFAULT '0',
  `last_death_at` timestamp NULL DEFAULT NULL,
  `max_mana` int unsigned DEFAULT '100',
  `stamina` int unsigned DEFAULT '100',
  `max_stamina` int unsigned DEFAULT '100',
  `strength` int unsigned DEFAULT '10',
  `dexterity` int unsigned DEFAULT '10',
  `intelligence` int unsigned DEFAULT '10',
  `vitality` int unsigned DEFAULT '10',
  `hair` int unsigned DEFAULT '0' COMMENT 'ID do cabelo do personagem',
  `head` int unsigned DEFAULT '0' COMMENT 'ID da cabeça do personagem',
  `class_id` bigint unsigned DEFAULT NULL,
  `faction_id` bigint unsigned DEFAULT NULL,
  `current_guild_id` bigint unsigned DEFAULT NULL,
  `equipped_title_id` bigint unsigned DEFAULT NULL,
  `selected_class` bigint unsigned DEFAULT NULL,
  `luck` int unsigned DEFAULT '10',
  `pvp` int unsigned DEFAULT '0',
  `chaos` int unsigned DEFAULT '0',
  `honor` int unsigned DEFAULT '0',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `last_played_at` timestamp NULL DEFAULT NULL,
  `gold` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'Quantidade de gold que o jogador possui',
  `inventory_extra_tabs` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'Abas extras da bolsa liberadas (0-2; +25 slots cada)',
  PRIMARY KEY (`id`),
  UNIQUE KEY `character_name` (`character_name`),
  KEY `idx_account` (`account_id`),
  KEY `idx_character_name` (`character_name`),
  KEY `idx_player_class` (`class_id`),
  KEY `idx_player_faction` (`faction_id`),
  KEY `idx_player_guild` (`current_guild_id`),
  KEY `idx_player_title` (`equipped_title_id`),
  KEY `idx_player_selected_class` (`selected_class`),
  KEY `idx_player_current_guild` (`current_guild_id`),
  CONSTRAINT `fk_player_class` FOREIGN KEY (`class_id`) REFERENCES `classes` (`class_id`) ON DELETE SET NULL,
  CONSTRAINT `fk_player_faction` FOREIGN KEY (`faction_id`) REFERENCES `factions` (`faction_id`) ON DELETE SET NULL,
  CONSTRAINT `fk_player_guild` FOREIGN KEY (`current_guild_id`) REFERENCES `guilds` (`guild_id`) ON DELETE SET NULL,
  CONSTRAINT `fk_player_selected_class` FOREIGN KEY (`selected_class`) REFERENCES `classes` (`class_id`) ON DELETE SET NULL,
  CONSTRAINT `fk_player_title` FOREIGN KEY (`equipped_title_id`) REFERENCES `titles` (`title_id`) ON DELETE SET NULL,
  CONSTRAINT `fk_players_current_guild` FOREIGN KEY (`current_guild_id`) REFERENCES `guilds` (`guild_id`) ON DELETE SET NULL,
  CONSTRAINT `players_ibfk_1` FOREIGN KEY (`account_id`) REFERENCES `accounts` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `trg_player_skills_grant_basic_attack` AFTER INSERT ON `players` FOR EACH ROW BEGIN
  DECLARE v_skill_id INT UNSIGNED DEFAULT NULL;
  SELECT s.skill_id INTO v_skill_id
    FROM skills s
   WHERE s.class_id = NEW.class_id
     AND s.is_basic_attack = 1
     AND s.is_enabled = 1
   ORDER BY s.skill_id ASC
   LIMIT 1;

  IF v_skill_id IS NOT NULL THEN
    INSERT IGNORE INTO player_skills (player_id, skill_id, current_rank)
    VALUES (NEW.id, v_skill_id, 1);
  END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `trg_update_stat_points_on_level` AFTER UPDATE ON `players` FOR EACH ROW BEGIN
    DECLARE levels_gained INT;
    IF NEW.level > OLD.level THEN
        SET levels_gained = NEW.level - OLD.level;
        INSERT INTO player_stat_points (player_id, unspent_points)
        VALUES (NEW.id, levels_gained * 10)
        ON DUPLICATE KEY UPDATE
            unspent_points = unspent_points + (levels_gained * 10);
    END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `trg_update_skill_points_on_level` AFTER UPDATE ON `players` FOR EACH ROW BEGIN
    IF NEW.level > OLD.level THEN
        UPDATE player_skill_points
        SET total_points_earned = (NEW.level * 3) + bonus_points,
            points_available = (NEW.level * 3) + bonus_points - points_spent
        WHERE player_id = NEW.id;
    END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;

--
-- Table structure for table `pvp_settings`
--

DROP TABLE IF EXISTS `pvp_settings`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `pvp_settings` (
  `id` tinyint unsigned NOT NULL DEFAULT '1',
  `open_world_pvp` tinyint(1) NOT NULL DEFAULT '0' COMMENT '1 = qualquer jogador ataca qualquer jogador fora do duelo',
  `pvp_damage_mult` float NOT NULL DEFAULT '0.7' COMMENT 'Multiplicador global de dano PvP',
  `duel_request_distance` float NOT NULL DEFAULT '1500' COMMENT 'Distância máxima (uu) para desafiar',
  `duel_request_timeout_sec` smallint unsigned NOT NULL DEFAULT '30',
  `duel_radius` float NOT NULL DEFAULT '3000' COMMENT 'Raio (uu) da área do duelo a partir da bandeira',
  `duel_countdown_sec` tinyint unsigned NOT NULL DEFAULT '3',
  `duel_max_duration_sec` smallint unsigned NOT NULL DEFAULT '180' COMMENT 'Tempo esgotado = empate',
  `duel_out_of_bounds_sec` tinyint unsigned NOT NULL DEFAULT '5' COMMENT 'Tempo fora da área até perder por fuga',
  `duel_restore_on_end` tinyint(1) NOT NULL DEFAULT '0' COMMENT '1 = HP/MP cheios para os dois no fim',
  `duel_flag_mesh_path` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'Soft path do StaticMesh da bandeira',
  `duel_flag_vfx_path` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT 'Soft path do Niagara da bandeira/área',
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `quest_accept_grants`
--

DROP TABLE IF EXISTS `quest_accept_grants`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `quest_accept_grants` (
  `grant_id` int unsigned NOT NULL AUTO_INCREMENT,
  `quest_id` int unsigned NOT NULL,
  `item_template_id` int NOT NULL,
  `quantity` int NOT NULL DEFAULT '1',
  `sort_order` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`grant_id`),
  KEY `idx_quest_accept_grants_quest` (`quest_id`),
  CONSTRAINT `fk_quest_accept_grants_quest` FOREIGN KEY (`quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `quest_objectives`
--

DROP TABLE IF EXISTS `quest_objectives`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `quest_objectives` (
  `objective_id` int unsigned NOT NULL AUTO_INCREMENT,
  `quest_id` int unsigned NOT NULL,
  `sort_order` int NOT NULL DEFAULT '0',
  `objective_type` enum('talk','kill','collect','deliver','reach_area','use_item_at','kill_any','use_skill','use_consumable','earn_gold','reach_level','craft_item','refine_item','complete_dungeon') COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `params_json` json NOT NULL,
  PRIMARY KEY (`objective_id`),
  KEY `idx_quest_objectives_quest` (`quest_id`),
  CONSTRAINT `fk_quest_objectives_quest` FOREIGN KEY (`quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `quest_reward_choices`
--

DROP TABLE IF EXISTS `quest_reward_choices`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `quest_reward_choices` (
  `choice_id` int unsigned NOT NULL AUTO_INCREMENT,
  `quest_id` int unsigned NOT NULL,
  `choice_group_id` int unsigned NOT NULL DEFAULT '1',
  `label` varchar(120) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `reward_type` enum('gold','experience','item','skill_points','stat_points','companion','guild_xp') COLLATE utf8mb4_unicode_ci NOT NULL,
  `amount` int NOT NULL DEFAULT '0',
  `item_template_id` int DEFAULT NULL,
  `quantity` int NOT NULL DEFAULT '1',
  `sort_order` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`choice_id`),
  KEY `idx_quest_reward_choices_quest` (`quest_id`),
  CONSTRAINT `fk_quest_reward_choices_quest` FOREIGN KEY (`quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `quest_rewards`
--

DROP TABLE IF EXISTS `quest_rewards`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `quest_rewards` (
  `reward_id` int unsigned NOT NULL AUTO_INCREMENT,
  `quest_id` int unsigned NOT NULL,
  `reward_type` enum('gold','experience','item','skill_points','stat_points','companion','guild_xp') COLLATE utf8mb4_unicode_ci NOT NULL,
  `amount` int NOT NULL DEFAULT '0',
  `item_template_id` int DEFAULT NULL,
  `quantity` int NOT NULL DEFAULT '1',
  `choice_group_id` int unsigned DEFAULT NULL,
  `sort_order` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`reward_id`),
  KEY `idx_quest_rewards_quest` (`quest_id`),
  CONSTRAINT `fk_quest_rewards_quest` FOREIGN KEY (`quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `quest_start_requirements`
--

DROP TABLE IF EXISTS `quest_start_requirements`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `quest_start_requirements` (
  `requirement_id` int unsigned NOT NULL AUTO_INCREMENT,
  `quest_id` int unsigned NOT NULL,
  `item_template_id` int NOT NULL,
  `quantity` int NOT NULL DEFAULT '1',
  `sort_order` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`requirement_id`),
  KEY `idx_quest_start_requirements_quest` (`quest_id`),
  CONSTRAINT `fk_quest_start_requirements_quest` FOREIGN KEY (`quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `quests`
--

DROP TABLE IF EXISTS `quests`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `quests` (
  `quest_id` int unsigned NOT NULL AUTO_INCREMENT,
  `quest_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `title` varchar(120) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` text COLLATE utf8mb4_unicode_ci,
  `offer_text` text COLLATE utf8mb4_unicode_ci,
  `turn_in_text` text COLLATE utf8mb4_unicode_ci,
  `min_level` int unsigned NOT NULL DEFAULT '1',
  `max_level` int unsigned NOT NULL DEFAULT '0' COMMENT '0 = sem limite',
  `class_ids` json DEFAULT NULL COMMENT '[class_id,...]; NULL/vazio = todas as classes',
  `quest_category` enum('main','side','daily','event') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'side' COMMENT 'Agrupamento no diário',
  `time_limit_minutes` int unsigned NOT NULL DEFAULT '0' COMMENT '0 = sem limite; estourou = failed',
  `prerequisite_quest_id` int unsigned DEFAULT NULL,
  `repeatable` tinyint(1) NOT NULL DEFAULT '0',
  `repeat_type` enum('none','always','daily','weekly') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'none' COMMENT 'none=uma vez; always=repete na hora; daily=1x por dia; weekly=1x por semana',
  `turn_in_npc_template_id` bigint unsigned DEFAULT NULL,
  `is_active` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`quest_id`),
  UNIQUE KEY `uk_quests_key` (`quest_key`),
  KEY `idx_quests_prereq` (`prerequisite_quest_id`),
  CONSTRAINT `fk_quests_prereq` FOREIGN KEY (`prerequisite_quest_id`) REFERENCES `quests` (`quest_id`) ON DELETE SET NULL ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `refinement_config`
--

DROP TABLE IF EXISTS `refinement_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `refinement_config` (
  `refinement_level` tinyint unsigned NOT NULL COMMENT 'Nível de refinação atual (+0 a +12)',
  `success_rate` float NOT NULL COMMENT 'Taxa de sucesso (0.0 a 1.0)',
  `required_item_id` int NOT NULL COMMENT 'ID do item de refinação necessário',
  `required_item_quantity` int NOT NULL DEFAULT '1' COMMENT 'Quantidade do item necessária',
  `stat_bonus_multiplier` float NOT NULL COMMENT 'Multiplicador de stats (ex: 1.05 = +5%, 1.10 = +10%)',
  `slot_vfx_json` json DEFAULT NULL COMMENT 'Niagara por slot visual no nivel de refine (main_hand, off_hand, head, chest, hands, legs, feet)',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`refinement_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `schema_version`
--

DROP TABLE IF EXISTS `schema_version`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `schema_version` (
  `version` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL,
  `applied_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`version`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_effects`
--

DROP TABLE IF EXISTS `skill_effects`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_effects` (
  `effect_id` int unsigned NOT NULL AUTO_INCREMENT,
  `skill_id` int unsigned NOT NULL,
  `effect_order` tinyint unsigned NOT NULL DEFAULT '1',
  `effect_type` enum('DAMAGE','HEAL','SHIELD','BUFF_STAT','DEBUFF_STAT','DOT','HOT','CLEANSE','DISPEL','STUN','SILENCE','SLOW','ROOT','KNOCKBACK','TAUNT','STEALTH','INVULNERABLE','LIFESTEAL','MANASTEAL','SUMMON','TELEPORT','EXECUTE','REFLECT','COOLDOWN_RESET','RESOURCE_RESTORE','INTERRUPT') COLLATE utf8mb4_unicode_ci NOT NULL,
  `target_stat` varchar(50) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `value_flat` int NOT NULL DEFAULT '0',
  `value_percent` smallint NOT NULL DEFAULT '0',
  `duration_ms` int unsigned NOT NULL DEFAULT '0',
  `tick_interval_ms` int unsigned NOT NULL DEFAULT '1000',
  `chance_percent` tinyint unsigned NOT NULL DEFAULT '100',
  `conditions_json` json DEFAULT NULL,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`effect_id`),
  KEY `idx_skill_effects` (`skill_id`,`effect_order`),
  CONSTRAINT `fk_effects_skill` FOREIGN KEY (`skill_id`) REFERENCES `skills` (`skill_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_elements`
--

DROP TABLE IF EXISTS `skill_elements`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_elements` (
  `element_id` tinyint unsigned NOT NULL AUTO_INCREMENT,
  `element_name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL,
  `element_key` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL,
  `color_hex` varchar(7) COLLATE utf8mb4_unicode_ci DEFAULT '#FFFFFF',
  `description` text COLLATE utf8mb4_unicode_ci,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`element_id`),
  UNIQUE KEY `uk_element_key` (`element_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_points_per_level`
--

DROP TABLE IF EXISTS `skill_points_per_level`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_points_per_level` (
  `level` tinyint unsigned NOT NULL,
  `points_granted` tinyint unsigned NOT NULL DEFAULT '3',
  `cumulative_points` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_rank_scaling`
--

DROP TABLE IF EXISTS `skill_rank_scaling`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_rank_scaling` (
  `scaling_id` int unsigned NOT NULL AUTO_INCREMENT,
  `skill_id` int unsigned NOT NULL,
  `rank` tinyint unsigned NOT NULL,
  `power_coef_bonus` smallint NOT NULL DEFAULT '0',
  `resource_cost_bonus` smallint NOT NULL DEFAULT '0',
  `cooldown_reduction_ms` int NOT NULL DEFAULT '0',
  `duration_bonus_ms` int NOT NULL DEFAULT '0',
  `extra_effects_json` json DEFAULT NULL,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`scaling_id`),
  UNIQUE KEY `uk_skill_rank` (`skill_id`,`rank`),
  CONSTRAINT `fk_rank_skill` FOREIGN KEY (`skill_id`) REFERENCES `skills` (`skill_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_rank_scaling_backup_v1`
--

DROP TABLE IF EXISTS `skill_rank_scaling_backup_v1`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_rank_scaling_backup_v1` (
  `scaling_id` int unsigned NOT NULL DEFAULT '0',
  `skill_id` int unsigned NOT NULL,
  `rank` tinyint unsigned NOT NULL,
  `extra_effects_json` json DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_scaling_stats`
--

DROP TABLE IF EXISTS `skill_scaling_stats`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_scaling_stats` (
  `scaling_id` tinyint unsigned NOT NULL AUTO_INCREMENT,
  `scaling_name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL,
  `scaling_key` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` text COLLATE utf8mb4_unicode_ci,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`scaling_id`),
  UNIQUE KEY `uk_scaling_key` (`scaling_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_targets`
--

DROP TABLE IF EXISTS `skill_targets`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_targets` (
  `target_id` tinyint unsigned NOT NULL AUTO_INCREMENT,
  `target_name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL,
  `target_key` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` text COLLATE utf8mb4_unicode_ci,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`target_id`),
  UNIQUE KEY `uk_target_key` (`target_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skill_types`
--

DROP TABLE IF EXISTS `skill_types`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skill_types` (
  `type_id` tinyint unsigned NOT NULL AUTO_INCREMENT,
  `type_name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL,
  `type_key` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` text COLLATE utf8mb4_unicode_ci,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`type_id`),
  UNIQUE KEY `uk_type_key` (`type_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skills`
--

DROP TABLE IF EXISTS `skills`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skills` (
  `skill_id` int unsigned NOT NULL AUTO_INCREMENT,
  `skill_key` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL,
  `skill_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `class_id` bigint unsigned NOT NULL,
  `skill_order` tinyint unsigned NOT NULL DEFAULT '1',
  `required_level` tinyint unsigned NOT NULL DEFAULT '1',
  `skill_cost` tinyint unsigned NOT NULL DEFAULT '1',
  `rank_cost_step` tinyint unsigned NOT NULL DEFAULT '1' COMMENT 'Pontos extras por rank: custo(N) = skill_cost + step ├ù (N ÔêÆ 1)',
  `rank_level_step` tinyint unsigned NOT NULL DEFAULT '4' COMMENT 'N├¡veis extras por rank: n├¡vel(N) = required_level + step ├ù (N ÔêÆ 1)',
  `max_rank` tinyint unsigned NOT NULL DEFAULT '5',
  `rank_growth_percent` decimal(5,2) DEFAULT NULL COMMENT '% de crescimento por rank; NULL = padr├úo por tipo de efeito; 0 = n├úo escala',
  `type_id` tinyint unsigned NOT NULL,
  `target_id` tinyint unsigned NOT NULL,
  `element_id` tinyint unsigned NOT NULL DEFAULT '1',
  `scaling_stat_id` tinyint unsigned NOT NULL DEFAULT '1',
  `str_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `dex_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `vit_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `int_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `lck_scaling` tinyint unsigned NOT NULL DEFAULT '0',
  `power_coef` smallint unsigned NOT NULL DEFAULT '100',
  `secondary_coef` smallint unsigned NOT NULL DEFAULT '0',
  `resource_type` enum('MANA','HEALTH','STAMINA','NONE') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'MANA',
  `resource_cost` smallint unsigned NOT NULL DEFAULT '0',
  `resource_cost_percent` tinyint unsigned NOT NULL DEFAULT '0',
  `cooldown_ms` int unsigned NOT NULL DEFAULT '0',
  `cast_time_ms` int unsigned NOT NULL DEFAULT '0',
  `duration_ms` int unsigned NOT NULL DEFAULT '0',
  `range_min` smallint unsigned NOT NULL DEFAULT '0',
  `range_max` smallint unsigned NOT NULL DEFAULT '100',
  `area_radius` smallint unsigned NOT NULL DEFAULT '0',
  `is_stackable` tinyint(1) NOT NULL DEFAULT '0',
  `max_stacks` tinyint unsigned NOT NULL DEFAULT '1',
  `can_crit` tinyint(1) NOT NULL DEFAULT '1',
  `ignores_defense` tinyint(1) NOT NULL DEFAULT '0',
  `is_interrupt` tinyint(1) NOT NULL DEFAULT '0',
  `requires_target` tinyint(1) NOT NULL DEFAULT '1',
  `can_move_while_casting` tinyint(1) NOT NULL DEFAULT '0',
  `include_caster` tinyint(1) NOT NULL DEFAULT '0',
  `threat_modifier` smallint NOT NULL DEFAULT '100',
  `pvp_modifier` tinyint unsigned NOT NULL DEFAULT '100',
  `icon_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `vfx_key` varchar(100) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `sfx_key` varchar(100) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `cast_anim_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `hit_vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `buff_vfx_path` varchar(512) COLLATE utf8mb4_unicode_ci DEFAULT NULL COMMENT 'Niagara loop no corpo enquanto o buff estiver ativo',
  `sfx_path` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `hit_window_ms` int unsigned NOT NULL DEFAULT '300',
  `damage_type` enum('PHYSICAL','MAGIC','TRUE') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'PHYSICAL',
  `description` text COLLATE utf8mb4_unicode_ci,
  `tooltip_template` text COLLATE utf8mb4_unicode_ci,
  `server_tags` json DEFAULT NULL,
  `effects_json` json DEFAULT NULL,
  `is_enabled` tinyint(1) NOT NULL DEFAULT '1',
  `is_basic_attack` tinyint(1) NOT NULL DEFAULT '0',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`skill_id`),
  UNIQUE KEY `uk_skill_key` (`skill_key`),
  KEY `idx_class_id` (`class_id`),
  KEY `idx_type_id` (`type_id`),
  KEY `idx_required_level` (`required_level`),
  KEY `idx_class_order` (`class_id`,`skill_order`),
  KEY `fk_skills_target` (`target_id`),
  KEY `fk_skills_element` (`element_id`),
  KEY `fk_skills_scaling` (`scaling_stat_id`),
  KEY `idx_class_basic` (`class_id`,`is_basic_attack`),
  CONSTRAINT `fk_skills_class` FOREIGN KEY (`class_id`) REFERENCES `classes` (`class_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_skills_element` FOREIGN KEY (`element_id`) REFERENCES `skill_elements` (`element_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_skills_scaling` FOREIGN KEY (`scaling_stat_id`) REFERENCES `skill_scaling_stats` (`scaling_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_skills_target` FOREIGN KEY (`target_id`) REFERENCES `skill_targets` (`target_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_skills_type` FOREIGN KEY (`type_id`) REFERENCES `skill_types` (`type_id`) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skills_dados_backup_v1`
--

DROP TABLE IF EXISTS `skills_dados_backup_v1`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skills_dados_backup_v1` (
  `skill_id` int unsigned NOT NULL DEFAULT '0',
  `power_coef` smallint unsigned NOT NULL DEFAULT '100',
  `duration_ms` int unsigned NOT NULL DEFAULT '0',
  `effects_json` json DEFAULT NULL,
  `description` text COLLATE utf8mb4_unicode_ci
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `skills_desc_backup`
--

DROP TABLE IF EXISTS `skills_desc_backup`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `skills_desc_backup` (
  `skill_id` int unsigned NOT NULL DEFAULT '0',
  `description` text COLLATE utf8mb4_unicode_ci,
  `tooltip_template` text COLLATE utf8mb4_unicode_ci
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `spawn_points`
--

DROP TABLE IF EXISTS `spawn_points`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `spawn_points` (
  `spawn_id` int unsigned NOT NULL AUTO_INCREMENT,
  `spawn_key` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL,
  `zone_id` int unsigned NOT NULL DEFAULT '1',
  `pos_x` float NOT NULL,
  `pos_y` float NOT NULL,
  `pos_z` float NOT NULL,
  `yaw` float NOT NULL DEFAULT '0',
  `is_default` tinyint(1) NOT NULL DEFAULT '0',
  `display_name` varchar(128) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  PRIMARY KEY (`spawn_id`),
  UNIQUE KEY `uk_zone_key` (`zone_id`,`spawn_key`),
  KEY `idx_zone_default` (`zone_id`,`is_default`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `titles`
--

DROP TABLE IF EXISTS `titles`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `titles` (
  `title_id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `title_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `title_description` text COLLATE utf8mb4_unicode_ci,
  `title_status` varchar(50) COLLATE utf8mb4_unicode_ci DEFAULT 'common',
  `bonus_strength` int DEFAULT '0',
  `bonus_dexterity` int DEFAULT '0',
  `bonus_intelligence` int DEFAULT '0',
  `bonus_vitality` int DEFAULT '0',
  `bonus_luck` int DEFAULT '0',
  `bonus_health` int DEFAULT '0',
  `bonus_mana` int DEFAULT '0',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`title_id`),
  UNIQUE KEY `title_name` (`title_name`),
  KEY `idx_title_name` (`title_name`),
  KEY `idx_title_status` (`title_status`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `trade_items`
--

DROP TABLE IF EXISTS `trade_items`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `trade_items` (
  `trade_item_id` int unsigned NOT NULL AUTO_INCREMENT,
  `trade_session_id` int unsigned NOT NULL,
  `player_id` bigint unsigned NOT NULL COMMENT 'Jogador que está oferecendo',
  `inventory_id` int NOT NULL COMMENT 'Item do inventário',
  `quantity` int unsigned NOT NULL DEFAULT '1',
  `added_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`trade_item_id`),
  KEY `idx_trade_session` (`trade_session_id`),
  KEY `idx_player` (`player_id`),
  KEY `inventory_id` (`inventory_id`),
  CONSTRAINT `trade_items_ibfk_1` FOREIGN KEY (`trade_session_id`) REFERENCES `trade_sessions` (`trade_session_id`) ON DELETE CASCADE,
  CONSTRAINT `trade_items_ibfk_2` FOREIGN KEY (`inventory_id`) REFERENCES `player_inventory` (`inventory_id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `trade_requests`
--

DROP TABLE IF EXISTS `trade_requests`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `trade_requests` (
  `request_id` int unsigned NOT NULL AUTO_INCREMENT,
  `trade_session_id` int unsigned DEFAULT NULL COMMENT 'ID da sessão de troca (NULL = pendente)',
  `from_player_id` bigint unsigned NOT NULL,
  `to_player_id` bigint unsigned NOT NULL,
  `status` enum('pending','accepted','declined','expired','cancelled') COLLATE utf8mb4_unicode_ci DEFAULT 'pending',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `responded_at` timestamp NULL DEFAULT NULL,
  `expires_at` timestamp NULL DEFAULT NULL COMMENT 'Solicitação expira após 2 minutos',
  PRIMARY KEY (`request_id`),
  KEY `idx_from_player` (`from_player_id`),
  KEY `idx_to_player` (`to_player_id`),
  KEY `idx_trade_session` (`trade_session_id`),
  KEY `idx_status` (`status`),
  CONSTRAINT `trade_requests_ibfk_1` FOREIGN KEY (`from_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `trade_requests_ibfk_2` FOREIGN KEY (`to_player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `trade_sessions`
--

DROP TABLE IF EXISTS `trade_sessions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `trade_sessions` (
  `trade_session_id` int unsigned NOT NULL AUTO_INCREMENT,
  `player1_id` bigint unsigned NOT NULL,
  `player2_id` bigint unsigned NOT NULL,
  `player1_ready` tinyint(1) DEFAULT '0',
  `player2_ready` tinyint(1) DEFAULT '0',
  `status` enum('active','completed','cancelled') COLLATE utf8mb4_unicode_ci DEFAULT 'active',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `completed_at` timestamp NULL DEFAULT NULL,
  `player1_gold_offer` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'Gold que player1 oferece na troca',
  `player2_gold_offer` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'Gold que player2 oferece na troca',
  PRIMARY KEY (`trade_session_id`),
  KEY `idx_player1` (`player1_id`),
  KEY `idx_player2` (`player2_id`),
  KEY `idx_status` (`status`),
  CONSTRAINT `trade_sessions_ibfk_1` FOREIGN KEY (`player1_id`) REFERENCES `players` (`id`) ON DELETE CASCADE,
  CONSTRAINT `trade_sessions_ibfk_2` FOREIGN KEY (`player2_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping events for database 'umbra_eternum'
--

--
-- Dumping routines for database 'umbra_eternum'
--
/*!50003 DROP PROCEDURE IF EXISTS `ApplyGuildSchemaHardening` */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
CREATE DEFINER=`root`@`localhost` PROCEDURE `ApplyGuildSchemaHardening`()
BEGIN
    -- ------------------------------------------------------------------------
    -- 1) guilds.guild_tag UNIQUE
    -- ------------------------------------------------------------------------
    IF EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guilds'
          AND COLUMN_NAME = 'guild_tag'
    ) AND NOT EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.STATISTICS
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guilds'
          AND INDEX_NAME = 'ux_guild_tag'
    ) THEN
        SET @sql = 'ALTER TABLE guilds ADD UNIQUE KEY ux_guild_tag (guild_tag)';
        PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
    END IF;

    -- ------------------------------------------------------------------------
    -- 2) remover indice redundante idx_guild_name
    -- ------------------------------------------------------------------------
    IF EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.STATISTICS
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guilds'
          AND INDEX_NAME = 'idx_guild_name'
    ) THEN
        SET @sql = 'ALTER TABLE guilds DROP INDEX idx_guild_name';
        PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
    END IF;

    -- ------------------------------------------------------------------------
    -- 3) guild_invites.status NOT NULL DEFAULT 'pending'
    -- ------------------------------------------------------------------------
    IF EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guild_invites'
          AND COLUMN_NAME = 'status'
    ) THEN
        SET @sql = "ALTER TABLE guild_invites MODIFY status ENUM('pending','accepted','declined','expired','cancelled') NOT NULL DEFAULT 'pending'";
        PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
    END IF;

    -- ------------------------------------------------------------------------
    -- 4) anti-duplicidade de convite pendente
    --    coluna gerada pending_invited_player_id + unique (guild_id, pending_invited_player_id)
    -- ------------------------------------------------------------------------
    IF EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.TABLES
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guild_invites'
    ) AND NOT EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guild_invites'
          AND COLUMN_NAME = 'pending_invited_player_id'
    ) THEN
        SET @sql = "ALTER TABLE guild_invites ADD COLUMN pending_invited_player_id BIGINT UNSIGNED GENERATED ALWAYS AS (CASE WHEN status = 'pending' THEN invited_player_id ELSE NULL END) STORED";
        PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
    END IF;

    IF EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guild_invites'
          AND COLUMN_NAME = 'pending_invited_player_id'
    ) AND NOT EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.STATISTICS
        WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'guild_invites'
          AND INDEX_NAME = 'ux_guild_pending_invite'
    ) THEN
        SET @sql = 'CREATE UNIQUE INDEX ux_guild_pending_invite ON guild_invites (guild_id, pending_invited_player_id)';
        PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
    END IF;
END ;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 DROP PROCEDURE IF EXISTS `calculate_skill_points` */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
CREATE DEFINER=`root`@`localhost` PROCEDURE `calculate_skill_points`(IN p_player_id BIGINT UNSIGNED)
BEGIN
    DECLARE v_level INT;
    DECLARE v_total_points INT;
    DECLARE v_spent_points INT;
    
    -- Obter nível do jogador
    SELECT `level` INTO v_level FROM `players` WHERE `id` = p_player_id;
    
    -- Calcular pontos totais baseado no nível
    SELECT COALESCE(cumulative_points, 0) INTO v_total_points 
    FROM `skill_points_per_level` 
    WHERE `level` = v_level;
    
    -- Calcular pontos gastos
    SELECT COALESCE(SUM(s.skill_cost * ps.current_rank), 0) INTO v_spent_points
    FROM `player_skills` ps
    JOIN `skills` s ON ps.skill_id = s.skill_id
    WHERE ps.player_id = p_player_id;
    
    -- Atualizar ou inserir registro
    INSERT INTO `player_skill_points` (`player_id`, `total_points_earned`, `points_spent`, `points_available`)
    VALUES (p_player_id, v_total_points, v_spent_points, v_total_points - v_spent_points)
    ON DUPLICATE KEY UPDATE
        total_points_earned = v_total_points,
        points_spent = v_spent_points,
        points_available = v_total_points - v_spent_points;
END ;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 DROP PROCEDURE IF EXISTS `CleanExpiredSocialRequests` */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
CREATE DEFINER=`root`@`localhost` PROCEDURE `CleanExpiredSocialRequests`()
BEGIN
    -- Limpar convites de grupo expirados
    UPDATE party_invites 
    SET status = 'expired' 
    WHERE status = 'pending' 
      AND expires_at IS NOT NULL 
      AND expires_at < NOW();
    
    -- Limpar solicitações de troca expiradas
    UPDATE trade_requests 
    SET status = 'expired' 
    WHERE status = 'pending' 
      AND expires_at IS NOT NULL 
      AND expires_at < NOW();
    
    -- Limpar solicitações de amizade expiradas
    UPDATE friend_requests 
    SET status = 'expired' 
    WHERE status = 'pending' 
      AND expires_at IS NOT NULL 
      AND expires_at < NOW();
    
    -- Limpar desafios de duelo expirados
    UPDATE duel_requests 
    SET status = 'expired' 
    WHERE status = 'pending' 
      AND expires_at IS NOT NULL 
      AND expires_at < NOW();
END ;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 DROP PROCEDURE IF EXISTS `cleanup_expired_buffs` */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
CREATE DEFINER=`root`@`localhost` PROCEDURE `cleanup_expired_buffs`()
BEGIN
    DELETE FROM `active_buffs` WHERE `expires_at` < NOW(3) AND `is_permanent` = 0;
END ;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 DROP PROCEDURE IF EXISTS `cleanup_expired_cooldowns` */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
CREATE DEFINER=`root`@`localhost` PROCEDURE `cleanup_expired_cooldowns`()
BEGIN
    DELETE FROM `player_cooldowns` WHERE `expires_at` < NOW(3);
END ;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 DROP PROCEDURE IF EXISTS `cleanup_expired_dots` */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
CREATE DEFINER=`root`@`localhost` PROCEDURE `cleanup_expired_dots`()
BEGIN
    DELETE FROM `active_dots` WHERE `expires_at` < NOW(3);
END ;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 DROP PROCEDURE IF EXISTS `sp_guild_missions_ensure` */;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
CREATE DEFINER=`root`@`localhost` PROCEDURE `sp_guild_missions_ensure`(IN p_guild_id BIGINT UNSIGNED)
BEGIN
  DECLARE v_level INT DEFAULT 1;
  DECLARE v_day DATE;
  DECLARE v_week DATE;
  DECLARE v_have INT DEFAULT 0;

  START TRANSACTION;
  SELECT guild_level INTO v_level FROM guilds WHERE guild_id = p_guild_id FOR UPDATE;
  SET v_day = CURDATE();
  SET v_week = DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY);

  SELECT COUNT(*) INTO v_have FROM guild_missions
   WHERE guild_id = p_guild_id AND period = 'daily' AND period_key = v_day;
  IF v_have = 0 THEN
    INSERT IGNORE INTO guild_missions (guild_id, mission_id, period, period_key, progress, required_total, status)
    SELECT p_guild_id, t.mission_id, 'daily', v_day, 0, t.required_total, 'active'
      FROM guild_mission_templates t
     WHERE t.is_active = 1 AND t.period = 'daily' AND t.min_guild_level <= IFNULL(v_level, 1)
     ORDER BY -LOG(1 - RAND()) / GREATEST(1, t.weight)
     LIMIT 3;
  END IF;

  SELECT COUNT(*) INTO v_have FROM guild_missions
   WHERE guild_id = p_guild_id AND period = 'weekly' AND period_key = v_week;
  IF v_have = 0 THEN
    INSERT IGNORE INTO guild_missions (guild_id, mission_id, period, period_key, progress, required_total, status)
    SELECT p_guild_id, t.mission_id, 'weekly', v_week, 0, t.required_total, 'active'
      FROM guild_mission_templates t
     WHERE t.is_active = 1 AND t.period = 'weekly' AND t.min_guild_level <= IFNULL(v_level, 1)
     ORDER BY -LOG(1 - RAND()) / GREATEST(1, t.weight)
     LIMIT 2;
  END IF;
  COMMIT;
END ;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed
