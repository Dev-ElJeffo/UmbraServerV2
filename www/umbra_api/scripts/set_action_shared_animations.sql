-- Clipes compartilhados do combate action (guarda, corrida, parry e equilíbrio) em todas as classes e nos mobs humanoides.
-- Origem: tools/blender/umbra_anim_shared.py (docs_main/ANIMACOES_COMPARTILHADAS_F_PROMPTS.md, seção "Combate action").
-- Idempotente e não destrutivo: JSON_INSERT só preenche a chave que ainda não existe, então o clipe próprio de uma classe
-- ou de um mob (cadastrado depois no Manager) nunca é sobrescrito.
-- Mobs: só os npc_templates no ABP_PlayerHumanoid (esqueleto UE5) que já têm anim_states_json; quadrúpedes e criaturas ficam fora.
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\set_action_shared_animations.sql
-- Depois: reload_classes / reload_npc_templates pelo Manager (ou reiniciar a zone) e relogar os clients.

SET NAMES utf8mb4;

UPDATE classes
SET anim_set_json = JSON_INSERT(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.guard_idle', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardIdle.A_Shared_F_GuardIdle',
  '$.guard_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_F.A_Shared_F_GuardWalk_F',
    'bwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_B.A_Shared_F_GuardWalk_B',
    'left', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_L.A_Shared_F_GuardWalk_L',
    'right', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_R.A_Shared_F_GuardWalk_R'),
  '$.sprint', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_F.A_Shared_F_Sprint_F',
    'bwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_B.A_Shared_F_Sprint_B',
    'left', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_L.A_Shared_F_Sprint_L',
    'right', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_R.A_Shared_F_Sprint_R'),
  '$.guard_block', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardBlock.A_Shared_F_GuardBlock',
  '$.parry', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Parry.A_Shared_F_Parry',
  '$.guard_break', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardBreak.A_Shared_F_GuardBreak',
  '$.parried', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Parried.A_Shared_F_Parried',
  '$.stagger', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Stagger.A_Shared_F_Stagger',
  '$.knockdown', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Knockdown.A_Shared_F_Knockdown',
  '$.getup', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Getup.A_Shared_F_Getup');

UPDATE npc_templates
SET anim_states_json = JSON_INSERT(anim_states_json,
  '$.guard_idle', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardIdle.A_Shared_F_GuardIdle',
  '$.guard_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_F.A_Shared_F_GuardWalk_F',
    'bwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_B.A_Shared_F_GuardWalk_B',
    'left', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_L.A_Shared_F_GuardWalk_L',
    'right', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardWalk_R.A_Shared_F_GuardWalk_R'),
  '$.sprint', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_F.A_Shared_F_Sprint_F',
    'bwd', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_B.A_Shared_F_Sprint_B',
    'left', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_L.A_Shared_F_Sprint_L',
    'right', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Sprint_R.A_Shared_F_Sprint_R'),
  '$.guard_block', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardBlock.A_Shared_F_GuardBlock',
  '$.parry', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Parry.A_Shared_F_Parry',
  '$.guard_break', '/Game/Game/Animations/Combat/Shared/A_Shared_F_GuardBreak.A_Shared_F_GuardBreak',
  '$.parried', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Parried.A_Shared_F_Parried',
  '$.stagger', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Stagger.A_Shared_F_Stagger',
  '$.knockdown', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Knockdown.A_Shared_F_Knockdown',
  '$.getup', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Getup.A_Shared_F_Getup')
WHERE anim_blueprint_path LIKE '%ABP_PlayerHumanoid%'
  AND anim_states_json IS NOT NULL
  AND JSON_VALID(anim_states_json);
