-- seed_level50_class_sets.sql — equipamentos nível 50 por classe, em conjuntos, e um vendedor por classe.
-- GERADO por scripts_main/gen_seed_level50_sets.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Por classe (Barbarian, Templar, DarkMage, Alchemist, Assassin, Martial), 4 conjuntos lendários nível 50:
--   da Fúria (Ofensivo), do Bastião (Defensivo), do Gladiador (PvP), do Caçador (PvE);
--   armadura: Elmo, Peitoral, Luvas, Calça, Botas;  acessórios: Colar, Brinco, Anel, Bracelete, Cinto.
--   Total: 6 x 4 x 10 = 240 itens. Todos refináveis (can_be_refined = 1) e negociáveis.
-- Conjunto: a descrição traz a marca [conjunto:<set>_<classe>_<armadura|acessorios>]; é por ela que o
--   seed_item_sets_level50.sql liga cada peça ao conjunto (item_set_items).
-- Vendedores: 6 npc_templates "Arsenal Nv 50 (<Classe>)" com has_vendor = 1 (sem mesh: definir no
--   Manager), npc_vendors e npc_vendor_stock com as 40 peças da classe. Posicionar/spawnar pelo Manager.
--
-- Idempotente: insere o que falta e ATUALIZA stats/descrição/estoque do que já existe (pelo nome).
-- Requer: add_item_allowed_class_ids.sql, add_equipment_slot_belt.sql, tabelas npc_vendors/npc_vendor_stock.
SET NAMES utf8mb4;
START TRANSACTION;

-- ============================== Barbarian (Bárbaro) ==============================

-- Barbarian: conjunto da Fúria (Ofensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'helmet', CAST('[1]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 24, "attack": 108, "critical": 30, "defense": 252, "double_attack_rate": 24, "health_bonus": 538, "magic_defense": 216, "mana_bonus": 108, "strength": 19, "vitality": 9}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 108, "critical": 30, "defense": 252, "double_attack_rate": 24, "health_bonus": 538, "magic_defense": 216, "mana_bonus": 108, "strength": 19, "vitality": 9}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 22, "defense": 420, "double_attack_rate": 18, "health_bonus": 899, "magic_defense": 360, "mana_bonus": 180, "strength": 33, "vitality": 14}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 22, "defense": 420, "double_attack_rate": 18, "health_bonus": 899, "magic_defense": 360, "mana_bonus": 180, "strength": 33, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "attack": 189, "critical": 54, "defense": 168, "double_attack_rate": 43, "health_bonus": 358, "magic_defense": 144, "mana_bonus": 72, "strength": 17, "vitality": 8}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 42, "attack": 189, "critical": 54, "defense": 168, "double_attack_rate": 43, "health_bonus": 358, "magic_defense": 144, "mana_bonus": 72, "strength": 17, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 22, "defense": 350, "double_attack_rate": 18, "health_bonus": 747, "magic_defense": 300, "mana_bonus": 150, "strength": 24, "vitality": 11}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 22, "defense": 350, "double_attack_rate": 18, "health_bonus": 747, "magic_defense": 300, "mana_bonus": 150, "strength": 24, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 22, "defense": 210, "double_attack_rate": 18, "health_bonus": 448, "magic_defense": 180, "mana_bonus": 90, "movement": 3, "strength": 17, "vitality": 8}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 22, "defense": 210, "double_attack_rate": 18, "health_bonus": 448, "magic_defense": 180, "mana_bonus": 90, "movement": 3, "strength": 17, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Barbarian)';

-- Barbarian: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "attack": 66, "critical": 22, "defense": 50, "double_attack_rate": 17, "health_bonus": 258, "magic_defense": 50, "strength": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 16, "attack": 66, "critical": 22, "defense": 50, "double_attack_rate": 17, "health_bonus": 258, "magic_defense": 50, "strength": 19}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "attack": 82, "critical": 27, "defense": 30, "double_attack_rate": 22, "health_bonus": 155, "magic_defense": 30, "strength": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 82, "critical": 27, "defense": 30, "double_attack_rate": 22, "health_bonus": 155, "magic_defense": 30, "strength": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "attack": 100, "critical": 34, "defense": 20, "double_attack_rate": 28, "health_bonus": 103, "magic_defense": 20, "strength": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 24, "attack": 100, "critical": 34, "defense": 20, "double_attack_rate": 28, "health_bonus": 103, "magic_defense": 20, "strength": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "attack": 49, "critical": 16, "defense": 40, "double_attack_rate": 13, "health_bonus": 207, "magic_defense": 40, "strength": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 12, "attack": 49, "critical": 16, "defense": 40, "double_attack_rate": 13, "health_bonus": 207, "magic_defense": 40, "strength": 11}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "attack": 33, "critical": 11, "defense": 60, "double_attack_rate": 8, "health_bonus": 312, "magic_defense": 60, "strength": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 8, "attack": 33, "critical": 11, "defense": 60, "double_attack_rate": 8, "health_bonus": 312, "magic_defense": 60, "strength": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Barbarian)';

-- Barbarian: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'helmet', CAST('[1]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 1, "attack": 52, "defense": 342, "double_attack_resistance": 19, "health_bonus": 765, "magic_defense": 306, "mana_bonus": 108, "resistance": 23, "strength": 12, "vitality": 18}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 52, "defense": 342, "double_attack_resistance": 19, "health_bonus": 765, "magic_defense": 306, "mana_bonus": 108, "resistance": 23, "strength": 12, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 4, "attack": 39, "defense": 570, "double_attack_resistance": 35, "health_bonus": 1279, "magic_defense": 510, "mana_bonus": 180, "resistance": 41, "strength": 21, "vitality": 28}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 4, "attack": 39, "defense": 570, "double_attack_resistance": 35, "health_bonus": 1279, "magic_defense": 510, "mana_bonus": 180, "resistance": 41, "strength": 21, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 91, "defense": 228, "double_attack_resistance": 13, "health_bonus": 510, "magic_defense": 204, "mana_bonus": 72, "resistance": 15, "strength": 11, "vitality": 16}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"attack": 91, "defense": 228, "double_attack_resistance": 13, "health_bonus": 510, "magic_defense": 204, "mana_bonus": 72, "resistance": 15, "strength": 11, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 2, "attack": 39, "defense": 475, "double_attack_resistance": 27, "health_bonus": 1063, "magic_defense": 425, "mana_bonus": 150, "resistance": 32, "strength": 15, "vitality": 22}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 2, "attack": 39, "defense": 475, "double_attack_resistance": 27, "health_bonus": 1063, "magic_defense": 425, "mana_bonus": 150, "resistance": 32, "strength": 15, "vitality": 22}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 1, "attack": 39, "defense": 285, "double_attack_resistance": 16, "health_bonus": 638, "magic_defense": 255, "mana_bonus": 90, "resistance": 19, "strength": 11, "vitality": 16}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 39, "defense": 285, "double_attack_resistance": 16, "health_bonus": 638, "magic_defense": 255, "mana_bonus": 90, "resistance": 19, "strength": 11, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Barbarian)';

-- Barbarian: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 24, "defense": 105, "double_attack_resistance": 17, "health_bonus": 431, "magic_defense": 105, "resistance": 22, "strength": 8, "vitality": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"attack": 24, "defense": 105, "double_attack_resistance": 17, "health_bonus": 431, "magic_defense": 105, "resistance": 22, "strength": 8, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 30, "defense": 63, "double_attack_resistance": 10, "health_bonus": 258, "magic_defense": 63, "resistance": 13, "strength": 5, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"attack": 30, "defense": 63, "double_attack_resistance": 10, "health_bonus": 258, "magic_defense": 63, "resistance": 13, "strength": 5, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 36, "defense": 42, "double_attack_resistance": 7, "health_bonus": 172, "magic_defense": 42, "resistance": 9, "strength": 6, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"attack": 36, "defense": 42, "double_attack_resistance": 7, "health_bonus": 172, "magic_defense": 42, "resistance": 9, "strength": 6, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 18, "defense": 84, "double_attack_resistance": 14, "health_bonus": 345, "magic_defense": 84, "resistance": 18, "strength": 5, "vitality": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"attack": 18, "defense": 84, "double_attack_resistance": 14, "health_bonus": 345, "magic_defense": 84, "resistance": 18, "strength": 5, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 12, "defense": 126, "double_attack_resistance": 22, "health_bonus": 519, "magic_defense": 126, "resistance": 28, "strength": 6, "vitality": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"attack": 12, "defense": 126, "double_attack_resistance": 22, "health_bonus": 519, "magic_defense": 126, "resistance": 28, "strength": 6, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Barbarian)';

-- Barbarian: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'helmet', CAST('[1]' AS JSON), 1,
       'head', 50, CAST('{"attack": 88, "defense": 270, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 621, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 16, "stun_resist": 6, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"attack": 88, "defense": 270, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 621, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 16, "stun_resist": 6, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"attack": 66, "defense": 450, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 1036, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 27, "stun_resist": 4, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"attack": 66, "defense": 450, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 1036, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 27, "stun_resist": 4, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 154, "defense": 180, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 414, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"attack": 154, "defense": 180, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 414, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"attack": 66, "defense": 375, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 862, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 19, "stun_resist": 4, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"attack": 66, "defense": 375, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 862, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 19, "stun_resist": 4, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"attack": 66, "defense": 225, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 517, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"attack": 66, "defense": 225, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 517, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Barbarian)';

-- Barbarian: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 52, "defense": 62, "double_attack_resistance": 20, "health_bonus": 345, "ignore_dodge": 1, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "strength": 13, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"attack": 52, "defense": 62, "double_attack_resistance": 20, "health_bonus": 345, "ignore_dodge": 1, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "strength": 13, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 65, "defense": 37, "double_attack_resistance": 12, "health_bonus": 207, "ignore_dodge": 2, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 9, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"attack": 65, "defense": 37, "double_attack_resistance": 12, "health_bonus": 207, "ignore_dodge": 2, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 9, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 78, "defense": 25, "double_attack_resistance": 8, "health_bonus": 138, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"attack": 78, "defense": 25, "double_attack_resistance": 8, "health_bonus": 138, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 39, "defense": 50, "double_attack_resistance": 16, "health_bonus": 276, "ignore_dodge": 1, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "strength": 8, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"attack": 39, "defense": 50, "double_attack_resistance": 16, "health_bonus": 276, "ignore_dodge": 1, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "strength": 8, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 26, "defense": 76, "double_attack_resistance": 24, "health_bonus": 414, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"attack": 26, "defense": 76, "double_attack_resistance": 24, "health_bonus": 414, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Barbarian)';

