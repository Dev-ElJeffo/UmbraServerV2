-- seed_item_sets_level50.sql — conjuntos nível 50: peças e bônus (2/4/6 na armadura, 2/4/5 nos acessórios).
-- GERADO por scripts_main/gen_seed_level50_sets.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Por classe: 4 conjuntos de armadura (5 peças + a arma do tema), 4 de acessórios (5 peças) e 4 de arma
-- (1 peça: o efeito próprio de cada arma). Total: 6 x 12 = 72 conjuntos.
-- Idempotente: os BÔNUS só são criados junto com o conjunto. Rodar de novo completa peças que faltem e
-- NÃO desfaz o que foi mudado no Manager. Para voltar ao padrão, apague o conjunto em item_sets e rode.
-- Requer: add_item_sets.sql, seed_level50_class_sets.sql e seed_level50_class_weapons.sql.
SET NAMES utf8mb4;
START TRANSACTION;

-- ============================== Barbarian (Bárbaro) ==============================

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_barbarian_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_barbarian_armor', 'Fúria (Bárbaro)', 1, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_barbarian_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_barbarian_armadura]%' OR item_description LIKE '%[conjunto:offense_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"critical": 60}' AS JSON), NULL, '+60 de crítico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 6}' AS JSON), '+6% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de explodir e causar 120% do ataque físico em área (recarga 6 s)', 'ON_HIT', 12, 6000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 120, 350, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_barbarian_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_barbarian_accessory', 'Joias: Fúria (Bárbaro)', 1, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_barbarian_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_barbarian_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"double_attack_rate": 50}' AS JSON), NULL, '+50 de ataque duplo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 4}' AS JSON), '+4% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao causar crítico, 20% de chance de ganhar +15% de ataque físico por 5 s (recarga 15 s)', 'ON_CRIT', 20, 15000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'attack', 0, 15, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire.NS_Free_Spells_Buff_Fire', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_barbarian_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_barbarian_weapon', 'Machado Carrasco', 1, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_barbarian_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de abrir um sangramento: 18% do ataque por segundo durante 5 s (recarga 8 s)', 'ON_HIT', 15, 8000, 35, 'DOT', 'TARGET', 'ANY', NULL, 0, 18, 0, 5000, 1000, 1, '/Game/VFX/Barbarian/NS_Barb_BleedSlash.NS_Barb_BleedSlash', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_barbarian_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_barbarian_armor', 'Bastião (Bárbaro)', 1, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_barbarian_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_barbarian_armadura]%' OR item_description LIKE '%[conjunto:defense_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"health_bonus": 6}' AS JSON), '+6% de vida máxima', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"damage_reduction_percent": 5, "root_resist": 15, "silence_resist": 15, "slow_resist": 15, "stun_resist": 15}' AS JSON), NULL, '+15% de resistência a todo controle e 5% menos dano recebido', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao ser atingido, 10% de chance de atordoar o atacante por 1 s (recarga 20 s)', 'ON_HIT_TAKEN', 10, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_barbarian_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_barbarian_accessory', 'Joias: Bastião (Bárbaro)', 1, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_barbarian_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_barbarian_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"defense": 8, "magic_defense": 8}' AS JSON), '+8% das duas defesas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"healing_bonus": 10}' AS JSON), NULL, '+10% nas curas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Com menos de 35% de vida, ganha um escudo de 15% da vida máxima por 8 s (recarga 60 s)', 'ON_LOW_HEALTH', 100, 60000, 35, 'SHIELD', 'SELF', 'ANY', NULL, 0, 15, 0, 8000, 1000, 1, '/Game/sA_Megapack_v1/sA_PickupSet_1/Fx/NiagaraSystems/NS_Shield.NS_Shield', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_barbarian_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_barbarian_weapon', 'Machado da Muralha', 1, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_barbarian_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 12% de chance de ganhar um escudo de 8% da vida máxima por 6 s (recarga 20 s)', 'ON_HIT', 12, 20000, 35, 'SHIELD', 'SELF', 'ANY', NULL, 0, 8, 0, 6000, 1000, 1, '/Game/VFX/Barbarian/NS_Barb_SelfHeal.NS_Barb_SelfHeal', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_barbarian_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_barbarian_armor', 'Gladiador (Bárbaro)', 1, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_barbarian_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_barbarian_armadura]%' OR item_description LIKE '%[conjunto:pvp_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_resist": 10, "silence_resist": 10, "slow_resist": 10, "stun_resist": 10}' AS JSON), NULL, '+10% de resistência a todo controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pvp_defense": 8}' AS JSON), NULL, '8% menos dano recebido de jogadores', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 8% de chance de atordoar o alvo por 1,2 s (recarga 20 s)', 'ON_HIT', 8, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1200, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_barbarian_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_barbarian_accessory', 'Joias: Gladiador (Bárbaro)', 1, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_barbarian_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_barbarian_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_chance": 5, "silence_chance": 5, "slow_chance": 5, "stun_chance": 5}' AS JSON), NULL, '+5% de chance de causar controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"ignore_dodge": 10}' AS JSON), NULL, 'Ignora 10% da esquiva do alvo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao sofrer controle, 35% de chance de se livrar dele na hora (recarga 30 s)', 'ON_CC_TAKEN', 35, 30000, 35, 'CLEANSE', 'SELF', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air.NS_Free_Spells_Buff_Air', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_barbarian_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_barbarian_weapon', 'Machado do Duelista', 1, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_barbarian_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de deixar o alvo 30% mais lento por 3 s (recarga 10 s)', 'ON_HIT', 15, 10000, 35, 'SLOW', 'TARGET', 'ANY', NULL, 0, 30, 0, 3000, 1000, 1, '/Game/VFX/Barbarian/NS_Barb_HeavyImpact_Ground.NS_Barb_HeavyImpact_Ground', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_barbarian_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_barbarian_armor', 'Caçador (Bárbaro)', 1, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_barbarian_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_barbarian_armadura]%' OR item_description LIKE '%[conjunto:pve_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"accuracy": 60}' AS JSON), NULL, '+60 de precisão', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pve_damage": 15}' AS JSON), NULL, '+15% de dano contra monstros', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de envenenar os monstros em volta: 30% do ataque físico por segundo durante 4 s (recarga 10 s)', 'ON_HIT', 12, 10000, 35, 'DOT', 'AREA', 'NPC', NULL, 0, 30, 350, 4000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_barbarian_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_barbarian_accessory', 'Joias: Caçador (Bárbaro)', 1, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_barbarian_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_barbarian_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"lifesteal": 3}' AS JSON), NULL, '+3% de roubo de vida', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"all_resistance": 5}' AS JSON), NULL, '+5% de resistência a todos os elementos', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao acertar, 10% de chance de recuperar 4% da vida e da mana (recarga 12 s)', 'ON_HIT', 10, 12000, 35, 'RESTORE', 'SELF', 'ANY', NULL, 0, 4, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_barbarian_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_barbarian_weapon', 'Machado Rachador', 1, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_barbarian_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_barbarian_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de dar um golpe em área de 80% do ataque (recarga 7 s)', 'ON_HIT', 15, 7000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 80, 350, 0, 1000, 1, '/Game/VFX/Barbarian/NS_Barb_GroundSlam_Ground.NS_Barb_GroundSlam_Ground', 100 FROM DUAL WHERE @is_new = 1;

