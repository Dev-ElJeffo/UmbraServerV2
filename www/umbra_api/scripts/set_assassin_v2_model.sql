-- set_assassin_v2_model.sql — corpo e cabeça do modelo novo do Assassin (classe 5).
--
-- Equivale ao cadastro no UmbraManager: Classes > Assassin > torso_mesh_path e Appearance Parts > head, part_id 1
-- (part_id 0 = sem cabeça). Idempotente.
-- Assets: tools/ue/import_class_gear.py. Rodar junto de set_class_leader_meshes.sql e set_class_animations.sql.
SET NAMES utf8mb4;
START TRANSACTION;

UPDATE classes
SET torso_mesh_path = '/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Body.SK_UmbraM_Assassin_Body'
WHERE class_id = 5;

UPDATE player_appearance_parts
SET mesh_path = '/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Head.SK_UmbraM_Assassin_Head'
WHERE part_type = 'head' AND part_id = 1 AND class_id = 5;

INSERT INTO player_appearance_parts (part_type, part_id, class_id, mesh_path, attach_socket, is_enabled)
SELECT 'head', 1, 5, '/Game/Characters/Umbra/AssassinV2/SK_UmbraM_Assassin_Head.SK_UmbraM_Assassin_Head', 'head', 1
WHERE NOT EXISTS (
  SELECT 1 FROM (SELECT part_type, part_id, class_id FROM player_appearance_parts) p
  WHERE p.part_type = 'head' AND p.part_id = 1 AND p.class_id = 5);

COMMIT;
