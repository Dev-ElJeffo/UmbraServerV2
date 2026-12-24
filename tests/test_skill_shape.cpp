// test_skill_shape.cpp — geometria do skill shot e encode/decode dos opcodes 96/97/148.
#include <gtest/gtest.h>

#include <limits>

#include "zone/CombatRange.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/SkillShape.hpp"
#include "services/SkillTypes.hpp"

using namespace Umbra::Zone;
namespace SS = Umbra::Zone::SkillShape;

TEST(SkillShape, CircleCountsTargetRadius) {
  EXPECT_TRUE(SS::inCircle(300.f, 0.f, 0.f, 0.f, 300.f));
  EXPECT_TRUE(SS::inCircle(335.f, 0.f, 0.f, 0.f, 300.f));  // raio 40 do alvo
  EXPECT_FALSE(SS::inCircle(345.f, 0.f, 0.f, 0.f, 300.f));
}

TEST(SkillShape, RectAlongYaw) {
  // Linha de 600 x 100 apontando para +Y (yaw 90).
  EXPECT_TRUE(SS::inRect(0.f, 500.f, 0.f, 0.f, 90.f, 600.f, 100.f));
  EXPECT_TRUE(SS::inRect(80.f, 300.f, 0.f, 0.f, 90.f, 600.f, 100.f));   // 50 + 40 de folga
  EXPECT_FALSE(SS::inRect(100.f, 300.f, 0.f, 0.f, 90.f, 600.f, 100.f));
  EXPECT_FALSE(SS::inRect(0.f, -100.f, 0.f, 0.f, 90.f, 600.f, 100.f));  // atrás do caster
  EXPECT_FALSE(SS::inRect(0.f, 700.f, 0.f, 0.f, 90.f, 600.f, 100.f));   // depois do fim
}

TEST(SkillShape, ConeHalfAngle) {
  // Cone de 90° para +X, raio 500.
  EXPECT_TRUE(SS::inCone(400.f, 0.f, 0.f, 0.f, 0.f, 500.f, 90.f));
  EXPECT_TRUE(SS::inCone(300.f, 250.f, 0.f, 0.f, 0.f, 500.f, 90.f));   // ~40°
  EXPECT_FALSE(SS::inCone(0.f, 400.f, 0.f, 0.f, 0.f, 500.f, 90.f));    // 90° de lado
  EXPECT_FALSE(SS::inCone(-300.f, 0.f, 0.f, 0.f, 0.f, 500.f, 90.f));   // atrás
  EXPECT_TRUE(SS::inCone(-300.f, 0.f, 0.f, 0.f, 0.f, 500.f, 360.f));   // círculo completo
  EXPECT_TRUE(SS::inCone(10.f, 10.f, 0.f, 0.f, 180.f, 500.f, 30.f));   // colado no vértice
}

TEST(SkillShape, ClampAndYaw) {
  float px = 1000.f, py = 0.f;
  EXPECT_TRUE(SS::clampPointToRange(0.f, 0.f, px, py, 600.f));
  EXPECT_NEAR(px, 600.f, 0.01f);
  EXPECT_NEAR(py, 0.f, 0.01f);
  float qx = 100.f, qy = 100.f;
  EXPECT_FALSE(SS::clampPointToRange(0.f, 0.f, qx, qy, 600.f));
  EXPECT_NEAR(SS::yawFromTo(0.f, 0.f, 0.f, 10.f, 0.f), 90.f, 0.01f);
  EXPECT_NEAR(SS::yawFromTo(5.f, 5.f, 5.f, 5.f, 33.f), 33.f, 0.01f);  // mesmo ponto: fallback
}

TEST(SkillShape, SegmentSweep) {
  EXPECT_NEAR(SS::distSqPointSegment(50.f, 30.f, 0.f, 0.f, 100.f, 0.f), 900.f, 0.01f);
  EXPECT_NEAR(SS::distSqPointSegment(150.f, 0.f, 0.f, 0.f, 100.f, 0.f), 2500.f, 0.01f);
  EXPECT_NEAR(SS::projectOnSegment(25.f, 10.f, 0.f, 0.f, 100.f, 0.f), 0.25f, 0.001f);
}