-- ============================== Templar (Templário) ==============================

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_templar_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_templar_armor', 'Fúria (Templário)', 2, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_templar_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_templar_armadura]%' OR item_description LIKE '%[conjunto:offense_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"critical": 60}' AS JSON), NULL, '+60 de crítico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 6}' AS JSON), '+6% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de explodir e causar 120% do ataque físico em área (recarga 6 s)', 'ON_HIT', 12, 6000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 120, 350, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_templar_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_templar_accessory', 'Joias: Fúria (Templário)', 2, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_templar_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_templar_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"double_attack_rate": 50}' AS JSON), NULL, '+50 de ataque duplo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 4}' AS JSON), '+4% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao causar crítico, 20% de chance de ganhar +15% de ataque físico por 5 s (recarga 15 s)', 'ON_CRIT', 20, 15000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'attack', 0, 15, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire.NS_Free_Spells_Buff_Fire', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_templar_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_templar_weapon', 'Espada do Juízo', 2, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_templar_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de dar um golpe sagrado de 90% do ataque (recarga 6 s)', 'ON_HIT', 15, 6000, 35, 'DAMAGE', 'TARGET', 'ANY', NULL, 0, 90, 0, 0, 1000, 4, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_templar_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_templar_armor', 'Bastião (Templário)', 2, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_templar_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_templar_armadura]%' OR item_description LIKE '%[conjunto:defense_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"health_bonus": 6}' AS JSON), '+6% de vida máxima', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"damage_reduction_percent": 5, "root_resist": 15, "silence_resist": 15, "slow_resist": 15, "stun_resist": 15}' AS JSON), NULL, '+15% de resistência a todo controle e 5% menos dano recebido', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao ser atingido, 10% de chance de atordoar o atacante por 1 s (recarga 20 s)', 'ON_HIT_TAKEN', 10, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_templar_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_templar_accessory', 'Joias: Bastião (Templário)', 2, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_templar_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_templar_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"defense": 8, "magic_defense": 8}' AS JSON), '+8% das duas defesas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"healing_bonus": 10}' AS JSON), NULL, '+10% nas curas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Com menos de 35% de vida, ganha um escudo de 15% da vida máxima por 8 s (recarga 60 s)', 'ON_LOW_HEALTH', 100, 60000, 35, 'SHIELD', 'SELF', 'ANY', NULL, 0, 15, 0, 8000, 1000, 1, '/Game/sA_Megapack_v1/sA_PickupSet_1/Fx/NiagaraSystems/NS_Shield.NS_Shield', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_templar_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_templar_weapon', 'Espada do Guardião', 2, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_templar_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 12% de chance de curar 5% da vida máxima (recarga 12 s)', 'ON_HIT', 12, 12000, 35, 'HEAL', 'SELF', 'ANY', NULL, 0, 5, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_templar_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_templar_armor', 'Gladiador (Templário)', 2, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_templar_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_templar_armadura]%' OR item_description LIKE '%[conjunto:pvp_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_resist": 10, "silence_resist": 10, "slow_resist": 10, "stun_resist": 10}' AS JSON), NULL, '+10% de resistência a todo controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pvp_defense": 8}' AS JSON), NULL, '8% menos dano recebido de jogadores', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 8% de chance de atordoar o alvo por 1,2 s (recarga 20 s)', 'ON_HIT', 8, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1200, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_templar_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_templar_accessory', 'Joias: Gladiador (Templário)', 2, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_templar_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_templar_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_chance": 5, "silence_chance": 5, "slow_chance": 5, "stun_chance": 5}' AS JSON), NULL, '+5% de chance de causar controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"ignore_dodge": 10}' AS JSON), NULL, 'Ignora 10% da esquiva do alvo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao sofrer controle, 35% de chance de se livrar dele na hora (recarga 30 s)', 'ON_CC_TAKEN', 35, 30000, 35, 'CLEANSE', 'SELF', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air.NS_Free_Spells_Buff_Air', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_templar_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_templar_weapon', 'Espada do Campeão', 2, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_templar_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 8% de chance de atordoar o alvo por 1 s (recarga 18 s)', 'ON_HIT', 8, 18000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_templar_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_templar_armor', 'Caçador (Templário)', 2, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_templar_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_templar_armadura]%' OR item_description LIKE '%[conjunto:pve_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"accuracy": 60}' AS JSON), NULL, '+60 de precisão', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pve_damage": 15}' AS JSON), NULL, '+15% de dano contra monstros', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de envenenar os monstros em volta: 30% do ataque físico por segundo durante 4 s (recarga 10 s)', 'ON_HIT', 12, 10000, 35, 'DOT', 'AREA', 'NPC', NULL, 0, 30, 350, 4000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_templar_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_templar_accessory', 'Joias: Caçador (Templário)', 2, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_templar_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_templar_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"lifesteal": 3}' AS JSON), NULL, '+3% de roubo de vida', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"all_resistance": 5}' AS JSON), NULL, '+5% de resistência a todos os elementos', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao acertar, 10% de chance de recuperar 4% da vida e da mana (recarga 12 s)', 'ON_HIT', 10, 12000, 35, 'RESTORE', 'SELF', 'ANY', NULL, 0, 4, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_templar_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_templar_weapon', 'Espada do Exorcista', 2, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_templar_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_templar_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de causar uma explosão sagrada de 80% do ataque em área (recarga 7 s)', 'ON_HIT', 15, 7000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 80, 350, 0, 1000, 4, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Circle.NS_Free_Spells_Circle', 100 FROM DUAL WHERE @is_new = 1;

