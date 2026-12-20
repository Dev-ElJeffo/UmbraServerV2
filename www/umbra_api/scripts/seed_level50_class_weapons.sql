-- seed_level50_class_weapons.sql — 24 armas lendárias nível 50 (4 por classe, uma por conjunto).
-- GERADO por scripts_main/gen_seed_level50_weapons.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Cada arma é a 6ª peça do conjunto de armadura do mesmo tema e tem um efeito próprio (os dois ligados
-- por seed_item_sets_level50.sql). Entram no vendedor "Arsenal Nv 50 (<Classe>)".
-- Idempotente: insere o que falta e atualiza atributos/descrição/estoque. Malha só no primeiro insert.
-- Requer: seed_level50_class_sets.sql (vendedores).
SET NAMES utf8mb4;
START TRANSACTION;

-- ============================== Barbarian (Bárbaro) ==============================
SET @vendor := (SELECT v.vendor_id FROM npc_vendors v JOIN npc_templates t USING (npc_template_id)
                WHERE t.npc_name = 'Arsenal Nv 50 (Barbarian)' ORDER BY v.vendor_id LIMIT 1);
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Machado Carrasco (Barbarian)', 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_barbarian_arma]', 'weapon', 'axe', CAST('[1]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 440, "critical": 50, "strength": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Black.SM_Barbarian_Axe_Legend_Black", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 8.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Machado Carrasco (Barbarian)');
UPDATE item_templates SET item_description = 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_barbarian_arma]', stats_json = CAST('{"attack": 440, "critical": 50, "strength": 35}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Machado Carrasco (Barbarian)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 40, 1 FROM item_templates
WHERE item_name = 'Machado Carrasco (Barbarian)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Machado da Muralha (Barbarian)', 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_barbarian_arma]', 'weapon', 'axe', CAST('[1]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Blue.SM_Barbarian_Axe_Legend_Blue", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 8.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Machado da Muralha (Barbarian)');
UPDATE item_templates SET item_description = 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_barbarian_arma]', stats_json = CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Machado da Muralha (Barbarian)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 41, 1 FROM item_templates
WHERE item_name = 'Machado da Muralha (Barbarian)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Machado do Duelista (Barbarian)', 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_barbarian_arma]', 'weapon', 'axe', CAST('[1]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 400, "health_bonus": 400, "pvp_damage": 4, "strength": 30}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Purple.SM_Barbarian_Axe_Legend_Purple", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 8.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Machado do Duelista (Barbarian)');
UPDATE item_templates SET item_description = 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_barbarian_arma]', stats_json = CAST('{"attack": 400, "health_bonus": 400, "pvp_damage": 4, "strength": 30}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Machado do Duelista (Barbarian)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 42, 1 FROM item_templates
WHERE item_name = 'Machado do Duelista (Barbarian)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Machado Rachador (Barbarian)', 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_barbarian_arma]', 'weapon', 'axe', CAST('[1]' AS JSON), 1, 'main_hand', 50,
       CAST('{"accuracy": 50, "attack": 410, "pve_damage": 8, "strength": 30}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Green.SM_Barbarian_Axe_Legend_Green", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 8.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Machado Rachador (Barbarian)');
UPDATE item_templates SET item_description = 'Arma lendária de Bárbaro, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_barbarian_arma]', stats_json = CAST('{"accuracy": 50, "attack": 410, "pve_damage": 8, "strength": 30}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Machado Rachador (Barbarian)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 43, 1 FROM item_templates
WHERE item_name = 'Machado Rachador (Barbarian)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Templar (Templário) ==============================
SET @vendor := (SELECT v.vendor_id FROM npc_vendors v JOIN npc_templates t USING (npc_template_id)
                WHERE t.npc_name = 'Arsenal Nv 50 (Templar)' ORDER BY v.vendor_id LIMIT 1);
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Espada do Juízo (Templar)', 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_templar_arma]', 'weapon', 'sword', CAST('[2]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 440, "critical": 50, "vitality": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Black.SM_Templar_Sword_Legend_Black", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Black.SM_Templar_Shield_Legend_Black", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Espada do Juízo (Templar)');
UPDATE item_templates SET item_description = 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_templar_arma]', stats_json = CAST('{"attack": 440, "critical": 50, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Espada do Juízo (Templar)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 40, 1 FROM item_templates
WHERE item_name = 'Espada do Juízo (Templar)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Espada do Guardião (Templar)', 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_templar_arma]', 'weapon', 'sword', CAST('[2]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Blue.SM_Templar_Sword_Legend_Blue", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Blue.SM_Templar_Shield_Legend_Blue", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Espada do Guardião (Templar)');
UPDATE item_templates SET item_description = 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_templar_arma]', stats_json = CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Espada do Guardião (Templar)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 41, 1 FROM item_templates
WHERE item_name = 'Espada do Guardião (Templar)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Espada do Campeão (Templar)', 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_templar_arma]', 'weapon', 'sword', CAST('[2]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 400, "health_bonus": 400, "pvp_damage": 4, "vitality": 30}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Purple.SM_Templar_Sword_Legend_Purple", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Purple.SM_Templar_Shield_Legend_Purple", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Espada do Campeão (Templar)');
UPDATE item_templates SET item_description = 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_templar_arma]', stats_json = CAST('{"attack": 400, "health_bonus": 400, "pvp_damage": 4, "vitality": 30}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Espada do Campeão (Templar)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 42, 1 FROM item_templates
WHERE item_name = 'Espada do Campeão (Templar)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Espada do Exorcista (Templar)', 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_templar_arma]', 'weapon', 'sword', CAST('[2]' AS JSON), 1, 'main_hand', 50,
       CAST('{"accuracy": 50, "attack": 410, "pve_damage": 8, "vitality": 30}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Green.SM_Templar_Sword_Legend_Green", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Green.SM_Templar_Shield_Legend_Green", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Espada do Exorcista (Templar)');
