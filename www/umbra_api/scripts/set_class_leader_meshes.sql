-- Malha líder por classe: a invisível que toca a animação passa a ter as proporções do corpo V2 (antes caía na Quinn do
-- Blueprint, porque /Game/.../SKM_Manny não existe no projeto, e braços, mãos e dedos eram deformados).
-- Assets criados por tools/ue/make_leader_meshes.py. Idempotente.

SET NAMES utf8mb4;
START TRANSACTION;

UPDATE classes SET skeletal_mesh_path = '/Game/Characters/Umbra/BarbarianV2/SK_UmbraF_Barbarian_Leader.SK_UmbraF_Barbarian_Leader' WHERE class_id = 1;
UPDATE classes SET skeletal_mesh_path = '/Game/Characters/Umbra/TemplarV2/SK_UmbraF_Templar_Leader.SK_UmbraF_Templar_Leader' WHERE class_id = 2;
UPDATE classes SET skeletal_mesh_path = '/Game/Characters/Umbra/DarkMageV2/SK_UmbraF_DarkMage_Leader.SK_UmbraF_DarkMage_Leader' WHERE class_id = 3;
UPDATE classes SET skeletal_mesh_path = '/Game/Characters/Umbra/AlchemistV2/SK_UmbraM_Alchemist_Leader.SK_UmbraM_Alchemist_Leader' WHERE class_id = 4;
UPDATE classes SET skeletal_mesh_path = '/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Leader.SK_UmbraM_Assassin_Leader' WHERE class_id = 5;
UPDATE classes SET skeletal_mesh_path = '/Game/Characters/Umbra/MartialV2/SK_UmbraM_Martial_Leader.SK_UmbraM_Martial_Leader' WHERE class_id = 6;

COMMIT;