-- Barbarian: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'helmet', CAST('[1]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 22, "defense": 261, "healing_bonus": 3, "health_bonus": 600, "magic_defense": 216, "mana_bonus": 180, "pve_damage": 4, "strength": 18, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 22, "defense": 261, "healing_bonus": 3, "health_bonus": 600, "magic_defense": 216, "mana_bonus": 180, "pve_damage": 4, "strength": 18, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 16, "defense": 436, "healing_bonus": 4, "health_bonus": 1002, "lifesteal": 3, "magic_defense": 360, "mana_bonus": 300, "pve_damage": 6, "strength": 28, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 16, "defense": 436, "healing_bonus": 4, "health_bonus": 1002, "lifesteal": 3, "magic_defense": 360, "mana_bonus": 300, "pve_damage": 6, "strength": 28, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 40, "defense": 174, "healing_bonus": 3, "health_bonus": 400, "magic_defense": 144, "mana_bonus": 120, "pve_damage": 4, "strength": 16, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 40, "defense": 174, "healing_bonus": 3, "health_bonus": 400, "magic_defense": 144, "mana_bonus": 120, "pve_damage": 4, "strength": 16, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 16, "defense": 362, "health_bonus": 833, "magic_defense": 300, "mana_bonus": 250, "strength": 22, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 16, "defense": 362, "health_bonus": 833, "magic_defense": 300, "mana_bonus": 250, "strength": 22, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 16, "defense": 217, "health_bonus": 500, "magic_defense": 180, "mana_bonus": 150, "movement": 4, "strength": 16, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 16, "defense": 217, "health_bonus": 500, "magic_defense": 180, "mana_bonus": 150, "movement": 4, "strength": 16, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Barbarian)';

-- Barbarian: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 50, "healing_bonus": 3, "health_bonus": 316, "magic_defense": 50, "mana_bonus": 150, "strength": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 50, "healing_bonus": 3, "health_bonus": 316, "magic_defense": 50, "mana_bonus": 150, "strength": 16}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "attack": 72, "defense": 30, "health_bonus": 189, "magic_defense": 30, "mana_bonus": 90, "strength": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 25, "attack": 72, "defense": 30, "health_bonus": 189, "magic_defense": 30, "mana_bonus": 90, "strength": 10}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 20, "healing_bonus": 4, "health_bonus": 126, "magic_defense": 20, "mana_bonus": 60, "strength": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 20, "healing_bonus": 4, "health_bonus": 126, "magic_defense": 20, "mana_bonus": 60, "strength": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 40, "healing_bonus": 3, "health_bonus": 253, "magic_defense": 40, "mana_bonus": 120, "strength": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 40, "healing_bonus": 3, "health_bonus": 253, "magic_defense": 40, "mana_bonus": 120, "strength": 10}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "attack": 29, "defense": 60, "health_bonus": 381, "magic_defense": 60, "mana_bonus": 180, "strength": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 10, "attack": 29, "defense": 60, "health_bonus": 381, "magic_defense": 60, "mana_bonus": 180, "strength": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Caçador (Barbarian)';

-- Vendedor de Barbarian
INSERT INTO npc_templates (npc_name, level, max_health, max_mana, is_attackable, is_hostile, has_vendor,
                           has_quest_dialog, dialog_title, dialog_text, anim_states_json, interaction_radius)
SELECT 'Arsenal Nv 50 (Barbarian)', 50, 1000, 100, 0, 0, 1, 1, 'Arsenal de Bárbaro',
       'Os conjuntos mais fortes para Bárbaro de nível 50: Fúria, Bastião, Gladiador e Caçador.',
       CAST('{"idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle", "walk": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd", "death_ms": 1500}' AS JSON),
       300
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Barbarian)');
SET @tpl := (SELECT npc_template_id FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Barbarian)' ORDER BY npc_template_id LIMIT 1);
INSERT INTO npc_vendors (npc_template_id, vendor_display_name, sell_rate_percent)
SELECT @tpl, 'Arsenal Nv 50 (Barbarian)', 50 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM npc_vendors WHERE npc_template_id = @tpl);
SET @vendor := (SELECT vendor_id FROM npc_vendors WHERE npc_template_id = @tpl);
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 0, 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 1, 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 2, 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 3, 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 4, 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 5, 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 6, 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 7, 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 8, 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 9, 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 10, 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 11, 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 12, 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 13, 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 14, 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 15, 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 16, 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 17, 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 18, 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 19, 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 20, 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 21, 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 22, 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 23, 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 24, 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 25, 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 26, 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 27, 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 28, 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 29, 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 30, 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 31, 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 32, 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 33, 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 34, 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 35, 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 36, 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 37, 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 38, 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 39, 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Barbarian)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Templar (Templário) ==============================

-- Templar: conjunto da Fúria (Ofensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'helmet', CAST('[2]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 24, "attack": 108, "critical": 24, "defense": 277, "double_attack_rate": 22, "health_bonus": 514, "magic_defense": 237, "mana_bonus": 108, "strength": 9, "vitality": 19}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 108, "critical": 24, "defense": 277, "double_attack_rate": 22, "health_bonus": 514, "magic_defense": 237, "mana_bonus": 108, "strength": 9, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 463, "double_attack_rate": 16, "health_bonus": 859, "magic_defense": 397, "mana_bonus": 180, "strength": 14, "vitality": 33}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 463, "double_attack_rate": 16, "health_bonus": 859, "magic_defense": 397, "mana_bonus": 180, "strength": 14, "vitality": 33}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "attack": 189, "critical": 42, "defense": 184, "double_attack_rate": 40, "health_bonus": 343, "magic_defense": 158, "mana_bonus": 72, "strength": 8, "vitality": 17}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 42, "attack": 189, "critical": 42, "defense": 184, "double_attack_rate": 40, "health_bonus": 343, "magic_defense": 158, "mana_bonus": 72, "strength": 8, "vitality": 17}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 385, "double_attack_rate": 16, "health_bonus": 715, "magic_defense": 330, "mana_bonus": 150, "strength": 11, "vitality": 24}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 385, "double_attack_rate": 16, "health_bonus": 715, "magic_defense": 330, "mana_bonus": 150, "strength": 11, "vitality": 24}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 231, "double_attack_rate": 16, "health_bonus": 429, "magic_defense": 198, "mana_bonus": 90, "movement": 3, "strength": 8, "vitality": 17}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 231, "double_attack_rate": 16, "health_bonus": 429, "magic_defense": 198, "mana_bonus": 90, "movement": 3, "strength": 8, "vitality": 17}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Templar)';

-- Templar: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "attack": 66, "critical": 17, "defense": 55, "double_attack_rate": 16, "health_bonus": 247, "magic_defense": 55, "vitality": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 16, "attack": 66, "critical": 17, "defense": 55, "double_attack_rate": 16, "health_bonus": 247, "magic_defense": 55, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "attack": 82, "critical": 22, "defense": 33, "double_attack_rate": 20, "health_bonus": 148, "magic_defense": 33, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 82, "critical": 22, "defense": 33, "double_attack_rate": 20, "health_bonus": 148, "magic_defense": 33, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "attack": 100, "critical": 28, "defense": 22, "double_attack_rate": 24, "health_bonus": 99, "magic_defense": 22, "vitality": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 24, "attack": 100, "critical": 28, "defense": 22, "double_attack_rate": 24, "health_bonus": 99, "magic_defense": 22, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "attack": 49, "critical": 13, "defense": 44, "double_attack_rate": 12, "health_bonus": 198, "magic_defense": 44, "vitality": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 12, "attack": 49, "critical": 13, "defense": 44, "double_attack_rate": 12, "health_bonus": 198, "magic_defense": 44, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "attack": 33, "critical": 8, "defense": 66, "double_attack_rate": 8, "health_bonus": 298, "magic_defense": 66, "vitality": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 8, "attack": 33, "critical": 8, "defense": 66, "double_attack_rate": 8, "health_bonus": 298, "magic_defense": 66, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Templar)';

-- Templar: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'helmet', CAST('[2]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 1, "attack": 52, "defense": 376, "double_attack_resistance": 19, "health_bonus": 732, "magic_defense": 336, "mana_bonus": 108, "resistance": 23, "vitality": 30}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 52, "defense": 376, "double_attack_resistance": 19, "health_bonus": 732, "magic_defense": 336, "mana_bonus": 108, "resistance": 23, "vitality": 30}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 4, "attack": 39, "defense": 629, "double_attack_resistance": 35, "health_bonus": 1223, "magic_defense": 563, "mana_bonus": 180, "resistance": 41, "vitality": 49}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 4, "attack": 39, "defense": 629, "double_attack_resistance": 35, "health_bonus": 1223, "magic_defense": 563, "mana_bonus": 180, "resistance": 41, "vitality": 49}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 91, "defense": 250, "double_attack_resistance": 13, "health_bonus": 488, "magic_defense": 224, "mana_bonus": 72, "resistance": 15, "vitality": 27}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"attack": 91, "defense": 250, "double_attack_resistance": 13, "health_bonus": 488, "magic_defense": 224, "mana_bonus": 72, "resistance": 15, "vitality": 27}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 2, "attack": 39, "defense": 522, "double_attack_resistance": 27, "health_bonus": 1017, "magic_defense": 467, "mana_bonus": 150, "resistance": 32, "vitality": 37}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 2, "attack": 39, "defense": 522, "double_attack_resistance": 27, "health_bonus": 1017, "magic_defense": 467, "mana_bonus": 150, "resistance": 32, "vitality": 37}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 1, "attack": 39, "defense": 313, "double_attack_resistance": 16, "health_bonus": 610, "magic_defense": 280, "mana_bonus": 90, "resistance": 19, "vitality": 27}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 39, "defense": 313, "double_attack_resistance": 16, "health_bonus": 610, "magic_defense": 280, "mana_bonus": 90, "resistance": 19, "vitality": 27}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Templar)';

-- Templar: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 24, "defense": 115, "double_attack_resistance": 17, "health_bonus": 412, "magic_defense": 115, "resistance": 22, "vitality": 23}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"attack": 24, "defense": 115, "double_attack_resistance": 17, "health_bonus": 412, "magic_defense": 115, "resistance": 22, "vitality": 23}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 30, "defense": 69, "double_attack_resistance": 10, "health_bonus": 247, "magic_defense": 69, "resistance": 13, "vitality": 16}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"attack": 30, "defense": 69, "double_attack_resistance": 10, "health_bonus": 247, "magic_defense": 69, "resistance": 13, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 36, "defense": 46, "double_attack_resistance": 7, "health_bonus": 165, "magic_defense": 46, "resistance": 9, "vitality": 18}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"attack": 36, "defense": 46, "double_attack_resistance": 7, "health_bonus": 165, "magic_defense": 46, "resistance": 9, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 18, "defense": 92, "double_attack_resistance": 14, "health_bonus": 330, "magic_defense": 92, "resistance": 18, "vitality": 15}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"attack": 18, "defense": 92, "double_attack_resistance": 14, "health_bonus": 330, "magic_defense": 92, "resistance": 18, "vitality": 15}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 12, "defense": 140, "double_attack_resistance": 22, "health_bonus": 496, "magic_defense": 140, "resistance": 28, "vitality": 18}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"attack": 12, "defense": 140, "double_attack_resistance": 22, "health_bonus": 496, "magic_defense": 140, "resistance": 28, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Templar)';

-- Templar: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'helmet', CAST('[2]' AS JSON), 1,
       'head', 50, CAST('{"attack": 88, "defense": 297, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 594, "ignore_dodge": 2, "magic_defense": 257, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6, "vitality": 16}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"attack": 88, "defense": 297, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 594, "ignore_dodge": 2, "magic_defense": 257, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"attack": 66, "defense": 496, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 990, "ignore_dodge": 1, "magic_defense": 431, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4, "vitality": 27}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"attack": 66, "defense": 496, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 990, "ignore_dodge": 1, "magic_defense": 431, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4, "vitality": 27}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 154, "defense": 198, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 396, "ignore_dodge": 5, "magic_defense": 171, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"attack": 154, "defense": 198, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 396, "ignore_dodge": 5, "magic_defense": 171, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"attack": 66, "defense": 412, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 825, "ignore_dodge": 1, "magic_defense": 357, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4, "vitality": 19}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"attack": 66, "defense": 412, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 825, "ignore_dodge": 1, "magic_defense": 357, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"attack": 66, "defense": 247, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 495, "ignore_dodge": 1, "magic_defense": 214, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"attack": 66, "defense": 247, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 495, "ignore_dodge": 1, "magic_defense": 214, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Templar)';

-- Templar: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 52, "defense": 68, "double_attack_resistance": 20, "health_bonus": 330, "ignore_dodge": 1, "magic_defense": 68, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5, "vitality": 13}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"attack": 52, "defense": 68, "double_attack_resistance": 20, "health_bonus": 330, "ignore_dodge": 1, "magic_defense": 68, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 65, "defense": 41, "double_attack_resistance": 12, "health_bonus": 198, "ignore_dodge": 2, "magic_defense": 41, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 9}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"attack": 65, "defense": 41, "double_attack_resistance": 12, "health_bonus": 198, "ignore_dodge": 2, "magic_defense": 41, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 9}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 78, "defense": 27, "double_attack_resistance": 8, "health_bonus": 132, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 27, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"attack": 78, "defense": 27, "double_attack_resistance": 8, "health_bonus": 132, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 27, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 39, "defense": 55, "double_attack_resistance": 16, "health_bonus": 264, "ignore_dodge": 1, "magic_defense": 55, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2, "vitality": 8}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"attack": 39, "defense": 55, "double_attack_resistance": 16, "health_bonus": 264, "ignore_dodge": 1, "magic_defense": 55, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 26, "defense": 84, "double_attack_resistance": 24, "health_bonus": 396, "magic_defense": 84, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"attack": 26, "defense": 84, "double_attack_resistance": 24, "health_bonus": 396, "magic_defense": 84, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Templar)';

