-- update_level50_sets_visual_v2.sql — malha, cor e ícone dos conjuntos nível 50 (Barbarian, Templar, Alchemist, Martial, DarkMage, Assassin).
--
-- Cada conjunto tem sempre a mesma cor, em todas as classes:
--   da Fúria     (Ofensivo)  -> Black   preto com metal vermelho
--   do Bastião   (Defensivo) -> Blue    azul com prata
--   do Gladiador (PvP)       -> Purple  roxo com ouro
--   do Caçador   (PvE)       -> Green   verde com bronze
--
-- Altera só visual_meshes_json e icon_path dos itens de armadura criados por seed_level50_class_sets.sql
-- (nome, nível 50 e marca [conjunto:...] na descrição). Atributos, preço e loja não mudam.
-- Peças: a saia do Martial e do Assassin e o cinto do Alchemist vão junto do Peitoral; os óculos são o Elmo do Alchemist
-- e o capuz é o Elmo do Assassin. No Assassin, Peitoral, Calça e Botas escondem Torso, Legs e Feet do corpo; as luvas
-- são sem dedos e não escondem Hands.
-- A DarkMage não tem calça: a saia longa (com tecido) é a peça de pernas.
-- No Templar a capa vem na malha do Peitoral, e a Calça é a saia de placas com o pano central.
-- Fora do script: Elmo de Barbarian, Martial e DarkMage (não há malha) e acessórios.
-- Elmo do Templar (tiara alada): set_templar_hair_helmet.sql.
--
-- Idempotente: pode rodar de novo (regrava o visual destes itens, inclusive ajuste feito no Manager).
-- Requer: add_item_visual_meshes_json.sql, seed_level50_class_sets.sql e o campo "material" por peça
--   (docs_main/GUIA_VARIACAO_COR_EQUIPAMENTO_UE561.md). Sem o cliente atualizado, aparece a cor original.
--
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_level50_sets_visual_v2.sql
--
-- Estado anterior (para desfazer): icon_path NULL em todos e visual_meshes_json NULL, exceto 6 itens que
-- tinham a mesma malha, sem material: 381 a 384 (Fúria Barbarian: peitoral, luvas, calça e botas),
-- 513 (Calça do Bastião Alchemist) e 603 (Calça do Gladiador Martial). A Calça da Fúria do Assassin tinha a malha de teste
-- /Game/Characters/Item_Meshes/Assassin_Itens/asspants (hide_body_slots Legs).
SET NAMES utf8mb4;

DROP TEMPORARY TABLE IF EXISTS tmp_set_cor;
CREATE TEMPORARY TABLE tmp_set_cor (
  conjunto VARCHAR(30) NOT NULL,
  chave    VARCHAR(20) NOT NULL,
  cor      VARCHAR(10) NOT NULL
) DEFAULT CHARSET = utf8mb4;
INSERT INTO tmp_set_cor (conjunto, chave, cor) VALUES
  ('da Fúria',     'offense', 'Black'),
  ('do Bastião',   'defense', 'Blue'),
  ('do Gladiador', 'pvp',     'Purple'),
  ('do Caçador',   'pve',     'Green');

