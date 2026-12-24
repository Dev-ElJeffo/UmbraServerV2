// test_npc_strike.cpp — A5 (NPCs legíveis): preparação, alcance + arco no impacto, imbloqueável e opcode 167.
#include <gtest/gtest.h>

#include "zone/ActionVitals.hpp"
#include "zone/MobBrainRules.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/NpcStrike.hpp"
#include "zone/StrikeHitShapes.hpp"

using namespace Umbra::Zone;
namespace NS = Umbra::Zone::NpcStrike;
namespace AV = Umbra::Zone::ActionVitals;

TEST(NpcStrike, WindupCappedByAttackCooldown) {
  EXPECT_EQ(NS::effectiveWindupMs(450, 1500), 450u);
  EXPECT_EQ(NS::effectiveWindupMs(1400, 1500), 1200u);  // 80% do intervalo
  EXPECT_EQ(NS::effectiveWindupMs(5000, 0), NS::kMaxWindupMs);
  EXPECT_EQ(NS::effectiveWindupMs(0, 1500), 0u);
}

TEST(NpcStrike, HitsInsideArcAndReach) {
  // NPC na origem olhando para +X (yaw 0), alcance 200 + folga 40, arco 120.
  EXPECT_TRUE(NS::hitsAtImpact(150.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 200.f, 40.f, 120.f));
  EXPECT_TRUE(NS::hitsAtImpact(230.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 200.f, 40.f, 120.f));  // na folga
  EXPECT_FALSE(NS::hitsAtImpact(260.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 200.f, 40.f, 120.f));  // fora do alcance
}

TEST(NpcStrike, SidestepLeavesArc) {
  // Alvo foi para o lado (90° do yaw travado): fora do arco de 120°.
  EXPECT_FALSE(NS::hitsAtImpact(0.f, 150.f, 0.f, 0.f, 0.f, 0.f, 0.f, 200.f, 40.f, 120.f));
  // Atrás do NPC.
  EXPECT_FALSE(NS::hitsAtImpact(-150.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 200.f, 40.f, 120.f));
  // Arco de 360 = só a distância.
  EXPECT_TRUE(NS::hitsAtImpact(-150.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 200.f, 40.f, 360.f));
}

TEST(NpcStrike, OtherFloorIsMiss) {
  EXPECT_FALSE(NS::hitsAtImpact(100.f, 0.f, 900.f, 0.f, 0.f, 0.f, 0.f, 200.f, 40.f, 120.f));
}

TEST(NpcStrike, UnblockableRoll) {
  EXPECT_FALSE(NS::rollUnblockable(0, 0));
  EXPECT_TRUE(NS::rollUnblockable(30, 29));
  EXPECT_FALSE(NS::rollUnblockable(30, 30));
  EXPECT_TRUE(NS::rollUnblockable(100, 99));
}

TEST(NpcStrike, MeleeSkillAndEndRange) {
  EXPECT_TRUE(NS::isMeleeTargetSkill(300, 400));
  EXPECT_FALSE(NS::isMeleeTargetSkill(1200, 400));
  EXPECT_FALSE(NS::isMeleeTargetSkill(300, 0));  // 0 = nunca testa arco
  EXPECT_FLOAT_EQ(NS::endOfCastRange(1000, 120), 1200.f);
  EXPECT_FLOAT_EQ(NS::endOfCastRange(1000, 50), 1000.f);  // mínimo 100%
  EXPECT_FLOAT_EQ(NS::endOfCastRange(10, 100), 50.f);     // alcance mínimo 50
}

TEST(NpcStrike, ProfileClampsStrikeFields) {
  MobBrain::MobAiProfile p;
  p.strikeWindupMs = 99999;
  p.strikeArcDeg = 1.f;
  p.unblockablePct = 250;
  p.skillEndRangePct = 10;
  p = MobBrain::clampProfile(p);
  EXPECT_EQ(p.strikeWindupMs, 3000u);
  EXPECT_FLOAT_EQ(p.strikeArcDeg, 10.f);
  EXPECT_EQ(p.unblockablePct, 100);
  EXPECT_EQ(p.skillEndRangePct, 100);
}

TEST(NpcStrikeGuard, UnblockablePassesGuard) {
  AV::Tuning t;
  AV::State s;
  AV::ensureInit(s, t, 1000);
  AV::raiseGuard(s, t, 1000);
  const auto out = AV::resolveIncoming(s, t, 2000, 300, true, AV::kGuardFlagUnblockable);
  EXPECT_EQ(out.result, AV::BlockResult::None);
  EXPECT_EQ(out.damage, 300);
  EXPECT_FLOAT_EQ(s.guard, t.guardMax);  // não gasta guarda
}