-- ============================== DarkMage (Mago Sombrio) ==============================

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_darkmage_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_darkmage_armor', 'Fúria (Mago Sombrio)', 3, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_darkmage_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_darkmage_armadura]%' OR item_description LIKE '%[conjunto:offense_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"critical": 60}' AS JSON), NULL, '+60 de crítico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"magic_attack": 6}' AS JSON), '+6% de ataque mágico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de explodir e causar 120% do ataque mágico em área (recarga 6 s)', 'ON_HIT', 12, 6000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 120, 350, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_darkmage_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_darkmage_accessory', 'Joias: Fúria (Mago Sombrio)', 3, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_darkmage_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_darkmage_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"double_attack_rate": 50}' AS JSON), NULL, '+50 de ataque duplo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"magic_attack": 4}' AS JSON), '+4% de ataque mágico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao causar crítico, 20% de chance de ganhar +15% de ataque mágico por 5 s (recarga 15 s)', 'ON_CRIT', 20, 15000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'magic_attack', 0, 15, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire.NS_Free_Spells_Buff_Fire', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_darkmage_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_darkmage_weapon', 'Foice da Ruína', 3, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_darkmage_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de causar uma explosão sombria de 80% do ataque mágico em área (recarga 7 s)', 'ON_HIT', 15, 7000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 80, 300, 0, 1000, 2, '/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area2.NS_Free_Magic_Area2', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_darkmage_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_darkmage_armor', 'Bastião (Mago Sombrio)', 3, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_darkmage_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_darkmage_armadura]%' OR item_description LIKE '%[conjunto:defense_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"health_bonus": 6}' AS JSON), '+6% de vida máxima', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"damage_reduction_percent": 5, "root_resist": 15, "silence_resist": 15, "slow_resist": 15, "stun_resist": 15}' AS JSON), NULL, '+15% de resistência a todo controle e 5% menos dano recebido', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao ser atingido, 10% de chance de atordoar o atacante por 1 s (recarga 20 s)', 'ON_HIT_TAKEN', 10, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_darkmage_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_darkmage_accessory', 'Joias: Bastião (Mago Sombrio)', 3, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_darkmage_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_darkmage_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"defense": 8, "magic_defense": 8}' AS JSON), '+8% das duas defesas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"healing_bonus": 10}' AS JSON), NULL, '+10% nas curas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Com menos de 35% de vida, ganha um escudo de 15% da vida máxima por 8 s (recarga 60 s)', 'ON_LOW_HEALTH', 100, 60000, 35, 'SHIELD', 'SELF', 'ANY', NULL, 0, 15, 0, 8000, 1000, 1, '/Game/sA_Megapack_v1/sA_PickupSet_1/Fx/NiagaraSystems/NS_Shield.NS_Shield', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_darkmage_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_darkmage_weapon', 'Foice Sanguessuga', 3, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_darkmage_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 12% de chance de sugar vida e curar 5% da vida máxima (recarga 12 s)', 'ON_HIT', 12, 12000, 35, 'HEAL', 'SELF', 'ANY', NULL, 0, 5, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Soul.NS_Free_Spells_Buff_Soul', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_darkmage_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_darkmage_armor', 'Gladiador (Mago Sombrio)', 3, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_darkmage_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_darkmage_armadura]%' OR item_description LIKE '%[conjunto:pvp_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_resist": 10, "silence_resist": 10, "slow_resist": 10, "stun_resist": 10}' AS JSON), NULL, '+10% de resistência a todo controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pvp_defense": 8}' AS JSON), NULL, '8% menos dano recebido de jogadores', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 8% de chance de silenciar o alvo por 1,8 s (recarga 20 s)', 'ON_HIT', 8, 20000, 35, 'SILENCE', 'TARGET', 'ANY', NULL, 0, 0, 0, 1800, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Soul.NS_Free_Spells_Aura_Soul', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_darkmage_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_darkmage_accessory', 'Joias: Gladiador (Mago Sombrio)', 3, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_darkmage_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_darkmage_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_chance": 5, "silence_chance": 5, "slow_chance": 5, "stun_chance": 5}' AS JSON), NULL, '+5% de chance de causar controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"ignore_dodge": 10}' AS JSON), NULL, 'Ignora 10% da esquiva do alvo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao sofrer controle, 35% de chance de se livrar dele na hora (recarga 30 s)', 'ON_CC_TAKEN', 35, 30000, 35, 'CLEANSE', 'SELF', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air.NS_Free_Spells_Buff_Air', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_darkmage_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_darkmage_weapon', 'Foice do Silêncio', 3, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_darkmage_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 8% de chance de silenciar o alvo por 1,5 s (recarga 18 s)', 'ON_HIT', 8, 18000, 35, 'SILENCE', 'TARGET', 'ANY', NULL, 0, 0, 0, 1500, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Soul.NS_Free_Spells_Aura_Soul', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_darkmage_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_darkmage_armor', 'Caçador (Mago Sombrio)', 3, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_darkmage_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_darkmage_armadura]%' OR item_description LIKE '%[conjunto:pve_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"accuracy": 60}' AS JSON), NULL, '+60 de precisão', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pve_damage": 15}' AS JSON), NULL, '+15% de dano contra monstros', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de envenenar os monstros em volta: 30% do ataque mágico por segundo durante 4 s (recarga 10 s)', 'ON_HIT', 12, 10000, 35, 'DOT', 'AREA', 'NPC', NULL, 0, 30, 350, 4000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_darkmage_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_darkmage_accessory', 'Joias: Caçador (Mago Sombrio)', 3, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_darkmage_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_darkmage_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"lifesteal": 3}' AS JSON), NULL, '+3% de roubo de vida', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"all_resistance": 5}' AS JSON), NULL, '+5% de resistência a todos os elementos', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao acertar, 10% de chance de recuperar 4% da vida e da mana (recarga 12 s)', 'ON_HIT', 10, 12000, 35, 'RESTORE', 'SELF', 'ANY', NULL, 0, 4, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_darkmage_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_darkmage_weapon', 'Foice da Praga', 3, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_darkmage_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_darkmage_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de amaldiçoar em área: -15% de defesa mágica por 6 s (recarga 12 s)', 'ON_HIT', 15, 12000, 35, 'DEBUFF_STAT', 'AREA', 'ANY', 'magic_defense', 0, 15, 350, 6000, 1000, 2, '/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2.NS_Free_Magic_Circle2', 100 FROM DUAL WHERE @is_new = 1;