-- malha2/rotulo2: segunda peça do mesmo item (NULL = só uma). esconde: slots do corpo escondidos (NULL = nenhum).
DROP TEMPORARY TABLE IF EXISTS tmp_set_peca;
CREATE TEMPORARY TABLE tmp_set_peca (
  classe  VARCHAR(20) NOT NULL,
  pasta   VARCHAR(40) NOT NULL,
  sk      VARCHAR(40) NOT NULL,
  mi      VARCHAR(20) NOT NULL,
  peca    VARCHAR(20) NOT NULL,
  slot    VARCHAR(20) NOT NULL,
  malha   VARCHAR(20) NOT NULL,
  rotulo  VARCHAR(30) NOT NULL,
  malha2  VARCHAR(20) NULL,
  rotulo2 VARCHAR(30) NULL,
  esconde VARCHAR(40) NULL
) DEFAULT CHARSET = utf8mb4;
INSERT INTO tmp_set_peca (classe, pasta, sk, mi, peca, slot, malha, rotulo, malha2, rotulo2, esconde) VALUES
  ('Barbarian', 'BarbarianV2', 'SK_UmbraF_Barbarian', 'Barb_F', 'Peitoral', 'chest', 'Chest',   'Peitoral', NULL,    NULL,    NULL),
  ('Barbarian', 'BarbarianV2', 'SK_UmbraF_Barbarian', 'Barb_F', 'Luvas',    'hands', 'Gloves',  'Luvas',    NULL,    NULL,    NULL),
  ('Barbarian', 'BarbarianV2', 'SK_UmbraF_Barbarian', 'Barb_F', 'Calça',    'legs',  'Pants',   'Saia',     NULL,    NULL,    NULL),
  ('Barbarian', 'BarbarianV2', 'SK_UmbraF_Barbarian', 'Barb_F', 'Botas',    'feet',  'Boots',   'Botas',    NULL,    NULL,    'Feet'),
  ('Templar',   'TemplarV2',   'SK_UmbraF_Templar',   'Temp_F', 'Peitoral', 'chest', 'Chest',   'Peitoral', NULL,    NULL,    NULL),
  ('Templar',   'TemplarV2',   'SK_UmbraF_Templar',   'Temp_F', 'Luvas',    'hands', 'Gloves',  'Luvas',    NULL,    NULL,    'Hands'),
  ('Templar',   'TemplarV2',   'SK_UmbraF_Templar',   'Temp_F', 'Calça',    'legs',  'Skirt',   'Saia',     NULL,    NULL,    NULL),
  ('Templar',   'TemplarV2',   'SK_UmbraF_Templar',   'Temp_F', 'Botas',    'feet',  'Boots',   'Botas',    NULL,    NULL,    'Feet'),
  ('Alchemist', 'AlchemistV2', 'SK_UmbraM_Alchemist', 'Alch_M', 'Elmo',     'head',  'Goggles', 'Óculos',   NULL,    NULL,    NULL),
  ('Alchemist', 'AlchemistV2', 'SK_UmbraM_Alchemist', 'Alch_M', 'Peitoral', 'chest', 'Coat',    'Casaco',   'Belt',  'Cinto', NULL),
  ('Alchemist', 'AlchemistV2', 'SK_UmbraM_Alchemist', 'Alch_M', 'Luvas',    'hands', 'Gloves',  'Luvas',    NULL,    NULL,    'Hands'),
  ('Alchemist', 'AlchemistV2', 'SK_UmbraM_Alchemist', 'Alch_M', 'Calça',    'legs',  'Pants',   'Calça',    NULL,    NULL,    NULL),
  ('Alchemist', 'AlchemistV2', 'SK_UmbraM_Alchemist', 'Alch_M', 'Botas',    'feet',  'Boots',   'Botas',    NULL,    NULL,    'Feet'),
  ('Martial',   'MartialV2',   'SK_UmbraM_Martial',   'Mart_M', 'Peitoral', 'chest', 'Chest',   'Peitoral', 'Skirt', 'Saia',  NULL),
  ('Martial',   'MartialV2',   'SK_UmbraM_Martial',   'Mart_M', 'Luvas',    'hands', 'Gloves',  'Luvas',    NULL,    NULL,    'Hands'),
  ('Martial',   'MartialV2',   'SK_UmbraM_Martial',   'Mart_M', 'Calça',    'legs',  'Pants',   'Calça',    NULL,    NULL,    NULL),
  ('Martial',   'MartialV2',   'SK_UmbraM_Martial',   'Mart_M', 'Botas',    'feet',  'Boots',   'Botas',    NULL,    NULL,    'Feet'),
  ('DarkMage',  'DarkMageV2',  'SK_UmbraF_DarkMage',  'Dark_F', 'Peitoral', 'chest', 'Chest',   'Peitoral', NULL,    NULL,    NULL),
  ('DarkMage',  'DarkMageV2',  'SK_UmbraF_DarkMage',  'Dark_F', 'Luvas',    'hands', 'Gloves',  'Luvas',    NULL,    NULL,    'Hands'),
  ('DarkMage',  'DarkMageV2',  'SK_UmbraF_DarkMage',  'Dark_F', 'Calça',    'legs',  'Skirt',   'Saia',     NULL,    NULL,    NULL),
  ('DarkMage',  'DarkMageV2',  'SK_UmbraF_DarkMage',  'Dark_F', 'Botas',    'feet',  'Boots',   'Botas',    NULL,    NULL,    'Feet'),
  ('Assassin',  'AssassinV2',  'SK_UmbraM_Assassin',  'Assa_M', 'Elmo',     'head',  'Hood',    'Capuz',    NULL,    NULL,    NULL),
  ('Assassin',  'AssassinV2',  'SK_UmbraM_Assassin',  'Assa_M', 'Peitoral', 'chest', 'Chest',   'Peitoral', 'Skirt', 'Saia',  'Torso'),
  ('Assassin',  'AssassinV2',  'SK_UmbraM_Assassin',  'Assa_M', 'Luvas',    'hands', 'Gloves',  'Luvas',    NULL,    NULL,    NULL),
  ('Assassin',  'AssassinV2',  'SK_UmbraM_Assassin',  'Assa_M', 'Calça',    'legs',  'Pants',   'Calça',    NULL,    NULL,    'Legs'),
  ('Assassin',  'AssassinV2',  'SK_UmbraM_Assassin',  'Assa_M', 'Botas',    'feet',  'Boots',   'Botas',    NULL,    NULL,    'Feet');

