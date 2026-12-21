-- Animações próprias de Barbarian (1), Templar (2), DarkMage (3), Assassin (5) e Martial (6): conjunto da máquina, básico A/B e skills ativas.
-- Idempotente. Preserva as chaves que não são da classe (stun, morte, pulo, sockets). As passivas ficam sem animação de uso.
-- Assets: /Game/Game/Animations/Combat/<Classe>/ (origem: tools/blender/umbra_anim_<classe>.py). Alchemist: set_alchemist_animations.sql.

SET NAMES utf8mb4;

-- ============================== Barbarian ==============================
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.idle', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Idle_Relaxed.A_Barb_F_Idle_Relaxed',
  '$.combat_idle', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Idle_Combat.A_Barb_F_Idle_Combat',
  '$.walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Walk_F.A_Barb_F_Walk_F',
    'bwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Walk_B.A_Barb_F_Walk_B',
    'left', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Walk_L.A_Barb_F_Walk_L',
    'right', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Walk_R.A_Barb_F_Walk_R'),
  '$.run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Run_F.A_Barb_F_Run_F',
    'bwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Run_B.A_Barb_F_Run_B',
    'left', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Run_L.A_Barb_F_Run_L',
    'right', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Run_R.A_Barb_F_Run_R'),
  '$.combat_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatWalk_F.A_Barb_F_CombatWalk_F',
    'bwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatWalk_B.A_Barb_F_CombatWalk_B',
    'left', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatWalk_L.A_Barb_F_CombatWalk_L',
    'right', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatWalk_R.A_Barb_F_CombatWalk_R'),
  '$.combat_run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatRun_F.A_Barb_F_CombatRun_F',
    'bwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatRun_B.A_Barb_F_CombatRun_B',
    'left', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatRun_L.A_Barb_F_CombatRun_L',
    'right', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CombatRun_R.A_Barb_F_CombatRun_R'),
  '$.draw', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_DrawWeapon.A_Barb_F_DrawWeapon',
  '$.draw_swap_ms', 267,
  '$.sheathe', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_SheatheWeapon.A_Barb_F_SheatheWeapon',
  '$.sheathe_swap_ms', 433,
  -- dash (opcode 149 / 147 kind 4): um clipe por direção
  '$.dodge_fwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Dash_F.A_Barb_F_Dash_F',
  '$.dodge_bwd', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Dash_B.A_Barb_F_Dash_B',
  '$.dodge_left', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Dash_L.A_Barb_F_Dash_L',
  '$.dodge_right', '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Dash_R.A_Barb_F_Dash_R')
WHERE class_id = 1;

UPDATE basic_attacks
SET cast_anim_path = '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_BasicAttack_A.A_Barb_F_BasicAttack_A;/Game/Game/Animations/Combat/Barbarian/A_Barb_F_BasicAttack_B.A_Barb_F_BasicAttack_B'
WHERE class_id = 1;

-- A zone usa primeiro o path da skill is_basic_attack e só depois o de basic_attacks.
UPDATE skills
SET cast_anim_path = '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_BasicAttack_A.A_Barb_F_BasicAttack_A;/Game/Game/Animations/Combat/Barbarian/A_Barb_F_BasicAttack_B.A_Barb_F_BasicAttack_B'
WHERE class_id = 1 AND is_basic_attack = 1;

UPDATE skills
SET cast_anim_path = CASE skill_id
  WHEN 1 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_RuinStrike.A_Barb_F_RuinStrike'
  WHEN 3 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_WildCharge.A_Barb_F_WildCharge'
  WHEN 5 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_WarCry.A_Barb_F_WarCry'
  WHEN 6 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Stomp.A_Barb_F_Stomp'
  WHEN 7 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_RendingCut.A_Barb_F_RendingCut'
  WHEN 8 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_ChainThrow.A_Barb_F_ChainThrow'
  WHEN 9 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_InstinctRecovery.A_Barb_F_InstinctRecovery'
  WHEN 10 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_PrimalRetaliation.A_Barb_F_PrimalRetaliation'
  WHEN 11 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CrimsonFrenzy.A_Barb_F_CrimsonFrenzy'
  WHEN 13 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_CrushingImpact.A_Barb_F_CrushingImpact'
  WHEN 15 THEN '/Game/Game/Animations/Combat/Barbarian/A_Barb_F_AvatarRuin.A_Barb_F_AvatarRuin'
  ELSE cast_anim_path