-- ============================== Alchemist (Alquimista) ==============================

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_alchemist_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_alchemist_armor', 'Fúria (Alquimista)', 4, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_alchemist_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_alchemist_armadura]%' OR item_description LIKE '%[conjunto:offense_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"critical": 60}' AS JSON), NULL, '+60 de crítico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"magic_attack": 6}' AS JSON), '+6% de ataque mágico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de explodir e causar 120% do ataque mágico em área (recarga 6 s)', 'ON_HIT', 12, 6000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 120, 350, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_alchemist_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_alchemist_accessory', 'Joias: Fúria (Alquimista)', 4, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_alchemist_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_alchemist_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"double_attack_rate": 50}' AS JSON), NULL, '+50 de ataque duplo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"magic_attack": 4}' AS JSON), '+4% de ataque mágico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao causar crítico, 20% de chance de ganhar +15% de ataque mágico por 5 s (recarga 15 s)', 'ON_CRIT', 20, 15000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'magic_attack', 0, 15, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire.NS_Free_Spells_Buff_Fire', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_alchemist_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_alchemist_weapon', 'Cajado Corrosivo', 4, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_alchemist_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de corroer com ácido: 18% do ataque mágico por segundo durante 5 s (recarga 8 s)', 'ON_HIT', 15, 8000, 35, 'DOT', 'TARGET', 'ANY', NULL, 0, 18, 0, 5000, 1000, 5, '/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_alchemist_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_alchemist_armor', 'Bastião (Alquimista)', 4, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_alchemist_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_alchemist_armadura]%' OR item_description LIKE '%[conjunto:defense_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"health_bonus": 6}' AS JSON), '+6% de vida máxima', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"damage_reduction_percent": 5, "root_resist": 15, "silence_resist": 15, "slow_resist": 15, "stun_resist": 15}' AS JSON), NULL, '+15% de resistência a todo controle e 5% menos dano recebido', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao ser atingido, 10% de chance de atordoar o atacante por 1 s (recarga 20 s)', 'ON_HIT_TAKEN', 10, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_alchemist_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_alchemist_accessory', 'Joias: Bastião (Alquimista)', 4, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_alchemist_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_alchemist_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"defense": 8, "magic_defense": 8}' AS JSON), '+8% das duas defesas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"healing_bonus": 10}' AS JSON), NULL, '+10% nas curas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Com menos de 35% de vida, ganha um escudo de 15% da vida máxima por 8 s (recarga 60 s)', 'ON_LOW_HEALTH', 100, 60000, 35, 'SHIELD', 'SELF', 'ANY', NULL, 0, 15, 0, 8000, 1000, 1, '/Game/sA_Megapack_v1/sA_PickupSet_1/Fx/NiagaraSystems/NS_Shield.NS_Shield', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_alchemist_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_alchemist_weapon', 'Cajado da Panaceia', 4, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_alchemist_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 12% de chance de curar o grupo próximo em 4% da vida máxima (recarga 14 s)', 'ON_HIT', 12, 14000, 35, 'HEAL', 'PARTY', 'ANY', NULL, 0, 4, 1000, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing.NS_Free_Spells_Aura_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_alchemist_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_alchemist_armor', 'Gladiador (Alquimista)', 4, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_alchemist_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_alchemist_armadura]%' OR item_description LIKE '%[conjunto:pvp_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_resist": 10, "silence_resist": 10, "slow_resist": 10, "stun_resist": 10}' AS JSON), NULL, '+10% de resistência a todo controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pvp_defense": 8}' AS JSON), NULL, '8% menos dano recebido de jogadores', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 8% de chance de silenciar o alvo por 1,8 s (recarga 20 s)', 'ON_HIT', 8, 20000, 35, 'SILENCE', 'TARGET', 'ANY', NULL, 0, 0, 0, 1800, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Soul.NS_Free_Spells_Aura_Soul', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_alchemist_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_alchemist_accessory', 'Joias: Gladiador (Alquimista)', 4, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_alchemist_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_alchemist_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_chance": 5, "silence_chance": 5, "slow_chance": 5, "stun_chance": 5}' AS JSON), NULL, '+5% de chance de causar controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"ignore_dodge": 10}' AS JSON), NULL, 'Ignora 10% da esquiva do alvo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao sofrer controle, 35% de chance de se livrar dele na hora (recarga 30 s)', 'ON_CC_TAKEN', 35, 30000, 35, 'CLEANSE', 'SELF', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air.NS_Free_Spells_Buff_Air', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_alchemist_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_alchemist_weapon', 'Cajado das Raízes', 4, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_alchemist_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 8% de chance de prender o alvo no chão por 1,5 s (recarga 18 s)', 'ON_HIT', 8, 18000, 35, 'ROOT', 'TARGET', 'ANY', NULL, 0, 0, 0, 1500, 1000, 1, '/Game/sA_Megapack_v1/sA_SkillSet_1/Fx/NiagaraSystems/NS_Thorns_1.NS_Thorns_1', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_alchemist_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_alchemist_armor', 'Caçador (Alquimista)', 4, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_alchemist_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_alchemist_armadura]%' OR item_description LIKE '%[conjunto:pve_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"accuracy": 60}' AS JSON), NULL, '+60 de precisão', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pve_damage": 15}' AS JSON), NULL, '+15% de dano contra monstros', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de envenenar os monstros em volta: 30% do ataque mágico por segundo durante 4 s (recarga 10 s)', 'ON_HIT', 12, 10000, 35, 'DOT', 'AREA', 'NPC', NULL, 0, 30, 350, 4000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_alchemist_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_alchemist_accessory', 'Joias: Caçador (Alquimista)', 4, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_alchemist_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_alchemist_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"lifesteal": 3}' AS JSON), NULL, '+3% de roubo de vida', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"all_resistance": 5}' AS JSON), NULL, '+5% de resistência a todos os elementos', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao acertar, 10% de chance de recuperar 4% da vida e da mana (recarga 12 s)', 'ON_HIT', 10, 12000, 35, 'RESTORE', 'SELF', 'ANY', NULL, 0, 4, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_alchemist_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_alchemist_weapon', 'Cajado Miasmático', 4, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_alchemist_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_alchemist_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de criar uma nuvem tóxica: 14% do ataque mágico por segundo em área durante 5 s (recarga 10 s)', 'ON_HIT', 15, 10000, 35, 'DOT', 'AREA', 'ANY', NULL, 0, 14, 350, 5000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

