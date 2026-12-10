-- Máquina de animação nova (GUIA_ANIMACAO_LOCOMOCAO_UE561.md): todos os humanoides no SK_Mannequin
-- passam a usar o ABP_PlayerHumanoid (pulo, 4 direções, camada de tronco nas montages).
-- - classes: todas as que usam ABP_Unarmed, um caminho de pasta ou nada;
-- - npc_templates: as que usam ABP_Unarmed ou o caminho de pasta "/Game/Characters/Mannequins/Anims"
--   (inválido). Os NPCs sem ABP e com mesh no SK_Mannequin já recebem o ABP novo pelo cliente.
-- - corrige o walk.bwd quebrado da classe 1 (apontava para MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Bwd).
-- Idempotente (os WHERE só pegam o que ainda está no estado antigo).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_humanoid_anim_blueprint.sql
-- Depois: reload_npc_templates pelo Manager (ou reiniciar a zone) e relogar os clients.

SET @abp := '/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid.ABP_PlayerHumanoid_C';

UPDATE classes
SET anim_blueprint_path = @abp
WHERE anim_blueprint_path IS NULL
   OR anim_blueprint_path = ''
   OR anim_blueprint_path LIKE '%/Mannequins/Anims/Unarmed/ABP_Unarmed%'
   OR anim_blueprint_path = '/Game/Characters/Mannequins/Anims';

UPDATE npc_templates
SET anim_blueprint_path = @abp
WHERE anim_blueprint_path LIKE '%/Mannequins/Anims/Unarmed/ABP_Unarmed%'
   OR anim_blueprint_path = '/Game/Characters/Mannequins/Anims';

UPDATE classes
SET anim_set_json = JSON_SET(anim_set_json, '$.walk.bwd',
    '/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Bwd.MF_Unarmed_Walk_Bwd')
WHERE JSON_VALID(anim_set_json)
  AND JSON_UNQUOTE(JSON_EXTRACT(anim_set_json, '$.walk.bwd'))
      = '/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Bwd';
