// test_lag_compensation.cpp — combate action A1: cápsulas do golpe, histórico de posições e trailing do 98/99.
#include <gtest/gtest.h>

#include "zone/LagCompensation.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/StrikeHitShapes.hpp"

using namespace Umbra::Zone;
namespace SH = Umbra::Zone::StrikeHit;

TEST(StrikeHit, DefaultCapsuleReachesRange) {
  const auto caps = SH::stepCapsules({}, 0, 250.f);
  ASSERT_EQ(caps.size(), 1u);
  // Atacante na origem olhando para +X: alvo a 240 à frente entra, a 400 não.
  EXPECT_TRUE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 0.f, 240.f, 0.f, 0.f));
  EXPECT_FALSE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 0.f, 400.f, 0.f, 0.f));
  // Atrás do atacante: fora.
  EXPECT_FALSE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 0.f, -200.f, 0.f, 0.f));
}

TEST(StrikeHit, YawRotatesCapsule) {
  const auto caps = SH::stepCapsules({}, 0, 250.f);
  // Olhando para +Y (yaw 90): o alvo em +Y entra, o em +X sai.
  EXPECT_TRUE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 90.f, 0.f, 200.f, 0.f));
  EXPECT_FALSE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 90.f, 250.f, 0.f, 0.f));
}

TEST(StrikeHit, RightSideIsPositiveY) {
  // Cápsula só do lado direito (y > 0 no espaço do atacante).
  const auto steps = SH::parseSteps(R"([{"a":[50,100],"b":[150,100],"r":30}])");
  ASSERT_EQ(steps.size(), 1u);
  const auto caps = SH::stepCapsules(steps, 3, 250.f);  // 1 etapa = todos os golpes
  // Yaw 0 (frente = +X): direita = +Y no mundo, como no UE.
  EXPECT_TRUE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 0.f, 100.f, 100.f, 0.f));
  EXPECT_FALSE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 0.f, 100.f, -100.f, 0.f));
}

TEST(StrikeHit, HeightLimit) {
  const auto steps = SH::parseSteps(R"({"a":[30,0],"b":[200,0],"r":60,"h":100})");
  const auto caps = SH::stepCapsules(steps, 0, 250.f);
  EXPECT_TRUE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 0.f, 150.f, 0.f, 90.f));
  EXPECT_FALSE(SH::hitsAny(caps, 0.f, 0.f, 0.f, 0.f, 150.f, 0.f, 150.f));
}

TEST(StrikeHit, PerStepAndFallback) {
  const auto steps = SH::parseSteps(
      R"([[{"a":[0,0],"b":[100,0],"r":20}], "lixo", [{"a":[0,0],"b":[400,0],"r":20},{"a":[0,0],"b":[0,300],"r":20}]])");
  ASSERT_EQ(steps.size(), 3u);
  EXPECT_EQ(SH::stepCapsules(steps, 0, 250.f).size(), 1u);
  // Etapa inválida e etapa sem dado usam a padrão (alcance 250).
  const auto bad = SH::stepCapsules(steps, 1, 250.f);
  ASSERT_EQ(bad.size(), 1u);
  EXPECT_FLOAT_EQ(bad[0].bx, 250.f);
  EXPECT_EQ(SH::stepCapsules(steps, 2, 250.f).size(), 2u);
  EXPECT_EQ(SH::stepCapsules(steps, 7, 250.f).size(), 1u);
}

TEST(StrikeHit, InvalidJsonAndClamps) {
  EXPECT_TRUE(SH::parseSteps("").empty());
  EXPECT_TRUE(SH::parseSteps("{nao e json").empty());
  EXPECT_TRUE(SH::parseSteps(R"([{"a":[1],"b":[2,3]}])").empty());
  const auto steps = SH::parseSteps(R"({"a":[0,0],"b":[99999,0],"r":9999})");
  ASSERT_EQ(steps.size(), 1u);
  EXPECT_FLOAT_EQ(steps[0][0].bx, SH::kMaxReach);
  EXPECT_FLOAT_EQ(steps[0][0].radius, SH::kMaxRadius);
  // No máximo 3 cápsulas por golpe.
  const auto many = SH::parseSteps(
      R"([{"a":[0,0],"b":[1,0]},{"a":[0,0],"b":[2,0]},{"a":[0,0],"b":[3,0]},{"a":[0,0],"b":[4,0]}])");
  ASSERT_EQ(many.size(), 1u);
  EXPECT_EQ(many[0].size(), SH::kMaxCapsulesPerStep);
}

TEST(StrikeHit, JsonRoundTrip) {
  const auto caps = SH::stepCapsules({}, 0, 300.f);
  const auto back = SH::parseSteps(SH::stepToJson(caps));
  ASSERT_EQ(back.size(), 1u);
  ASSERT_EQ(back[0].size(), 1u);
  EXPECT_FLOAT_EQ(back[0][0].bx, 300.f);
}

