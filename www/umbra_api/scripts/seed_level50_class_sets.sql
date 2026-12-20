-- seed_level50_class_sets.sql — equipamentos nível 50 por classe, em conjuntos, e um vendedor por classe.
-- GERADO por scripts_main/gen_seed_level50_sets.py: não editar à mão; mudar o gerador e gerar de novo.
--
-- Por classe (Barbarian, Templar, DarkMage, Alchemist, Assassin, Martial), 4 conjuntos lendários nível 50:
--   da Fúria (Ofensivo), do Bastião (Defensivo), do Gladiador (PvP), do Caçador (PvE);
--   armadura: Elmo, Peitoral, Luvas, Calça, Botas;  acessórios: Colar, Brinco, Anel, Bracelete, Cinto.
--   Total: 6 x 4 x 10 = 240 itens. Todos refináveis (can_be_refined = 1) e negociáveis.
-- Conjunto (sistema futuro): a descrição traz a marca [conjunto:<set>_<classe>_<armadura|acessorios>]
--   e o nome segue "<Peça> <conjunto> (<Classe>)": dá para montar a tabela de conjuntos a partir deles.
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
       'head', 50, CAST('{"accuracy": 24, "critical": 32, "double_attack_rate": 26, "health_bonus": 310, "magic_defense": 126, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 162, "strength": 21, "vitality": 9}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 32, "double_attack_rate": 26, "health_bonus": 310, "magic_defense": 126, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 162, "strength": 21, "vitality": 9}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 19, "health_bonus": 519, "magic_defense": 210, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 270, "strength": 35, "vitality": 14}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 19, "health_bonus": 519, "magic_defense": 210, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 270, "strength": 35, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 56, "double_attack_rate": 49, "health_bonus": 207, "magic_defense": 84, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 108, "strength": 19, "vitality": 8}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 56, "double_attack_rate": 49, "health_bonus": 207, "magic_defense": 84, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 108, "strength": 19, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 19, "health_bonus": 431, "magic_defense": 175, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 225, "strength": 26, "vitality": 11}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 19, "health_bonus": 431, "magic_defense": 175, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 225, "strength": 26, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:offense_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 19, "health_bonus": 258, "magic_defense": 105, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 135, "strength": 19, "vitality": 8}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:offense_barbarian_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 19, "health_bonus": 258, "magic_defense": 105, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 135, "strength": 19, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Barbarian)';

-- Barbarian: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 24, "double_attack_rate": 17, "health_bonus": 172, "physical_attack": 70, "strength": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 24, "double_attack_rate": 17, "health_bonus": 172, "physical_attack": 70, "strength": 19}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 30, "double_attack_rate": 22, "health_bonus": 103, "physical_attack": 87, "strength": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 30, "double_attack_rate": 22, "health_bonus": 103, "physical_attack": 87, "strength": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 36, "double_attack_rate": 28, "health_bonus": 69, "physical_attack": 106, "strength": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 36, "double_attack_rate": 28, "health_bonus": 69, "physical_attack": 106, "strength": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 18, "double_attack_rate": 13, "health_bonus": 138, "physical_attack": 52, "strength": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 18, "double_attack_rate": 13, "health_bonus": 138, "physical_attack": 52, "strength": 11}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Barbarian)', 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:offense_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 12, "double_attack_rate": 8, "health_bonus": 208, "physical_attack": 35, "strength": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:offense_barbarian_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 12, "double_attack_rate": 8, "health_bonus": 208, "physical_attack": 35, "strength": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Barbarian)';

-- Barbarian: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'helmet', CAST('[1]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 931, "magic_defense": 360, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 432, "resistance": 27, "strength": 10, "vitality": 21}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 931, "magic_defense": 360, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 432, "resistance": 27, "strength": 10, "vitality": 21}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1554, "magic_defense": 600, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 720, "resistance": 46, "strength": 19, "vitality": 35}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1554, "magic_defense": 600, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 720, "resistance": 46, "strength": 19, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 621, "magic_defense": 240, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 288, "resistance": 18, "strength": 9, "vitality": 19}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 621, "magic_defense": 240, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 288, "resistance": 18, "strength": 9, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1293, "magic_defense": 500, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 600, "resistance": 37, "strength": 13, "vitality": 26}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1293, "magic_defense": 500, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 600, "resistance": 37, "strength": 13, "vitality": 26}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:defense_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 776, "magic_defense": 300, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 360, "resistance": 22, "strength": 9, "vitality": 19}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:defense_barbarian_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 776, "magic_defense": 300, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 360, "resistance": 22, "strength": 9, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Barbarian)';

-- Barbarian: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 575, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "strength": 8, "vitality": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 575, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "strength": 8, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 345, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "strength": 5, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 345, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "strength": 5, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 230, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "strength": 6, "vitality": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 230, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "strength": 6, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 460, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "strength": 5, "vitality": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 460, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "strength": 5, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Barbarian)', 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:defense_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 690, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "strength": 6, "vitality": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:defense_barbarian_acessorios]', stats_json = CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 690, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "strength": 6, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Barbarian)';

-- Barbarian: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'helmet', CAST('[1]' AS JSON), 1,
       'head', 50, CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 621, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 16, "stun_resist": 6, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 621, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 16, "stun_resist": 6, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 1036, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 27, "stun_resist": 4, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 1036, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 27, "stun_resist": 4, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 414, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 414, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 862, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 19, "stun_resist": 4, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 862, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 19, "stun_resist": 4, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pvp_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 517, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pvp_barbarian_armadura]', stats_json = CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 517, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 14, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Barbarian)';

-- Barbarian: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"double_attack_resistance": 25, "health_bonus": 345, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "strength": 13, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"double_attack_resistance": 25, "health_bonus": 345, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "strength": 13, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"double_attack_resistance": 15, "health_bonus": 207, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 9, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"double_attack_resistance": 15, "health_bonus": 207, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 9, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"double_attack_resistance": 10, "health_bonus": 138, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"double_attack_resistance": 10, "health_bonus": 138, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"double_attack_resistance": 20, "health_bonus": 276, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "strength": 8, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"double_attack_resistance": 20, "health_bonus": 276, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "strength": 8, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Barbarian)', 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"double_attack_resistance": 30, "health_bonus": 414, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_barbarian_acessorios]', stats_json = CAST('{"double_attack_resistance": 30, "health_bonus": 414, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "strength": 10, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Barbarian)';

-- Barbarian: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'helmet', CAST('[1]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 20, "healing_bonus": 3, "health_bonus": 662, "lifesteal": 1, "magic_defense": 180, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 234, "strength": 18, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 20, "healing_bonus": 3, "health_bonus": 662, "lifesteal": 1, "magic_defense": 180, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 234, "strength": 18, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'chest', CAST('[1]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 15, "healing_bonus": 4, "health_bonus": 1105, "lifesteal": 4, "magic_defense": 300, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 390, "strength": 28, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 15, "healing_bonus": 4, "health_bonus": 1105, "lifesteal": 4, "magic_defense": 300, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 390, "strength": 28, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'gloves', CAST('[1]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 35, "healing_bonus": 3, "health_bonus": 441, "lifesteal": 1, "magic_defense": 120, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 156, "strength": 16, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 35, "healing_bonus": 3, "health_bonus": 441, "lifesteal": 1, "magic_defense": 120, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 156, "strength": 16, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'pants', CAST('[1]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "all_resistance": 2, "critical": 15, "health_bonus": 920, "magic_defense": 250, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 325, "strength": 22, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 2, "critical": 15, "health_bonus": 920, "magic_defense": 250, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 325, "strength": 22, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pve_barbarian_armadura]', 'armor', 'boots', CAST('[1]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "all_resistance": 1, "critical": 15, "health_bonus": 552, "magic_defense": 150, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 195, "strength": 16, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de armadura. [conjunto:pve_barbarian_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 1, "critical": 15, "health_bonus": 552, "magic_defense": 150, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 195, "strength": 16, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Barbarian)';

-- Barbarian: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'necklace', CAST('[1]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 345, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60, "strength": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 1/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 345, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60, "strength": 16}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'earring', CAST('[1]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 207, "mana_bonus": 90, "physical_attack": 75, "strength": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 2/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 207, "mana_bonus": 90, "physical_attack": 75, "strength": 10}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'ring', CAST('[1]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "healing_bonus": 4, "health_bonus": 138, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90, "strength": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 3/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "healing_bonus": 4, "health_bonus": 138, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90, "strength": 12}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'bracelet', CAST('[1]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 276, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45, "strength": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 4/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 276, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45, "strength": 10}' AS JSON),
       allowed_class_ids = CAST('[1]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Barbarian)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Barbarian)', 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pve_barbarian_acessorios]', 'armor', 'belt', CAST('[1]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 414, "mana_bonus": 180, "physical_attack": 30, "strength": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Barbarian)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Bárbaro, nível 50. Peça 5/5 de acessorios. [conjunto:pve_barbarian_acessorios]', stats_json = CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 414, "mana_bonus": 180, "physical_attack": 30, "strength": 12}' AS JSON),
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
       'head', 50, CAST('{"accuracy": 24, "critical": 25, "double_attack_rate": 24, "health_bonus": 297, "magic_defense": 138, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 178, "strength": 9, "vitality": 21}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 25, "double_attack_rate": 24, "health_bonus": 297, "magic_defense": 138, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 178, "strength": 9, "vitality": 21}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 19, "double_attack_rate": 18, "health_bonus": 496, "magic_defense": 233, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 299, "strength": 14, "vitality": 35}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 19, "double_attack_rate": 18, "health_bonus": 496, "magic_defense": 233, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 299, "strength": 14, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 46, "double_attack_rate": 42, "health_bonus": 198, "magic_defense": 92, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 118, "strength": 8, "vitality": 19}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 46, "double_attack_rate": 42, "health_bonus": 198, "magic_defense": 92, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 118, "strength": 8, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 19, "double_attack_rate": 18, "health_bonus": 412, "magic_defense": 192, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 247, "strength": 11, "vitality": 26}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 19, "double_attack_rate": 18, "health_bonus": 412, "magic_defense": 192, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 247, "strength": 11, "vitality": 26}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:offense_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 19, "double_attack_rate": 18, "health_bonus": 247, "magic_defense": 115, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 148, "strength": 8, "vitality": 19}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:offense_templar_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 19, "double_attack_rate": 18, "health_bonus": 247, "magic_defense": 115, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 148, "strength": 8, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Templar)';

-- Templar: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 19, "double_attack_rate": 16, "health_bonus": 165, "physical_attack": 70, "vitality": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 19, "double_attack_rate": 16, "health_bonus": 165, "physical_attack": 70, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 24, "double_attack_rate": 20, "health_bonus": 99, "physical_attack": 87, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 24, "double_attack_rate": 20, "health_bonus": 99, "physical_attack": 87, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 30, "double_attack_rate": 24, "health_bonus": 66, "physical_attack": 106, "vitality": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 30, "double_attack_rate": 24, "health_bonus": 66, "physical_attack": 106, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 14, "double_attack_rate": 12, "health_bonus": 132, "physical_attack": 52, "vitality": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 14, "double_attack_rate": 12, "health_bonus": 132, "physical_attack": 52, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Templar)', 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:offense_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 9, "double_attack_rate": 8, "health_bonus": 198, "physical_attack": 35, "vitality": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:offense_templar_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 9, "double_attack_rate": 8, "health_bonus": 198, "physical_attack": 35, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Templar)';