-- ============================== Assassin (Assassino) ==============================

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_assassin_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_assassin_armor', 'Fúria (Assassino)', 5, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_assassin_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_assassin_armadura]%' OR item_description LIKE '%[conjunto:offense_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"critical": 60}' AS JSON), NULL, '+60 de crítico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 6}' AS JSON), '+6% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de explodir e causar 120% do ataque físico em área (recarga 6 s)', 'ON_HIT', 12, 6000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 120, 350, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_assassin_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_assassin_accessory', 'Joias: Fúria (Assassino)', 5, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_assassin_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_assassin_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"double_attack_rate": 50}' AS JSON), NULL, '+50 de ataque duplo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 4}' AS JSON), '+4% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao causar crítico, 20% de chance de ganhar +15% de ataque físico por 5 s (recarga 15 s)', 'ON_CRIT', 20, 15000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'attack', 0, 15, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire.NS_Free_Spells_Buff_Fire', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_assassin_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_assassin_weapon', 'Adagas da Víbora', 5, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_assassin_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de envenenar: 18% do ataque por segundo durante 5 s (recarga 8 s)', 'ON_HIT', 15, 8000, 35, 'DOT', 'TARGET', 'ANY', NULL, 0, 18, 0, 5000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_assassin_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_assassin_armor', 'Bastião (Assassino)', 5, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_assassin_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_assassin_armadura]%' OR item_description LIKE '%[conjunto:defense_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"health_bonus": 6}' AS JSON), '+6% de vida máxima', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"damage_reduction_percent": 5, "root_resist": 15, "silence_resist": 15, "slow_resist": 15, "stun_resist": 15}' AS JSON), NULL, '+15% de resistência a todo controle e 5% menos dano recebido', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao ser atingido, 10% de chance de atordoar o atacante por 1 s (recarga 20 s)', 'ON_HIT_TAKEN', 10, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_assassin_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_assassin_accessory', 'Joias: Bastião (Assassino)', 5, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_assassin_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_assassin_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"defense": 8, "magic_defense": 8}' AS JSON), '+8% das duas defesas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"healing_bonus": 10}' AS JSON), NULL, '+10% nas curas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Com menos de 35% de vida, ganha um escudo de 15% da vida máxima por 8 s (recarga 60 s)', 'ON_LOW_HEALTH', 100, 60000, 35, 'SHIELD', 'SELF', 'ANY', NULL, 0, 15, 0, 8000, 1000, 1, '/Game/sA_Megapack_v1/sA_PickupSet_1/Fx/NiagaraSystems/NS_Shield.NS_Shield', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_assassin_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_assassin_weapon', 'Adagas da Névoa', 5, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_assassin_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 12% de chance de ganhar +40 de esquiva por 5 s (recarga 14 s)', 'ON_HIT', 12, 14000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'dodge', 40, 0, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air.NS_Free_Spells_Buff_Air', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_assassin_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_assassin_armor', 'Gladiador (Assassino)', 5, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_assassin_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_assassin_armadura]%' OR item_description LIKE '%[conjunto:pvp_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_resist": 10, "silence_resist": 10, "slow_resist": 10, "stun_resist": 10}' AS JSON), NULL, '+10% de resistência a todo controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pvp_defense": 8}' AS JSON), NULL, '8% menos dano recebido de jogadores', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 8% de chance de atordoar o alvo por 1,2 s (recarga 20 s)', 'ON_HIT', 8, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1200, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_assassin_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_assassin_accessory', 'Joias: Gladiador (Assassino)', 5, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_assassin_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_assassin_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_chance": 5, "silence_chance": 5, "slow_chance": 5, "stun_chance": 5}' AS JSON), NULL, '+5% de chance de causar controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"ignore_dodge": 10}' AS JSON), NULL, 'Ignora 10% da esquiva do alvo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao sofrer controle, 35% de chance de se livrar dele na hora (recarga 30 s)', 'ON_CC_TAKEN', 35, 30000, 35, 'CLEANSE', 'SELF', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air.NS_Free_Spells_Buff_Air', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_assassin_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_assassin_weapon', 'Adagas do Sussurro', 5, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_assassin_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 8% de chance de silenciar o alvo por 1,5 s (recarga 18 s)', 'ON_HIT', 8, 18000, 35, 'SILENCE', 'TARGET', 'ANY', NULL, 0, 0, 0, 1500, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Soul.NS_Free_Spells_Aura_Soul', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_assassin_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_assassin_armor', 'Caçador (Assassino)', 5, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_assassin_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_assassin_armadura]%' OR item_description LIKE '%[conjunto:pve_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"accuracy": 60}' AS JSON), NULL, '+60 de precisão', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pve_damage": 15}' AS JSON), NULL, '+15% de dano contra monstros', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de envenenar os monstros em volta: 30% do ataque físico por segundo durante 4 s (recarga 10 s)', 'ON_HIT', 12, 10000, 35, 'DOT', 'AREA', 'NPC', NULL, 0, 30, 350, 4000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_assassin_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_assassin_accessory', 'Joias: Caçador (Assassino)', 5, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_assassin_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_assassin_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"lifesteal": 3}' AS JSON), NULL, '+3% de roubo de vida', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"all_resistance": 5}' AS JSON), NULL, '+5% de resistência a todos os elementos', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao acertar, 10% de chance de recuperar 4% da vida e da mana (recarga 12 s)', 'ON_HIT', 10, 12000, 35, 'RESTORE', 'SELF', 'ANY', NULL, 0, 4, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_assassin_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_assassin_weapon', 'Adagas do Esfolador', 5, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_assassin_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_assassin_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de abrir sangramento em área: 14% do ataque por segundo durante 5 s (recarga 10 s)', 'ON_HIT', 15, 10000, 35, 'DOT', 'AREA', 'ANY', NULL, 0, 14, 300, 5000, 1000, 1, '/Game/VFX/Barbarian/NS_Barb_BleedSlash1.NS_Barb_BleedSlash1', 100 FROM DUAL WHERE @is_new = 1;

