// test_mob_brain.cpp — regras puras do cérebro dos mobs (E5): ameaça, troca de alvo, cura, skill por
// situação e mira prevista do círculo no chão. Ver src/zone/MobBrainRules.hpp.
#include <gtest/gtest.h>

#include <cmath>

#include "zone/MobBrainRules.hpp"

using namespace Umbra::Zone::MobBrain;

TEST(MobThreat, AddCreatesAndSums) {
  std::vector<ThreatEntry> t;
  addThreat(t, 7, 100.f);
  addThreat(t, 7, 50.f);
  addThreat(t, 9, 0.f);
  addThreat(t, 0, 999.f);  // jogador 0 é ignorado
  ASSERT_EQ(t.size(), 2u);
  EXPECT_FLOAT_EQ(threatOf(t, 7), 150.f);
  EXPECT_FLOAT_EQ(threatOf(t, 9), 0.f);
  EXPECT_TRUE(hasEntry(t, 9));
  EXPECT_FALSE(hasEntry(t, 3));
  addThreat(t, 9, -40.f);  // negativo não tira ameaça
  EXPECT_FLOAT_EQ(threatOf(t, 9), 0.f);
}

TEST(MobThreat, TauntTakesTop) {
  std::vector<ThreatEntry> t;
  addThreat(t, 1, 1000.f);
  addThreat(t, 2, 10.f);
  applyTaunt(t, 2);
  EXPECT_GT(threatOf(t, 2), 1000.f * 1.1f);
  applyTaunt(t, 3);  // quem não estava na tabela também entra no topo
  EXPECT_GT(threatOf(t, 3), threatOf(t, 2));
}

TEST(MobThreat, PruneDropsInvalid) {
  std::vector<ThreatEntry> t;
  addThreat(t, 1, 5.f);
  addThreat(t, 2, 5.f);
  addThreat(t, 3, 5.f);
  pruneThreat(t, [](uint32_t id) { return id != 2; });
  ASSERT_EQ(t.size(), 2u);
  EXPECT_FALSE(hasEntry(t, 2));
}

TEST(MobTarget, NeedsMarginToSwitch) {
  // Atual com 100. Desafiante no corpo a corpo precisa de > 110; longe, de > 130.
  EXPECT_EQ(pickThreatTarget({{1, 100.f, true}, {2, 109.f, true}}, 1), 1u);
  EXPECT_EQ(pickThreatTarget({{1, 100.f, true}, {2, 111.f, true}}, 1), 2u);
  EXPECT_EQ(pickThreatTarget({{1, 100.f, true}, {2, 125.f, false}}, 1), 1u);
  EXPECT_EQ(pickThreatTarget({{1, 100.f, true}, {2, 131.f, false}}, 1), 2u);
}

TEST(MobTarget, NoCurrentPicksHighest) {
  EXPECT_EQ(pickThreatTarget({{1, 10.f, false}, {2, 30.f, false}, {3, 20.f, true}}, 0), 2u);
  EXPECT_EQ(pickThreatTarget({{1, 10.f, false}}, 99), 1u);  // atual saiu da lista
  EXPECT_EQ(pickThreatTarget({}, 1), 0u);
}

TEST(MobTarget, BiggestOvershootWins) {
  // Dois passam da margem: fica com o que passou mais.
  EXPECT_EQ(pickThreatTarget({{1, 100.f, true}, {2, 150.f, true}, {3, 200.f, false}}, 1), 3u);
}

TEST(MobThreat, HealShare) {
  EXPECT_FLOAT_EQ(healThreatShare(1000, 2), 250.f);
  EXPECT_FLOAT_EQ(healThreatShare(1000, 0), 0.f);
  EXPECT_FLOAT_EQ(healThreatShare(-5, 3), 0.f);
}

