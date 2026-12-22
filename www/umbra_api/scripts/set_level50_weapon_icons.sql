-- Ícones das armas lendárias nível 50 (24 itens: 6 classes x 4 conjuntos), no mesmo padrão dos ícones dos conjuntos.
-- Ícones: /Game/Models/weapons/Icons/ICO_Weapon_<Classe>_<Cor> (tools/blender/umbra_weapon_icons.py + tools/ue/import_weapon_icons.py).
-- Cor por conjunto: Fúria (offense) = Black, Bastião (defense) = Blue, Gladiador (pvp) = Purple, Caçador (pve) = Green.
-- A linha Item_<id> do DT_ItemIcons venceria o icon_path; conferido em 2026-12-21: não há linha para estes itens.
-- Altera só icon_path das armas dos conjuntos "weapon". Idempotente: pode rodar de novo.
-- Estado anterior (para desfazer): icon_path NULL nesses 24 itens.
-- Guia: docs_main/GUIA_ARMAS_E_ANIMACOES_UE561.md

SET NAMES utf8mb4;

UPDATE item_templates t
JOIN item_set_items si ON si.item_template_id = t.item_id
JOIN item_sets s ON s.set_id = si.set_id AND s.set_kind = 'weapon'
SET t.icon_path = CONCAT('/Game/Models/weapons/Icons/ICO_Weapon_',
  CASE s.class_id WHEN 1 THEN 'Barbarian' WHEN 2 THEN 'Templar' WHEN 3 THEN 'DarkMage'
                  WHEN 4 THEN 'Alchemist' WHEN 5 THEN 'Assassin' WHEN 6 THEN 'Martial' END,
  '_',
  CASE SUBSTRING_INDEX(s.set_key, '_', 1) WHEN 'offense' THEN 'Black' WHEN 'defense' THEN 'Blue'
                                          WHEN 'pvp' THEN 'Purple' WHEN 'pve' THEN 'Green' END)
WHERE s.class_id BETWEEN 1 AND 6
  AND SUBSTRING_INDEX(s.set_key, '_', 1) IN ('offense', 'defense', 'pvp', 'pve');

-- Conferência
SELECT t.item_id, t.item_name, s.set_key, t.icon_path
FROM item_templates t
JOIN item_set_items si ON si.item_template_id = t.item_id
JOIN item_sets s ON s.set_id = si.set_id AND s.set_kind = 'weapon'
ORDER BY s.class_id, s.set_id;