-- Templar: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'helmet', CAST('[2]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 17, "defense": 287, "healing_bonus": 3, "health_bonus": 574, "magic_defense": 237, "mana_bonus": 180, "pve_damage": 4, "strength": 7, "vitality": 18}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 17, "defense": 287, "healing_bonus": 3, "health_bonus": 574, "magic_defense": 237, "mana_bonus": 180, "pve_damage": 4, "strength": 7, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 13, "defense": 480, "healing_bonus": 4, "health_bonus": 959, "lifesteal": 3, "magic_defense": 397, "mana_bonus": 300, "pve_damage": 6, "strength": 13, "vitality": 28}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 13, "defense": 480, "healing_bonus": 4, "health_bonus": 959, "lifesteal": 3, "magic_defense": 397, "mana_bonus": 300, "pve_damage": 6, "strength": 13, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 32, "defense": 191, "healing_bonus": 3, "health_bonus": 382, "magic_defense": 158, "mana_bonus": 120, "pve_damage": 4, "strength": 6, "vitality": 16}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 32, "defense": 191, "healing_bonus": 3, "health_bonus": 382, "magic_defense": 158, "mana_bonus": 120, "pve_damage": 4, "strength": 6, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 398, "health_bonus": 797, "magic_defense": 330, "mana_bonus": 250, "strength": 8, "vitality": 22}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 398, "health_bonus": 797, "magic_defense": 330, "mana_bonus": 250, "strength": 8, "vitality": 22}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 239, "health_bonus": 478, "magic_defense": 198, "mana_bonus": 150, "movement": 4, "strength": 6, "vitality": 16}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 239, "health_bonus": 478, "magic_defense": 198, "mana_bonus": 150, "movement": 4, "strength": 6, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Templar)';

-- Templar: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 55, "healing_bonus": 3, "health_bonus": 302, "magic_defense": 55, "mana_bonus": 150, "vitality": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 55, "healing_bonus": 3, "health_bonus": 302, "magic_defense": 55, "mana_bonus": 150, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "attack": 72, "defense": 33, "health_bonus": 181, "magic_defense": 33, "mana_bonus": 90, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 25, "attack": 72, "defense": 33, "health_bonus": 181, "magic_defense": 33, "mana_bonus": 90, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 22, "healing_bonus": 4, "health_bonus": 121, "magic_defense": 22, "mana_bonus": 60, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 22, "healing_bonus": 4, "health_bonus": 121, "magic_defense": 22, "mana_bonus": 60, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 44, "healing_bonus": 3, "health_bonus": 242, "magic_defense": 44, "mana_bonus": 120, "vitality": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 44, "healing_bonus": 3, "health_bonus": 242, "magic_defense": 44, "mana_bonus": 120, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "attack": 29, "defense": 66, "health_bonus": 364, "magic_defense": 66, "mana_bonus": 180, "vitality": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 10, "attack": 29, "defense": 66, "health_bonus": 364, "magic_defense": 66, "mana_bonus": 180, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Caçador (Templar)';

-- Vendedor de Templar
INSERT INTO npc_templates (npc_name, level, max_health, max_mana, is_attackable, is_hostile, has_vendor,
                           has_quest_dialog, dialog_title, dialog_text, anim_states_json, interaction_radius)
SELECT 'Arsenal Nv 50 (Templar)', 50, 1000, 100, 0, 0, 1, 1, 'Arsenal de Templário',
       'Os conjuntos mais fortes para Templário de nível 50: Fúria, Bastião, Gladiador e Caçador.',
       CAST('{"idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle", "walk": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd", "death_ms": 1500}' AS JSON),
       300
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Templar)');
SET @tpl := (SELECT npc_template_id FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Templar)' ORDER BY npc_template_id LIMIT 1);
INSERT INTO npc_vendors (npc_template_id, vendor_display_name, sell_rate_percent)
SELECT @tpl, 'Arsenal Nv 50 (Templar)', 50 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM npc_vendors WHERE npc_template_id = @tpl);
SET @vendor := (SELECT vendor_id FROM npc_vendors WHERE npc_template_id = @tpl);
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 0, 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 1, 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 2, 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 3, 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 4, 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 5, 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 6, 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 7, 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 8, 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 9, 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 10, 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 11, 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 12, 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 13, 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 14, 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 15, 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 16, 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 17, 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 18, 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 19, 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 20, 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 21, 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 22, 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 23, 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 24, 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 25, 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 26, 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 27, 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 28, 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 29, 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 30, 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 31, 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 32, 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 33, 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 34, 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 35, 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 36, 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 37, 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 38, 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 39, 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Templar)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== DarkMage (Mago Sombrio) ==============================

-- DarkMage: conjunto da Fúria (Ofensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'helmet', CAST('[3]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 24, "critical": 36, "defense": 289, "double_attack_rate": 17, "health_bonus": 561, "intelligence": 19, "luck": 9, "magic_attack": 108, "magic_defense": 248, "mana_bonus": 172}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 36, "defense": 289, "double_attack_rate": 17, "health_bonus": 561, "intelligence": 19, "luck": 9, "magic_attack": 108, "magic_defense": 248, "mana_bonus": 172}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 27, "defense": 485, "double_attack_rate": 13, "health_bonus": 937, "intelligence": 33, "luck": 14, "magic_attack": 81, "magic_defense": 415, "mana_bonus": 289}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 27, "defense": 485, "double_attack_rate": 13, "health_bonus": 937, "intelligence": 33, "luck": 14, "magic_attack": 81, "magic_defense": 415, "mana_bonus": 289}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 63, "defense": 193, "double_attack_rate": 32, "health_bonus": 374, "intelligence": 17, "luck": 8, "magic_attack": 189, "magic_defense": 165, "mana_bonus": 115}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 63, "defense": 193, "double_attack_rate": 32, "health_bonus": 374, "intelligence": 17, "luck": 8, "magic_attack": 189, "magic_defense": 165, "mana_bonus": 115}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 27, "defense": 402, "double_attack_rate": 13, "health_bonus": 780, "intelligence": 24, "luck": 11, "magic_attack": 81, "magic_defense": 345, "mana_bonus": 240}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 27, "defense": 402, "double_attack_rate": 13, "health_bonus": 780, "intelligence": 24, "luck": 11, "magic_attack": 81, "magic_defense": 345, "mana_bonus": 240}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 27, "defense": 241, "double_attack_rate": 13, "health_bonus": 468, "intelligence": 17, "luck": 8, "magic_attack": 81, "magic_defense": 207, "mana_bonus": 144, "movement": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 27, "defense": 241, "double_attack_rate": 13, "health_bonus": 468, "intelligence": 17, "luck": 8, "magic_attack": 81, "magic_defense": 207, "mana_bonus": 144, "movement": 3}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (DarkMage)';

-- DarkMage: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 26, "defense": 57, "double_attack_rate": 12, "health_bonus": 270, "intelligence": 19, "magic_attack": 66, "magic_defense": 57}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 26, "defense": 57, "double_attack_rate": 12, "health_bonus": 270, "intelligence": 19, "magic_attack": 66, "magic_defense": 57}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 33, "defense": 34, "double_attack_rate": 16, "health_bonus": 162, "intelligence": 12, "magic_attack": 82, "magic_defense": 34}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 33, "defense": 34, "double_attack_rate": 16, "health_bonus": 162, "intelligence": 12, "magic_attack": 82, "magic_defense": 34}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 41, "defense": 23, "double_attack_rate": 21, "health_bonus": 108, "intelligence": 14, "magic_attack": 100, "magic_defense": 23}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 41, "defense": 23, "double_attack_rate": 21, "health_bonus": 108, "intelligence": 14, "magic_attack": 100, "magic_defense": 23}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 19, "defense": 46, "double_attack_rate": 9, "health_bonus": 216, "intelligence": 11, "magic_attack": 49, "magic_defense": 46}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 19, "defense": 46, "double_attack_rate": 9, "health_bonus": 216, "intelligence": 11, "magic_attack": 49, "magic_defense": 46}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 13, "defense": 70, "double_attack_rate": 6, "health_bonus": 324, "intelligence": 14, "magic_attack": 33, "magic_defense": 70}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 13, "defense": 70, "double_attack_rate": 6, "health_bonus": 324, "intelligence": 14, "magic_attack": 33, "magic_defense": 70}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (DarkMage)';