TEST(MobSkill, SituationalWeight) {
  EXPECT_TRUE(isAreaSkill(1));
  EXPECT_TRUE(isAreaSkill(2));
  EXPECT_TRUE(isAreaSkill(3));
  EXPECT_TRUE(isAreaSkill(5));
  EXPECT_TRUE(isAreaSkill(4));   // E6a: investida acerta o caminho
  EXPECT_TRUE(isAreaSkill(7));   // E6a: salto acerta o círculo do pouso
  EXPECT_FALSE(isAreaSkill(6));  // projétil para no primeiro
  EXPECT_FALSE(isAreaSkill(0));
  EXPECT_EQ(situationalWeight(100, false, 1), 100);
  EXPECT_EQ(situationalWeight(100, true, 1), 30);
  EXPECT_EQ(situationalWeight(100, true, 2), 200);
  EXPECT_EQ(situationalWeight(100, true, 4), 250);
  EXPECT_EQ(situationalWeight(0, true, 4), 0);
  EXPECT_EQ(situationalWeight(1, true, 1), 1);  // nunca zera um peso positivo
}

TEST(MobAim, GroundCircleLeadIsCapped) {
  float x = 0.f, y = 0.f;
  // Alvo parado: centro no alvo.
  groundCircleAim(0.f, 0.f, 500.f, 0.f, 0.f, 0.f, 1.5f, 300.f, 1000.f, x, y);
  EXPECT_FLOAT_EQ(x, 500.f);
  EXPECT_FLOAT_EQ(y, 0.f);
  // Correndo a 600 cm/s com cast de 1,5 s: previsto 900 cm à frente, mas o teto é 75% do raio (225).
  groundCircleAim(0.f, 0.f, 500.f, 0.f, 0.f, 600.f, 1.5f, 300.f, 1000.f, x, y);
  EXPECT_NEAR(x, 500.f, 0.01f);
  EXPECT_NEAR(y, 225.f, 0.01f);
  // Nunca além do alcance da skill.
  groundCircleAim(0.f, 0.f, 900.f, 0.f, 600.f, 0.f, 1.5f, 300.f, 1000.f, x, y);
  EXPECT_LE(std::sqrt(x * x + y * y), 1000.01f);
}

TEST(MobAggro, SameFloor) {
  EXPECT_TRUE(sameFloor(-250.f, -100.f, 400.f));
  EXPECT_FALSE(sameFloor(-250.f, 300.f, 400.f));
}

// ---- Itens 1 a 4 (perfis, recuo em rajadas, curva de vida por grupo) ----

TEST(MobProfile, DefaultByRole) {
  const MobAiProfile trash = defaultProfileForRole(1);
  EXPECT_EQ(trash.skillGcdMs, 3000u);
  EXPECT_EQ(trash.kiteMode, 1);
  const MobAiProfile boss = defaultProfileForRole(2);
  EXPECT_EQ(boss.skillGcdMs, 2000u);
  EXPECT_EQ(boss.kiteMode, 0);  // chefe não recua
  EXPECT_EQ(defaultProfileForRole(3).kiteMode, 0);
}

TEST(MobProfile, ClampKeepsSaneRanges) {
  MobAiProfile p;
  p.skillGcdMs = 1;
  p.threatMeleePct = 10.f;
  p.kiteMode = 9;
  p.kiteMaxLeashPct = 0.f;
  const MobAiProfile c = clampProfile(p);
  EXPECT_EQ(c.skillGcdMs, 300u);
  EXPECT_FLOAT_EQ(c.threatMeleePct, 100.f);
  EXPECT_EQ(c.kiteMode, 1);
  EXPECT_FLOAT_EQ(c.kiteMaxLeashPct, 5.f);
}

TEST(MobProfile, MarginsAndMultsFromProfile) {
  // Margem de 150% no corpo a corpo: 140 não toma o alvo, 160 toma.
  EXPECT_EQ(pickThreatTarget({{1, 100.f, true}, {2, 140.f, true}}, 1, 150.f, 200.f), 1u);
  EXPECT_EQ(pickThreatTarget({{1, 100.f, true}, {2, 160.f, true}}, 1, 150.f, 200.f), 2u);
  EXPECT_EQ(situationalWeight(100, true, 1, 50.f, 300.f, 400.f), 50);
  EXPECT_EQ(situationalWeight(100, true, 2, 50.f, 300.f, 400.f), 300);
  EXPECT_FLOAT_EQ(healThreatShare(1000, 1, 100.f), 1000.f);
}