-- Templar: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'helmet', CAST('[2]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 891, "magic_defense": 396, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 475, "resistance": 27, "vitality": 32}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 891, "magic_defense": 396, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 475, "resistance": 27, "vitality": 32}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1486, "magic_defense": 660, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 793, "resistance": 46, "vitality": 53}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1486, "magic_defense": 660, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 793, "resistance": 46, "vitality": 53}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 594, "magic_defense": 264, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 316, "resistance": 18, "vitality": 28}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 594, "magic_defense": 264, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 316, "resistance": 18, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1237, "magic_defense": 550, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 660, "resistance": 37, "vitality": 39}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1237, "magic_defense": 550, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 660, "resistance": 37, "vitality": 39}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:defense_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 742, "magic_defense": 330, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 396, "resistance": 22, "vitality": 28}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:defense_templar_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 742, "magic_defense": 330, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 396, "resistance": 22, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Templar)';

-- Templar: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 550, "magic_defense": 137, "physical_defense": 137, "resistance": 25, "vitality": 25}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 550, "magic_defense": 137, "physical_defense": 137, "resistance": 25, "vitality": 25}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 330, "magic_defense": 82, "physical_defense": 82, "resistance": 15, "vitality": 18}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 330, "magic_defense": 82, "physical_defense": 82, "resistance": 15, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 220, "magic_defense": 55, "physical_defense": 55, "resistance": 10, "vitality": 20}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 220, "magic_defense": 55, "physical_defense": 55, "resistance": 10, "vitality": 20}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 440, "magic_defense": 110, "physical_defense": 110, "resistance": 20, "vitality": 17}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 440, "magic_defense": 110, "physical_defense": 110, "resistance": 20, "vitality": 17}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Templar)', 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:defense_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 660, "magic_defense": 166, "physical_defense": 166, "resistance": 30, "vitality": 20}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:defense_templar_acessorios]', stats_json = CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 660, "magic_defense": 166, "physical_defense": 166, "resistance": 30, "vitality": 20}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Templar)';

-- Templar: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'helmet', CAST('[2]' AS JSON), 1,
       'head', 50, CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 594, "ignore_dodge": 2, "magic_defense": 257, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 297, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6, "vitality": 16}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 594, "ignore_dodge": 2, "magic_defense": 257, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 297, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 990, "ignore_dodge": 1, "magic_defense": 431, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 496, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4, "vitality": 27}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 990, "ignore_dodge": 1, "magic_defense": 431, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 496, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4, "vitality": 27}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 396, "ignore_dodge": 5, "magic_defense": 171, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 198, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 396, "ignore_dodge": 5, "magic_defense": 171, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 198, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 825, "ignore_dodge": 1, "magic_defense": 357, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 412, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4, "vitality": 19}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 825, "ignore_dodge": 1, "magic_defense": 357, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 412, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pvp_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 495, "ignore_dodge": 1, "magic_defense": 214, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 247, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pvp_templar_armadura]', stats_json = CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 495, "ignore_dodge": 1, "magic_defense": 214, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 247, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Templar)';

-- Templar: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"double_attack_resistance": 25, "health_bonus": 330, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5, "vitality": 13}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"double_attack_resistance": 25, "health_bonus": 330, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"double_attack_resistance": 15, "health_bonus": 198, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 9}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"double_attack_resistance": 15, "health_bonus": 198, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 9}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"double_attack_resistance": 10, "health_bonus": 132, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"double_attack_resistance": 10, "health_bonus": 132, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"double_attack_resistance": 20, "health_bonus": 264, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2, "vitality": 8}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"double_attack_resistance": 20, "health_bonus": 264, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Templar)', 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"double_attack_resistance": 30, "health_bonus": 396, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_templar_acessorios]', stats_json = CAST('{"double_attack_resistance": 30, "health_bonus": 396, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Templar)';

-- Templar: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'helmet', CAST('[2]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 16, "healing_bonus": 3, "health_bonus": 633, "lifesteal": 1, "magic_defense": 198, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 257, "strength": 7, "vitality": 18}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 16, "healing_bonus": 3, "health_bonus": 633, "lifesteal": 1, "magic_defense": 198, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 257, "strength": 7, "vitality": 18}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'chest', CAST('[2]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 12, "healing_bonus": 4, "health_bonus": 1057, "lifesteal": 4, "magic_defense": 330, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 431, "strength": 13, "vitality": 28}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 12, "healing_bonus": 4, "health_bonus": 1057, "lifesteal": 4, "magic_defense": 330, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 431, "strength": 13, "vitality": 28}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'gloves', CAST('[2]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 28, "healing_bonus": 3, "health_bonus": 422, "lifesteal": 1, "magic_defense": 132, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 171, "strength": 6, "vitality": 16}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 28, "healing_bonus": 3, "health_bonus": 422, "lifesteal": 1, "magic_defense": 132, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 171, "strength": 6, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'pants', CAST('[2]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "all_resistance": 2, "critical": 12, "health_bonus": 880, "magic_defense": 275, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 357, "strength": 8, "vitality": 22}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 2, "critical": 12, "health_bonus": 880, "magic_defense": 275, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 357, "strength": 8, "vitality": 22}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pve_templar_armadura]', 'armor', 'boots', CAST('[2]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "all_resistance": 1, "critical": 12, "health_bonus": 528, "magic_defense": 165, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 214, "strength": 6, "vitality": 16}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de armadura. [conjunto:pve_templar_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 1, "critical": 12, "health_bonus": 528, "magic_defense": 165, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 214, "strength": 6, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Templar)';