TEST(SkillShotProtocol, CastNotifyLegacyAndAim) {
  SkillCastPayload legacy;
  legacy.sourcePlayerId = 7;
  legacy.skillId = 42;
  legacy.targetX = 10.f;
  auto frame = encodeSkillCastNotify(legacy);
  EXPECT_EQ(frame.size(), 26u);
  SkillCastPayload out;
  ASSERT_TRUE(decodeSkillCastNotify(frame, out));
  EXPECT_EQ(out.aimFlags, 0);

  SkillCastPayload aimed = legacy;
  aimed.aimFlags = 1;
  aimed.aimYawDeg = -45.5f;
  frame = encodeSkillCastNotify(aimed);
  EXPECT_EQ(frame.size(), 31u);
  ASSERT_TRUE(decodeSkillCastNotify(frame, out));
  EXPECT_EQ(out.aimFlags, 1);
  EXPECT_FLOAT_EQ(out.aimYawDeg, -45.5f);
  EXPECT_EQ(out.skillId, 42u);
}

TEST(SkillShotProtocol, CastBroadcastTrailingShape) {
  SkillCastBroadcastPayload bc;
  bc.sourcePlayerId = 3;
  bc.skillId = 9;
  bc.castTimeMs = 800;
  bc.vfxPath = "/Game/VFX/NS_Test.NS_Test";
  SkillCastBroadcastPayload out;
  ASSERT_TRUE(decodeSkillCastBroadcast(encodeSkillCastBroadcast(bc), out));
  EXPECT_EQ(out.aimMode, 0);

  bc.aimMode = 5;
  bc.aimX = 1.f;
  bc.aimY = 2.f;
  bc.aimZ = 3.f;
  bc.aimYawDeg = 270.f;
  bc.shapeLength = 700;
  bc.shapeWidth = 150;
  bc.shapeAngleDeg = 60;
  bc.areaRadius = 300;
  ASSERT_TRUE(decodeSkillCastBroadcast(encodeSkillCastBroadcast(bc), out));
  EXPECT_EQ(out.aimMode, 5);
  EXPECT_FLOAT_EQ(out.aimYawDeg, 270.f);
  EXPECT_EQ(out.shapeLength, 700);
  EXPECT_EQ(out.shapeAngleDeg, 60);
  EXPECT_EQ(out.areaRadius, 300);
  EXPECT_EQ(out.vfxPath, bc.vfxPath);
}

TEST(SkillShotProtocol, CastBroadcastTrailingSkillName) {
  // A11a: nome no fim; sem forma nem fases, os blocos vão zerados e o decoder lê os dois de volta.
  SkillCastBroadcastPayload bc;
  bc.sourcePlayerId = 4;
  bc.skillId = 12;
  bc.castTimeMs = 1200;
  bc.skillName = "Bola de Fogo Sombria";
  SkillCastBroadcastPayload out;
  ASSERT_TRUE(decodeSkillCastBroadcast(encodeSkillCastBroadcast(bc), out));
  EXPECT_EQ(out.skillName, bc.skillName);
  EXPECT_EQ(out.aimMode, 0);
  EXPECT_EQ(out.contactMs, 0);

  // Com forma e fases, o nome continua no fim.
  bc.aimMode = 5;
  bc.shapeLength = 600;
  bc.hasStrike = true;
  bc.contactMs = 450;
  bc.strikeFlags = kStrikeFlagSuperArmor;
  ASSERT_TRUE(decodeSkillCastBroadcast(encodeSkillCastBroadcast(bc), out));
  EXPECT_EQ(out.skillName, bc.skillName);
  EXPECT_EQ(out.shapeLength, 600);
  EXPECT_EQ(out.contactMs, 450);
  EXPECT_EQ(out.strikeFlags, kStrikeFlagSuperArmor);

  // Nome comprido corta sem partir caractere UTF-8 ("ç" = 2 bytes).
  bc.skillName = std::string(95, 'a') + "\xc3\xa7";
  ASSERT_TRUE(decodeSkillCastBroadcast(encodeSkillCastBroadcast(bc), out));
  EXPECT_EQ(out.skillName, std::string(95, 'a'));

  // Frame sem nome continua igual ao antigo.
  bc.skillName.clear();
  ASSERT_TRUE(decodeSkillCastBroadcast(encodeSkillCastBroadcast(bc), out));
  EXPECT_TRUE(out.skillName.empty());
}