END
WHERE class_id = 1 AND skill_id IN (1, 3, 5, 6, 7, 8, 9, 10, 11, 13, 15);

UPDATE skills SET cast_anim_path = NULL WHERE class_id = 1 AND skill_id IN (2, 4, 12, 14);

-- ============================== Templar ==============================
-- Controle, pulo, reações e morte usam os clipes compartilhados (Shared), como nas outras classes.
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.idle', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Idle_Relaxed.A_Templar_F_Idle_Relaxed',
  '$.combat_idle', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Idle_Combat.A_Templar_F_Idle_Combat',
  '$.walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Walk_F.A_Templar_F_Walk_F',
    'bwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Walk_B.A_Templar_F_Walk_B',
    'left', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Walk_L.A_Templar_F_Walk_L',
    'right', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Walk_R.A_Templar_F_Walk_R'),
  '$.run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Run_F.A_Templar_F_Run_F',
    'bwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Run_B.A_Templar_F_Run_B',
    'left', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Run_L.A_Templar_F_Run_L',
    'right', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Run_R.A_Templar_F_Run_R'),
  '$.combat_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatWalk_F.A_Templar_F_CombatWalk_F',
    'bwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatWalk_B.A_Templar_F_CombatWalk_B',
    'left', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatWalk_L.A_Templar_F_CombatWalk_L',
    'right', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatWalk_R.A_Templar_F_CombatWalk_R'),
  '$.combat_run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatRun_F.A_Templar_F_CombatRun_F',
    'bwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatRun_B.A_Templar_F_CombatRun_B',
    'left', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatRun_L.A_Templar_F_CombatRun_L',
    'right', '/Game/Game/Animations/Combat/Templar/A_Templar_F_CombatRun_R.A_Templar_F_CombatRun_R'),
  '$.draw', '/Game/Game/Animations/Combat/Templar/A_Templar_F_DrawWeapon.A_Templar_F_DrawWeapon',
  '$.draw_swap_ms', 267,
  '$.sheathe', '/Game/Game/Animations/Combat/Templar/A_Templar_F_SheatheWeapon.A_Templar_F_SheatheWeapon',
  '$.sheathe_swap_ms', 433,
  -- dash (opcode 149 / 147 kind 4): um clipe por direção
  '$.dodge_fwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Dash_F.A_Templar_F_Dash_F',
  '$.dodge_bwd', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Dash_B.A_Templar_F_Dash_B',
  '$.dodge_left', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Dash_L.A_Templar_F_Dash_L',
  '$.dodge_right', '/Game/Game/Animations/Combat/Templar/A_Templar_F_Dash_R.A_Templar_F_Dash_R',
  '$.stun', '/Game/Game/Animations/Combat/Shared/A_Shared_F_StunLoop.A_Shared_F_StunLoop',
  '$.rooted', '/Game/Game/Animations/Combat/Shared/A_Shared_F_RootedLoop.A_Shared_F_RootedLoop',
  '$.pulled', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Pulled.A_Shared_F_Pulled',
  '$.knockback', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Knockback.A_Shared_F_Knockback',
  '$.interrupted', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Interrupted.A_Shared_F_Interrupted',
  '$.hit_heavy', '/Game/Game/Animations/Combat/Shared/A_Shared_F_HitHeavy.A_Shared_F_HitHeavy',
  '$.jump_start', '/Game/Game/Animations/Combat/Shared/A_Shared_F_JumpStart.A_Shared_F_JumpStart',
  '$.fall_loop', '/Game/Game/Animations/Combat/Shared/A_Shared_F_FallLoop.A_Shared_F_FallLoop',
  '$.land', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Land.A_Shared_F_Land',
  '$.death', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Death.A_Shared_F_Death',
  '$.death_ms', 3000,
  '$.hits', JSON_ARRAY('/Game/Game/Animations/Combat/Shared/A_Shared_F_HitFront.A_Shared_F_HitFront'))
WHERE class_id = 2;

UPDATE basic_attacks
SET cast_anim_path = '/Game/Game/Animations/Combat/Templar/A_Templar_F_BasicAttack_A.A_Templar_F_BasicAttack_A;/Game/Game/Animations/Combat/Templar/A_Templar_F_BasicAttack_B.A_Templar_F_BasicAttack_B'
WHERE class_id = 2;