-- ============================== Martial (Marcial) ==============================

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_martial_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_martial_armor', 'Fúria (Marcial)', 6, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_martial_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_martial_armadura]%' OR item_description LIKE '%[conjunto:offense_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"critical": 60}' AS JSON), NULL, '+60 de crítico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 6}' AS JSON), '+6% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de explodir e causar 120% do ataque físico em área (recarga 6 s)', 'ON_HIT', 12, 6000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 120, 350, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_martial_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_martial_accessory', 'Joias: Fúria (Marcial)', 6, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_martial_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_martial_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"double_attack_rate": 50}' AS JSON), NULL, '+50 de ataque duplo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, NULL, CAST('{"attack": 4}' AS JSON), '+4% de ataque físico', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao causar crítico, 20% de chance de ganhar +15% de ataque físico por 5 s (recarga 15 s)', 'ON_CRIT', 20, 15000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'attack', 0, 15, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire.NS_Free_Spells_Buff_Fire', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'offense_martial_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('offense_martial_weapon', 'Cestus do Tufão', 6, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'offense_martial_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:offense_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de dar um golpe extra de 90% do ataque (recarga 6 s)', 'ON_HIT', 15, 6000, 35, 'DAMAGE', 'TARGET', 'ANY', NULL, 0, 90, 0, 0, 1000, 1, '/Game/VFX/Barbarian/NS_Barb_HitSpark_Big.NS_Barb_HitSpark_Big', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_martial_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_martial_armor', 'Bastião (Marcial)', 6, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_martial_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_martial_armadura]%' OR item_description LIKE '%[conjunto:defense_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"health_bonus": 6}' AS JSON), '+6% de vida máxima', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"damage_reduction_percent": 5, "root_resist": 15, "silence_resist": 15, "slow_resist": 15, "stun_resist": 15}' AS JSON), NULL, '+15% de resistência a todo controle e 5% menos dano recebido', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao ser atingido, 10% de chance de atordoar o atacante por 1 s (recarga 20 s)', 'ON_HIT_TAKEN', 10, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_martial_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_martial_accessory', 'Joias: Bastião (Marcial)', 6, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_martial_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_martial_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, NULL, CAST('{"defense": 8, "magic_defense": 8}' AS JSON), '+8% das duas defesas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"healing_bonus": 10}' AS JSON), NULL, '+10% nas curas', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Com menos de 35% de vida, ganha um escudo de 15% da vida máxima por 8 s (recarga 60 s)', 'ON_LOW_HEALTH', 100, 60000, 35, 'SHIELD', 'SELF', 'ANY', NULL, 0, 15, 0, 8000, 1000, 1, '/Game/sA_Megapack_v1/sA_PickupSet_1/Fx/NiagaraSystems/NS_Shield.NS_Shield', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'defense_martial_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('defense_martial_weapon', 'Cestus da Montanha', 6, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'defense_martial_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:defense_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 12% de chance de receber 8% menos dano por 5 s (recarga 16 s)', 'ON_HIT', 12, 16000, 35, 'BUFF_STAT', 'SELF', 'ANY', 'damage_reduction_percent', 0, 8, 0, 5000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Mana.NS_Free_Spells_Buff_Mana', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_martial_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_martial_armor', 'Gladiador (Marcial)', 6, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_martial_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_martial_armadura]%' OR item_description LIKE '%[conjunto:pvp_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_resist": 10, "silence_resist": 10, "slow_resist": 10, "stun_resist": 10}' AS JSON), NULL, '+10% de resistência a todo controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pvp_defense": 8}' AS JSON), NULL, '8% menos dano recebido de jogadores', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 8% de chance de atordoar o alvo por 1,2 s (recarga 20 s)', 'ON_HIT', 8, 20000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1200, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_martial_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_martial_accessory', 'Joias: Gladiador (Marcial)', 6, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_martial_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_martial_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"root_chance": 5, "silence_chance": 5, "slow_chance": 5, "stun_chance": 5}' AS JSON), NULL, '+5% de chance de causar controle', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"ignore_dodge": 10}' AS JSON), NULL, 'Ignora 10% da esquiva do alvo', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao sofrer controle, 35% de chance de se livrar dele na hora (recarga 30 s)', 'ON_CC_TAKEN', 35, 30000, 35, 'CLEANSE', 'SELF', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air.NS_Free_Spells_Buff_Air', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pvp_martial_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pvp_martial_weapon', 'Cestus do Trovão', 6, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pvp_martial_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pvp_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 8% de chance de atordoar o alvo por 1 s (recarga 18 s)', 'ON_HIT', 8, 18000, 35, 'STUN', 'TARGET', 'ANY', NULL, 0, 0, 0, 1000, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_martial_armor');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_martial_armor', 'Caçador (Marcial)', 6, 'armor')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_martial_armor');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_martial_armadura]%' OR item_description LIKE '%[conjunto:pve_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"accuracy": 60}' AS JSON), NULL, '+60 de precisão', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"pve_damage": 15}' AS JSON), NULL, '+15% de dano contra monstros', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 6, NULL, NULL, 'Ao acertar, 12% de chance de envenenar os monstros em volta: 30% do ataque físico por segundo durante 4 s (recarga 10 s)', 'ON_HIT', 12, 10000, 35, 'DOT', 'AREA', 'NPC', NULL, 0, 30, 350, 4000, 1000, 5, '/Game/Niagara_Effects/NS_Poison.NS_Poison', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_martial_accessory');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_martial_accessory', 'Joias: Caçador (Marcial)', 6, 'accessory')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_martial_accessory');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_martial_acessorios]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 2, CAST('{"lifesteal": 3}' AS JSON), NULL, '+3% de roubo de vida', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 4, CAST('{"all_resistance": 5}' AS JSON), NULL, '+5% de resistência a todos os elementos', 'NONE', 0, 0, 35, 'NONE', 'TARGET', 'ANY', NULL, 0, 0, 0, 0, 1000, 1, NULL, 100 FROM DUAL WHERE @is_new = 1;
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 5, NULL, NULL, 'Ao acertar, 10% de chance de recuperar 4% da vida e da mana (recarga 12 s)', 'ON_HIT', 10, 12000, 35, 'RESTORE', 'SELF', 'ANY', NULL, 0, 4, 0, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing', 100 FROM DUAL WHERE @is_new = 1;