-- DarkMage: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'helmet', CAST('[3]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 1, "defense": 393, "double_attack_resistance": 19, "health_bonus": 799, "intelligence": 12, "magic_attack": 52, "magic_defense": 351, "mana_bonus": 172, "resistance": 23, "vitality": 18}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 1, "defense": 393, "double_attack_resistance": 19, "health_bonus": 799, "intelligence": 12, "magic_attack": 52, "magic_defense": 351, "mana_bonus": 172, "resistance": 23, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 4, "defense": 657, "double_attack_resistance": 35, "health_bonus": 1333, "intelligence": 21, "magic_attack": 39, "magic_defense": 589, "mana_bonus": 289, "resistance": 41, "vitality": 28}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 4, "defense": 657, "double_attack_resistance": 35, "health_bonus": 1333, "intelligence": 21, "magic_attack": 39, "magic_defense": 589, "mana_bonus": 289, "resistance": 41, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"defense": 262, "double_attack_resistance": 13, "health_bonus": 532, "intelligence": 11, "magic_attack": 91, "magic_defense": 234, "mana_bonus": 115, "resistance": 15, "vitality": 16}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"defense": 262, "double_attack_resistance": 13, "health_bonus": 532, "intelligence": 11, "magic_attack": 91, "magic_defense": 234, "mana_bonus": 115, "resistance": 15, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 2, "defense": 546, "double_attack_resistance": 27, "health_bonus": 1110, "intelligence": 15, "magic_attack": 39, "magic_defense": 488, "mana_bonus": 240, "resistance": 32, "vitality": 22}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 2, "defense": 546, "double_attack_resistance": 27, "health_bonus": 1110, "intelligence": 15, "magic_attack": 39, "magic_defense": 488, "mana_bonus": 240, "resistance": 32, "vitality": 22}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 1, "defense": 327, "double_attack_resistance": 16, "health_bonus": 666, "intelligence": 11, "magic_attack": 39, "magic_defense": 293, "mana_bonus": 144, "resistance": 19, "vitality": 16}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 1, "defense": 327, "double_attack_resistance": 16, "health_bonus": 666, "intelligence": 11, "magic_attack": 39, "magic_defense": 293, "mana_bonus": 144, "resistance": 19, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (DarkMage)';

-- DarkMage: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"defense": 120, "double_attack_resistance": 17, "health_bonus": 450, "intelligence": 8, "magic_attack": 24, "magic_defense": 120, "resistance": 22, "vitality": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"defense": 120, "double_attack_resistance": 17, "health_bonus": 450, "intelligence": 8, "magic_attack": 24, "magic_defense": 120, "resistance": 22, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"defense": 72, "double_attack_resistance": 10, "health_bonus": 270, "intelligence": 5, "magic_attack": 30, "magic_defense": 72, "resistance": 13, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"defense": 72, "double_attack_resistance": 10, "health_bonus": 270, "intelligence": 5, "magic_attack": 30, "magic_defense": 72, "resistance": 13, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"defense": 48, "double_attack_resistance": 7, "health_bonus": 180, "intelligence": 6, "magic_attack": 36, "magic_defense": 48, "resistance": 9, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"defense": 48, "double_attack_resistance": 7, "health_bonus": 180, "intelligence": 6, "magic_attack": 36, "magic_defense": 48, "resistance": 9, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"defense": 96, "double_attack_resistance": 14, "health_bonus": 360, "intelligence": 5, "magic_attack": 18, "magic_defense": 96, "resistance": 18, "vitality": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"defense": 96, "double_attack_resistance": 14, "health_bonus": 360, "intelligence": 5, "magic_attack": 18, "magic_defense": 96, "resistance": 18, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"defense": 147, "double_attack_resistance": 22, "health_bonus": 540, "intelligence": 6, "magic_attack": 12, "magic_defense": 147, "resistance": 28, "vitality": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"defense": 147, "double_attack_resistance": 22, "health_bonus": 540, "intelligence": 6, "magic_attack": 12, "magic_defense": 147, "resistance": 28, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (DarkMage)';

-- DarkMage: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'helmet', CAST('[3]' AS JSON), 1,
       'head', 50, CAST('{"defense": 310, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 648, "ignore_dodge": 2, "intelligence": 16, "luck": 7, "magic_attack": 88, "magic_defense": 269, "mana_bonus": 172, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"defense": 310, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 648, "ignore_dodge": 2, "intelligence": 16, "luck": 7, "magic_attack": 88, "magic_defense": 269, "mana_bonus": 172, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"defense": 519, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 1080, "ignore_dodge": 1, "intelligence": 27, "luck": 13, "magic_attack": 66, "magic_defense": 450, "mana_bonus": 289, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"defense": 519, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 1080, "ignore_dodge": 1, "intelligence": 27, "luck": 13, "magic_attack": 66, "magic_defense": 450, "mana_bonus": 289, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"defense": 207, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 432, "ignore_dodge": 5, "intelligence": 14, "luck": 6, "magic_attack": 154, "magic_defense": 179, "mana_bonus": 115, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"defense": 207, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 432, "ignore_dodge": 5, "intelligence": 14, "luck": 6, "magic_attack": 154, "magic_defense": 179, "mana_bonus": 115, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"defense": 431, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 900, "ignore_dodge": 1, "intelligence": 19, "luck": 8, "magic_attack": 66, "magic_defense": 373, "mana_bonus": 240, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"defense": 431, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 900, "ignore_dodge": 1, "intelligence": 19, "luck": 8, "magic_attack": 66, "magic_defense": 373, "mana_bonus": 240, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"defense": 258, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 540, "ignore_dodge": 1, "intelligence": 14, "luck": 6, "magic_attack": 66, "magic_defense": 224, "mana_bonus": 144, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"defense": 258, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 540, "ignore_dodge": 1, "intelligence": 14, "luck": 6, "magic_attack": 66, "magic_defense": 224, "mana_bonus": 144, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (DarkMage)';

-- DarkMage: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"defense": 72, "double_attack_resistance": 20, "health_bonus": 360, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 52, "magic_defense": 72, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"defense": 72, "double_attack_resistance": 20, "health_bonus": 360, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 52, "magic_defense": 72, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"defense": 43, "double_attack_resistance": 12, "health_bonus": 216, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 65, "magic_defense": 43, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"defense": 43, "double_attack_resistance": 12, "health_bonus": 216, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 65, "magic_defense": 43, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"defense": 28, "double_attack_resistance": 8, "health_bonus": 144, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 78, "magic_defense": 28, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"defense": 28, "double_attack_resistance": 8, "health_bonus": 144, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 78, "magic_defense": 28, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"defense": 57, "double_attack_resistance": 16, "health_bonus": 288, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 39, "magic_defense": 57, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"defense": 57, "double_attack_resistance": 16, "health_bonus": 288, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 39, "magic_defense": 57, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"defense": 88, "double_attack_resistance": 24, "health_bonus": 432, "intelligence": 10, "magic_attack": 26, "magic_defense": 88, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"defense": 88, "double_attack_resistance": 24, "health_bonus": 432, "intelligence": 10, "magic_attack": 26, "magic_defense": 88, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (DarkMage)';

-- DarkMage: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'helmet', CAST('[3]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "buff_duration": 4, "critical": 26, "defense": 300, "healing_bonus": 3, "health_bonus": 626, "intelligence": 18, "luck": 7, "magic_attack": 106, "magic_defense": 248, "mana_bonus": 288, "pve_damage": 4}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 32, "buff_duration": 4, "critical": 26, "defense": 300, "healing_bonus": 3, "health_bonus": 626, "intelligence": 18, "luck": 7, "magic_attack": 106, "magic_defense": 248, "mana_bonus": 288, "pve_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "buff_duration": 7, "critical": 19, "defense": 501, "healing_bonus": 4, "health_bonus": 1045, "intelligence": 28, "lifesteal": 3, "luck": 13, "magic_attack": 79, "magic_defense": 415, "mana_bonus": 480, "pve_damage": 6}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "buff_duration": 7, "critical": 19, "defense": 501, "healing_bonus": 4, "health_bonus": 1045, "intelligence": 28, "lifesteal": 3, "luck": 13, "magic_attack": 79, "magic_defense": 415, "mana_bonus": 480, "pve_damage": 6}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "buff_duration": 4, "critical": 49, "defense": 200, "healing_bonus": 3, "health_bonus": 417, "intelligence": 16, "luck": 6, "magic_attack": 187, "magic_defense": 165, "mana_bonus": 192, "pve_damage": 4}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 56, "buff_duration": 4, "critical": 49, "defense": 200, "healing_bonus": 3, "health_bonus": 417, "intelligence": 16, "luck": 6, "magic_attack": 187, "magic_defense": 165, "mana_bonus": 192, "pve_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "critical": 19, "defense": 416, "health_bonus": 870, "intelligence": 22, "luck": 8, "magic_attack": 79, "magic_defense": 345, "mana_bonus": 400}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 19, "defense": 416, "health_bonus": 870, "intelligence": 22, "luck": 8, "magic_attack": 79, "magic_defense": 345, "mana_bonus": 400}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "critical": 19, "defense": 250, "health_bonus": 522, "intelligence": 16, "luck": 6, "magic_attack": 79, "magic_defense": 207, "mana_bonus": 240, "movement": 4}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 19, "defense": 250, "health_bonus": 522, "intelligence": 16, "luck": 6, "magic_attack": 79, "magic_defense": 207, "mana_bonus": 240, "movement": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (DarkMage)';

-- DarkMage: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "buff_duration": 3, "defense": 57, "healing_bonus": 3, "health_bonus": 330, "intelligence": 16, "magic_attack": 58, "magic_defense": 57, "mana_bonus": 240}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 20, "buff_duration": 3, "defense": 57, "healing_bonus": 3, "health_bonus": 330, "intelligence": 16, "magic_attack": 58, "magic_defense": 57, "mana_bonus": 240}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "defense": 34, "health_bonus": 198, "intelligence": 10, "magic_attack": 72, "magic_defense": 34, "mana_bonus": 144}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 25, "defense": 34, "health_bonus": 198, "intelligence": 10, "magic_attack": 72, "magic_defense": 34, "mana_bonus": 144}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "buff_duration": 4, "defense": 23, "healing_bonus": 4, "health_bonus": 132, "intelligence": 12, "magic_attack": 88, "magic_defense": 23, "mana_bonus": 96}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 30, "buff_duration": 4, "defense": 23, "healing_bonus": 4, "health_bonus": 132, "intelligence": 12, "magic_attack": 88, "magic_defense": 23, "mana_bonus": 96}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "buff_duration": 3, "defense": 46, "healing_bonus": 3, "health_bonus": 264, "intelligence": 10, "magic_attack": 43, "magic_defense": 46, "mana_bonus": 192}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 15, "buff_duration": 3, "defense": 46, "healing_bonus": 3, "health_bonus": 264, "intelligence": 10, "magic_attack": 43, "magic_defense": 46, "mana_bonus": 192}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "defense": 70, "health_bonus": 396, "intelligence": 12, "magic_attack": 29, "magic_defense": 70, "mana_bonus": 288}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 10, "defense": 70, "health_bonus": 396, "intelligence": 12, "magic_attack": 29, "magic_defense": 70, "mana_bonus": 288}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Caçador (DarkMage)';

-- Vendedor de DarkMage
INSERT INTO npc_templates (npc_name, level, max_health, max_mana, is_attackable, is_hostile, has_vendor,
                           has_quest_dialog, dialog_title, dialog_text, anim_states_json, interaction_radius)
SELECT 'Arsenal Nv 50 (DarkMage)', 50, 1000, 100, 0, 0, 1, 1, 'Arsenal de Mago Sombrio',
       'Os conjuntos mais fortes para Mago Sombrio de nível 50: Fúria, Bastião, Gladiador e Caçador.',
       CAST('{"idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle", "walk": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd", "death_ms": 1500}' AS JSON),
       300
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (DarkMage)');
SET @tpl := (SELECT npc_template_id FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (DarkMage)' ORDER BY npc_template_id LIMIT 1);
INSERT INTO npc_vendors (npc_template_id, vendor_display_name, sell_rate_percent)
SELECT @tpl, 'Arsenal Nv 50 (DarkMage)', 50 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM npc_vendors WHERE npc_template_id = @tpl);
SET @vendor := (SELECT vendor_id FROM npc_vendors WHERE npc_template_id = @tpl);
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 0, 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 1, 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 2, 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 3, 1 FROM item_templates WHERE item_name = 'Calça da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 4, 1 FROM item_templates WHERE item_name = 'Botas da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 5, 1 FROM item_templates WHERE item_name = 'Colar da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 6, 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 7, 1 FROM item_templates WHERE item_name = 'Anel da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 8, 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 9, 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 10, 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 11, 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 12, 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 13, 1 FROM item_templates WHERE item_name = 'Calça do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 14, 1 FROM item_templates WHERE item_name = 'Botas do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 15, 1 FROM item_templates WHERE item_name = 'Colar do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 16, 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 17, 1 FROM item_templates WHERE item_name = 'Anel do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 18, 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 19, 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 20, 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 21, 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 22, 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 23, 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 24, 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 25, 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 26, 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 27, 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 28, 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 29, 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 30, 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 31, 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 32, 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 33, 1 FROM item_templates WHERE item_name = 'Calça do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 34, 1 FROM item_templates WHERE item_name = 'Botas do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 35, 1 FROM item_templates WHERE item_name = 'Colar do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 36, 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 37, 1 FROM item_templates WHERE item_name = 'Anel do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 38, 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 39, 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (DarkMage)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Alchemist (Alquimista) ==============================