-- A zone usa primeiro o path da skill is_basic_attack e só depois o de basic_attacks.
UPDATE skills
SET cast_anim_path = '/Game/Game/Animations/Combat/Templar/A_Templar_F_BasicAttack_A.A_Templar_F_BasicAttack_A;/Game/Game/Animations/Combat/Templar/A_Templar_F_BasicAttack_B.A_Templar_F_BasicAttack_B'
WHERE class_id = 2 AND is_basic_attack = 1;

UPDATE skills
SET cast_anim_path = CASE skill_id
  WHEN 46 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_ConsecratedStrike.A_Templar_F_ConsecratedStrike'
  WHEN 47 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_VowShield.A_Templar_F_VowShield'
  WHEN 48 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_Challenge.A_Templar_F_Challenge'
  WHEN 49 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_AshLight.A_Templar_F_AshLight'
  WHEN 50 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_GuardianAura.A_Templar_F_GuardianAura'
  WHEN 51 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_GuardianStep.A_Templar_F_GuardianStep'
  WHEN 52 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_Judgment.A_Templar_F_Judgment'
  WHEN 53 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_RunicBarrier.A_Templar_F_RunicBarrier'
  WHEN 54 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_FieldPrayer.A_Templar_F_FieldPrayer'
  WHEN 55 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_OathMark.A_Templar_F_OathMark'
  WHEN 57 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_Interpose.A_Templar_F_Interpose'
  WHEN 58 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_VowFlame.A_Templar_F_VowFlame'
  WHEN 60 THEN '/Game/Game/Animations/Combat/Templar/A_Templar_F_AshMiracle.A_Templar_F_AshMiracle'
  ELSE cast_anim_path
END
WHERE class_id = 2 AND skill_id IN (46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 57, 58, 60);

UPDATE skills SET cast_anim_path = NULL WHERE class_id = 2 AND skill_id IN (56, 59);

-- ============================== DarkMage ==============================
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.idle', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Idle_Relaxed.A_DarkMage_F_Idle_Relaxed',
  '$.combat_idle', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Idle_Combat.A_DarkMage_F_Idle_Combat',
  '$.walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Walk_F.A_DarkMage_F_Walk_F',
    'bwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Walk_B.A_DarkMage_F_Walk_B',
    'left', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Walk_L.A_DarkMage_F_Walk_L',
    'right', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Walk_R.A_DarkMage_F_Walk_R'),
  '$.run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Run_F.A_DarkMage_F_Run_F',
    'bwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Run_B.A_DarkMage_F_Run_B',
    'left', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Run_L.A_DarkMage_F_Run_L',
    'right', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Run_R.A_DarkMage_F_Run_R'),
  '$.combat_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatWalk_F.A_DarkMage_F_CombatWalk_F',
    'bwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatWalk_B.A_DarkMage_F_CombatWalk_B',
    'left', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatWalk_L.A_DarkMage_F_CombatWalk_L',
    'right', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatWalk_R.A_DarkMage_F_CombatWalk_R'),
  '$.combat_run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatRun_F.A_DarkMage_F_CombatRun_F',
    'bwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatRun_B.A_DarkMage_F_CombatRun_B',
    'left', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatRun_L.A_DarkMage_F_CombatRun_L',
    'right', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CombatRun_R.A_DarkMage_F_CombatRun_R'),
  '$.draw', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_DrawWeapon.A_DarkMage_F_DrawWeapon',
  '$.draw_swap_ms', 267,
  '$.sheathe', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_SheatheWeapon.A_DarkMage_F_SheatheWeapon',
  '$.sheathe_swap_ms', 433,
  -- dash (opcode 149 / 147 kind 4): um clipe por direção
  '$.dodge_fwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Dash_F.A_DarkMage_F_Dash_F',
  '$.dodge_bwd', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Dash_B.A_DarkMage_F_Dash_B',
  '$.dodge_left', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Dash_L.A_DarkMage_F_Dash_L',
  '$.dodge_right', '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_Dash_R.A_DarkMage_F_Dash_R')
WHERE class_id = 3;

UPDATE basic_attacks
SET cast_anim_path = '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_BasicAttack_A.A_DarkMage_F_BasicAttack_A;/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_BasicAttack_B.A_DarkMage_F_BasicAttack_B'
WHERE class_id = 3;