SET @is_new := (SELECT COUNT(*) = 0 FROM item_sets WHERE set_key = 'pve_martial_weapon');
INSERT INTO item_sets (set_key, set_name, class_id, set_kind) VALUES ('pve_martial_weapon', 'Cestus do Terremoto', 6, 'weapon')
ON DUPLICATE KEY UPDATE class_id = VALUES(class_id), set_kind = VALUES(set_kind);
SET @set := (SELECT set_id FROM item_sets WHERE set_key = 'pve_martial_weapon');
INSERT IGNORE INTO item_set_items (set_id, item_template_id)
SELECT @set, item_id FROM item_templates WHERE item_description LIKE '%[conjunto:pve_martial_arma]%';
INSERT INTO item_set_bonuses (set_id, pieces_required, stats_json, stats_percent_json, description,
  trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, only_vs,
  effect_stat, value_flat, value_percent, radius, duration_ms, tick_interval_ms, element_id, vfx_path,
  vfx_scale_percent)
SELECT @set, 1, NULL, NULL, 'Ao acertar, 15% de chance de criar uma onda de choque de 80% do ataque em área (recarga 7 s)', 'ON_HIT', 15, 7000, 35, 'DAMAGE', 'AREA', 'ANY', NULL, 0, 80, 350, 0, 1000, 1, '/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave', 100 FROM DUAL WHERE @is_new = 1;

COMMIT;
