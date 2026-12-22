-- Ícones das joias dos conjuntos nível 50 (120 itens: 6 classes x 4 conjuntos x 5 peças), compartilhados pelas classes.
-- Ícones: /Game/Models/Accessories/Icons/ICO_Acc_<Peça>_<Cor> (tools/blender/umbra_accessory_icons.py + tools/ue/import_accessory_icons.py).
-- Peça pelo slot: ring = Ring, necklace = Necklace, earring = Earring, bracelet = Bracelet, belt = Belt.
-- Cor por conjunto: Fúria (offense) = Black, Bastião (defense) = Blue, Gladiador (pvp) = Purple, Caçador (pve) = Green.
-- A linha Item_<id> do DT_ItemIcons venceria o icon_path.
-- Altera só icon_path das joias dos conjuntos "accessory". Idempotente: pode rodar de novo.
-- Estado anterior (para desfazer): icon_path NULL nesses 120 itens.
-- Guia: docs_main/GUIA_CONJUNTOS_EQUIPAMENTO_UE561.md

SET NAMES utf8mb4;

UPDATE item_templates t
JOIN item_set_items si ON si.item_template_id = t.item_id
JOIN item_sets s ON s.set_id = si.set_id AND s.set_kind = 'accessory'
SET t.icon_path = CONCAT('/Game/Models/Accessories/Icons/ICO_Acc_',
  CASE t.equipment_slot WHEN 'ring' THEN 'Ring' WHEN 'necklace' THEN 'Necklace' WHEN 'earring' THEN 'Earring'
                        WHEN 'bracelet' THEN 'Bracelet' WHEN 'belt' THEN 'Belt' END,
  '_',
  CASE SUBSTRING_INDEX(s.set_key, '_', 1) WHEN 'offense' THEN 'Black' WHEN 'defense' THEN 'Blue'
                                          WHEN 'pvp' THEN 'Purple' WHEN 'pve' THEN 'Green' END)
WHERE s.class_id BETWEEN 1 AND 6
  AND t.equipment_slot IN ('ring', 'necklace', 'earring', 'bracelet', 'belt')
  AND SUBSTRING_INDEX(s.set_key, '_', 1) IN ('offense', 'defense', 'pvp', 'pve');

-- Conferência: deve listar 120 itens, 24 por peça, sem NULL
SELECT t.equipment_slot, COUNT(*) AS itens, SUM(t.icon_path IS NULL) AS sem_icone,
       MIN(t.icon_path) AS exemplo
FROM item_templates t
JOIN item_set_items si ON si.item_template_id = t.item_id
JOIN item_sets s ON s.set_id = si.set_id AND s.set_kind = 'accessory'
GROUP BY t.equipment_slot;