-- A zone usa primeiro o path da skill is_basic_attack e só depois o de basic_attacks.
UPDATE skills
SET cast_anim_path = '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_BasicAttack_A.A_DarkMage_F_BasicAttack_A;/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_BasicAttack_B.A_DarkMage_F_BasicAttack_B'
WHERE class_id = 3 AND is_basic_attack = 1;

UPDATE skills
SET cast_anim_path = CASE skill_id
  WHEN 16 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CrimsonBurst.A_DarkMage_F_CrimsonBurst'
  WHEN 17 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_DimensionalMark.A_DarkMage_F_DimensionalMark'
  WHEN 18 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_ShadowChains.A_DarkMage_F_ShadowChains'
  WHEN 20 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_RuptureSeal.A_DarkMage_F_RuptureSeal'
  WHEN 22 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CorruptionOrb.A_DarkMage_F_CorruptionOrb'
  WHEN 24 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_CrimsonDrain.A_DarkMage_F_CrimsonDrain'
  WHEN 25 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_RubicineConvergence.A_DarkMage_F_RubicineConvergence'
  WHEN 26 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_RealityTwist.A_DarkMage_F_RealityTwist'
  WHEN 27 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_RiftStep.A_DarkMage_F_RiftStep'
  WHEN 28 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_ArcaneCollapse.A_DarkMage_F_ArcaneCollapse'
  WHEN 29 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_VoidWave.A_DarkMage_F_VoidWave'
  WHEN 30 THEN '/Game/Game/Animations/Combat/DarkMage/A_DarkMage_F_MinorPortal.A_DarkMage_F_MinorPortal'
  ELSE cast_anim_path
END
WHERE class_id = 3 AND skill_id IN (16, 17, 18, 20, 22, 24, 25, 26, 27, 28, 29, 30);

UPDATE skills SET cast_anim_path = NULL WHERE class_id = 3 AND skill_id IN (19, 21, 23);

-- ============================== Martial ==============================
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.idle', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Idle_Relaxed.A_Martial_M_Idle_Relaxed',
  '$.combat_idle', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Idle_Combat.A_Martial_M_Idle_Combat',
  '$.walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Walk_F.A_Martial_M_Walk_F',
    'bwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Walk_B.A_Martial_M_Walk_B',
    'left', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Walk_L.A_Martial_M_Walk_L',
    'right', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Walk_R.A_Martial_M_Walk_R'),
  '$.run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Run_F.A_Martial_M_Run_F',
    'bwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Run_B.A_Martial_M_Run_B',
    'left', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Run_L.A_Martial_M_Run_L',
    'right', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Run_R.A_Martial_M_Run_R'),
  '$.combat_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatWalk_F.A_Martial_M_CombatWalk_F',
    'bwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatWalk_B.A_Martial_M_CombatWalk_B',
    'left', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatWalk_L.A_Martial_M_CombatWalk_L',
    'right', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatWalk_R.A_Martial_M_CombatWalk_R'),
  '$.combat_run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatRun_F.A_Martial_M_CombatRun_F',
    'bwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatRun_B.A_Martial_M_CombatRun_B',
    'left', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatRun_L.A_Martial_M_CombatRun_L',
    'right', '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatRun_R.A_Martial_M_CombatRun_R'),
  '$.draw', '/Game/Game/Animations/Combat/Martial/A_Martial_M_DrawWeapon.A_Martial_M_DrawWeapon',
  '$.draw_swap_ms', 267,
  '$.sheathe', '/Game/Game/Animations/Combat/Martial/A_Martial_M_SheatheWeapon.A_Martial_M_SheatheWeapon',
  '$.sheathe_swap_ms', 433,
  '$.hits', JSON_ARRAY('/Game/Game/Animations/Combat/Shared/A_Shared_F_HitFront.A_Shared_F_HitFront'))
WHERE class_id = 6;

UPDATE basic_attacks
SET cast_anim_path = '/Game/Game/Animations/Combat/Martial/A_Martial_M_BasicAttack_A.A_Martial_M_BasicAttack_A;/Game/Game/Animations/Combat/Martial/A_Martial_M_BasicAttack_B.A_Martial_M_BasicAttack_B'
WHERE class_id = 6;

-- A zone usa primeiro o path da skill is_basic_attack e só depois o de basic_attacks.
UPDATE skills
SET cast_anim_path = '/Game/Game/Animations/Combat/Martial/A_Martial_M_BasicAttack_A.A_Martial_M_BasicAttack_A;/Game/Game/Animations/Combat/Martial/A_Martial_M_BasicAttack_B.A_Martial_M_BasicAttack_B'
WHERE class_id = 6 AND is_basic_attack = 1;