-- Alchemist: conjunto da Fúria (Ofensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'helmet', CAST('[4]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 24, "critical": 30, "defense": 277, "double_attack_rate": 13, "health_bonus": 491, "intelligence": 19, "magic_attack": 108, "magic_defense": 216, "mana_bonus": 162, "vitality": 9}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 30, "defense": 277, "double_attack_rate": 13, "health_bonus": 491, "intelligence": 19, "magic_attack": 108, "magic_defense": 216, "mana_bonus": 162, "vitality": 9}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 22, "defense": 463, "double_attack_rate": 9, "health_bonus": 821, "intelligence": 33, "magic_attack": 81, "magic_defense": 360, "mana_bonus": 270, "vitality": 14}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 22, "defense": 463, "double_attack_rate": 9, "health_bonus": 821, "intelligence": 33, "magic_attack": 81, "magic_defense": 360, "mana_bonus": 270, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 54, "defense": 184, "double_attack_rate": 26, "health_bonus": 327, "intelligence": 17, "magic_attack": 189, "magic_defense": 144, "mana_bonus": 108, "vitality": 8}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 54, "defense": 184, "double_attack_rate": 26, "health_bonus": 327, "intelligence": 17, "magic_attack": 189, "magic_defense": 144, "mana_bonus": 108, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 22, "defense": 385, "double_attack_rate": 9, "health_bonus": 682, "intelligence": 24, "magic_attack": 81, "magic_defense": 300, "mana_bonus": 225, "vitality": 11}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 22, "defense": 385, "double_attack_rate": 9, "health_bonus": 682, "intelligence": 24, "magic_attack": 81, "magic_defense": 300, "mana_bonus": 225, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 22, "defense": 231, "double_attack_rate": 9, "health_bonus": 409, "intelligence": 17, "magic_attack": 81, "magic_defense": 180, "mana_bonus": 135, "movement": 3, "vitality": 8}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 22, "defense": 231, "double_attack_rate": 9, "health_bonus": 409, "intelligence": 17, "magic_attack": 81, "magic_defense": 180, "mana_bonus": 135, "movement": 3, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Alchemist)';

-- Alchemist: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 22, "defense": 55, "double_attack_rate": 9, "health_bonus": 236, "intelligence": 19, "magic_attack": 66, "magic_defense": 50}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 22, "defense": 55, "double_attack_rate": 9, "health_bonus": 236, "intelligence": 19, "magic_attack": 66, "magic_defense": 50}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 27, "defense": 33, "double_attack_rate": 12, "health_bonus": 141, "intelligence": 12, "magic_attack": 82, "magic_defense": 30}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 27, "defense": 33, "double_attack_rate": 12, "health_bonus": 141, "intelligence": 12, "magic_attack": 82, "magic_defense": 30}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 34, "defense": 22, "double_attack_rate": 16, "health_bonus": 94, "intelligence": 14, "magic_attack": 100, "magic_defense": 20}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 34, "defense": 22, "double_attack_rate": 16, "health_bonus": 94, "intelligence": 14, "magic_attack": 100, "magic_defense": 20}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 16, "defense": 44, "double_attack_rate": 7, "health_bonus": 189, "intelligence": 11, "magic_attack": 49, "magic_defense": 40}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 16, "defense": 44, "double_attack_rate": 7, "health_bonus": 189, "intelligence": 11, "magic_attack": 49, "magic_defense": 40}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 11, "defense": 66, "double_attack_rate": 4, "health_bonus": 285, "intelligence": 14, "magic_attack": 33, "magic_defense": 60}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 11, "defense": 66, "double_attack_rate": 4, "health_bonus": 285, "intelligence": 14, "magic_attack": 33, "magic_defense": 60}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Alchemist)';

-- Alchemist: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'helmet', CAST('[4]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 1, "defense": 376, "double_attack_resistance": 19, "health_bonus": 699, "intelligence": 12, "magic_attack": 52, "magic_defense": 306, "mana_bonus": 162, "resistance": 23, "vitality": 18}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 1, "defense": 376, "double_attack_resistance": 19, "health_bonus": 699, "intelligence": 12, "magic_attack": 52, "magic_defense": 306, "mana_bonus": 162, "resistance": 23, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 4, "defense": 629, "double_attack_resistance": 35, "health_bonus": 1167, "intelligence": 21, "magic_attack": 39, "magic_defense": 510, "mana_bonus": 270, "resistance": 41, "vitality": 28}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 4, "defense": 629, "double_attack_resistance": 35, "health_bonus": 1167, "intelligence": 21, "magic_attack": 39, "magic_defense": 510, "mana_bonus": 270, "resistance": 41, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"defense": 250, "double_attack_resistance": 13, "health_bonus": 466, "intelligence": 11, "magic_attack": 91, "magic_defense": 204, "mana_bonus": 108, "resistance": 15, "vitality": 16}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"defense": 250, "double_attack_resistance": 13, "health_bonus": 466, "intelligence": 11, "magic_attack": 91, "magic_defense": 204, "mana_bonus": 108, "resistance": 15, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 2, "defense": 522, "double_attack_resistance": 27, "health_bonus": 971, "intelligence": 15, "magic_attack": 39, "magic_defense": 425, "mana_bonus": 225, "resistance": 32, "vitality": 22}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 2, "defense": 522, "double_attack_resistance": 27, "health_bonus": 971, "intelligence": 15, "magic_attack": 39, "magic_defense": 425, "mana_bonus": 225, "resistance": 32, "vitality": 22}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 1, "defense": 313, "double_attack_resistance": 16, "health_bonus": 582, "intelligence": 11, "magic_attack": 39, "magic_defense": 255, "mana_bonus": 135, "resistance": 19, "vitality": 16}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 1, "defense": 313, "double_attack_resistance": 16, "health_bonus": 582, "intelligence": 11, "magic_attack": 39, "magic_defense": 255, "mana_bonus": 135, "resistance": 19, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Alchemist)';

-- Alchemist: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"defense": 115, "double_attack_resistance": 17, "health_bonus": 393, "intelligence": 8, "magic_attack": 24, "magic_defense": 105, "resistance": 22, "vitality": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"defense": 115, "double_attack_resistance": 17, "health_bonus": 393, "intelligence": 8, "magic_attack": 24, "magic_defense": 105, "resistance": 22, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"defense": 69, "double_attack_resistance": 10, "health_bonus": 236, "intelligence": 5, "magic_attack": 30, "magic_defense": 63, "resistance": 13, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"defense": 69, "double_attack_resistance": 10, "health_bonus": 236, "intelligence": 5, "magic_attack": 30, "magic_defense": 63, "resistance": 13, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"defense": 46, "double_attack_resistance": 7, "health_bonus": 157, "intelligence": 6, "magic_attack": 36, "magic_defense": 42, "resistance": 9, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"defense": 46, "double_attack_resistance": 7, "health_bonus": 157, "intelligence": 6, "magic_attack": 36, "magic_defense": 42, "resistance": 9, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"defense": 92, "double_attack_resistance": 14, "health_bonus": 315, "intelligence": 5, "magic_attack": 18, "magic_defense": 84, "resistance": 18, "vitality": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"defense": 92, "double_attack_resistance": 14, "health_bonus": 315, "intelligence": 5, "magic_attack": 18, "magic_defense": 84, "resistance": 18, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"defense": 140, "double_attack_resistance": 22, "health_bonus": 474, "intelligence": 6, "magic_attack": 12, "magic_defense": 126, "resistance": 28, "vitality": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"defense": 140, "double_attack_resistance": 22, "health_bonus": 474, "intelligence": 6, "magic_attack": 12, "magic_defense": 126, "resistance": 28, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Alchemist)';

-- Alchemist: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'helmet', CAST('[4]' AS JSON), 1,
       'head', 50, CAST('{"defense": 297, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 567, "ignore_dodge": 2, "intelligence": 16, "magic_attack": 88, "magic_defense": 234, "mana_bonus": 162, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"defense": 297, "dodge": 8, "double_attack_resistance": 23, "health_bonus": 567, "ignore_dodge": 2, "intelligence": 16, "magic_attack": 88, "magic_defense": 234, "mana_bonus": 162, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"defense": 496, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 946, "ignore_dodge": 1, "intelligence": 27, "magic_attack": 66, "magic_defense": 390, "mana_bonus": 270, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"defense": 496, "dodge": 12, "double_attack_resistance": 41, "health_bonus": 946, "ignore_dodge": 1, "intelligence": 27, "magic_attack": 66, "magic_defense": 390, "mana_bonus": 270, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"defense": 198, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 378, "ignore_dodge": 5, "intelligence": 14, "magic_attack": 154, "magic_defense": 156, "mana_bonus": 108, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"defense": 198, "dodge": 12, "double_attack_resistance": 15, "health_bonus": 378, "ignore_dodge": 5, "intelligence": 14, "magic_attack": 154, "magic_defense": 156, "mana_bonus": 108, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"defense": 412, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 787, "ignore_dodge": 1, "intelligence": 19, "magic_attack": 66, "magic_defense": 325, "mana_bonus": 225, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"defense": 412, "dodge": 20, "double_attack_resistance": 32, "health_bonus": 787, "ignore_dodge": 1, "intelligence": 19, "magic_attack": 66, "magic_defense": 325, "mana_bonus": 225, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"defense": 247, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 472, "ignore_dodge": 1, "intelligence": 14, "magic_attack": 66, "magic_defense": 195, "mana_bonus": 135, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"defense": 247, "dodge": 28, "double_attack_resistance": 19, "health_bonus": 472, "ignore_dodge": 1, "intelligence": 14, "magic_attack": 66, "magic_defense": 195, "mana_bonus": 135, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Alchemist)';

-- Alchemist: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"defense": 68, "double_attack_resistance": 20, "health_bonus": 315, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 52, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"defense": 68, "double_attack_resistance": 20, "health_bonus": 315, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 52, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"defense": 41, "double_attack_resistance": 12, "health_bonus": 189, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 65, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"defense": 41, "double_attack_resistance": 12, "health_bonus": 189, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 65, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"defense": 27, "double_attack_resistance": 8, "health_bonus": 126, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 78, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"defense": 27, "double_attack_resistance": 8, "health_bonus": 126, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 78, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"defense": 55, "double_attack_resistance": 16, "health_bonus": 252, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 39, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"defense": 55, "double_attack_resistance": 16, "health_bonus": 252, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 39, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"defense": 84, "double_attack_resistance": 24, "health_bonus": 378, "intelligence": 10, "magic_attack": 26, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"defense": 84, "double_attack_resistance": 24, "health_bonus": 378, "intelligence": 10, "magic_attack": 26, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Alchemist)';

-- Alchemist: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'helmet', CAST('[4]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "buff_duration": 6, "critical": 22, "defense": 287, "healing_bonus": 6, "health_bonus": 548, "intelligence": 18, "magic_attack": 106, "magic_defense": 216, "mana_bonus": 270, "pve_damage": 4, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 32, "buff_duration": 6, "critical": 22, "defense": 287, "healing_bonus": 6, "health_bonus": 548, "intelligence": 18, "magic_attack": 106, "magic_defense": 216, "mana_bonus": 270, "pve_damage": 4, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "buff_duration": 10, "critical": 16, "defense": 480, "healing_bonus": 8, "health_bonus": 915, "intelligence": 28, "lifesteal": 3, "magic_attack": 79, "magic_defense": 360, "mana_bonus": 450, "pve_damage": 6, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "buff_duration": 10, "critical": 16, "defense": 480, "healing_bonus": 8, "health_bonus": 915, "intelligence": 28, "lifesteal": 3, "magic_attack": 79, "magic_defense": 360, "mana_bonus": 450, "pve_damage": 6, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "buff_duration": 6, "critical": 40, "defense": 191, "healing_bonus": 6, "health_bonus": 365, "intelligence": 16, "magic_attack": 187, "magic_defense": 144, "mana_bonus": 180, "pve_damage": 4, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 56, "buff_duration": 6, "critical": 40, "defense": 191, "healing_bonus": 6, "health_bonus": 365, "intelligence": 16, "magic_attack": 187, "magic_defense": 144, "mana_bonus": 180, "pve_damage": 4, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "critical": 16, "defense": 398, "health_bonus": 761, "intelligence": 22, "magic_attack": 79, "magic_defense": 300, "mana_bonus": 375, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 16, "defense": 398, "health_bonus": 761, "intelligence": 22, "magic_attack": 79, "magic_defense": 300, "mana_bonus": 375, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "critical": 16, "defense": 239, "health_bonus": 456, "intelligence": 16, "magic_attack": 79, "magic_defense": 180, "mana_bonus": 225, "movement": 4, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 16, "defense": 239, "health_bonus": 456, "intelligence": 16, "magic_attack": 79, "magic_defense": 180, "mana_bonus": 225, "movement": 4, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Alchemist)';

-- Alchemist: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "buff_duration": 4, "defense": 55, "healing_bonus": 6, "health_bonus": 288, "intelligence": 16, "magic_attack": 58, "magic_defense": 50, "mana_bonus": 225}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 20, "buff_duration": 4, "defense": 55, "healing_bonus": 6, "health_bonus": 288, "intelligence": 16, "magic_attack": 58, "magic_defense": 50, "mana_bonus": 225}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "defense": 33, "health_bonus": 173, "intelligence": 10, "magic_attack": 72, "magic_defense": 30, "mana_bonus": 135}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 25, "defense": 33, "health_bonus": 173, "intelligence": 10, "magic_attack": 72, "magic_defense": 30, "mana_bonus": 135}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "buff_duration": 7, "defense": 22, "healing_bonus": 8, "health_bonus": 115, "intelligence": 12, "magic_attack": 88, "magic_defense": 20, "mana_bonus": 90}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 30, "buff_duration": 7, "defense": 22, "healing_bonus": 8, "health_bonus": 115, "intelligence": 12, "magic_attack": 88, "magic_defense": 20, "mana_bonus": 90}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "buff_duration": 4, "defense": 44, "healing_bonus": 6, "health_bonus": 231, "intelligence": 10, "magic_attack": 43, "magic_defense": 40, "mana_bonus": 180}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 15, "buff_duration": 4, "defense": 44, "healing_bonus": 6, "health_bonus": 231, "intelligence": 10, "magic_attack": 43, "magic_defense": 40, "mana_bonus": 180}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "defense": 66, "health_bonus": 348, "intelligence": 12, "magic_attack": 29, "magic_defense": 60, "mana_bonus": 270}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 10, "defense": 66, "health_bonus": 348, "intelligence": 12, "magic_attack": 29, "magic_defense": 60, "mana_bonus": 270}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Caçador (Alchemist)';