-- Templar: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'necklace', CAST('[2]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 330, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60, "vitality": 16}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 1/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 330, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60, "vitality": 16}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'earring', CAST('[2]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 198, "mana_bonus": 90, "physical_attack": 75, "vitality": 10}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 2/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 198, "mana_bonus": 90, "physical_attack": 75, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'ring', CAST('[2]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "healing_bonus": 4, "health_bonus": 132, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 3/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "healing_bonus": 4, "health_bonus": 132, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'bracelet', CAST('[2]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 264, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45, "vitality": 10}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 4/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 264, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45, "vitality": 10}' AS JSON),
       allowed_class_ids = CAST('[2]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Templar)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Templar)', 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pve_templar_acessorios]', 'armor', 'belt', CAST('[2]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 396, "mana_bonus": 180, "physical_attack": 30, "vitality": 12}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Templar)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Templário, nível 50. Peça 5/5 de acessorios. [conjunto:pve_templar_acessorios]', stats_json = CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 396, "mana_bonus": 180, "physical_attack": 30, "vitality": 12}' AS JSON),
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
       'head', 50, CAST('{"accuracy": 24, "critical": 38, "double_attack_rate": 14, "health_bonus": 243, "intelligence": 21, "luck": 9, "magic_attack": 120, "magic_defense": 138, "mana_bonus": 172, "physical_defense": 162}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 38, "double_attack_rate": 14, "health_bonus": 243, "intelligence": 21, "luck": 9, "magic_attack": 120, "magic_defense": 138, "mana_bonus": 172, "physical_defense": 162}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 28, "double_attack_rate": 10, "health_bonus": 406, "intelligence": 35, "luck": 14, "magic_attack": 90, "magic_defense": 233, "mana_bonus": 289, "physical_defense": 270}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 28, "double_attack_rate": 10, "health_bonus": 406, "intelligence": 35, "luck": 14, "magic_attack": 90, "magic_defense": 233, "mana_bonus": 289, "physical_defense": 270}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 70, "double_attack_rate": 28, "health_bonus": 162, "intelligence": 19, "luck": 8, "magic_attack": 210, "magic_defense": 92, "mana_bonus": 115, "physical_defense": 108}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 70, "double_attack_rate": 28, "health_bonus": 162, "intelligence": 19, "luck": 8, "magic_attack": 210, "magic_defense": 92, "mana_bonus": 115, "physical_defense": 108}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 28, "double_attack_rate": 10, "health_bonus": 337, "intelligence": 26, "luck": 11, "magic_attack": 90, "magic_defense": 192, "mana_bonus": 240, "physical_defense": 225}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 28, "double_attack_rate": 10, "health_bonus": 337, "intelligence": 26, "luck": 11, "magic_attack": 90, "magic_defense": 192, "mana_bonus": 240, "physical_defense": 225}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:offense_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 28, "double_attack_rate": 10, "health_bonus": 202, "intelligence": 19, "luck": 8, "magic_attack": 90, "magic_defense": 115, "mana_bonus": 144, "movement": 3, "physical_defense": 135}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:offense_darkmage_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 28, "double_attack_rate": 10, "health_bonus": 202, "intelligence": 19, "luck": 8, "magic_attack": 90, "magic_defense": 115, "mana_bonus": 144, "movement": 3, "physical_defense": 135}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (DarkMage)';

-- DarkMage: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 28, "double_attack_rate": 9, "health_bonus": 135, "intelligence": 19, "magic_attack": 70}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 28, "double_attack_rate": 9, "health_bonus": 135, "intelligence": 19, "magic_attack": 70}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 36, "double_attack_rate": 12, "health_bonus": 81, "intelligence": 12, "magic_attack": 87}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 36, "double_attack_rate": 12, "health_bonus": 81, "intelligence": 12, "magic_attack": 87}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 45, "double_attack_rate": 16, "health_bonus": 54, "intelligence": 14, "magic_attack": 106}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 45, "double_attack_rate": 16, "health_bonus": 54, "intelligence": 14, "magic_attack": 106}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 21, "double_attack_rate": 7, "health_bonus": 108, "intelligence": 11, "magic_attack": 52}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 21, "double_attack_rate": 7, "health_bonus": 108, "intelligence": 11, "magic_attack": 52}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (DarkMage)', 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:offense_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 14, "double_attack_rate": 4, "health_bonus": 162, "intelligence": 14, "magic_attack": 35}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:offense_darkmage_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 14, "double_attack_rate": 4, "health_bonus": 162, "intelligence": 14, "magic_attack": 35}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (DarkMage)';

-- DarkMage: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'helmet', CAST('[3]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 729, "intelligence": 10, "magic_attack": 30, "magic_defense": 396, "mana_bonus": 172, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 729, "intelligence": 10, "magic_attack": 30, "magic_defense": 396, "mana_bonus": 172, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1216, "intelligence": 19, "magic_attack": 22, "magic_defense": 660, "mana_bonus": 289, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1216, "intelligence": 19, "magic_attack": 22, "magic_defense": 660, "mana_bonus": 289, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 486, "intelligence": 9, "magic_attack": 54, "magic_defense": 264, "mana_bonus": 115, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 486, "intelligence": 9, "magic_attack": 54, "magic_defense": 264, "mana_bonus": 115, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1012, "intelligence": 13, "magic_attack": 22, "magic_defense": 550, "mana_bonus": 240, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1012, "intelligence": 13, "magic_attack": 22, "magic_defense": 550, "mana_bonus": 240, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:defense_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 607, "intelligence": 9, "magic_attack": 22, "magic_defense": 330, "mana_bonus": 144, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:defense_darkmage_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 607, "intelligence": 9, "magic_attack": 22, "magic_defense": 330, "mana_bonus": 144, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (DarkMage)';

-- DarkMage: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 450, "intelligence": 8, "magic_defense": 137, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 450, "intelligence": 8, "magic_defense": 137, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 270, "intelligence": 5, "magic_defense": 82, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 270, "intelligence": 5, "magic_defense": 82, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 180, "intelligence": 6, "magic_defense": 55, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 180, "intelligence": 6, "magic_defense": 55, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 360, "intelligence": 5, "magic_defense": 110, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 360, "intelligence": 5, "magic_defense": 110, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (DarkMage)', 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:defense_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 540, "intelligence": 6, "magic_defense": 166, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:defense_darkmage_acessorios]', stats_json = CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 540, "intelligence": 6, "magic_defense": 166, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (DarkMage)';

-- DarkMage: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'helmet', CAST('[3]' AS JSON), 1,
       'head', 50, CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 486, "ignore_dodge": 2, "intelligence": 16, "luck": 7, "magic_attack": 80, "magic_defense": 257, "mana_bonus": 172, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 486, "ignore_dodge": 2, "intelligence": 16, "luck": 7, "magic_attack": 80, "magic_defense": 257, "mana_bonus": 172, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 810, "ignore_dodge": 1, "intelligence": 27, "luck": 13, "magic_attack": 60, "magic_defense": 431, "mana_bonus": 289, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 810, "ignore_dodge": 1, "intelligence": 27, "luck": 13, "magic_attack": 60, "magic_defense": 431, "mana_bonus": 289, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 324, "ignore_dodge": 5, "intelligence": 14, "luck": 6, "magic_attack": 140, "magic_defense": 171, "mana_bonus": 115, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 324, "ignore_dodge": 5, "intelligence": 14, "luck": 6, "magic_attack": 140, "magic_defense": 171, "mana_bonus": 115, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 675, "ignore_dodge": 1, "intelligence": 19, "luck": 8, "magic_attack": 60, "magic_defense": 357, "mana_bonus": 240, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 675, "ignore_dodge": 1, "intelligence": 19, "luck": 8, "magic_attack": 60, "magic_defense": 357, "mana_bonus": 240, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pvp_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 405, "ignore_dodge": 1, "intelligence": 14, "luck": 6, "magic_attack": 60, "magic_defense": 214, "mana_bonus": 144, "movement": 6, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pvp_darkmage_armadura]', stats_json = CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 405, "ignore_dodge": 1, "intelligence": 14, "luck": 6, "magic_attack": 60, "magic_defense": 214, "mana_bonus": 144, "movement": 6, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (DarkMage)';

-- DarkMage: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"double_attack_resistance": 25, "health_bonus": 270, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"double_attack_resistance": 25, "health_bonus": 270, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"double_attack_resistance": 15, "health_bonus": 162, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"double_attack_resistance": 15, "health_bonus": 162, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"double_attack_resistance": 10, "health_bonus": 108, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"double_attack_resistance": 10, "health_bonus": 108, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"double_attack_resistance": 20, "health_bonus": 216, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"double_attack_resistance": 20, "health_bonus": 216, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (DarkMage)', 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"double_attack_resistance": 30, "health_bonus": 324, "intelligence": 10, "magic_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_darkmage_acessorios]', stats_json = CAST('{"double_attack_resistance": 30, "health_bonus": 324, "intelligence": 10, "magic_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (DarkMage)';

-- DarkMage: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'helmet', CAST('[3]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 24, "healing_bonus": 3, "health_bonus": 518, "intelligence": 18, "lifesteal": 1, "luck": 7, "magic_attack": 100, "magic_defense": 198, "mana_bonus": 288, "physical_defense": 234}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 24, "healing_bonus": 3, "health_bonus": 518, "intelligence": 18, "lifesteal": 1, "luck": 7, "magic_attack": 100, "magic_defense": 198, "mana_bonus": 288, "physical_defense": 234}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'chest', CAST('[3]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 18, "healing_bonus": 4, "health_bonus": 865, "intelligence": 28, "lifesteal": 4, "luck": 13, "magic_attack": 75, "magic_defense": 330, "mana_bonus": 480, "physical_defense": 390}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 18, "healing_bonus": 4, "health_bonus": 865, "intelligence": 28, "lifesteal": 4, "luck": 13, "magic_attack": 75, "magic_defense": 330, "mana_bonus": 480, "physical_defense": 390}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'gloves', CAST('[3]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 42, "healing_bonus": 3, "health_bonus": 345, "intelligence": 16, "lifesteal": 1, "luck": 6, "magic_attack": 175, "magic_defense": 132, "mana_bonus": 192, "physical_defense": 156}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 42, "healing_bonus": 3, "health_bonus": 345, "intelligence": 16, "lifesteal": 1, "luck": 6, "magic_attack": 175, "magic_defense": 132, "mana_bonus": 192, "physical_defense": 156}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'pants', CAST('[3]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "all_resistance": 2, "critical": 18, "health_bonus": 720, "intelligence": 22, "luck": 8, "magic_attack": 75, "magic_defense": 275, "mana_bonus": 400, "physical_defense": 325}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 2, "critical": 18, "health_bonus": 720, "intelligence": 22, "luck": 8, "magic_attack": 75, "magic_defense": 275, "mana_bonus": 400, "physical_defense": 325}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pve_darkmage_armadura]', 'armor', 'boots', CAST('[3]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "all_resistance": 1, "critical": 18, "health_bonus": 432, "intelligence": 16, "luck": 6, "magic_attack": 75, "magic_defense": 165, "mana_bonus": 240, "movement": 4, "physical_defense": 195}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de armadura. [conjunto:pve_darkmage_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 1, "critical": 18, "health_bonus": 432, "intelligence": 16, "luck": 6, "magic_attack": 75, "magic_defense": 165, "mana_bonus": 240, "movement": 4, "physical_defense": 195}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (DarkMage)';