UPDATE skills
SET cast_anim_path = CASE skill_id
  WHEN 31 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_TechnicalCut.A_Martial_M_TechnicalCut'
  WHEN 32 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_HighGuard.A_Martial_M_HighGuard'
  WHEN 33 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_DisciplinedSequence.A_Martial_M_DisciplinedSequence'
  WHEN 34 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_TacticalStep.A_Martial_M_TacticalStep'
  WHEN 37 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_BreakerStrike.A_Martial_M_BreakerStrike'
  WHEN 38 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_Riposte.A_Martial_M_Riposte'
  WHEN 39 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_CombatBreath.A_Martial_M_CombatBreath'
  WHEN 40 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_SpinKick.A_Martial_M_SpinKick'
  WHEN 41 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_Sweep.A_Martial_M_Sweep'
  WHEN 42 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_MartialExecution.A_Martial_M_MartialExecution'
  WHEN 43 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_WarRhythm.A_Martial_M_WarRhythm'
  WHEN 45 THEN '/Game/Game/Animations/Combat/Martial/A_Martial_M_VeteranForm.A_Martial_M_VeteranForm'
  ELSE cast_anim_path
END
WHERE class_id = 6 AND skill_id IN (31, 32, 33, 34, 37, 38, 39, 40, 41, 42, 43, 45);

UPDATE skills SET cast_anim_path = NULL WHERE class_id = 6 AND skill_id IN (35, 36, 44);

-- ============================== Assassin ==============================
-- Corpo M, duas adagas em pegada reversa (uma em cada quadril). Controle, pulo, reações e morte usam os clipes Shared.
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.idle', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Idle_Relaxed.A_Assassin_M_Idle_Relaxed',
  '$.combat_idle', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Idle_Combat.A_Assassin_M_Idle_Combat',
  '$.walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Walk_F.A_Assassin_M_Walk_F',
    'bwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Walk_B.A_Assassin_M_Walk_B',
    'left', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Walk_L.A_Assassin_M_Walk_L',
    'right', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Walk_R.A_Assassin_M_Walk_R'),
  '$.run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Run_F.A_Assassin_M_Run_F',
    'bwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Run_B.A_Assassin_M_Run_B',
    'left', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Run_L.A_Assassin_M_Run_L',
    'right', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Run_R.A_Assassin_M_Run_R'),
  '$.combat_walk', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatWalk_F.A_Assassin_M_CombatWalk_F',
    'bwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatWalk_B.A_Assassin_M_CombatWalk_B',
    'left', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatWalk_L.A_Assassin_M_CombatWalk_L',
    'right', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatWalk_R.A_Assassin_M_CombatWalk_R'),
  '$.combat_run', JSON_OBJECT(
    'fwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatRun_F.A_Assassin_M_CombatRun_F',
    'bwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatRun_B.A_Assassin_M_CombatRun_B',
    'left', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatRun_L.A_Assassin_M_CombatRun_L',
    'right', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_CombatRun_R.A_Assassin_M_CombatRun_R'),
  '$.draw', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_DrawWeapon.A_Assassin_M_DrawWeapon',
  '$.draw_swap_ms', 267,
  '$.sheathe', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_SheatheWeapon.A_Assassin_M_SheatheWeapon',
  '$.sheathe_swap_ms', 433,
  '$.stun', '/Game/Game/Animations/Combat/Shared/A_Shared_F_StunLoop.A_Shared_F_StunLoop',
  '$.rooted', '/Game/Game/Animations/Combat/Shared/A_Shared_F_RootedLoop.A_Shared_F_RootedLoop',
  '$.pulled', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Pulled.A_Shared_F_Pulled',
  '$.knockback', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Knockback.A_Shared_F_Knockback',
  '$.interrupted', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Interrupted.A_Shared_F_Interrupted',
  '$.hit_heavy', '/Game/Game/Animations/Combat/Shared/A_Shared_F_HitHeavy.A_Shared_F_HitHeavy',
  '$.jump_start', '/Game/Game/Animations/Combat/Shared/A_Shared_F_JumpStart.A_Shared_F_JumpStart',
  '$.fall_loop', '/Game/Game/Animations/Combat/Shared/A_Shared_F_FallLoop.A_Shared_F_FallLoop',
  '$.land', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Land.A_Shared_F_Land',
  '$.death', '/Game/Game/Animations/Combat/Shared/A_Shared_F_Death.A_Shared_F_Death',
  '$.death_ms', 3000,
  '$.hits', JSON_ARRAY('/Game/Game/Animations/Combat/Shared/A_Shared_F_HitFront.A_Shared_F_HitFront'))