TEST(SkillShotProtocol, ProjectileEvents) {
  ProjectileSpawnPayload s;
  s.projectileId = 11;
  s.sourceId = 5;
  s.skillId = 77;
  s.yawDeg = 12.f;
  s.speed = 1800.f;
  s.maxDist = 900.f;
  s.radius = 50.f;
  ProjectileSpawnPayload so;
  const auto spawn = encodeProjectileSpawn(s);
  EXPECT_EQ(spawn.size(), 45u);
  ASSERT_TRUE(decodeProjectileSpawn(spawn, so));
  EXPECT_EQ(so.projectileId, 11u);
  EXPECT_FLOAT_EQ(so.speed, 1800.f);

  ProjectileEndPayload e;
  e.projectileId = 11;
  e.x = 4.f;
  e.reason = static_cast<uint8_t>(ProjectileEndReason::MaxRange);
  ProjectileEndPayload eo;
  const auto end = encodeProjectileEnd(e);
  EXPECT_EQ(end.size(), 19u);
  ASSERT_TRUE(decodeProjectileEnd(end, eo));
  EXPECT_EQ(eo.reason, 1);
  EXPECT_FLOAT_EQ(eo.x, 4.f);
}

TEST(SkillShotProtocol, LobTrailingRoundTripAndOldFrame) {
  // A10 (aim_mode 8): [arcApexUu:u16][targetZ:f32] depois do vfx; frame sem arco segue em 45 B.
  ProjectileSpawnPayload s;
  s.projectileId = 7;
  s.originZ = 100.f;
  s.vfxPath = "/Game/VFX/A.A";
  s.arcApexUu = 350;
  s.targetZ = -20.f;
  const auto data = encodeProjectileSpawn(s);
  EXPECT_EQ(data.size(), 45u + s.vfxPath.size() + 6u);
  ProjectileSpawnPayload o;
  ASSERT_TRUE(decodeProjectileSpawn(data, o));
  EXPECT_EQ(o.arcApexUu, 350u);
  EXPECT_FLOAT_EQ(o.targetZ, -20.f);
  EXPECT_EQ(o.vfxPath, s.vfxPath);

  s.arcApexUu = 0;
  ProjectileSpawnPayload old;
  ASSERT_TRUE(decodeProjectileSpawn(encodeProjectileSpawn(s), old));
  EXPECT_EQ(old.arcApexUu, 0u);
  EXPECT_FLOAT_EQ(old.targetZ, 100.f);  // sem arco: pousa na altura da origem
}