-- DarkMage: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'necklace', CAST('[3]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 270, "intelligence": 16, "lifesteal": 1, "magic_attack": 60, "mana_bonus": 240}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 1/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 270, "intelligence": 16, "lifesteal": 1, "magic_attack": 60, "mana_bonus": 240}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'earring', CAST('[3]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 162, "intelligence": 10, "magic_attack": 75, "mana_bonus": 144}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 2/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 162, "intelligence": 10, "magic_attack": 75, "mana_bonus": 144}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'ring', CAST('[3]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "healing_bonus": 4, "health_bonus": 108, "intelligence": 12, "lifesteal": 2, "magic_attack": 90, "mana_bonus": 96}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 3/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "healing_bonus": 4, "health_bonus": 108, "intelligence": 12, "lifesteal": 2, "magic_attack": 90, "mana_bonus": 96}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'bracelet', CAST('[3]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 216, "intelligence": 10, "lifesteal": 1, "magic_attack": 45, "mana_bonus": 192}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 4/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "healing_bonus": 3, "health_bonus": 216, "intelligence": 10, "lifesteal": 1, "magic_attack": 45, "mana_bonus": 192}' AS JSON),
       allowed_class_ids = CAST('[3]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (DarkMage)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (DarkMage)', 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pve_darkmage_acessorios]', 'armor', 'belt', CAST('[3]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 324, "intelligence": 12, "magic_attack": 30, "mana_bonus": 288}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (DarkMage)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Mago Sombrio, nível 50. Peça 5/5 de acessorios. [conjunto:pve_darkmage_acessorios]', stats_json = CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 324, "intelligence": 12, "magic_attack": 30, "mana_bonus": 288}' AS JSON),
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
       'head', 50, CAST('{"accuracy": 24, "critical": 32, "double_attack_rate": 14, "health_bonus": 270, "intelligence": 21, "magic_attack": 120, "magic_defense": 126, "mana_bonus": 162, "physical_defense": 162, "vitality": 9}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 32, "double_attack_rate": 14, "health_bonus": 270, "intelligence": 21, "magic_attack": 120, "magic_defense": 126, "mana_bonus": 162, "physical_defense": 162, "vitality": 9}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 10, "health_bonus": 450, "intelligence": 35, "magic_attack": 90, "magic_defense": 210, "mana_bonus": 270, "physical_defense": 270, "vitality": 14}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 10, "health_bonus": 450, "intelligence": 35, "magic_attack": 90, "magic_defense": 210, "mana_bonus": 270, "physical_defense": 270, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 56, "double_attack_rate": 28, "health_bonus": 180, "intelligence": 19, "magic_attack": 210, "magic_defense": 84, "mana_bonus": 108, "physical_defense": 108, "vitality": 8}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 56, "double_attack_rate": 28, "health_bonus": 180, "intelligence": 19, "magic_attack": 210, "magic_defense": 84, "mana_bonus": 108, "physical_defense": 108, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 10, "health_bonus": 375, "intelligence": 26, "magic_attack": 90, "magic_defense": 175, "mana_bonus": 225, "physical_defense": 225, "vitality": 11}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 10, "health_bonus": 375, "intelligence": 26, "magic_attack": 90, "magic_defense": 175, "mana_bonus": 225, "physical_defense": 225, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:offense_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 10, "health_bonus": 225, "intelligence": 19, "magic_attack": 90, "magic_defense": 105, "mana_bonus": 135, "movement": 3, "physical_defense": 135, "vitality": 8}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:offense_alchemist_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 24, "double_attack_rate": 10, "health_bonus": 225, "intelligence": 19, "magic_attack": 90, "magic_defense": 105, "mana_bonus": 135, "movement": 3, "physical_defense": 135, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Alchemist)';

-- Alchemist: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 24, "double_attack_rate": 9, "health_bonus": 150, "intelligence": 19, "magic_attack": 70}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 24, "double_attack_rate": 9, "health_bonus": 150, "intelligence": 19, "magic_attack": 70}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 30, "double_attack_rate": 12, "health_bonus": 90, "intelligence": 12, "magic_attack": 87}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 30, "double_attack_rate": 12, "health_bonus": 90, "intelligence": 12, "magic_attack": 87}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 36, "double_attack_rate": 16, "health_bonus": 60, "intelligence": 14, "magic_attack": 106}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 36, "double_attack_rate": 16, "health_bonus": 60, "intelligence": 14, "magic_attack": 106}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 18, "double_attack_rate": 7, "health_bonus": 120, "intelligence": 11, "magic_attack": 52}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 18, "double_attack_rate": 7, "health_bonus": 120, "intelligence": 11, "magic_attack": 52}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Alchemist)', 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:offense_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 12, "double_attack_rate": 4, "health_bonus": 180, "intelligence": 14, "magic_attack": 35}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:offense_alchemist_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 12, "double_attack_rate": 4, "health_bonus": 180, "intelligence": 14, "magic_attack": 35}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Alchemist)';

-- Alchemist: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'helmet', CAST('[4]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 810, "intelligence": 10, "magic_attack": 30, "magic_defense": 360, "mana_bonus": 162, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 18, "double_attack_resistance": 21, "health_bonus": 810, "intelligence": 10, "magic_attack": 30, "magic_defense": 360, "mana_bonus": 162, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1350, "intelligence": 19, "magic_attack": 22, "magic_defense": 600, "mana_bonus": 270, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 7, "damage_reduction": 30, "double_attack_resistance": 37, "health_bonus": 1350, "intelligence": 19, "magic_attack": 22, "magic_defense": 600, "mana_bonus": 270, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 540, "intelligence": 9, "magic_attack": 54, "magic_defense": 240, "mana_bonus": 108, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 12, "double_attack_resistance": 14, "health_bonus": 540, "intelligence": 9, "magic_attack": 54, "magic_defense": 240, "mana_bonus": 108, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1125, "intelligence": 13, "magic_attack": 22, "magic_defense": 500, "mana_bonus": 225, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 3, "damage_reduction": 25, "double_attack_resistance": 30, "health_bonus": 1125, "intelligence": 13, "magic_attack": 22, "magic_defense": 500, "mana_bonus": 225, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:defense_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 675, "intelligence": 9, "magic_attack": 22, "magic_defense": 300, "mana_bonus": 135, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:defense_alchemist_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 18, "health_bonus": 675, "intelligence": 9, "magic_attack": 22, "magic_defense": 300, "mana_bonus": 135, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Alchemist)';

-- Alchemist: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 500, "intelligence": 8, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "double_attack_resistance": 20, "health_bonus": 500, "intelligence": 8, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 300, "intelligence": 5, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 9, "double_attack_resistance": 12, "health_bonus": 300, "intelligence": 5, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 200, "intelligence": 6, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 6, "double_attack_resistance": 8, "health_bonus": 200, "intelligence": 6, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 400, "intelligence": 5, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 12, "double_attack_resistance": 16, "health_bonus": 400, "intelligence": 5, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Alchemist)', 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:defense_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 600, "intelligence": 6, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:defense_alchemist_acessorios]', stats_json = CAST('{"all_resistance": 4, "damage_reduction": 18, "double_attack_resistance": 24, "health_bonus": 600, "intelligence": 6, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Alchemist)';

-- Alchemist: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'helmet', CAST('[4]' AS JSON), 1,
       'head', 50, CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 540, "ignore_dodge": 2, "intelligence": 16, "magic_attack": 80, "magic_defense": 234, "mana_bonus": 162, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"dodge": 12, "double_attack_resistance": 27, "health_bonus": 540, "ignore_dodge": 2, "intelligence": 16, "magic_attack": 80, "magic_defense": 234, "mana_bonus": 162, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 900, "ignore_dodge": 1, "intelligence": 27, "magic_attack": 60, "magic_defense": 390, "mana_bonus": 270, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 46, "health_bonus": 900, "ignore_dodge": 1, "intelligence": 27, "magic_attack": 60, "magic_defense": 390, "mana_bonus": 270, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 360, "ignore_dodge": 5, "intelligence": 14, "magic_attack": 140, "magic_defense": 156, "mana_bonus": 108, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"dodge": 18, "double_attack_resistance": 18, "health_bonus": 360, "ignore_dodge": 5, "intelligence": 14, "magic_attack": 140, "magic_defense": 156, "mana_bonus": 108, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 750, "ignore_dodge": 1, "intelligence": 19, "magic_attack": 60, "magic_defense": 325, "mana_bonus": 225, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"dodge": 30, "double_attack_resistance": 37, "health_bonus": 750, "ignore_dodge": 1, "intelligence": 19, "magic_attack": 60, "magic_defense": 325, "mana_bonus": 225, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pvp_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 450, "ignore_dodge": 1, "intelligence": 14, "magic_attack": 60, "magic_defense": 195, "mana_bonus": 135, "movement": 6, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pvp_alchemist_armadura]', stats_json = CAST('{"dodge": 42, "double_attack_resistance": 22, "health_bonus": 450, "ignore_dodge": 1, "intelligence": 14, "magic_attack": 60, "magic_defense": 195, "mana_bonus": 135, "movement": 6, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Alchemist)';