-- Vendedor de Alchemist
INSERT INTO npc_templates (npc_name, level, max_health, max_mana, is_attackable, is_hostile, has_vendor,
                           has_quest_dialog, dialog_title, dialog_text, anim_states_json, interaction_radius)
SELECT 'Arsenal Nv 50 (Alchemist)', 50, 1000, 100, 0, 0, 1, 1, 'Arsenal de Alquimista',
       'Os conjuntos mais fortes para Alquimista de nível 50: Fúria, Bastião, Gladiador e Caçador.',
       CAST('{"idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle", "walk": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd", "death_ms": 1500}' AS JSON),
       300
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Alchemist)');
SET @tpl := (SELECT npc_template_id FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Alchemist)' ORDER BY npc_template_id LIMIT 1);
INSERT INTO npc_vendors (npc_template_id, vendor_display_name, sell_rate_percent)
SELECT @tpl, 'Arsenal Nv 50 (Alchemist)', 50 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM npc_vendors WHERE npc_template_id = @tpl);
SET @vendor := (SELECT vendor_id FROM npc_vendors WHERE npc_template_id = @tpl);
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 0, 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 1, 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 2, 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 3, 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 4, 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 5, 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 6, 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 7, 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 8, 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 9, 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 10, 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 11, 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 12, 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 13, 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 14, 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 15, 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 16, 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 17, 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 18, 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 19, 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 20, 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 21, 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 22, 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 23, 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 24, 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 25, 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 26, 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 27, 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 28, 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 29, 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 30, 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 31, 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 32, 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 33, 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 34, 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 35, 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 36, 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 37, 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 38, 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 39, 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Alchemist)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Assassin (Assassino) ==============================

-- Assassin: conjunto da Fúria (Ofensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'helmet', CAST('[5]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 24, "attack": 108, "critical": 42, "defense": 252, "dexterity": 19, "double_attack_rate": 13, "health_bonus": 421, "luck": 9, "magic_defense": 216, "mana_bonus": 108}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 108, "critical": 42, "defense": 252, "dexterity": 19, "double_attack_rate": 13, "health_bonus": 421, "luck": 9, "magic_defense": 216, "mana_bonus": 108}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 31, "defense": 420, "dexterity": 33, "double_attack_rate": 9, "health_bonus": 703, "luck": 14, "magic_defense": 360, "mana_bonus": 180}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 31, "defense": 420, "dexterity": 33, "double_attack_rate": 9, "health_bonus": 703, "luck": 14, "magic_defense": 360, "mana_bonus": 180}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "attack": 189, "critical": 75, "defense": 168, "dexterity": 17, "double_attack_rate": 26, "health_bonus": 280, "luck": 8, "magic_defense": 144, "mana_bonus": 72}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 42, "attack": 189, "critical": 75, "defense": 168, "dexterity": 17, "double_attack_rate": 26, "health_bonus": 280, "luck": 8, "magic_defense": 144, "mana_bonus": 72}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 31, "defense": 350, "dexterity": 24, "double_attack_rate": 9, "health_bonus": 585, "luck": 11, "magic_defense": 300, "mana_bonus": 150}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 31, "defense": 350, "dexterity": 24, "double_attack_rate": 9, "health_bonus": 585, "luck": 11, "magic_defense": 300, "mana_bonus": 150}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 31, "defense": 210, "dexterity": 17, "double_attack_rate": 9, "health_bonus": 351, "luck": 8, "magic_defense": 180, "mana_bonus": 90, "movement": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 31, "defense": 210, "dexterity": 17, "double_attack_rate": 9, "health_bonus": 351, "luck": 8, "magic_defense": 180, "mana_bonus": 90, "movement": 3}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Assassin)';

-- Assassin: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "attack": 66, "critical": 30, "defense": 50, "dexterity": 19, "double_attack_rate": 9, "health_bonus": 202, "magic_defense": 50}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 16, "attack": 66, "critical": 30, "defense": 50, "dexterity": 19, "double_attack_rate": 9, "health_bonus": 202, "magic_defense": 50}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "attack": 82, "critical": 38, "defense": 30, "dexterity": 12, "double_attack_rate": 12, "health_bonus": 121, "magic_defense": 30}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 82, "critical": 38, "defense": 30, "dexterity": 12, "double_attack_rate": 12, "health_bonus": 121, "magic_defense": 30}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "attack": 100, "critical": 48, "defense": 20, "dexterity": 14, "double_attack_rate": 16, "health_bonus": 81, "magic_defense": 20}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 24, "attack": 100, "critical": 48, "defense": 20, "dexterity": 14, "double_attack_rate": 16, "health_bonus": 81, "magic_defense": 20}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "attack": 49, "critical": 23, "defense": 40, "dexterity": 11, "double_attack_rate": 7, "health_bonus": 162, "magic_defense": 40}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 12, "attack": 49, "critical": 23, "defense": 40, "dexterity": 11, "double_attack_rate": 7, "health_bonus": 162, "magic_defense": 40}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "attack": 33, "critical": 15, "defense": 60, "dexterity": 14, "double_attack_rate": 4, "health_bonus": 244, "magic_defense": 60}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 8, "attack": 33, "critical": 15, "defense": 60, "dexterity": 14, "double_attack_rate": 4, "health_bonus": 244, "magic_defense": 60}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Assassin)';

-- Assassin: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'helmet', CAST('[5]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 1, "attack": 52, "defense": 342, "dexterity": 12, "double_attack_resistance": 19, "health_bonus": 599, "magic_defense": 306, "mana_bonus": 108, "resistance": 23, "vitality": 18}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 52, "defense": 342, "dexterity": 12, "double_attack_resistance": 19, "health_bonus": 599, "magic_defense": 306, "mana_bonus": 108, "resistance": 23, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 4, "attack": 39, "defense": 570, "dexterity": 21, "double_attack_resistance": 35, "health_bonus": 1001, "magic_defense": 510, "mana_bonus": 180, "resistance": 41, "vitality": 28}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 4, "attack": 39, "defense": 570, "dexterity": 21, "double_attack_resistance": 35, "health_bonus": 1001, "magic_defense": 510, "mana_bonus": 180, "resistance": 41, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 91, "defense": 228, "dexterity": 11, "double_attack_resistance": 13, "health_bonus": 399, "magic_defense": 204, "mana_bonus": 72, "resistance": 15, "vitality": 16}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"attack": 91, "defense": 228, "dexterity": 11, "double_attack_resistance": 13, "health_bonus": 399, "magic_defense": 204, "mana_bonus": 72, "resistance": 15, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 2, "attack": 39, "defense": 475, "dexterity": 15, "double_attack_resistance": 27, "health_bonus": 832, "magic_defense": 425, "mana_bonus": 150, "resistance": 32, "vitality": 22}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 2, "attack": 39, "defense": 475, "dexterity": 15, "double_attack_resistance": 27, "health_bonus": 832, "magic_defense": 425, "mana_bonus": 150, "resistance": 32, "vitality": 22}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 1, "attack": 39, "defense": 285, "dexterity": 11, "double_attack_resistance": 16, "health_bonus": 499, "magic_defense": 255, "mana_bonus": 90, "resistance": 19, "vitality": 16}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 39, "defense": 285, "dexterity": 11, "double_attack_resistance": 16, "health_bonus": 499, "magic_defense": 255, "mana_bonus": 90, "resistance": 19, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Assassin)';

-- Assassin: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 24, "defense": 105, "dexterity": 8, "double_attack_resistance": 17, "health_bonus": 337, "magic_defense": 105, "resistance": 22, "vitality": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"attack": 24, "defense": 105, "dexterity": 8, "double_attack_resistance": 17, "health_bonus": 337, "magic_defense": 105, "resistance": 22, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 30, "defense": 63, "dexterity": 5, "double_attack_resistance": 10, "health_bonus": 202, "magic_defense": 63, "resistance": 13, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"attack": 30, "defense": 63, "dexterity": 5, "double_attack_resistance": 10, "health_bonus": 202, "magic_defense": 63, "resistance": 13, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 36, "defense": 42, "dexterity": 6, "double_attack_resistance": 7, "health_bonus": 135, "magic_defense": 42, "resistance": 9, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"attack": 36, "defense": 42, "dexterity": 6, "double_attack_resistance": 7, "health_bonus": 135, "magic_defense": 42, "resistance": 9, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 18, "defense": 84, "dexterity": 5, "double_attack_resistance": 14, "health_bonus": 270, "magic_defense": 84, "resistance": 18, "vitality": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"attack": 18, "defense": 84, "dexterity": 5, "double_attack_resistance": 14, "health_bonus": 270, "magic_defense": 84, "resistance": 18, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 12, "defense": 126, "dexterity": 6, "double_attack_resistance": 22, "health_bonus": 406, "magic_defense": 126, "resistance": 28, "vitality": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"attack": 12, "defense": 126, "dexterity": 6, "double_attack_resistance": 22, "health_bonus": 406, "magic_defense": 126, "resistance": 28, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Assassin)';