UPDATE item_templates SET item_description = 'Arma lendária de Templário, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_templar_arma]', stats_json = CAST('{"accuracy": 50, "attack": 410, "pve_damage": 8, "vitality": 30}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Espada do Exorcista (Templar)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 43, 1 FROM item_templates
WHERE item_name = 'Espada do Exorcista (Templar)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== DarkMage (Mago Sombrio) ==============================
SET @vendor := (SELECT v.vendor_id FROM npc_vendors v JOIN npc_templates t USING (npc_template_id)
                WHERE t.npc_name = 'Arsenal Nv 50 (DarkMage)' ORDER BY v.vendor_id LIMIT 1);
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Foice da Ruína (DarkMage)', 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_darkmage_arma]', 'weapon', 'scythe', CAST('[3]' AS JSON), 1, 'main_hand', 50,
       CAST('{"critical": 50, "intelligence": 35, "magic_attack": 440}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Black.SM_DarkMage_Scythe_Legend_Black", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 5.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Foice da Ruína (DarkMage)');
UPDATE item_templates SET item_description = 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_darkmage_arma]', stats_json = CAST('{"critical": 50, "intelligence": 35, "magic_attack": 440}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Foice da Ruína (DarkMage)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 40, 1 FROM item_templates
WHERE item_name = 'Foice da Ruína (DarkMage)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Foice Sanguessuga (DarkMage)', 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_darkmage_arma]', 'weapon', 'scythe', CAST('[3]' AS JSON), 1, 'main_hand', 50,
       CAST('{"defense": 150, "health_bonus": 700, "magic_attack": 340, "magic_defense": 150, "vitality": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Blue.SM_DarkMage_Scythe_Legend_Blue", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 5.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Foice Sanguessuga (DarkMage)');
UPDATE item_templates SET item_description = 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_darkmage_arma]', stats_json = CAST('{"defense": 150, "health_bonus": 700, "magic_attack": 340, "magic_defense": 150, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Foice Sanguessuga (DarkMage)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 41, 1 FROM item_templates
WHERE item_name = 'Foice Sanguessuga (DarkMage)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Foice do Silêncio (DarkMage)', 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_darkmage_arma]', 'weapon', 'scythe', CAST('[3]' AS JSON), 1, 'main_hand', 50,
       CAST('{"health_bonus": 400, "intelligence": 30, "magic_attack": 400, "pvp_damage": 4}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Purple.SM_DarkMage_Scythe_Legend_Purple", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 5.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Foice do Silêncio (DarkMage)');
UPDATE item_templates SET item_description = 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_darkmage_arma]', stats_json = CAST('{"health_bonus": 400, "intelligence": 30, "magic_attack": 400, "pvp_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Foice do Silêncio (DarkMage)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 42, 1 FROM item_templates
WHERE item_name = 'Foice do Silêncio (DarkMage)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Foice da Praga (DarkMage)', 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_darkmage_arma]', 'weapon', 'scythe', CAST('[3]' AS JSON), 1, 'main_hand', 50,
       CAST('{"accuracy": 50, "intelligence": 30, "magic_attack": 410, "pve_damage": 8}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Green.SM_DarkMage_Scythe_Legend_Green", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 5.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Foice da Praga (DarkMage)');
