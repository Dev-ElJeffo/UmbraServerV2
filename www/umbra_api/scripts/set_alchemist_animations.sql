-- Cadastro das animações próprias do Alchemist (class_id 4): conjunto da máquina, básico A/B e 14 skills.
-- Idempotente: pode rodar de novo. Preserva as chaves que não são da classe (stun, morte, pulo, hits, sockets).
-- Assets: /Game/Game/Animations/Combat/Alchemist/ (script de origem: tools/blender/umbra_anim_alchemist.py).

SET NAMES utf8mb4;

UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.idle', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Idle_Relaxed.A_Alchemist_M_Idle_Relaxed',
  '$.combat_idle', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Idle_Combat.A_Alchemist_M_Idle_Combat',
  '$.walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Walk_F.A_Alchemist_M_Walk_F',
    'bwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Walk_B.A_Alchemist_M_Walk_B',
    'left', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Walk_L.A_Alchemist_M_Walk_L',
    'right', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Walk_R.A_Alchemist_M_Walk_R'),
  '$.run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Run_F.A_Alchemist_M_Run_F',
    'bwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Run_B.A_Alchemist_M_Run_B',
    'left', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Run_L.A_Alchemist_M_Run_L',
    'right', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Run_R.A_Alchemist_M_Run_R'),
  '$.combat_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatWalk_F.A_Alchemist_M_CombatWalk_F',
    'bwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatWalk_B.A_Alchemist_M_CombatWalk_B',
    'left', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatWalk_L.A_Alchemist_M_CombatWalk_L',
    'right', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatWalk_R.A_Alchemist_M_CombatWalk_R'),
  '$.combat_run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatRun_F.A_Alchemist_M_CombatRun_F',
    'bwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatRun_B.A_Alchemist_M_CombatRun_B',
    'left', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatRun_L.A_Alchemist_M_CombatRun_L',
    'right', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatRun_R.A_Alchemist_M_CombatRun_R'),
  '$.draw', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_DrawWeapon.A_Alchemist_M_DrawWeapon',
  '$.draw_swap_ms', 267,
  '$.sheathe', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_SheatheWeapon.A_Alchemist_M_SheatheWeapon',
  '$.sheathe_swap_ms', 433)
WHERE class_id = 4;

UPDATE basic_attacks
SET cast_anim_path = '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_BasicAttack_A.A_Alchemist_M_BasicAttack_A;/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_BasicAttack_B.A_Alchemist_M_BasicAttack_B'
WHERE class_id = 4;

UPDATE skills
SET cast_anim_path = CASE skill_id
  WHEN 61 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_AcidFlask.A_Alchemist_M_AcidFlask'
  WHEN 62 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_OffensiveElixir.A_Alchemist_M_OffensiveElixir'
  WHEN 63 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_FieldTonic.A_Alchemist_M_FieldTonic'
  WHEN 64 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_DefensiveElixir.A_Alchemist_M_DefensiveElixir'
  WHEN 65 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_ParalyzingGas.A_Alchemist_M_ParalyzingGas'
  WHEN 66 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_FireBomb.A_Alchemist_M_FireBomb'
  WHEN 67 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_RestoringMist.A_Alchemist_M_RestoringMist'
  WHEN 68 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_ProtectiveCoat.A_Alchemist_M_ProtectiveCoat'
  WHEN 69 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_CombatStimulant.A_Alchemist_M_CombatStimulant'
  WHEN 70 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Neutralizer.A_Alchemist_M_Neutralizer'
  WHEN 71 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_StabilizingAmpoule.A_Alchemist_M_StabilizingAmpoule'
  WHEN 72 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_ManaCatalyst.A_Alchemist_M_ManaCatalyst'
  WHEN 73 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_DisruptiveBomb.A_Alchemist_M_DisruptiveBomb'
  WHEN 75 THEN '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_SurvivalProtocol.A_Alchemist_M_SurvivalProtocol'
  ELSE cast_anim_path
END
WHERE class_id = 4 AND skill_id IN (61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 75);

-- A zone usa primeiro o path da skill is_basic_attack e só depois o de basic_attacks.
UPDATE skills
SET cast_anim_path = '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_BasicAttack_A.A_Alchemist_M_BasicAttack_A;/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_BasicAttack_B.A_Alchemist_M_BasicAttack_B'
WHERE class_id = 4 AND is_basic_attack = 1;