TEST(PositionHistory, InterpolatesAndClampsEnds) {
  PositionHistory h(1000);
  const auto k = PositionHistory::key(2, 7);
  h.record(k, 1000, 0.f, 0.f, 0.f);
  h.record(k, 1100, 100.f, 0.f, 0.f);
  float x = 0.f, y = 0.f, z = 0.f;
  ASSERT_TRUE(h.sample(k, 1050, x, y, z));
  EXPECT_NEAR(x, 50.f, 0.01f);
  ASSERT_TRUE(h.sample(k, 500, x, y, z));  // antes da primeira
  EXPECT_FLOAT_EQ(x, 0.f);
  ASSERT_TRUE(h.sample(k, 5000, x, y, z));  // depois da última
  EXPECT_FLOAT_EQ(x, 100.f);
  EXPECT_FALSE(h.sample(PositionHistory::key(1, 7), 1050, x, y, z));  // player 7 ≠ NPC 7
}

TEST(PositionHistory, KeepsWindowAndPrunes) {
  PositionHistory h(200);
  const auto k = PositionHistory::key(1, 1);
  for (int64_t t = 0; t <= 1000; t += 50) h.record(k, t, static_cast<float>(t), 0.f, 0.f);
  float x = 0.f, y = 0.f, z = 0.f;
  // Mais velho que 200 ms foi descartado: pedir t=100 devolve a amostra mais antiga guardada (800).
  ASSERT_TRUE(h.sample(k, 100, x, y, z));
  EXPECT_FLOAT_EQ(x, 800.f);
  h.pruneStale(5000);
  EXPECT_EQ(h.size(), 0u);
}

TEST(PositionHistory, RewindIsCapped) {
  EXPECT_EQ(clampRewindMs(150, 200), 150u);
  EXPECT_EQ(clampRewindMs(900, 200), 200u);
  EXPECT_EQ(clampRewindMs(150, 0), 0u);
}

TEST(ActionProtocol, BasicAttackNotifyTrailing) {
  BasicAttackPayload p;
  p.sourcePlayerId = 42;
  p.targetType = 2;
  p.targetId = 0;
  p.actionFlags = kBasicAttackFlagAction;
  p.aimYawDeg = -123.45f;
  p.viewDelayMs = 137;
  const auto bytes = encodeBasicAttackNotify(p);
  EXPECT_EQ(bytes.size(), 15u);
  BasicAttackPayload d;
  ASSERT_TRUE(decodeBasicAttackNotify(bytes, d));
  EXPECT_EQ(d.sourcePlayerId, 42u);
  EXPECT_EQ(d.actionFlags, kBasicAttackFlagAction);
  EXPECT_NEAR(d.aimYawDeg, -123.45f, 0.01f);
  EXPECT_EQ(d.viewDelayMs, 137);
  // Frame antigo (10 bytes): golpe com alvo, sem os campos novos.
  std::vector<uint8_t> legacy(bytes.begin(), bytes.begin() + 10);
  BasicAttackPayload l;
  ASSERT_TRUE(decodeBasicAttackNotify(legacy, l));
  EXPECT_EQ(l.actionFlags, 0);
  EXPECT_EQ(l.viewDelayMs, 0);
}

TEST(ActionProtocol, BasicAttackBroadcastTrailing) {
  BasicAttackBroadcastPayload p;
  p.sourcePlayerId = 9;
  p.classId = 1;
  p.castAnimPath = "/Game/A.A";
  p.comboStep = 2;
  p.aimYawDeg = 45.5f;
  p.hitShapesJson = R"([{"a":[30,0],"b":[200,0],"r":60,"h":160}])";
  const auto bytes = encodeBasicAttackBroadcast(p);
  BasicAttackBroadcastPayload d;
  ASSERT_TRUE(decodeBasicAttackBroadcast(bytes, d));
  EXPECT_EQ(d.comboStep, 2);
  EXPECT_NEAR(d.aimYawDeg, 45.5f, 0.01f);
  EXPECT_EQ(d.hitShapesJson, p.hitShapesJson);
  // Sem os campos A1 (frame que termina no comboStep): yaw 0 e sem cápsulas.
  std::vector<uint8_t> old(bytes.begin(), bytes.end() - static_cast<long>(2 + 2 + p.hitShapesJson.size()));
  BasicAttackBroadcastPayload o;
  ASSERT_TRUE(decodeBasicAttackBroadcast(old, o));
  EXPECT_EQ(o.comboStep, 2);
  EXPECT_FLOAT_EQ(o.aimYawDeg, 0.f);
  EXPECT_TRUE(o.hitShapesJson.empty());
}