-- Alchemist: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"double_attack_resistance": 25, "health_bonus": 300, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"double_attack_resistance": 25, "health_bonus": 300, "ignore_dodge": 1, "intelligence": 13, "magic_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"double_attack_resistance": 15, "health_bonus": 180, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"double_attack_resistance": 15, "health_bonus": 180, "ignore_dodge": 2, "intelligence": 9, "magic_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"double_attack_resistance": 10, "health_bonus": 120, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"double_attack_resistance": 10, "health_bonus": 120, "ignore_dodge": 4, "intelligence": 10, "lifesteal": 2, "magic_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"double_attack_resistance": 20, "health_bonus": 240, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"double_attack_resistance": 20, "health_bonus": 240, "ignore_dodge": 1, "intelligence": 8, "magic_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Alchemist)', 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"double_attack_resistance": 30, "health_bonus": 360, "intelligence": 10, "magic_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_alchemist_acessorios]', stats_json = CAST('{"double_attack_resistance": 30, "health_bonus": 360, "intelligence": 10, "magic_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Alchemist)';

-- Alchemist: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'helmet', CAST('[4]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 6, "critical": 20, "healing_bonus": 6, "health_bonus": 576, "intelligence": 18, "lifesteal": 1, "magic_attack": 100, "magic_defense": 180, "mana_bonus": 270, "physical_defense": 234, "vitality": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 6, "critical": 20, "healing_bonus": 6, "health_bonus": 576, "intelligence": 18, "lifesteal": 1, "magic_attack": 100, "magic_defense": 180, "mana_bonus": 270, "physical_defense": 234, "vitality": 7}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'chest', CAST('[4]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 10, "critical": 15, "healing_bonus": 8, "health_bonus": 960, "intelligence": 28, "lifesteal": 4, "magic_attack": 75, "magic_defense": 300, "mana_bonus": 450, "physical_defense": 390, "vitality": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 10, "critical": 15, "healing_bonus": 8, "health_bonus": 960, "intelligence": 28, "lifesteal": 4, "magic_attack": 75, "magic_defense": 300, "mana_bonus": 450, "physical_defense": 390, "vitality": 13}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'gloves', CAST('[4]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 6, "critical": 35, "healing_bonus": 6, "health_bonus": 384, "intelligence": 16, "lifesteal": 1, "magic_attack": 175, "magic_defense": 120, "mana_bonus": 180, "physical_defense": 156, "vitality": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 6, "critical": 35, "healing_bonus": 6, "health_bonus": 384, "intelligence": 16, "lifesteal": 1, "magic_attack": 175, "magic_defense": 120, "mana_bonus": 180, "physical_defense": 156, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'pants', CAST('[4]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "all_resistance": 2, "critical": 15, "health_bonus": 800, "intelligence": 22, "magic_attack": 75, "magic_defense": 250, "mana_bonus": 375, "physical_defense": 325, "vitality": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 2, "critical": 15, "health_bonus": 800, "intelligence": 22, "magic_attack": 75, "magic_defense": 250, "mana_bonus": 375, "physical_defense": 325, "vitality": 8}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pve_alchemist_armadura]', 'armor', 'boots', CAST('[4]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "all_resistance": 1, "critical": 15, "health_bonus": 480, "intelligence": 16, "magic_attack": 75, "magic_defense": 150, "mana_bonus": 225, "movement": 4, "physical_defense": 195, "vitality": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de armadura. [conjunto:pve_alchemist_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 1, "critical": 15, "health_bonus": 480, "intelligence": 16, "magic_attack": 75, "magic_defense": 150, "mana_bonus": 225, "movement": 4, "physical_defense": 195, "vitality": 6}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Alchemist)';

-- Alchemist: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'necklace', CAST('[4]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 4, "healing_bonus": 6, "health_bonus": 300, "intelligence": 16, "lifesteal": 1, "magic_attack": 60, "mana_bonus": 225}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 1/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 4, "healing_bonus": 6, "health_bonus": 300, "intelligence": 16, "lifesteal": 1, "magic_attack": 60, "mana_bonus": 225}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'earring', CAST('[4]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 180, "intelligence": 10, "magic_attack": 75, "mana_bonus": 135}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 2/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 25, "all_resistance": 1, "health_bonus": 180, "intelligence": 10, "magic_attack": 75, "mana_bonus": 135}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'ring', CAST('[4]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 7, "healing_bonus": 8, "health_bonus": 120, "intelligence": 12, "lifesteal": 2, "magic_attack": 90, "mana_bonus": 90}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 3/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 7, "healing_bonus": 8, "health_bonus": 120, "intelligence": 12, "lifesteal": 2, "magic_attack": 90, "mana_bonus": 90}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'bracelet', CAST('[4]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 4, "healing_bonus": 6, "health_bonus": 240, "intelligence": 10, "lifesteal": 1, "magic_attack": 45, "mana_bonus": 180}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 4/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 4, "healing_bonus": 6, "health_bonus": 240, "intelligence": 10, "lifesteal": 1, "magic_attack": 45, "mana_bonus": 180}' AS JSON),
       allowed_class_ids = CAST('[4]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Alchemist)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Alchemist)', 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pve_alchemist_acessorios]', 'armor', 'belt', CAST('[4]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 360, "intelligence": 12, "magic_attack": 30, "mana_bonus": 270}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Alchemist)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Alquimista, nível 50. Peça 5/5 de acessorios. [conjunto:pve_alchemist_acessorios]', stats_json = CAST('{"accuracy": 10, "all_resistance": 4, "health_bonus": 360, "intelligence": 12, "magic_attack": 30, "mana_bonus": 270}' AS JSON),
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
       'head', 50, CAST('{"accuracy": 24, "critical": 44, "dexterity": 21, "double_attack_rate": 14, "health_bonus": 243, "luck": 9, "magic_defense": 126, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 162}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 44, "dexterity": 21, "double_attack_rate": 14, "health_bonus": 243, "luck": 9, "magic_defense": 126, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 162}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 33, "dexterity": 35, "double_attack_rate": 10, "health_bonus": 406, "luck": 14, "magic_defense": 210, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 270}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 33, "dexterity": 35, "double_attack_rate": 10, "health_bonus": 406, "luck": 14, "magic_defense": 210, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 270}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 81, "dexterity": 19, "double_attack_rate": 28, "health_bonus": 162, "luck": 8, "magic_defense": 84, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 108}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 81, "dexterity": 19, "double_attack_rate": 28, "health_bonus": 162, "luck": 8, "magic_defense": 84, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 108}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 33, "dexterity": 26, "double_attack_rate": 10, "health_bonus": 337, "luck": 11, "magic_defense": 175, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 225}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 33, "dexterity": 26, "double_attack_rate": 10, "health_bonus": 337, "luck": 11, "magic_defense": 175, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 225}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:offense_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 33, "dexterity": 19, "double_attack_rate": 10, "health_bonus": 202, "luck": 8, "magic_defense": 105, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 135}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:offense_assassin_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 33, "dexterity": 19, "double_attack_rate": 10, "health_bonus": 202, "luck": 8, "magic_defense": 105, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 135}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Assassin)';

-- Assassin: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 33, "dexterity": 19, "double_attack_rate": 9, "health_bonus": 135, "physical_attack": 70}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 33, "dexterity": 19, "double_attack_rate": 9, "health_bonus": 135, "physical_attack": 70}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 42, "dexterity": 12, "double_attack_rate": 12, "health_bonus": 81, "physical_attack": 87}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 42, "dexterity": 12, "double_attack_rate": 12, "health_bonus": 81, "physical_attack": 87}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 52, "dexterity": 14, "double_attack_rate": 16, "health_bonus": 54, "physical_attack": 106}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 52, "dexterity": 14, "double_attack_rate": 16, "health_bonus": 54, "physical_attack": 106}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 25, "dexterity": 11, "double_attack_rate": 7, "health_bonus": 108, "physical_attack": 52}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 25, "dexterity": 11, "double_attack_rate": 7, "health_bonus": 108, "physical_attack": 52}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Assassin)', 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:offense_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 16, "dexterity": 14, "double_attack_rate": 4, "health_bonus": 162, "physical_attack": 35}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:offense_assassin_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 16, "dexterity": 14, "double_attack_rate": 4, "health_bonus": 162, "physical_attack": 35}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Assassin)';