-- Monta o visual de cada peça x conjunto. JSON_MERGE_PATCH descarta as chaves com valor NULL (hide_body_slots).
DROP TEMPORARY TABLE IF EXISTS tmp_set_visual;
CREATE TEMPORARY TABLE tmp_set_visual AS
SELECT CONCAT(p.peca, ' ', c.conjunto, ' (', p.classe, ')') AS item_nome,
       CONCAT('%[conjunto:', c.chave, '\_', LOWER(p.classe), '\_armadura]') AS marca,
       p.slot AS slot,
       CONCAT('/Game/Characters/Umbra/', p.pasta, '/ICO_', p.mi, '_', p.malha, '_', c.cor) AS icone,
       JSON_OBJECT(
         'default',
         JSON_MERGE_PRESERVE(
           JSON_ARRAY(JSON_MERGE_PATCH(JSON_OBJECT(), JSON_OBJECT(
             'slot', p.slot,
             'part', p.rotulo,
             'path', CONCAT('/Game/Characters/Umbra/', p.pasta, '/', p.sk, '_', p.malha, '.', p.sk, '_', p.malha),
             'material', CONCAT('/Game/Characters/Umbra/', p.pasta, '/Materials/Variants/MI_', p.mi, '_', p.malha, '_', c.cor,
                                '.MI_', p.mi, '_', p.malha, '_', c.cor),
             'hide_body_slots', p.esconde))),
           IF(p.malha2 IS NULL, JSON_ARRAY(), JSON_ARRAY(JSON_OBJECT(
             'slot', p.slot,
             'part', p.rotulo2,
             'path', CONCAT('/Game/Characters/Umbra/', p.pasta, '/', p.sk, '_', p.malha2, '.', p.sk, '_', p.malha2),
             'material', CONCAT('/Game/Characters/Umbra/', p.pasta, '/Materials/Variants/MI_', p.mi, '_', p.malha2, '_', c.cor,
                                '.MI_', p.mi, '_', p.malha2, '_', c.cor))))),
         'by_class', JSON_OBJECT()) AS visual
FROM tmp_set_peca p
CROSS JOIN tmp_set_cor c;

START TRANSACTION;

UPDATE item_templates t
JOIN tmp_set_visual v ON t.item_name COLLATE utf8mb4_unicode_ci = v.item_nome COLLATE utf8mb4_unicode_ci
SET t.visual_meshes_json = v.visual,
    t.icon_path = v.icone
WHERE t.required_level = 50
  AND t.equipment_slot COLLATE utf8mb4_unicode_ci = v.slot COLLATE utf8mb4_unicode_ci
  AND t.item_description COLLATE utf8mb4_unicode_ci LIKE v.marca COLLATE utf8mb4_unicode_ci;

COMMIT;

-- Conferência: 104 itens (16 Barbarian, 16 Templar, 20 Alchemist, 16 Martial, 16 DarkMage, 20 Assassin).
SELECT COUNT(*) AS itens_com_cor
FROM item_templates
WHERE required_level = 50
  AND item_description LIKE '%[conjunto:%'
  AND JSON_SEARCH(visual_meshes_json, 'one', '%/Materials/Variants/MI\_%', NULL, '$.default[*].material') IS NOT NULL;

DROP TEMPORARY TABLE tmp_set_visual;
DROP TEMPORARY TABLE tmp_set_peca;
DROP TEMPORARY TABLE tmp_set_cor;