UPDATE item_templates SET item_description = 'Arma lendária de Mago Sombrio, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_darkmage_arma]', stats_json = CAST('{"accuracy": 50, "intelligence": 30, "magic_attack": 410, "pve_damage": 8}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Foice da Praga (DarkMage)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 43, 1 FROM item_templates
WHERE item_name = 'Foice da Praga (DarkMage)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Alchemist (Alquimista) ==============================
SET @vendor := (SELECT v.vendor_id FROM npc_vendors v JOIN npc_templates t USING (npc_template_id)
                WHERE t.npc_name = 'Arsenal Nv 50 (Alchemist)' ORDER BY v.vendor_id LIMIT 1);
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cajado Corrosivo (Alchemist)', 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_alchemist_arma]', 'weapon', 'staff', CAST('[4]' AS JSON), 1, 'main_hand', 50,
       CAST('{"critical": 50, "intelligence": 35, "magic_attack": 440}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Black.SM_Alchemist_Mace_Legend_Black", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cajado Corrosivo (Alchemist)');
UPDATE item_templates SET item_description = 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_alchemist_arma]', stats_json = CAST('{"critical": 50, "intelligence": 35, "magic_attack": 440}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cajado Corrosivo (Alchemist)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 40, 1 FROM item_templates
WHERE item_name = 'Cajado Corrosivo (Alchemist)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cajado da Panaceia (Alchemist)', 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_alchemist_arma]', 'weapon', 'staff', CAST('[4]' AS JSON), 1, 'main_hand', 50,
       CAST('{"defense": 150, "health_bonus": 700, "magic_attack": 340, "magic_defense": 150, "vitality": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Blue.SM_Alchemist_Mace_Legend_Blue", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cajado da Panaceia (Alchemist)');
UPDATE item_templates SET item_description = 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_alchemist_arma]', stats_json = CAST('{"defense": 150, "health_bonus": 700, "magic_attack": 340, "magic_defense": 150, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cajado da Panaceia (Alchemist)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 41, 1 FROM item_templates
WHERE item_name = 'Cajado da Panaceia (Alchemist)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cajado das Raízes (Alchemist)', 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_alchemist_arma]', 'weapon', 'staff', CAST('[4]' AS JSON), 1, 'main_hand', 50,
       CAST('{"health_bonus": 400, "intelligence": 30, "magic_attack": 400, "pvp_damage": 4}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Purple.SM_Alchemist_Mace_Legend_Purple", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cajado das Raízes (Alchemist)');
UPDATE item_templates SET item_description = 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_alchemist_arma]', stats_json = CAST('{"health_bonus": 400, "intelligence": 30, "magic_attack": 400, "pvp_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cajado das Raízes (Alchemist)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 42, 1 FROM item_templates
WHERE item_name = 'Cajado das Raízes (Alchemist)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cajado Miasmático (Alchemist)', 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_alchemist_arma]', 'weapon', 'staff', CAST('[4]' AS JSON), 1, 'main_hand', 50,
       CAST('{"accuracy": 50, "intelligence": 30, "magic_attack": 410, "pve_damage": 8}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Green.SM_Alchemist_Mace_Legend_Green", "slot": "main_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cajado Miasmático (Alchemist)');
UPDATE item_templates SET item_description = 'Arma lendária de Alquimista, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_alchemist_arma]', stats_json = CAST('{"accuracy": 50, "intelligence": 30, "magic_attack": 410, "pve_damage": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cajado Miasmático (Alchemist)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 43, 1 FROM item_templates
WHERE item_name = 'Cajado Miasmático (Alchemist)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Assassin (Assassino) ==============================
SET @vendor := (SELECT v.vendor_id FROM npc_vendors v JOIN npc_templates t USING (npc_template_id)
                WHERE t.npc_name = 'Arsenal Nv 50 (Assassin)' ORDER BY v.vendor_id LIMIT 1);
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Adagas da Víbora (Assassin)', 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_assassin_arma]', 'weapon', 'dagger', CAST('[5]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 440, "critical": 50, "dexterity": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Black.SM_Assassin_Dagger_Legend_Black", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Black.SM_Assassin_Dagger_Legend_Black", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Adagas da Víbora (Assassin)');
UPDATE item_templates SET item_description = 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_assassin_arma]', stats_json = CAST('{"attack": 440, "critical": 50, "dexterity": 35}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Adagas da Víbora (Assassin)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 40, 1 FROM item_templates
WHERE item_name = 'Adagas da Víbora (Assassin)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Adagas da Névoa (Assassin)', 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_assassin_arma]', 'weapon', 'dagger', CAST('[5]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Blue.SM_Assassin_Dagger_Legend_Blue", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Blue.SM_Assassin_Dagger_Legend_Blue", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Adagas da Névoa (Assassin)');
UPDATE item_templates SET item_description = 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_assassin_arma]', stats_json = CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Adagas da Névoa (Assassin)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 41, 1 FROM item_templates
WHERE item_name = 'Adagas da Névoa (Assassin)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Adagas do Sussurro (Assassin)', 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_assassin_arma]', 'weapon', 'dagger', CAST('[5]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 400, "dexterity": 30, "health_bonus": 400, "pvp_damage": 4}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Purple.SM_Assassin_Dagger_Legend_Purple", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Purple.SM_Assassin_Dagger_Legend_Purple", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Adagas do Sussurro (Assassin)');
UPDATE item_templates SET item_description = 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_assassin_arma]', stats_json = CAST('{"attack": 400, "dexterity": 30, "health_bonus": 400, "pvp_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Adagas do Sussurro (Assassin)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 42, 1 FROM item_templates
WHERE item_name = 'Adagas do Sussurro (Assassin)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Adagas do Esfolador (Assassin)', 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_assassin_arma]', 'weapon', 'dagger', CAST('[5]' AS JSON), 1, 'main_hand', 50,
       CAST('{"accuracy": 50, "attack": 410, "dexterity": 30, "pve_damage": 8}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Green.SM_Assassin_Dagger_Legend_Green", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Green.SM_Assassin_Dagger_Legend_Green", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Adagas do Esfolador (Assassin)');