-- Assassin: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'helmet', CAST('[5]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 2, "damage_reduction": 18, "dexterity": 10, "double_attack_resistance": 21, "health_bonus": 729, "magic_defense": 360, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 18, "dexterity": 10, "double_attack_resistance": 21, "health_bonus": 729, "magic_defense": 360, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 7, "damage_reduction": 30, "dexterity": 19, "double_attack_resistance": 37, "health_bonus": 1216, "magic_defense": 600, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 7, "damage_reduction": 30, "dexterity": 19, "double_attack_resistance": 37, "health_bonus": 1216, "magic_defense": 600, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"all_resistance": 1, "damage_reduction": 12, "dexterity": 9, "double_attack_resistance": 14, "health_bonus": 486, "magic_defense": 240, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 12, "dexterity": 9, "double_attack_resistance": 14, "health_bonus": 486, "magic_defense": 240, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 3, "damage_reduction": 25, "dexterity": 13, "double_attack_resistance": 30, "health_bonus": 1012, "magic_defense": 500, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 3, "damage_reduction": 25, "dexterity": 13, "double_attack_resistance": 30, "health_bonus": 1012, "magic_defense": 500, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:defense_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 9, "double_attack_resistance": 18, "health_bonus": 607, "magic_defense": 300, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:defense_assassin_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 9, "double_attack_resistance": 18, "health_bonus": 607, "magic_defense": 300, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Assassin)';

-- Assassin: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 8, "double_attack_resistance": 20, "health_bonus": 450, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 8, "double_attack_resistance": 20, "health_bonus": 450, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"all_resistance": 1, "damage_reduction": 9, "dexterity": 5, "double_attack_resistance": 12, "health_bonus": 270, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 9, "dexterity": 5, "double_attack_resistance": 12, "health_bonus": 270, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"all_resistance": 1, "damage_reduction": 6, "dexterity": 6, "double_attack_resistance": 8, "health_bonus": 180, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 6, "dexterity": 6, "double_attack_resistance": 8, "health_bonus": 180, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"all_resistance": 2, "damage_reduction": 12, "dexterity": 5, "double_attack_resistance": 16, "health_bonus": 360, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 12, "dexterity": 5, "double_attack_resistance": 16, "health_bonus": 360, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Assassin)', 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:defense_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"all_resistance": 4, "damage_reduction": 18, "dexterity": 6, "double_attack_resistance": 24, "health_bonus": 540, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:defense_assassin_acessorios]', stats_json = CAST('{"all_resistance": 4, "damage_reduction": 18, "dexterity": 6, "double_attack_resistance": 24, "health_bonus": 540, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Assassin)';

-- Assassin: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'helmet', CAST('[5]' AS JSON), 1,
       'head', 50, CAST('{"dexterity": 16, "dodge": 16, "double_attack_resistance": 27, "health_bonus": 486, "ignore_dodge": 2, "luck": 7, "magic_defense": 234, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"dexterity": 16, "dodge": 16, "double_attack_resistance": 27, "health_bonus": 486, "ignore_dodge": 2, "luck": 7, "magic_defense": 234, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "stun_resist": 6}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"dexterity": 27, "dodge": 25, "double_attack_resistance": 46, "health_bonus": 810, "ignore_dodge": 1, "luck": 13, "magic_defense": 390, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"dexterity": 27, "dodge": 25, "double_attack_resistance": 46, "health_bonus": 810, "ignore_dodge": 1, "luck": 13, "magic_defense": 390, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"dexterity": 14, "dodge": 25, "double_attack_resistance": 18, "health_bonus": 324, "ignore_dodge": 5, "luck": 6, "magic_defense": 156, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"dexterity": 14, "dodge": 25, "double_attack_resistance": 18, "health_bonus": 324, "ignore_dodge": 5, "luck": 6, "magic_defense": 156, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"dexterity": 19, "dodge": 42, "double_attack_resistance": 37, "health_bonus": 675, "ignore_dodge": 1, "luck": 8, "magic_defense": 325, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"dexterity": 19, "dodge": 42, "double_attack_resistance": 37, "health_bonus": 675, "ignore_dodge": 1, "luck": 8, "magic_defense": 325, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pvp_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"dexterity": 14, "dodge": 60, "double_attack_resistance": 22, "health_bonus": 405, "ignore_dodge": 1, "luck": 6, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pvp_assassin_armadura]', stats_json = CAST('{"dexterity": 14, "dodge": 60, "double_attack_resistance": 22, "health_bonus": 405, "ignore_dodge": 1, "luck": 6, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Assassin)';

-- Assassin: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"dexterity": 13, "double_attack_resistance": 25, "health_bonus": 270, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"dexterity": 13, "double_attack_resistance": 25, "health_bonus": 270, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"dexterity": 9, "double_attack_resistance": 15, "health_bonus": 162, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"dexterity": 9, "double_attack_resistance": 15, "health_bonus": 162, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"dexterity": 10, "double_attack_resistance": 10, "health_bonus": 108, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"dexterity": 10, "double_attack_resistance": 10, "health_bonus": 108, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"dexterity": 8, "double_attack_resistance": 20, "health_bonus": 216, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"dexterity": 8, "double_attack_resistance": 20, "health_bonus": 216, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Assassin)', 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"dexterity": 10, "double_attack_resistance": 30, "health_bonus": 324, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_assassin_acessorios]', stats_json = CAST('{"dexterity": 10, "double_attack_resistance": 30, "health_bonus": 324, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Assassin)';

-- Assassin: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'helmet', CAST('[5]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 28, "dexterity": 18, "healing_bonus": 3, "health_bonus": 518, "lifesteal": 1, "luck": 7, "magic_defense": 180, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 234}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 28, "dexterity": 18, "healing_bonus": 3, "health_bonus": 518, "lifesteal": 1, "luck": 7, "magic_defense": 180, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 234}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'chest', CAST('[5]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 21, "dexterity": 28, "healing_bonus": 4, "health_bonus": 865, "lifesteal": 4, "luck": 13, "magic_defense": 300, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 390}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 21, "dexterity": 28, "healing_bonus": 4, "health_bonus": 865, "lifesteal": 4, "luck": 13, "magic_defense": 300, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 390}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'gloves', CAST('[5]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 49, "dexterity": 16, "healing_bonus": 3, "health_bonus": 345, "lifesteal": 1, "luck": 6, "magic_defense": 120, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 156}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 49, "dexterity": 16, "healing_bonus": 3, "health_bonus": 345, "lifesteal": 1, "luck": 6, "magic_defense": 120, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 156}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'pants', CAST('[5]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "all_resistance": 2, "critical": 21, "dexterity": 22, "health_bonus": 720, "luck": 8, "magic_defense": 250, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 325}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 2, "critical": 21, "dexterity": 22, "health_bonus": 720, "luck": 8, "magic_defense": 250, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 325}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pve_assassin_armadura]', 'armor', 'boots', CAST('[5]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "all_resistance": 1, "critical": 21, "dexterity": 16, "health_bonus": 432, "luck": 6, "magic_defense": 150, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 195}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de armadura. [conjunto:pve_assassin_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 1, "critical": 21, "dexterity": 16, "health_bonus": 432, "luck": 6, "magic_defense": 150, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 195}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Assassin)';