-- Assassin: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'helmet', CAST('[5]' AS JSON), 1,
       'head', 50, CAST('{"attack": 88, "defense": 270, "dexterity": 16, "dodge": 11, "double_attack_resistance": 23, "health_bonus": 486, "ignore_dodge": 2, "luck": 7, "magic_defense": 234, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"attack": 88, "defense": 270, "dexterity": 16, "dodge": 11, "double_attack_resistance": 23, "health_bonus": 486, "ignore_dodge": 2, "luck": 7, "magic_defense": 234, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"attack": 66, "defense": 450, "dexterity": 27, "dodge": 16, "double_attack_resistance": 41, "health_bonus": 810, "ignore_dodge": 1, "luck": 13, "magic_defense": 390, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"attack": 66, "defense": 450, "dexterity": 27, "dodge": 16, "double_attack_resistance": 41, "health_bonus": 810, "ignore_dodge": 1, "luck": 13, "magic_defense": 390, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 154, "defense": 180, "dexterity": 14, "dodge": 16, "double_attack_resistance": 15, "health_bonus": 324, "ignore_dodge": 5, "luck": 6, "magic_defense": 156, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"attack": 154, "defense": 180, "dexterity": 14, "dodge": 16, "double_attack_resistance": 15, "health_bonus": 324, "ignore_dodge": 5, "luck": 6, "magic_defense": 156, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"attack": 66, "defense": 375, "dexterity": 19, "dodge": 28, "double_attack_resistance": 32, "health_bonus": 675, "ignore_dodge": 1, "luck": 8, "magic_defense": 325, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"attack": 66, "defense": 375, "dexterity": 19, "dodge": 28, "double_attack_resistance": 32, "health_bonus": 675, "ignore_dodge": 1, "luck": 8, "magic_defense": 325, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"attack": 66, "defense": 225, "dexterity": 14, "dodge": 41, "double_attack_resistance": 19, "health_bonus": 405, "ignore_dodge": 1, "luck": 6, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"attack": 66, "defense": 225, "dexterity": 14, "dodge": 41, "double_attack_resistance": 19, "health_bonus": 405, "ignore_dodge": 1, "luck": 6, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Assassin)';

-- Assassin: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 52, "defense": 62, "dexterity": 13, "double_attack_resistance": 20, "health_bonus": 270, "ignore_dodge": 1, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"attack": 52, "defense": 62, "dexterity": 13, "double_attack_resistance": 20, "health_bonus": 270, "ignore_dodge": 1, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 65, "defense": 37, "dexterity": 9, "double_attack_resistance": 12, "health_bonus": 162, "ignore_dodge": 2, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"attack": 65, "defense": 37, "dexterity": 9, "double_attack_resistance": 12, "health_bonus": 162, "ignore_dodge": 2, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 78, "defense": 25, "dexterity": 10, "double_attack_resistance": 8, "health_bonus": 108, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"attack": 78, "defense": 25, "dexterity": 10, "double_attack_resistance": 8, "health_bonus": 108, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 39, "defense": 50, "dexterity": 8, "double_attack_resistance": 16, "health_bonus": 216, "ignore_dodge": 1, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"attack": 39, "defense": 50, "dexterity": 8, "double_attack_resistance": 16, "health_bonus": 216, "ignore_dodge": 1, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 26, "defense": 76, "dexterity": 10, "double_attack_resistance": 24, "health_bonus": 324, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"attack": 26, "defense": 76, "dexterity": 10, "double_attack_resistance": 24, "health_bonus": 324, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Assassin)';

-- Assassin: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'helmet', CAST('[5]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 30, "defense": 261, "dexterity": 18, "healing_bonus": 3, "health_bonus": 469, "luck": 7, "magic_defense": 216, "mana_bonus": 180, "pve_damage": 4}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 30, "defense": 261, "dexterity": 18, "healing_bonus": 3, "health_bonus": 469, "luck": 7, "magic_defense": 216, "mana_bonus": 180, "pve_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 23, "defense": 436, "dexterity": 28, "healing_bonus": 4, "health_bonus": 785, "lifesteal": 3, "luck": 13, "magic_defense": 360, "mana_bonus": 300, "pve_damage": 6}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 23, "defense": 436, "dexterity": 28, "healing_bonus": 4, "health_bonus": 785, "lifesteal": 3, "luck": 13, "magic_defense": 360, "mana_bonus": 300, "pve_damage": 6}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 55, "defense": 174, "dexterity": 16, "healing_bonus": 3, "health_bonus": 313, "luck": 6, "magic_defense": 144, "mana_bonus": 120, "pve_damage": 4}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 55, "defense": 174, "dexterity": 16, "healing_bonus": 3, "health_bonus": 313, "luck": 6, "magic_defense": 144, "mana_bonus": 120, "pve_damage": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 23, "defense": 362, "dexterity": 22, "health_bonus": 652, "luck": 8, "magic_defense": 300, "mana_bonus": 250}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 23, "defense": 362, "dexterity": 22, "health_bonus": 652, "luck": 8, "magic_defense": 300, "mana_bonus": 250}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 23, "defense": 217, "dexterity": 16, "health_bonus": 391, "luck": 6, "magic_defense": 180, "mana_bonus": 150, "movement": 4}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 23, "defense": 217, "dexterity": 16, "health_bonus": 391, "luck": 6, "magic_defense": 180, "mana_bonus": 150, "movement": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Assassin)';

-- Assassin: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 50, "dexterity": 16, "healing_bonus": 3, "health_bonus": 247, "magic_defense": 50, "mana_bonus": 150}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 50, "dexterity": 16, "healing_bonus": 3, "health_bonus": 247, "magic_defense": 50, "mana_bonus": 150}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "attack": 72, "defense": 30, "dexterity": 10, "health_bonus": 148, "magic_defense": 30, "mana_bonus": 90}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 25, "attack": 72, "defense": 30, "dexterity": 10, "health_bonus": 148, "magic_defense": 30, "mana_bonus": 90}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 20, "dexterity": 12, "healing_bonus": 4, "health_bonus": 99, "magic_defense": 20, "mana_bonus": 60}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 20, "dexterity": 12, "healing_bonus": 4, "health_bonus": 99, "magic_defense": 20, "mana_bonus": 60}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 40, "dexterity": 10, "healing_bonus": 3, "health_bonus": 198, "magic_defense": 40, "mana_bonus": 120}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 40, "dexterity": 10, "healing_bonus": 3, "health_bonus": 198, "magic_defense": 40, "mana_bonus": 120}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "attack": 29, "defense": 60, "dexterity": 12, "health_bonus": 298, "magic_defense": 60, "mana_bonus": 180}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 10, "attack": 29, "defense": 60, "dexterity": 12, "health_bonus": 298, "magic_defense": 60, "mana_bonus": 180}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Caçador (Assassin)';

-- Vendedor de Assassin
INSERT INTO npc_templates (npc_name, level, max_health, max_mana, is_attackable, is_hostile, has_vendor,
                           has_quest_dialog, dialog_title, dialog_text, anim_states_json, interaction_radius)
SELECT 'Arsenal Nv 50 (Assassin)', 50, 1000, 100, 0, 0, 1, 1, 'Arsenal de Assassino',
       'Os conjuntos mais fortes para Assassino de nível 50: Fúria, Bastião, Gladiador e Caçador.',
       CAST('{"idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle", "walk": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd", "death_ms": 1500}' AS JSON),
       300
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Assassin)');
SET @tpl := (SELECT npc_template_id FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Assassin)' ORDER BY npc_template_id LIMIT 1);
INSERT INTO npc_vendors (npc_template_id, vendor_display_name, sell_rate_percent)
SELECT @tpl, 'Arsenal Nv 50 (Assassin)', 50 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM npc_vendors WHERE npc_template_id = @tpl);
SET @vendor := (SELECT vendor_id FROM npc_vendors WHERE npc_template_id = @tpl);
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 0, 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 1, 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 2, 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 3, 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 4, 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 5, 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 6, 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 7, 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 8, 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 9, 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 10, 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 11, 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 12, 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 13, 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 14, 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 15, 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 16, 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 17, 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 18, 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 19, 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 20, 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 21, 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 22, 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 23, 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 24, 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 25, 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 26, 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 27, 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 28, 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 29, 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 30, 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 31, 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 32, 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 33, 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 34, 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 35, 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 36, 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 37, 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 38, 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 39, 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Assassin)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

-- ============================== Martial (Marcial) ==============================

-- Martial: conjunto da Fúria (Ofensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'helmet', CAST('[6]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 24, "attack": 108, "critical": 24, "defense": 252, "dexterity": 19, "double_attack_rate": 30, "health_bonus": 468, "magic_defense": 216, "mana_bonus": 108, "strength": 9}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 108, "critical": 24, "defense": 252, "dexterity": 19, "double_attack_rate": 30, "health_bonus": 468, "magic_defense": 216, "mana_bonus": 108, "strength": 9}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 420, "dexterity": 33, "double_attack_rate": 23, "health_bonus": 780, "magic_defense": 360, "mana_bonus": 180, "strength": 14}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 420, "dexterity": 33, "double_attack_rate": 23, "health_bonus": 780, "magic_defense": 360, "mana_bonus": 180, "strength": 14}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "attack": 189, "critical": 42, "defense": 168, "dexterity": 17, "double_attack_rate": 55, "health_bonus": 312, "magic_defense": 144, "mana_bonus": 72, "strength": 8}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 42, "attack": 189, "critical": 42, "defense": 168, "dexterity": 17, "double_attack_rate": 55, "health_bonus": 312, "magic_defense": 144, "mana_bonus": 72, "strength": 8}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 350, "dexterity": 24, "double_attack_rate": 23, "health_bonus": 650, "magic_defense": 300, "mana_bonus": 150, "strength": 11}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 350, "dexterity": 24, "double_attack_rate": 23, "health_bonus": 650, "magic_defense": 300, "mana_bonus": 150, "strength": 11}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 210, "dexterity": 17, "double_attack_rate": 23, "health_bonus": 390, "magic_defense": 180, "mana_bonus": 90, "movement": 3, "strength": 8}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 18, "attack": 81, "critical": 18, "defense": 210, "dexterity": 17, "double_attack_rate": 23, "health_bonus": 390, "magic_defense": 180, "mana_bonus": 90, "movement": 3, "strength": 8}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Martial)';

-- Martial: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "attack": 66, "critical": 17, "defense": 50, "dexterity": 19, "double_attack_rate": 22, "health_bonus": 225, "magic_defense": 50}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 16, "attack": 66, "critical": 17, "defense": 50, "dexterity": 19, "double_attack_rate": 22, "health_bonus": 225, "magic_defense": 50}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "attack": 82, "critical": 22, "defense": 30, "dexterity": 12, "double_attack_rate": 28, "health_bonus": 135, "magic_defense": 30}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 82, "critical": 22, "defense": 30, "dexterity": 12, "double_attack_rate": 28, "health_bonus": 135, "magic_defense": 30}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "attack": 100, "critical": 28, "defense": 20, "dexterity": 14, "double_attack_rate": 35, "health_bonus": 90, "magic_defense": 20}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 24, "attack": 100, "critical": 28, "defense": 20, "dexterity": 14, "double_attack_rate": 35, "health_bonus": 90, "magic_defense": 20}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "attack": 49, "critical": 13, "defense": 40, "dexterity": 11, "double_attack_rate": 16, "health_bonus": 180, "magic_defense": 40}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 12, "attack": 49, "critical": 13, "defense": 40, "dexterity": 11, "double_attack_rate": 16, "health_bonus": 180, "magic_defense": 40}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "attack": 33, "critical": 8, "defense": 60, "dexterity": 14, "double_attack_rate": 11, "health_bonus": 270, "magic_defense": 60}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 8, "attack": 33, "critical": 8, "defense": 60, "dexterity": 14, "double_attack_rate": 11, "health_bonus": 270, "magic_defense": 60}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Martial)';

