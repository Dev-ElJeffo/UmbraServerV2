-- Malhas novas das armas (tools/blender/umbra_weapons.py): padrão da classe, armas de teste e lendárias nível 50.
-- Lendárias: uma cor por conjunto (Fúria = Black, Bastião = Blue, Gladiador = Purple, Caçador = Green).
-- Idempotente. Requer os sockets atualizados no SK_Mannequin (tools/ue/set_weapon_sockets.py).

SET NAMES utf8mb4;
START TRANSACTION;

UPDATE classes SET main_hand_mesh_path = '/Game/Models/weapons/Barbarian/SM_Barbarian_Axe.SM_Barbarian_Axe', off_hand_mesh_path = NULL WHERE class_id = 1;
UPDATE classes SET main_hand_mesh_path = '/Game/Models/weapons/Templar/SM_Templar_Sword.SM_Templar_Sword', off_hand_mesh_path = '/Game/Models/weapons/Templar/SM_Templar_Shield.SM_Templar_Shield' WHERE class_id = 2;
UPDATE classes SET main_hand_mesh_path = '/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe.SM_DarkMage_Scythe', off_hand_mesh_path = NULL WHERE class_id = 3;
UPDATE classes SET main_hand_mesh_path = '/Game/Models/weapons/Alchemist/SM_Alchemist_Mace.SM_Alchemist_Mace', off_hand_mesh_path = NULL WHERE class_id = 4;
UPDATE classes SET main_hand_mesh_path = '/Game/Models/weapons/Assassin/SM_Assassin_Dagger.SM_Assassin_Dagger', off_hand_mesh_path = '/Game/Models/weapons/Assassin/SM_Assassin_Dagger.SM_Assassin_Dagger' WHERE class_id = 5;
UPDATE classes SET main_hand_mesh_path = '/Game/Models/weapons/Martial/SM_Martial_Cestus_R.SM_Martial_Cestus_R', off_hand_mesh_path = '/Game/Models/weapons/Martial/SM_Martial_Cestus_L.SM_Martial_Cestus_L' WHERE class_id = 6;

-- Martial: os cestus ficam sempre nas mãos (*_sheath vazio). Assassin: cada adaga no seu lado do quadril.
UPDATE classes SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()), '$.sockets', JSON_OBJECT(
  'main_hand', 'HandGrip_R_Martial', 'off_hand', 'HandGrip_L_Martial', 'main_sheath', '', 'off_sheath', ''))
WHERE class_id = 6;
UPDATE classes SET anim_set_json = JSON_SET(anim_set_json, '$.sockets.off_sheath', 'WeaponHip_L_Assassin') WHERE class_id = 5;

-- Barbarian
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe.SM_Barbarian_Axe", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 83 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Black.SM_Barbarian_Axe_Legend_Black", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 620 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Blue.SM_Barbarian_Axe_Legend_Blue", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 621 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Purple.SM_Barbarian_Axe_Legend_Purple", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 622 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Barbarian/SM_Barbarian_Axe_Legend_Green.SM_Barbarian_Axe_Legend_Green", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 623 AND item_type = 'weapon';
-- Templar
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword.SM_Templar_Sword", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield.SM_Templar_Shield", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 84 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Black.SM_Templar_Sword_Legend_Black", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Black.SM_Templar_Shield_Legend_Black", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 624 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Blue.SM_Templar_Sword_Legend_Blue", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Blue.SM_Templar_Shield_Legend_Blue", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 625 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Purple.SM_Templar_Sword_Legend_Purple", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Purple.SM_Templar_Shield_Legend_Purple", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 626 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Templar/SM_Templar_Sword_Legend_Green.SM_Templar_Sword_Legend_Green", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Templar/SM_Templar_Shield_Legend_Green.SM_Templar_Shield_Legend_Green", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 627 AND item_type = 'weapon';
-- DarkMage
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe.SM_DarkMage_Scythe", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 85 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Black.SM_DarkMage_Scythe_Legend_Black", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 628 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Blue.SM_DarkMage_Scythe_Legend_Blue", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 629 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Purple.SM_DarkMage_Scythe_Legend_Purple", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 630 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Legend_Green.SM_DarkMage_Scythe_Legend_Green", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 631 AND item_type = 'weapon';
-- Alchemist
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace.SM_Alchemist_Mace", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 86 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Black.SM_Alchemist_Mace_Legend_Black", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 632 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Blue.SM_Alchemist_Mace_Legend_Blue", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 633 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Purple.SM_Alchemist_Mace_Legend_Purple", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 634 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Legend_Green.SM_Alchemist_Mace_Legend_Green", "slot": "main_hand"}], "by_class": {}}'
WHERE item_id = 635 AND item_type = 'weapon';
-- Assassin
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger.SM_Assassin_Dagger", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger.SM_Assassin_Dagger", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 87 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Black.SM_Assassin_Dagger_Legend_Black", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Black.SM_Assassin_Dagger_Legend_Black", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 636 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Blue.SM_Assassin_Dagger_Legend_Blue", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Blue.SM_Assassin_Dagger_Legend_Blue", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 637 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Purple.SM_Assassin_Dagger_Legend_Purple", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Purple.SM_Assassin_Dagger_Legend_Purple", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 638 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Green.SM_Assassin_Dagger_Legend_Green", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Legend_Green.SM_Assassin_Dagger_Legend_Green", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 639 AND item_type = 'weapon';
-- Martial
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R.SM_Martial_Cestus_R", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L.SM_Martial_Cestus_L", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 88 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Black.SM_Martial_Cestus_R_Legend_Black", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Black.SM_Martial_Cestus_L_Legend_Black", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 640 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Blue.SM_Martial_Cestus_R_Legend_Blue", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Blue.SM_Martial_Cestus_L_Legend_Blue", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 641 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Purple.SM_Martial_Cestus_R_Legend_Purple", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Purple.SM_Martial_Cestus_L_Legend_Purple", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 642 AND item_type = 'weapon';
UPDATE item_templates SET visual_meshes_json = '{"default": [{"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Legend_Green.SM_Martial_Cestus_R_Legend_Green", "slot": "main_hand"}, {"path": "/Game/Models/weapons/Martial/SM_Martial_Cestus_L_Legend_Green.SM_Martial_Cestus_L_Legend_Green", "slot": "off_hand"}], "by_class": {}}'
WHERE item_id = 643 AND item_type = 'weapon';

COMMIT;