UPDATE item_templates SET item_description = 'Arma lendária de Assassino, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_assassin_arma]', stats_json = CAST('{"accuracy": 50, "attack": 410, "dexterity": 30, "pve_damage": 8}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Adagas do Esfolador (Assassin)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 43, 1 FROM item_templates
WHERE item_name = 'Adagas do Esfolador (Assassin)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Martial (Marcial) ==============================
SET @vendor := (SELECT v.vendor_id FROM npc_vendors v JOIN npc_templates t USING (npc_template_id)
                WHERE t.npc_name = 'Arsenal Nv 50 (Martial)' ORDER BY v.vendor_id LIMIT 1);
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cestus do Tufão (Martial)', 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_martial_arma]', 'weapon', 'cestus', CAST('[6]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 440, "critical": 50, "dexterity": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Black.SM_Martial_Cestus_R_Legend_Black", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Black.SM_Martial_Cestus_L_Legend_Black", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cestus do Tufão (Martial)');
UPDATE item_templates SET item_description = 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Fúria (Ofensivo). [conjunto:offense_martial_arma]', stats_json = CAST('{"attack": 440, "critical": 50, "dexterity": 35}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cestus do Tufão (Martial)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 40, 1 FROM item_templates
WHERE item_name = 'Cestus do Tufão (Martial)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cestus da Montanha (Martial)', 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_martial_arma]', 'weapon', 'cestus', CAST('[6]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Blue.SM_Martial_Cestus_R_Legend_Blue", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Blue.SM_Martial_Cestus_L_Legend_Blue", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cestus da Montanha (Martial)');
UPDATE item_templates SET item_description = 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Bastião (Defensivo). [conjunto:defense_martial_arma]', stats_json = CAST('{"attack": 340, "defense": 150, "health_bonus": 700, "magic_defense": 150, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cestus da Montanha (Martial)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 41, 1 FROM item_templates
WHERE item_name = 'Cestus da Montanha (Martial)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cestus do Trovão (Martial)', 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_martial_arma]', 'weapon', 'cestus', CAST('[6]' AS JSON), 1, 'main_hand', 50,
       CAST('{"attack": 400, "dexterity": 30, "health_bonus": 400, "pvp_damage": 4}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Purple.SM_Martial_Cestus_R_Legend_Purple", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Purple.SM_Martial_Cestus_L_Legend_Purple", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cestus do Trovão (Martial)');
UPDATE item_templates SET item_description = 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Gladiador (PvP). [conjunto:pvp_martial_arma]', stats_json = CAST('{"attack": 400, "dexterity": 30, "health_bonus": 400, "pvp_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cestus do Trovão (Martial)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 42, 1 FROM item_templates
WHERE item_name = 'Cestus do Trovão (Martial)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, visual_meshes_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cestus do Terremoto (Martial)', 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_martial_arma]', 'weapon', 'cestus', CAST('[6]' AS JSON), 1, 'main_hand', 50,
       CAST('{"accuracy": 50, "attack": 410, "dexterity": 30, "pve_damage": 8}' AS JSON), CAST('{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Green.SM_Martial_Cestus_R_Legend_Green", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Green.SM_Martial_Cestus_L_Legend_Green", "slot": "off_hand"}], "by_class": {}}' AS JSON), 'legendary', 40000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cestus do Terremoto (Martial)');
UPDATE item_templates SET item_description = 'Arma lendária de Marcial, nível 50. Conta como peça do conjunto Caçador (PvE). [conjunto:pve_martial_arma]', stats_json = CAST('{"accuracy": 50, "attack": 410, "dexterity": 30, "pve_damage": 8}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       can_be_refined = 1 WHERE item_name = 'Cestus do Terremoto (Martial)';
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 80000, -1, 1, 43, 1 FROM item_templates
WHERE item_name = 'Cestus do Terremoto (Martial)' AND @vendor IS NOT NULL
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

COMMIT;