TEST(SkillShotProtocol, ChannelBeamRoundTrip) {
  // A10 (169): cliente manda mira/parar; servidor manda início/giro/fim.
  ChannelBeamClientPayload aim;
  aim.kind = static_cast<uint8_t>(ChannelBeamKind::Aim);
  aim.skillId = 24;
  aim.yawDeg = -35.5f;
  const auto aimData = encodeChannelBeamClient(aim);
  EXPECT_EQ(aimData.size(), 10u);
  ChannelBeamClientPayload aimOut;
  ASSERT_TRUE(decodeChannelBeamClient(aimData, aimOut));
  EXPECT_EQ(aimOut.skillId, 24u);
  EXPECT_FLOAT_EQ(aimOut.yawDeg, -35.5f);

  ChannelBeamClientPayload stop;
  stop.kind = static_cast<uint8_t>(ChannelBeamKind::Stop);
  stop.skillId = 24;
  const auto stopData = encodeChannelBeamClient(stop);
  EXPECT_EQ(stopData.size(), 6u);
  ChannelBeamClientPayload stopOut;
  ASSERT_TRUE(decodeChannelBeamClient(stopData, stopOut));
  EXPECT_EQ(stopOut.kind, static_cast<uint8_t>(ChannelBeamKind::Stop));
  // Mira truncada é recusada.
  std::vector<uint8_t> shortAim(aimData.begin(), aimData.begin() + 7);
  EXPECT_FALSE(decodeChannelBeamClient(shortAim, aimOut));

  ChannelBeamStartPayload s;
  s.sourceId = 9;
  s.skillId = 24;
  s.yawDeg = 90.f;
  s.length = 1000;
  s.width = 100;
  s.durationMs = 2500;
  s.tickMs = 250;
  s.movePct = 40;
  s.vfxPath = "/Game/VFX/B.B";
  s.tipVfxPath = "/Game/VFX/T.T";
  const auto startData = encodeChannelBeamStart(s);
  EXPECT_EQ(startData.size(), 25u + 2u + s.vfxPath.size() + 2u + s.tipVfxPath.size());
  ChannelBeamStartPayload so;
  ASSERT_TRUE(decodeChannelBeamStart(startData, so));
  EXPECT_EQ(so.sourceId, 9u);
  EXPECT_EQ(so.durationMs, 2500u);
  EXPECT_EQ(so.tickMs, 250u);
  EXPECT_EQ(so.movePct, 40u);
  EXPECT_EQ(so.vfxPath, s.vfxPath);
  EXPECT_EQ(so.tipVfxPath, s.tipVfxPath);

  EXPECT_EQ(encodeChannelBeamUpdate(9, 10.f).size(), 10u);
  const auto end = encodeChannelBeamEnd(9, ChannelEndReason::Interrupted);
  ASSERT_EQ(end.size(), 7u);
  EXPECT_EQ(end[6], 2u);
}

TEST(SkillShotData, BeamChannelDefaultsAndTickScale) {
  Umbra::Combat::SkillData beam;
  beam.aimMode = Umbra::Combat::aimModeFromInt(9);
  EXPECT_TRUE(beam.isBeam());
  EXPECT_EQ(beam.effectiveChannelMs(), 2500u);
  EXPECT_EQ(beam.effectiveChannelTickMs(), 250u);
  EXPECT_FLOAT_EQ(beam.effectiveChannelTurnDps(), 360.f);
  EXPECT_FLOAT_EQ(beam.effectiveChannelMovePct(), 40.f);
  EXPECT_FLOAT_EQ(beam.channelTickScale(), 0.1f);  // 10 acertos somam o poder uma vez
  beam.channelMs = 3000;
  beam.channelTickMs = 500;
  EXPECT_FLOAT_EQ(beam.channelTickScale(), 1.f / 6.f);
  beam.channelTickMs = 50;  // abaixo do piso: 100 ms
  EXPECT_EQ(beam.effectiveChannelTickMs(), 100u);
}

TEST(SkillShotData, LobUsesAimRangeAndSlowerFlight) {
  Umbra::Combat::SkillData lob;
  lob.aimMode = Umbra::Combat::aimModeFromInt(8);
  EXPECT_TRUE(lob.isLob());
  EXPECT_TRUE(lob.isShapedAim());
  lob.rangeMax = 1000;
  EXPECT_FLOAT_EQ(lob.effectiveAimRange(), 1000.f);
  EXPECT_FLOAT_EQ(lob.effectiveTravelSpeed(), 1100.f);
  EXPECT_EQ(Umbra::Combat::aimModeFromInt(10), Umbra::Combat::AimMode::TARGET);
}

TEST(SkillShotData, EffectiveAimRangeNeverUnlimited) {
  Umbra::Combat::SkillData leap;
  leap.aimMode = Umbra::Combat::AimMode::LEAP;
  leap.rangeMax = 150;  // alcance de golpe: não limita o salto
  leap.shapeLength = 800;
  EXPECT_FLOAT_EQ(leap.effectiveAimRange(), 800.f);
  leap.shapeLength = 0;
  EXPECT_FLOAT_EQ(leap.effectiveAimRange(), 600.f);

  Umbra::Combat::SkillData ground;
  ground.aimMode = Umbra::Combat::AimMode::GROUND_CIRCLE;
  ground.rangeMax = 900;
  EXPECT_FLOAT_EQ(ground.effectiveAimRange(), 900.f);
  ground.rangeMax = 0;  // antes: sem limite
  ground.shapeLength = 0;
  EXPECT_FLOAT_EQ(ground.effectiveAimRange(), 600.f);
}

