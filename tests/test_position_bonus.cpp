// test_position_bonus.cpp — A6 (costas e flancos): classificação, bônus por classe, condições e fim do 92/103.
#include <gtest/gtest.h>

#include "zone/MovementProtocol.hpp"
#include "zone/PositionBonus.hpp"

using namespace Umbra::Zone;
namespace PB = Umbra::Zone::PositionBonus;

// Alvo na origem olhando para +X (yaw 0).
TEST(PositionBonus, ClassifiesFrontFlankBack) {
  const PB::Arcs arcs;  // frente 120°, costas 90°
  EXPECT_EQ(PB::classify(0.f, 0.f, 0.f, 100.f, 0.f, arcs), PB::HitPosition::Front);
  EXPECT_EQ(PB::classify(0.f, 0.f, 0.f, 100.f, 150.f, arcs), PB::HitPosition::Front);   // ~56°
  EXPECT_EQ(PB::classify(0.f, 0.f, 0.f, 0.f, 100.f, arcs), PB::HitPosition::Flank);     // 90°
  EXPECT_EQ(PB::classify(0.f, 0.f, 0.f, -100.f, 0.f, arcs), PB::HitPosition::Back);     // 180°
  EXPECT_EQ(PB::classify(0.f, 0.f, 0.f, -100.f, -90.f, arcs), PB::HitPosition::Back);   // ~138°
  EXPECT_EQ(PB::classify(0.f, 0.f, 0.f, 0.5f, 0.f, arcs), PB::HitPosition::Front);      // colado
}

TEST(PositionBonus, FollowsTargetYaw) {
  const PB::Arcs arcs;
  // Alvo olhando para +Y (yaw 90): quem está em -Y está nas costas.
  EXPECT_EQ(PB::classify(90.f, 0.f, 0.f, 0.f, -200.f, arcs), PB::HitPosition::Back);
  EXPECT_EQ(PB::classify(-270.f, 0.f, 0.f, 0.f, -200.f, arcs), PB::HitPosition::Back);
  EXPECT_EQ(PB::classify(90.f, 0.f, 0.f, 0.f, 200.f, arcs), PB::HitPosition::Front);
}

TEST(PositionBonus, ArcsAreClamped) {
  PB::Arcs a;
  a.frontArcDeg = 300;
  a.backArcDeg = 200;
  const PB::Arcs c = PB::clampArcs(a);
  EXPECT_EQ(c.frontArcDeg, 300);
  EXPECT_EQ(c.backArcDeg, 60);
  // Sem cone de costas: tudo que não é frente é flanco.
  PB::Arcs noBack;
  noBack.backArcDeg = 0;
  EXPECT_EQ(PB::classify(0.f, 0.f, 0.f, -100.f, 0.f, noBack), PB::HitPosition::Flank);
}

TEST(PositionBonus, ClassBonusByPosition) {
  PB::ClassBonus b;
  b.backDamagePct = 150;
  b.backCritPct = 20;
  b.flankDamagePct = 115;
  b.flankCritPct = 5;
  EXPECT_EQ(PB::damagePctFor(PB::HitPosition::Back, b), 150);
  EXPECT_EQ(PB::critPctFor(PB::HitPosition::Back, b), 20);
  EXPECT_EQ(PB::damagePctFor(PB::HitPosition::Flank, b), 115);
  EXPECT_EQ(PB::critPctFor(PB::HitPosition::Flank, b), 5);
  EXPECT_EQ(PB::damagePctFor(PB::HitPosition::Front, b), 100);
  EXPECT_EQ(PB::critPctFor(PB::HitPosition::Front, b), 0);
  PB::ClassBonus wild;
  wild.backDamagePct = 900;
  wild.backCritPct = -5;
  const PB::ClassBonus c = PB::clampBonus(wild);
  EXPECT_EQ(c.backDamagePct, 300);
  EXPECT_EQ(c.backCritPct, 0);
}

TEST(PositionBonus, Conditions) {
  EXPECT_TRUE(PB::conditionMet(false, false, PB::HitPosition::Front));
  EXPECT_TRUE(PB::conditionMet(true, false, PB::HitPosition::Back));
  EXPECT_FALSE(PB::conditionMet(true, false, PB::HitPosition::Flank));
  EXPECT_TRUE(PB::conditionMet(false, true, PB::HitPosition::Flank));
  EXPECT_TRUE(PB::conditionMet(false, true, PB::HitPosition::Back));
  EXPECT_FALSE(PB::conditionMet(false, true, PB::HitPosition::Front));
}

TEST(PositionBonus, CombatEventTrailingPosition) {
  CombatEventPayload p;
  p.targetId = 7;
  p.sourceId = 9;
  p.delta = -120;
  p.positionFlag = 2;
  const auto bytes = encodeCombatEventNotify(p);
  ASSERT_EQ(bytes.size(), 20u);  // 16 + shake/hitStop/flags + posição
  CombatEventPayload out;
  ASSERT_TRUE(decodeCombatEventNotify(bytes, out));
  EXPECT_EQ(out.positionFlag, 2);
  // Sem posição e sem sensação: tamanho antigo.
  CombatEventPayload plain;
  plain.delta = -1;
  EXPECT_EQ(encodeCombatEventNotify(plain).size(), 16u);
  CombatEventPayload old;
  ASSERT_TRUE(decodeCombatEventNotify(encodeCombatEventNotify(plain), old));
  EXPECT_EQ(old.positionFlag, 0);
}

TEST(PositionBonus, NpcCombatEventTrailingPosition) {
  NpcCombatEventPayload p;
  p.npcId = 3;
  p.sourcePlayerId = 4;
  p.delta = -50;
  p.positionFlag = 1;
  const auto bytes = encodeNpcCombatEvent(p);
  ASSERT_EQ(bytes.size(), 20u);  // 17 + shake/hitStop + posição
  NpcCombatEventPayload out;
  ASSERT_TRUE(decodeNpcCombatEvent(bytes, out));
  EXPECT_EQ(out.positionFlag, 1);
  NpcCombatEventPayload plain;
  plain.delta = -1;
  EXPECT_EQ(encodeNpcCombatEvent(plain).size(), 17u);
}