-- Assassin: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'necklace', CAST('[5]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "dexterity": 16, "healing_bonus": 3, "health_bonus": 270, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 1/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "dexterity": 16, "healing_bonus": 3, "health_bonus": 270, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'earring', CAST('[5]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "all_resistance": 1, "dexterity": 10, "health_bonus": 162, "mana_bonus": 90, "physical_attack": 75}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 2/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 25, "all_resistance": 1, "dexterity": 10, "health_bonus": 162, "mana_bonus": 90, "physical_attack": 75}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'ring', CAST('[5]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "dexterity": 12, "healing_bonus": 4, "health_bonus": 108, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 3/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "dexterity": 12, "healing_bonus": 4, "health_bonus": 108, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'bracelet', CAST('[5]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "dexterity": 10, "healing_bonus": 3, "health_bonus": 216, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 4/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "dexterity": 10, "healing_bonus": 3, "health_bonus": 216, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45}' AS JSON),
       allowed_class_ids = CAST('[5]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Assassin)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Assassin)', 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pve_assassin_acessorios]', 'armor', 'belt', CAST('[5]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "all_resistance": 4, "dexterity": 12, "health_bonus": 324, "mana_bonus": 180, "physical_attack": 30}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Assassin)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Assassino, nível 50. Peça 5/5 de acessorios. [conjunto:pve_assassin_acessorios]', stats_json = CAST('{"accuracy": 10, "all_resistance": 4, "dexterity": 12, "health_bonus": 324, "mana_bonus": 180, "physical_attack": 30}' AS JSON),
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
       'head', 50, CAST('{"accuracy": 24, "critical": 25, "dexterity": 21, "double_attack_rate": 33, "health_bonus": 270, "magic_defense": 126, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 162, "strength": 9}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 24, "critical": 25, "dexterity": 21, "double_attack_rate": 33, "health_bonus": 270, "magic_defense": 126, "mana_bonus": 108, "physical_attack": 120, "physical_defense": 162, "strength": 9}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 18, "critical": 19, "dexterity": 35, "double_attack_rate": 25, "health_bonus": 450, "magic_defense": 210, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 270, "strength": 14}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 19, "dexterity": 35, "double_attack_rate": 25, "health_bonus": 450, "magic_defense": 210, "mana_bonus": 180, "physical_attack": 90, "physical_defense": 270, "strength": 14}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 42, "critical": 46, "dexterity": 19, "double_attack_rate": 60, "health_bonus": 180, "magic_defense": 84, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 108, "strength": 8}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 42, "critical": 46, "dexterity": 19, "double_attack_rate": 60, "health_bonus": 180, "magic_defense": 84, "mana_bonus": 72, "physical_attack": 210, "physical_defense": 108, "strength": 8}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 18, "critical": 19, "dexterity": 26, "double_attack_rate": 25, "health_bonus": 375, "magic_defense": 175, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 225, "strength": 11}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 19, "dexterity": 26, "double_attack_rate": 25, "health_bonus": 375, "magic_defense": 175, "mana_bonus": 150, "physical_attack": 90, "physical_defense": 225, "strength": 11}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:offense_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 18, "critical": 19, "dexterity": 19, "double_attack_rate": 25, "health_bonus": 225, "magic_defense": 105, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 135, "strength": 8}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:offense_martial_armadura]', stats_json = CAST('{"accuracy": 18, "critical": 19, "dexterity": 19, "double_attack_rate": 25, "health_bonus": 225, "magic_defense": 105, "mana_bonus": 90, "movement": 3, "physical_attack": 90, "physical_defense": 135, "strength": 8}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas da Fúria (Martial)';

-- Martial: conjunto da Fúria (Ofensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 16, "critical": 19, "dexterity": 19, "double_attack_rate": 22, "health_bonus": 150, "physical_attack": 70}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 16, "critical": 19, "dexterity": 19, "double_attack_rate": 22, "health_bonus": 150, "physical_attack": 70}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 20, "critical": 24, "dexterity": 12, "double_attack_rate": 28, "health_bonus": 90, "physical_attack": 87}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 20, "critical": 24, "dexterity": 12, "double_attack_rate": 28, "health_bonus": 90, "physical_attack": 87}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 24, "critical": 30, "dexterity": 14, "double_attack_rate": 35, "health_bonus": 60, "physical_attack": 106}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 24, "critical": 30, "dexterity": 14, "double_attack_rate": 35, "health_bonus": 60, "physical_attack": 106}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 12, "critical": 14, "dexterity": 11, "double_attack_rate": 16, "health_bonus": 120, "physical_attack": 52}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 12, "critical": 14, "dexterity": 11, "double_attack_rate": 16, "health_bonus": 120, "physical_attack": 52}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete da Fúria (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto da Fúria (Martial)', 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:offense_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 8, "critical": 9, "dexterity": 14, "double_attack_rate": 11, "health_bonus": 180, "physical_attack": 35}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto da Fúria (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Fúria (Ofensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:offense_martial_acessorios]', stats_json = CAST('{"accuracy": 8, "critical": 9, "dexterity": 14, "double_attack_rate": 11, "health_bonus": 180, "physical_attack": 35}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto da Fúria (Martial)';

-- Martial: conjunto do Bastião (Defensivo), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'helmet', CAST('[6]' AS JSON), 1,
       'head', 50, CAST('{"all_resistance": 2, "damage_reduction": 18, "dexterity": 10, "double_attack_resistance": 21, "health_bonus": 810, "magic_defense": 360, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 18, "dexterity": 10, "double_attack_resistance": 21, "health_bonus": 810, "magic_defense": 360, "mana_bonus": 108, "physical_attack": 30, "physical_defense": 432, "resistance": 27, "vitality": 21}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"all_resistance": 7, "damage_reduction": 30, "dexterity": 19, "double_attack_resistance": 37, "health_bonus": 1350, "magic_defense": 600, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 7, "damage_reduction": 30, "dexterity": 19, "double_attack_resistance": 37, "health_bonus": 1350, "magic_defense": 600, "mana_bonus": 180, "physical_attack": 22, "physical_defense": 720, "resistance": 46, "vitality": 35}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"all_resistance": 1, "damage_reduction": 12, "dexterity": 9, "double_attack_resistance": 14, "health_bonus": 540, "magic_defense": 240, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 12, "dexterity": 9, "double_attack_resistance": 14, "health_bonus": 540, "magic_defense": 240, "mana_bonus": 72, "physical_attack": 54, "physical_defense": 288, "resistance": 18, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"all_resistance": 3, "damage_reduction": 25, "dexterity": 13, "double_attack_resistance": 30, "health_bonus": 1125, "magic_defense": 500, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 3, "damage_reduction": 25, "dexterity": 13, "double_attack_resistance": 30, "health_bonus": 1125, "magic_defense": 500, "mana_bonus": 150, "physical_attack": 22, "physical_defense": 600, "resistance": 37, "vitality": 26}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:defense_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 9, "double_attack_resistance": 18, "health_bonus": 675, "magic_defense": 300, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:defense_martial_armadura]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 9, "double_attack_resistance": 18, "health_bonus": 675, "magic_defense": 300, "mana_bonus": 90, "physical_attack": 22, "physical_defense": 360, "resistance": 22, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Bastião (Martial)';

-- Martial: conjunto do Bastião (Defensivo), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 8, "double_attack_resistance": 20, "health_bonus": 500, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 15, "dexterity": 8, "double_attack_resistance": 20, "health_bonus": 500, "magic_defense": 125, "physical_defense": 125, "resistance": 25, "vitality": 19}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"all_resistance": 1, "damage_reduction": 9, "dexterity": 5, "double_attack_resistance": 12, "health_bonus": 300, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 9, "dexterity": 5, "double_attack_resistance": 12, "health_bonus": 300, "magic_defense": 75, "physical_defense": 75, "resistance": 15, "vitality": 12}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"all_resistance": 1, "damage_reduction": 6, "dexterity": 6, "double_attack_resistance": 8, "health_bonus": 200, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"all_resistance": 1, "damage_reduction": 6, "dexterity": 6, "double_attack_resistance": 8, "health_bonus": 200, "magic_defense": 50, "physical_defense": 50, "resistance": 10, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"all_resistance": 2, "damage_reduction": 12, "dexterity": 5, "double_attack_resistance": 16, "health_bonus": 400, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"all_resistance": 2, "damage_reduction": 12, "dexterity": 5, "double_attack_resistance": 16, "health_bonus": 400, "magic_defense": 100, "physical_defense": 100, "resistance": 20, "vitality": 11}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Bastião (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Bastião (Martial)', 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:defense_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"all_resistance": 4, "damage_reduction": 18, "dexterity": 6, "double_attack_resistance": 24, "health_bonus": 600, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Bastião (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Bastião (Defensivo) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:defense_martial_acessorios]', stats_json = CAST('{"all_resistance": 4, "damage_reduction": 18, "dexterity": 6, "double_attack_resistance": 24, "health_bonus": 600, "magic_defense": 150, "physical_defense": 150, "resistance": 30, "vitality": 14}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Bastião (Martial)';

-- Martial: conjunto do Gladiador (PvP), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'helmet', CAST('[6]' AS JSON), 1,
       'head', 50, CAST('{"dexterity": 16, "dodge": 14, "double_attack_resistance": 27, "health_bonus": 540, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"dexterity": 16, "dodge": 14, "double_attack_resistance": 27, "health_bonus": 540, "ignore_dodge": 2, "magic_defense": 234, "mana_bonus": 108, "physical_attack": 80, "physical_defense": 270, "resistance": 36, "root_resist": 6, "silence_resist": 6, "slow_resist": 6, "strength": 7, "stun_resist": 6}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"dexterity": 27, "dodge": 21, "double_attack_resistance": 46, "health_bonus": 900, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"dexterity": 27, "dodge": 21, "double_attack_resistance": 46, "health_bonus": 900, "ignore_dodge": 1, "magic_defense": 390, "mana_bonus": 180, "physical_attack": 60, "physical_defense": 450, "resistance": 60, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 13, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"dexterity": 14, "dodge": 21, "double_attack_resistance": 18, "health_bonus": 360, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"dexterity": 14, "dodge": 21, "double_attack_resistance": 18, "health_bonus": 360, "ignore_dodge": 5, "magic_defense": 156, "mana_bonus": 72, "physical_attack": 140, "physical_defense": 180, "resistance": 24, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"dexterity": 19, "dodge": 36, "double_attack_resistance": 37, "health_bonus": 750, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"dexterity": 19, "dodge": 36, "double_attack_resistance": 37, "health_bonus": 750, "ignore_dodge": 1, "magic_defense": 325, "mana_bonus": 150, "physical_attack": 60, "physical_defense": 375, "resistance": 50, "root_resist": 4, "silence_resist": 4, "slow_resist": 4, "strength": 8, "stun_resist": 4}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pvp_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"dexterity": 14, "dodge": 52, "double_attack_resistance": 22, "health_bonus": 450, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pvp_martial_armadura]', stats_json = CAST('{"dexterity": 14, "dodge": 52, "double_attack_resistance": 22, "health_bonus": 450, "ignore_dodge": 1, "magic_defense": 195, "mana_bonus": 90, "movement": 6, "physical_attack": 60, "physical_defense": 225, "resistance": 30, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "strength": 6, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Gladiador (Martial)';

-- Martial: conjunto do Gladiador (PvP), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"dexterity": 13, "double_attack_resistance": 25, "health_bonus": 300, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"dexterity": 13, "double_attack_resistance": 25, "health_bonus": 300, "ignore_dodge": 1, "physical_attack": 50, "resistance": 30, "root_resist": 5, "silence_resist": 5, "slow_resist": 5, "stun_resist": 5}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"dexterity": 9, "double_attack_resistance": 15, "health_bonus": 180, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"dexterity": 9, "double_attack_resistance": 15, "health_bonus": 180, "ignore_dodge": 2, "physical_attack": 62, "resistance": 18, "root_resist": 3, "silence_resist": 3, "slow_resist": 3, "stun_resist": 3}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"dexterity": 10, "double_attack_resistance": 10, "health_bonus": 120, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"dexterity": 10, "double_attack_resistance": 10, "health_bonus": 120, "ignore_dodge": 4, "lifesteal": 2, "physical_attack": 76, "resistance": 12, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"dexterity": 8, "double_attack_resistance": 20, "health_bonus": 240, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"dexterity": 8, "double_attack_resistance": 20, "health_bonus": 240, "ignore_dodge": 1, "physical_attack": 37, "resistance": 24, "root_resist": 2, "silence_resist": 2, "slow_resist": 2, "stun_resist": 2}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Gladiador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Gladiador (Martial)', 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"dexterity": 10, "double_attack_resistance": 30, "health_bonus": 360, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Gladiador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Gladiador (PvP) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pvp_martial_acessorios]', stats_json = CAST('{"dexterity": 10, "double_attack_resistance": 30, "health_bonus": 360, "physical_attack": 25, "resistance": 36, "root_resist": 1, "silence_resist": 1, "slow_resist": 1, "stun_resist": 1}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'belt', can_be_refined = 1
WHERE item_name = 'Cinto do Gladiador (Martial)';

-- Martial: conjunto do Caçador (PvE), armadura
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Elmo do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'helmet', CAST('[6]' AS JSON), 1,
       'head', 50, CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 16, "dexterity": 18, "healing_bonus": 3, "health_bonus": 576, "lifesteal": 1, "magic_defense": 180, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 234, "strength": 7}' AS JSON), 'legendary', 25000, 3.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Elmo do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 32, "all_resistance": 1, "buff_duration": 4, "critical": 16, "dexterity": 18, "healing_bonus": 3, "health_bonus": 576, "lifesteal": 1, "magic_defense": 180, "mana_bonus": 180, "physical_attack": 100, "physical_defense": 234, "strength": 7}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'head', can_be_refined = 1
WHERE item_name = 'Elmo do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Peitoral do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'chest', CAST('[6]' AS JSON), 1,
       'chest', 50, CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 12, "dexterity": 28, "healing_bonus": 4, "health_bonus": 960, "lifesteal": 4, "magic_defense": 300, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 390, "strength": 13}' AS JSON), 'legendary', 25000, 6.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Peitoral do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 5, "buff_duration": 7, "critical": 12, "dexterity": 28, "healing_bonus": 4, "health_bonus": 960, "lifesteal": 4, "magic_defense": 300, "mana_bonus": 300, "physical_attack": 75, "physical_defense": 390, "strength": 13}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'chest', can_be_refined = 1