TEST(PlayerDashProtocol, RequestRoundTrip) {
  PlayerDashRequestPayload in;
  in.yawDeg = -135.5f;
  const auto frame = encodePlayerDashRequest(in);
  ASSERT_EQ(frame.size(), 5u);
  EXPECT_EQ(frame[0], 149);
  PlayerDashRequestPayload out;
  ASSERT_TRUE(decodePlayerDashRequest(frame, out));
  EXPECT_FLOAT_EQ(out.yawDeg, -135.5f);
}

TEST(PlayerDashProtocol, RequestRejectsNaNAndShortFrame) {
  PlayerDashRequestPayload in;
  in.yawDeg = std::numeric_limits<float>::quiet_NaN();
  PlayerDashRequestPayload out;
  EXPECT_FALSE(decodePlayerDashRequest(encodePlayerDashRequest(in), out));
  EXPECT_FALSE(decodePlayerDashRequest({149, 0, 0}, out));
}

TEST(PlayerDashProtocol, ResultRoundTrip) {
  PlayerDashResultPayload in;
  in.status = static_cast<uint8_t>(PlayerDashStatus::OnCooldown);
  in.cooldownMs = 3210;
  in.totalCooldownMs = 5000;
  const auto frame = encodePlayerDashResult(in);
  ASSERT_EQ(frame.size(), 10u);
  EXPECT_EQ(frame[0], 150);
  PlayerDashResultPayload out;
  ASSERT_TRUE(decodePlayerDashResult(frame, out));
  EXPECT_EQ(out.status, in.status);
  EXPECT_EQ(out.cooldownMs, 3210u);
  EXPECT_EQ(out.totalCooldownMs, 5000u);
}

TEST(PlayerDashProtocol, DodgeKindIsTrailingInActorDisplaced) {
  ActorDisplacedPayload in;
  in.kind = static_cast<uint8_t>(ActorDisplaceKind::Dodge);
  in.targetId = 7;
  in.durationMs = 200;
  ActorDisplacedPayload out;
  ASSERT_TRUE(decodeActorDisplaced(encodeActorDisplaced(in), out));
  EXPECT_EQ(out.kind, 4);
  EXPECT_EQ(out.durationMs, 200);
}

TEST(SkillShotProtocol, CastBroadcastTelegraphKindTrailing) {
  SkillCastBroadcastPayload bc;
  bc.sourcePlayerId = 5;
  bc.skillId = 58;
  bc.aimMode = 2;  // SELF_CIRCLE (buff em área)
  bc.areaRadius = 800;
  bc.telegraphKind = 1;
  SkillCastBroadcastPayload out;
  ASSERT_TRUE(decodeSkillCastBroadcast(encodeSkillCastBroadcast(bc), out));
  EXPECT_EQ(out.telegraphKind, 1);
  EXPECT_EQ(out.areaRadius, 800);

  // Frame antigo (sem o byte trailing) = ofensiva.
  std::vector<uint8_t> legacy = encodeSkillCastBroadcast(bc);
  legacy.pop_back();
  ASSERT_TRUE(decodeSkillCastBroadcast(legacy, out));
  EXPECT_EQ(out.aimMode, 2);
  EXPECT_EQ(out.telegraphKind, 0);
}

TEST(CombatRange, PlayerTargetGetsCapsuleAndMoveSlack) {
  // Melee 320: tolerância 1.1x + cápsula + folga de movimento.
  EXPECT_FLOAT_EQ(effectiveMaxRangeVsPlayer(320.f), 320.f * kRangeLatencyTolerance +
                                                        kPlayerCapsuleRangeMargin +
                                                        kPlayerMoveRangeSlack);
  EXPECT_GT(effectiveMaxRangeVsPlayer(275.f), effectiveMaxRange(275.f) + 90.f);
  // Ponto de área no chão continua só com a tolerância.
  EXPECT_FLOAT_EQ(effectiveMaxRange(1000.f), 1100.f);
}