TEST(MobKite, BurstThenCooldown) {
  bool active = false;
  int64_t start = 0, cdUntil = 0;
  // Começa a rajada.
  EXPECT_TRUE(updateKiteBurst(true, 1000, 1500, 4000, active, start, cdUntil));
  EXPECT_TRUE(updateKiteBurst(true, 2000, 1500, 4000, active, start, cdUntil));
  // Passou de 1,5 s: para e entra no intervalo.
  EXPECT_FALSE(updateKiteBurst(true, 2600, 1500, 4000, active, start, cdUntil));
  EXPECT_FALSE(updateKiteBurst(true, 5000, 1500, 4000, active, start, cdUntil));
  // Fim do intervalo (2600 + 4000): pode recuar de novo.
  EXPECT_TRUE(updateKiteBurst(true, 6700, 1500, 4000, active, start, cdUntil));
  // Parou de querer: fecha a rajada e espera o intervalo.
  EXPECT_FALSE(updateKiteBurst(false, 6800, 1500, 4000, active, start, cdUntil));
  EXPECT_FALSE(updateKiteBurst(true, 7000, 1500, 4000, active, start, cdUntil));
}

TEST(MobKite, LeashLimit) {
  EXPECT_TRUE(kiteWithinLeash(1000.f, 2500.f, 50.f));
  EXPECT_FALSE(kiteWithinLeash(1300.f, 2500.f, 50.f));
}

TEST(PartyScale, ParseAndLookup) {
  const auto c = parseScaleCurve("1.0, 1.7,2.3");
  ASSERT_EQ(c.size(), 3u);
  EXPECT_FLOAT_EQ(partyScaleAt(c, 1), 1.0f);
  EXPECT_FLOAT_EQ(partyScaleAt(c, 2), 1.7f);
  EXPECT_FLOAT_EQ(partyScaleAt(c, 5), 2.3f);  // além do fim: o último
  EXPECT_TRUE(parseScaleCurve("").empty());
  EXPECT_TRUE(parseScaleCurve("1.0,abc").empty());  // inválida = sem escala
  EXPECT_FLOAT_EQ(partyScaleAt({}, 3), 1.f);
  EXPECT_FLOAT_EQ(parseScaleCurve("99")[0], 20.f);  // teto
}

// ---- E6a (investida, salto e projétil de mob) ----

TEST(MobAim, ProjectileLeadsMovingTarget) {
  // Alvo a 1000 uu correndo de lado a 400 uu/s; projétil a 1000 uu/s sem cast: chega em ~1 s.
  float x = 0.f, y = 0.f;
  projectileAim(0.f, 0.f, 1000.f, 0.f, 0.f, 400.f, 0.f, 1000.f, x, y, 100.f);
  EXPECT_FLOAT_EQ(x, 1000.f);
  EXPECT_GT(y, 200.f);    // mira à frente do alvo
  EXPECT_LE(y, 300.01f);  // avanço limitado a 300 uu com cap 100%
}

TEST(MobAim, ProjectileStillTargetNoLead) {
  float x = 0.f, y = 0.f;
  projectileAim(0.f, 0.f, 800.f, 100.f, 0.f, 0.f, 0.5f, 1800.f, x, y);
  EXPECT_FLOAT_EQ(x, 800.f);
  EXPECT_FLOAT_EQ(y, 100.f);
}

TEST(MobAim, ProjectileCapZeroAimsAtTarget) {
  float x = 0.f, y = 0.f;
  projectileAim(0.f, 0.f, 1000.f, 0.f, 0.f, 600.f, 1.f, 1000.f, x, y, 0.f);
  EXPECT_FLOAT_EQ(y, 0.f);
}