TEST(NpcStrikeGuard, UnparryableBecomesBlock) {
  AV::Tuning t;
  AV::State s;
  AV::ensureInit(s, t, 1000);
  AV::raiseGuard(s, t, 1000);
  const auto out = AV::resolveIncoming(s, t, 1000 + t.parryWindowMs, 100, true, AV::kGuardFlagUnparryable);
  EXPECT_EQ(out.result, AV::BlockResult::Blocked);
  EXPECT_LT(out.damage, 100);
}

TEST(NpcStrikeProtocol, WarningRoundTrip) {
  NpcStrikeWarningPayload p;
  p.npcId = 123456;
  p.kind = static_cast<uint8_t>(NS::StrikeKind::Skill);
  p.impactMs = 1450;
  p.flags = NS::kUnblockable | NS::kUnparryable;
  const auto d = encodeNpcStrikeWarning(p);
  ASSERT_EQ(d.size(), kNpcStrikeWarningFullSize);
  EXPECT_EQ(d[0], 167);
  NpcStrikeWarningPayload q;
  ASSERT_TRUE(decodeNpcStrikeWarning(d, q));
  EXPECT_EQ(q.npcId, p.npcId);
  EXPECT_EQ(q.kind, p.kind);
  EXPECT_EQ(q.impactMs, p.impactMs);
  EXPECT_EQ(q.flags, p.flags);
  EXPECT_FALSE(decodeNpcStrikeWarning(std::vector<uint8_t>(d.begin(), d.begin() + 8), q));
}

TEST(NpcStrike, WarningCarriesConeTrailing) {
  NpcStrikeWarningPayload p;
  p.npcId = 42;
  p.kind = 0;
  p.impactMs = 450;
  p.flags = 1;
  p.reach = 260;
  p.arcDeg = 120;
  p.yawDeg = -135.5f;
  const auto bytes = encodeNpcStrikeWarning(p);
  ASSERT_EQ(bytes.size(), kNpcStrikeWarningFullSize);
  NpcStrikeWarningPayload out;
  ASSERT_TRUE(decodeNpcStrikeWarning(bytes, out));
  EXPECT_EQ(out.reach, 260);
  EXPECT_EQ(out.arcDeg, 120);
  EXPECT_NEAR(out.yawDeg, -135.5f, 0.05f);
  // Frame antigo (9 B): sem cone.
  std::vector<uint8_t> old(bytes.begin(), bytes.begin() + kNpcStrikeWarningSize);
  NpcStrikeWarningPayload oldOut;
  ASSERT_TRUE(decodeNpcStrikeWarning(old, oldOut));
  EXPECT_EQ(oldOut.reach, 0);
  EXPECT_EQ(oldOut.impactMs, 450);
}

TEST(NpcStrike, PlayerStrikeConeInBasicAttackBroadcast) {
  BasicAttackBroadcastPayload p;
  p.sourcePlayerId = 7;
  p.classId = 1;
  p.hitWindowMs = 320;
  p.aimYawDeg = 30.f;
  p.strikeReach = 210;
  p.strikeArcDeg = 90;
  BasicAttackBroadcastPayload out;
  ASSERT_TRUE(decodeBasicAttackBroadcast(encodeBasicAttackBroadcast(p), out));
  EXPECT_EQ(out.strikeReach, 210);
  EXPECT_EQ(out.strikeArcDeg, 90);
  BasicAttackBroadcastPayload none;
  none.sourcePlayerId = 7;
  BasicAttackBroadcastPayload noneOut;
  ASSERT_TRUE(decodeBasicAttackBroadcast(encodeBasicAttackBroadcast(none), noneOut));
  EXPECT_EQ(noneOut.strikeReach, 0);
}

TEST(NpcStrike, CapsuleArcApproximation) {
  StrikeHit::Step straight{StrikeHit::defaultCapsule(200.f)};
  const float a = StrikeHit::approxArcDeg(straight);
  EXPECT_GT(a, 20.f);
  EXPECT_LT(a, 180.f);
  StrikeHit::Capsule side;
  side.ax = 50.f;
  side.ay = -150.f;
  side.bx = 50.f;
  side.by = 150.f;
  side.radius = 40.f;
  EXPECT_GT(StrikeHit::approxArcDeg(StrikeHit::Step{side}), 140.f);
}