-- Martial: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'helmet', CAST('[6]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 1, "attack": 52, "defense": 342, "dexterity": 12, "double_attack_resistance": 19, "health_bonus": 666, "magic_defense": 306, "mana_bonus": 108, "resistance": 23, "vitality": 18}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 52, "defense": 342, "dexterity": 12, "double_attack_resistance": 19, "health_bonus": 666, "magic_defense": 306, "mana_bonus": 108, "resistance": 23, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 4, "attack": 39, "defense": 570, "dexterity": 21, "double_attack_resistance": 35, "health_bonus": 1110, "magic_defense": 510, "mana_bonus": 180, "resistance": 41, "vitality": 28}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 4, "attack": 39, "defense": 570, "dexterity": 21, "double_attack_resistance": 35, "health_bonus": 1110, "magic_defense": 510, "mana_bonus": 180, "resistance": 41, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 91, "defense": 228, "dexterity": 11, "double_attack_resistance": 13, "health_bonus": 444, "magic_defense": 204, "mana_bonus": 72, "resistance": 15, "vitality": 16}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"attack": 91, "defense": 228, "dexterity": 11, "double_attack_resistance": 13, "health_bonus": 444, "magic_defense": 204, "mana_bonus": 72, "resistance": 15, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 2, "attack": 39, "defense": 475, "dexterity": 15, "double_attack_resistance": 27, "health_bonus": 925, "magic_defense": 425, "mana_bonus": 150, "resistance": 32, "vitality": 22}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 2, "attack": 39, "defense": 475, "dexterity": 15, "double_attack_resistance": 27, "health_bonus": 925, "magic_defense": 425, "mana_bonus": 150, "resistance": 32, "vitality": 22}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 1, "attack": 39, "defense": 285, "dexterity": 11, "double_attack_resistance": 16, "health_bonus": 555, "magic_defense": 255, "mana_bonus": 90, "resistance": 19, "vitality": 16}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 1, "attack": 39, "defense": 285, "dexterity": 11, "double_attack_resistance": 16, "health_bonus": 555, "magic_defense": 255, "mana_bonus": 90, "resistance": 19, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Martial)';

-- Martial: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 24, "defense": 105, "dexterity": 8, "double_attack_resistance": 17, "health_bonus": 375, "magic_defense": 105, "resistance": 22, "vitality": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"attack": 24, "defense": 105, "dexterity": 8, "double_attack_resistance": 17, "health_bonus": 375, "magic_defense": 105, "resistance": 22, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 30, "defense": 63, "dexterity": 5, "double_attack_resistance": 10, "health_bonus": 225, "magic_defense": 63, "resistance": 13, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"attack": 30, "defense": 63, "dexterity": 5, "double_attack_resistance": 10, "health_bonus": 225, "magic_defense": 63, "resistance": 13, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 36, "defense": 42, "dexterity": 6, "double_attack_resistance": 7, "health_bonus": 150, "magic_defense": 42, "resistance": 9, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"attack": 36, "defense": 42, "dexterity": 6, "double_attack_resistance": 7, "health_bonus": 150, "magic_defense": 42, "resistance": 9, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 18, "defense": 84, "dexterity": 5, "double_attack_resistance": 14, "health_bonus": 300, "magic_defense": 84, "resistance": 18, "vitality": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"attack": 18, "defense": 84, "dexterity": 5, "double_attack_resistance": 14, "health_bonus": 300, "magic_defense": 84, "resistance": 18, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 12, "defense": 126, "dexterity": 6, "double_attack_resistance": 22, "health_bonus": 450, "magic_defense": 126, "resistance": 28, "vitality": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"attack": 12, "defense": 126, "dexterity": 6, "double_attack_resistance": 22, "health_bonus": 450, "magic_defense": 126, "resistance": 28, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Martial)';

-- Martial: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'helmet', CAST('[6]' AS JSON), 1,
       'head', 50, CAST('{"attack": 88, "defense": 270, "dexterity": 16, "dodge": 9, "double_attack_resistance": 23, "health_bonus": 540, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"attack": 88, "defense": 270, "dexterity": 16, "dodge": 9, "double_attack_resistance": 23, "health_bonus": 540, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "pvp_damage": 1, "resistance": 30, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"attack": 66, "defense": 450, "dexterity": 27, "dodge": 14, "double_attack_resistance": 41, "health_bonus": 900, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"attack": 66, "defense": 450, "dexterity": 27, "dodge": 14, "double_attack_resistance": 41, "health_bonus": 900, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "pvp_damage": 4, "resistance": 53, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"attack": 154, "defense": 180, "dexterity": 14, "dodge": 14, "double_attack_resistance": 15, "health_bonus": 360, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"attack": 154, "defense": 180, "dexterity": 14, "dodge": 14, "double_attack_resistance": 15, "health_bonus": 360, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "pvp_damage": 1, "resistance": 20, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"attack": 66, "defense": 375, "dexterity": 19, "dodge": 24, "double_attack_resistance": 32, "health_bonus": 750, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"attack": 66, "defense": 375, "dexterity": 19, "dodge": 24, "double_attack_resistance": 32, "health_bonus": 750, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "resistance": 42, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"attack": 66, "defense": 225, "dexterity": 14, "dodge": 35, "double_attack_resistance": 19, "health_bonus": 450, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"attack": 66, "defense": 225, "dexterity": 14, "dodge": 35, "double_attack_resistance": 19, "health_bonus": 450, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "resistance": 25, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Martial)';

-- Martial: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"attack": 52, "defense": 62, "dexterity": 13, "double_attack_resistance": 20, "health_bonus": 300, "ignore_dodge": 1, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"attack": 52, "defense": 62, "dexterity": 13, "double_attack_resistance": 20, "health_bonus": 300, "ignore_dodge": 1, "magic_defense": 62, "resistance": 25, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"attack": 65, "defense": 37, "dexterity": 9, "double_attack_resistance": 12, "health_bonus": 180, "ignore_dodge": 2, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"attack": 65, "defense": 37, "dexterity": 9, "double_attack_resistance": 12, "health_bonus": 180, "ignore_dodge": 2, "magic_defense": 37, "resistance": 15, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"attack": 78, "defense": 25, "dexterity": 10, "double_attack_resistance": 8, "health_bonus": 120, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"attack": 78, "defense": 25, "dexterity": 10, "double_attack_resistance": 8, "health_bonus": 120, "ignore_dodge": 4, "lifesteal": 2, "magic_defense": 25, "resistance": 10, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"attack": 39, "defense": 50, "dexterity": 8, "double_attack_resistance": 16, "health_bonus": 240, "ignore_dodge": 1, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"attack": 39, "defense": 50, "dexterity": 8, "double_attack_resistance": 16, "health_bonus": 240, "ignore_dodge": 1, "magic_defense": 50, "resistance": 20, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"attack": 26, "defense": 76, "dexterity": 10, "double_attack_resistance": 24, "health_bonus": 360, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"attack": 26, "defense": 76, "dexterity": 10, "double_attack_resistance": 24, "health_bonus": 360, "magic_defense": 76, "resistance": 30, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Martial)';

-- Martial: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'helmet', CAST('[6]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 17, "defense": 261, "dexterity": 18, "healing_bonus": 3, "health_bonus": 522, "magic_defense": 216, "mana_bonus": 180, "pve_damage": 4, "strength": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 32, "attack": 106, "buff_duration": 4, "critical": 17, "defense": 261, "dexterity": 18, "healing_bonus": 3, "health_bonus": 522, "magic_defense": 216, "mana_bonus": 180, "pve_damage": 4, "strength": 7}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 13, "defense": 436, "dexterity": 28, "healing_bonus": 4, "health_bonus": 870, "lifesteal": 3, "magic_defense": 360, "mana_bonus": 300, "pve_damage": 6, "strength": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "buff_duration": 7, "critical": 13, "defense": 436, "dexterity": 28, "healing_bonus": 4, "health_bonus": 870, "lifesteal": 3, "magic_defense": 360, "mana_bonus": 300, "pve_damage": 6, "strength": 13}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 32, "defense": 174, "dexterity": 16, "healing_bonus": 3, "health_bonus": 348, "magic_defense": 144, "mana_bonus": 120, "pve_damage": 4, "strength": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 56, "attack": 187, "buff_duration": 4, "critical": 32, "defense": 174, "dexterity": 16, "healing_bonus": 3, "health_bonus": 348, "magic_defense": 144, "mana_bonus": 120, "pve_damage": 4, "strength": 6}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 362, "dexterity": 22, "health_bonus": 725, "magic_defense": 300, "mana_bonus": 250, "strength": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 362, "dexterity": 22, "health_bonus": 725, "magic_defense": 300, "mana_bonus": 250, "strength": 8}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 217, "dexterity": 16, "health_bonus": 435, "magic_defense": 180, "mana_bonus": 150, "movement": 4, "strength": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 24, "attack": 79, "critical": 13, "defense": 217, "dexterity": 16, "health_bonus": 435, "magic_defense": 180, "mana_bonus": 150, "movement": 4, "strength": 6}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Martial)';

-- Martial: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 50, "dexterity": 16, "healing_bonus": 3, "health_bonus": 275, "magic_defense": 50, "mana_bonus": 150}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 20, "attack": 58, "buff_duration": 3, "defense": 50, "dexterity": 16, "healing_bonus": 3, "health_bonus": 275, "magic_defense": 50, "mana_bonus": 150}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "attack": 72, "defense": 30, "dexterity": 10, "health_bonus": 165, "magic_defense": 30, "mana_bonus": 90}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 25, "attack": 72, "defense": 30, "dexterity": 10, "health_bonus": 165, "magic_defense": 30, "mana_bonus": 90}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 20, "dexterity": 12, "healing_bonus": 4, "health_bonus": 110, "magic_defense": 20, "mana_bonus": 60}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 30, "attack": 88, "buff_duration": 4, "defense": 20, "dexterity": 12, "healing_bonus": 4, "health_bonus": 110, "magic_defense": 20, "mana_bonus": 60}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 40, "dexterity": 10, "healing_bonus": 3, "health_bonus": 220, "magic_defense": 40, "mana_bonus": 120}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 15, "attack": 43, "buff_duration": 3, "defense": 40, "dexterity": 10, "healing_bonus": 3, "health_bonus": 220, "magic_defense": 40, "mana_bonus": 120}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "attack": 29, "defense": 60, "dexterity": 12, "health_bonus": 330, "magic_defense": 60, "mana_bonus": 180}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 10, "attack": 29, "defense": 60, "dexterity": 12, "health_bonus": 330, "magic_defense": 60, "mana_bonus": 180}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Caçador (Martial)';

-- Vendedor de Martial
INSERT INTO npc_templates (npc_name, level, max_health, max_mana, is_attackable, is_hostile, has_vendor,
                           has_quest_dialog, dialog_title, dialog_text, anim_states_json, interaction_radius)
SELECT 'Arsenal Nv 50 (Martial)', 50, 1000, 100, 0, 0, 1, 1, 'Arsenal de Marcial',
       'Os conjuntos mais fortes para Marcial de nível 50: Fúria, Bastião, Gladiador e Caçador.',
       CAST('{"idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle", "walk": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd", "death_ms": 1500}' AS JSON),
       300
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Martial)');
SET @tpl := (SELECT npc_template_id FROM npc_templates WHERE npc_name = 'Arsenal Nv 50 (Martial)' ORDER BY npc_template_id LIMIT 1);
INSERT INTO npc_vendors (npc_template_id, vendor_display_name, sell_rate_percent)
SELECT @tpl, 'Arsenal Nv 50 (Martial)', 50 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM npc_vendors WHERE npc_template_id = @tpl);
SET @vendor := (SELECT vendor_id FROM npc_vendors WHERE npc_template_id = @tpl);
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 0, 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 1, 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 2, 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 3, 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 4, 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 5, 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 6, 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 7, 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 8, 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 9, 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 10, 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 11, 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 12, 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 13, 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 14, 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 15, 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 16, 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 17, 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 18, 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 19, 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 20, 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 21, 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 22, 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 23, 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 24, 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 25, 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 26, 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 27, 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 28, 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 29, 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 30, 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 31, 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 32, 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 33, 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 50000, -1, 1, 34, 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 35, 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 36, 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 37, 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 38, 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;
INSERT INTO npc_vendor_stock (vendor_id, item_template_id, buy_price_gold, stock_qty, max_buy_per_tx, sort_order, is_active)
SELECT @vendor, item_id, 40000, -1, 1, 39, 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Martial)'
ON DUPLICATE KEY UPDATE buy_price_gold = VALUES(buy_price_gold), sort_order = VALUES(sort_order), is_active = 1;

COMMIT;