WHERE class_id = 5;

UPDATE basic_attacks
SET cast_anim_path = '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_BasicAttack_A.A_Assassin_M_BasicAttack_A;/Game/Game/Animations/Combat/Assassin/A_Assassin_M_BasicAttack_B.A_Assassin_M_BasicAttack_B'
WHERE class_id = 5;

-- A zone usa primeiro o path da skill is_basic_attack e só depois o de basic_attacks.
UPDATE skills
SET cast_anim_path = '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_BasicAttack_A.A_Assassin_M_BasicAttack_A;/Game/Game/Animations/Combat/Assassin/A_Assassin_M_BasicAttack_B.A_Assassin_M_BasicAttack_B'
WHERE class_id = 5 AND is_basic_attack = 1;

UPDATE skills
SET cast_anim_path = CASE skill_id
  WHEN 76 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_ShadowStrike.A_Assassin_M_ShadowStrike'
  WHEN 77 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_VanishStep.A_Assassin_M_VanishStep'
  WHEN 78 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_PreciseBlade.A_Assassin_M_PreciseBlade'
  WHEN 79 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_DoubleStrike.A_Assassin_M_DoubleStrike'
  WHEN 80 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_HamstringCut.A_Assassin_M_HamstringCut'
  WHEN 81 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_DeepBleed.A_Assassin_M_DeepBleed'
  WHEN 82 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_DeadlyReflex.A_Assassin_M_DeadlyReflex'
  WHEN 85 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_SmokeBomb.A_Assassin_M_SmokeBomb'
  WHEN 86 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Execution.A_Assassin_M_Execution'
  WHEN 87 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_PredatorEye.A_Assassin_M_PredatorEye'
  WHEN 88 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_BetweenStrikes.A_Assassin_M_BetweenStrikes'
  WHEN 90 THEN '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_PerfectAssassination.A_Assassin_M_PerfectAssassination'
  ELSE cast_anim_path
END
WHERE class_id = 5 AND skill_id IN (76, 77, 78, 79, 80, 81, 82, 85, 86, 87, 88, 90);

UPDATE skills SET cast_anim_path = NULL WHERE class_id = 5 AND skill_id IN (83, 84, 89);

-- ---------------------------------------------------------------- Alchemist (class_id 4)
-- O conjunto completo fica em set_alchemist_animations.sql; aqui só o dash (opcode 149 / 147 kind 4), um clipe por direção.
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.dodge_fwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Dash_F.A_Alchemist_M_Dash_F',
  '$.dodge_bwd', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Dash_B.A_Alchemist_M_Dash_B',
  '$.dodge_left', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Dash_L.A_Alchemist_M_Dash_L',
  '$.dodge_right', '/Game/Game/Animations/Combat/Alchemist/A_Alchemist_M_Dash_R.A_Alchemist_M_Dash_R')
WHERE class_id = 4;

-- ---------------------------------------------------------------- Assassin (class_id 5): dash (opcode 149 / 147 kind 4)
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.dodge_fwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Dash_F.A_Assassin_M_Dash_F',
  '$.dodge_bwd', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Dash_B.A_Assassin_M_Dash_B',
  '$.dodge_left', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Dash_L.A_Assassin_M_Dash_L',
  '$.dodge_right', '/Game/Game/Animations/Combat/Assassin/A_Assassin_M_Dash_R.A_Assassin_M_Dash_R')
WHERE class_id = 5;

-- ---------------------------------------------------------------- Martial (class_id 6): dash (opcode 149 / 147 kind 4)
UPDATE classes
SET anim_set_json = JSON_SET(COALESCE(anim_set_json, JSON_OBJECT()),
  '$.dodge_fwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Dash_F.A_Martial_M_Dash_F',
  '$.dodge_bwd', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Dash_B.A_Martial_M_Dash_B',
  '$.dodge_left', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Dash_L.A_Martial_M_Dash_L',
  '$.dodge_right', '/Game/Game/Animations/Combat/Martial/A_Martial_M_Dash_R.A_Martial_M_Dash_R')
WHERE class_id = 6;