WHERE item_name = 'Peitoral do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Luvas do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'gloves', CAST('[6]' AS JSON), 1,
       'hands', 50, CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 28, "dexterity": 16, "healing_bonus": 3, "health_bonus": 384, "lifesteal": 1, "magic_defense": 120, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 156, "strength": 6}' AS JSON), 'legendary', 25000, 2.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Luvas do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 56, "all_resistance": 1, "buff_duration": 4, "critical": 28, "dexterity": 16, "healing_bonus": 3, "health_bonus": 384, "lifesteal": 1, "magic_defense": 120, "mana_bonus": 120, "physical_attack": 175, "physical_defense": 156, "strength": 6}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'hands', can_be_refined = 1
WHERE item_name = 'Luvas do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Calça do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'pants', CAST('[6]' AS JSON), 1,
       'legs', 50, CAST('{"accuracy": 24, "all_resistance": 2, "critical": 12, "dexterity": 22, "health_bonus": 800, "magic_defense": 250, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 325, "strength": 8}' AS JSON), 'legendary', 25000, 4.0, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Calça do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 2, "critical": 12, "dexterity": 22, "health_bonus": 800, "magic_defense": 250, "mana_bonus": 250, "physical_attack": 75, "physical_defense": 325, "strength": 8}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'legs', can_be_refined = 1
WHERE item_name = 'Calça do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Botas do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pve_martial_armadura]', 'armor', 'boots', CAST('[6]' AS JSON), 1,
       'feet', 50, CAST('{"accuracy": 24, "all_resistance": 1, "critical": 12, "dexterity": 16, "health_bonus": 480, "magic_defense": 150, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 195, "strength": 6}' AS JSON), 'legendary', 25000, 2.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Botas do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de armadura. [conjunto:pve_martial_armadura]', stats_json = CAST('{"accuracy": 24, "all_resistance": 1, "critical": 12, "dexterity": 16, "health_bonus": 480, "magic_defense": 150, "mana_bonus": 150, "movement": 4, "physical_attack": 75, "physical_defense": 195, "strength": 6}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'feet', can_be_refined = 1
WHERE item_name = 'Botas do Caçador (Martial)';

-- Martial: conjunto do Caçador (PvE), acessorios
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Colar do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'necklace', CAST('[6]' AS JSON), 1,
       'necklace', 50, CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "dexterity": 16, "healing_bonus": 3, "health_bonus": 300, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Colar do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 1/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 20, "all_resistance": 2, "buff_duration": 3, "dexterity": 16, "healing_bonus": 3, "health_bonus": 300, "lifesteal": 1, "mana_bonus": 150, "physical_attack": 60}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'necklace', can_be_refined = 1
WHERE item_name = 'Colar do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Brinco do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'earring', CAST('[6]' AS JSON), 1,
       'earring', 50, CAST('{"accuracy": 25, "all_resistance": 1, "dexterity": 10, "health_bonus": 180, "mana_bonus": 90, "physical_attack": 75}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Brinco do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 2/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 25, "all_resistance": 1, "dexterity": 10, "health_bonus": 180, "mana_bonus": 90, "physical_attack": 75}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'earring', can_be_refined = 1
WHERE item_name = 'Brinco do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Anel do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'ring', CAST('[6]' AS JSON), 1,
       'ring', 50, CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "dexterity": 12, "healing_bonus": 4, "health_bonus": 120, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90}' AS JSON), 'legendary', 20000, 0.1, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Anel do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 3/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 30, "all_resistance": 1, "buff_duration": 4, "dexterity": 12, "healing_bonus": 4, "health_bonus": 120, "lifesteal": 2, "mana_bonus": 60, "physical_attack": 90}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'ring', can_be_refined = 1
WHERE item_name = 'Anel do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Bracelete do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'bracelet', CAST('[6]' AS JSON), 1,
       'bracelet', 50, CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "dexterity": 10, "healing_bonus": 3, "health_bonus": 240, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45}' AS JSON), 'legendary', 20000, 0.2, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Bracelete do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 4/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 15, "all_resistance": 2, "buff_duration": 3, "dexterity": 10, "healing_bonus": 3, "health_bonus": 240, "lifesteal": 1, "mana_bonus": 120, "physical_attack": 45}' AS JSON),
       allowed_class_ids = CAST('[6]' AS JSON), required_level = 50, rarity = 'legendary',
       equipment_slot = 'bracelet', can_be_refined = 1
WHERE item_name = 'Bracelete do Caçador (Martial)';
INSERT INTO item_templates (item_name, item_description, item_type, item_subtype, allowed_class_ids, max_stack_size, equipment_slot, required_level, stats_json, rarity, value, weight, can_be_refined, tradeable, item_category)
SELECT 'Cinto do Caçador (Martial)', 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pve_martial_acessorios]', 'armor', 'belt', CAST('[6]' AS JSON), 1,
       'belt', 50, CAST('{"accuracy": 10, "all_resistance": 4, "dexterity": 12, "health_bonus": 360, "mana_bonus": 180, "physical_attack": 30}' AS JSON), 'legendary', 20000, 0.5, 1, 1, 'equipment'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM item_templates WHERE item_name = 'Cinto do Caçador (Martial)');
UPDATE item_templates SET item_description = 'Conjunto Caçador (PvE) de Marcial, nível 50. Peça 5/5 de acessorios. [conjunto:pve_martial_acessorios]', stats_json = CAST('{"accuracy": 10, "all_resistance": 4, "dexterity": 12, "health_bonus": 360, "mana_bonus": 180, "physical_attack": 30}' AS JSON),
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
