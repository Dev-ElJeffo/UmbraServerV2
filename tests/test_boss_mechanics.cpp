// test_boss_mechanics.cpp — mecânicas de chefe (E6b): formas de cada padrão, acerto com zona segura,
// limites e o opcode 162. Ver src/zone/BossMechanicRules.hpp.
#include <gtest/gtest.h>

#include <cmath>
#include <set>

#include "zone/BossMechanicRules.hpp"
#include "zone/MovementProtocol.hpp"

using namespace Umbra::Zone;
using namespace Umbra::Zone::BossMech;

namespace {
MechanicDef make(Pattern p) {
  MechanicDef m;
  m.pattern = static_cast<uint8_t>(p);
  m.npcSkillId = 1;
  return m;
}
WaveContext ctxWithPlayers(size_t n) {
  WaveContext c;
  for (size_t i = 0; i < n; ++i) {
    c.players.push_back({static_cast<uint32_t>(10 + i), 500.f * static_cast<float>(i + 1), 0.f, 0.f});
  }
  return c;
}
}  // namespace

TEST(BossMechClamp, KeepsSaneRanges) {
  MechanicDef m;
  m.pattern = 99;
  m.trigger = 2;
  m.triggerHpPct = 0;
  m.waves = 200;
  m.telegraphMs = 10;
  m.radius = 100.f;
  m.innerRadius = 500.f;
  m.count = 200;
  m.flags = 0xFF;
  clampMechanic(m);
  EXPECT_EQ(m.pattern, 6);
  EXPECT_EQ(m.triggerHpPct, 1);  // gatilho por vida precisa de 1..99
  EXPECT_EQ(m.waves, kMaxWaves);
  EXPECT_EQ(m.telegraphMs, 300u);
  EXPECT_FLOAT_EQ(m.innerRadius, 50.f);  // interno sempre 50 uu menor que o externo
  EXPECT_EQ(m.count, kMaxShapesPerWave);
  EXPECT_EQ(m.flags, kFlagLockBoss | kFlagBossLeaps);
}

TEST(BossMechTiming, DurationAndHealthTrigger) {
  MechanicDef m;
  m.waves = 3;
  m.waveIntervalMs = 1000;
  m.telegraphMs = 1500;
  EXPECT_EQ(mechanicDurationMs(m), 3500);
  EXPECT_TRUE(healthTriggerDue(30, 300, 1000));
  EXPECT_FALSE(healthTriggerDue(30, 301, 1000));
  EXPECT_FALSE(healthTriggerDue(0, 0, 1000));  // 0 = nunca
}

TEST(BossMechPlayerCircles, AllOrCount) {
  MechanicDef m = make(Pattern::PlayerCircles);
  m.radius = 250.f;
  WaveContext c = ctxWithPlayers(4);
  EXPECT_EQ(buildWave(m, c).size(), 4u);  // 0 = todos
  m.count = 2;
  const auto two = buildWave(m, c);
  ASSERT_EQ(two.size(), 2u);
  EXPECT_FLOAT_EQ(two[0].a, 250.f);
  EXPECT_TRUE(buildWave(m, WaveContext{}).empty());  // ninguém perto: onda vazia
}

TEST(BossMechPlayerCircles, LeapPicksDifferentPlayersPerWave) {
  MechanicDef m = make(Pattern::PlayerCircles);
  m.flags = kFlagBossLeaps;
  WaveContext c = ctxWithPlayers(3);
  c.seed = 7;
  std::set<float> xs;
  for (uint32_t w = 0; w < 3; ++w) {
    c.waveIndex = w;
    const auto s = buildWave(m, c);
    ASSERT_EQ(s.size(), 1u);
    xs.insert(s[0].x);
  }
  EXPECT_EQ(xs.size(), 3u);
}

TEST(BossMechRing, SafeInsideAndOutside) {
  MechanicDef m = make(Pattern::Ring);
  m.innerRadius = 300.f;
  m.radius = 900.f;
  WaveContext c;
  const auto s = buildWave(m, c);
  ASSERT_EQ(s.size(), 1u);
  EXPECT_EQ(s[0].kind, ShapeKind::Ring);
  EXPECT_FALSE(waveHits(s, 100.f, 0.f, 0.f));   // colado no chefe
  EXPECT_TRUE(waveHits(s, 600.f, 0.f, 0.f));    // no anel
  EXPECT_FALSE(waveHits(s, 1200.f, 0.f, 0.f));  // longe
}

TEST(BossMechRing, ExpandsPerWave) {
  MechanicDef m = make(Pattern::Ring);
  m.innerRadius = 0.f;
  m.radius = 300.f;
  m.waveStep = 300.f;
  WaveContext c;
  c.waveIndex = 2;
  const auto s = buildWave(m, c);
  ASSERT_EQ(s.size(), 1u);
  EXPECT_FLOAT_EQ(s[0].a, 900.f);
  EXPECT_FLOAT_EQ(s[0].b, 600.f);
  EXPECT_FALSE(waveHits(s, 100.f, 0.f, 0.f));  // a onda já passou do centro
  EXPECT_TRUE(waveHits(s, 750.f, 0.f, 0.f));
}

TEST(BossMechCross, LinesRotatePerWave) {
  MechanicDef m = make(Pattern::CrossLines);
  m.count = 4;
  m.length = 1000.f;
  m.width = 200.f;
  m.waveStep = 45.f;
  WaveContext c;
  auto s0 = buildWave(m, c);
  ASSERT_EQ(s0.size(), 4u);
  EXPECT_TRUE(waveHits(s0, 500.f, 0.f, 0.f));     // na linha de 0°
  EXPECT_FALSE(waveHits(s0, 400.f, 400.f, 0.f));  // na diagonal (entre as linhas)
  c.waveIndex = 1;
  auto s1 = buildWave(m, c);
  EXPECT_FALSE(waveHits(s1, 500.f, 0.f, 0.f));
  EXPECT_TRUE(waveHits(s1, 400.f, 400.f, 0.f));
}

TEST(BossMechCones, CountAndAngle) {
  MechanicDef m = make(Pattern::RotatingCones);
  m.count = 2;
  m.length = 800.f;
  m.angleDeg = 60.f;
  WaveContext c;
  const auto s = buildWave(m, c);
  ASSERT_EQ(s.size(), 2u);
  EXPECT_EQ(s[0].kind, ShapeKind::Cone);
  EXPECT_TRUE(waveHits(s, 500.f, 0.f, 0.f));
  EXPECT_TRUE(waveHits(s, -500.f, 0.f, 0.f));  // 2º cone a 180°
  EXPECT_FALSE(waveHits(s, 0.f, 500.f, 0.f));
}

TEST(BossMechRain, DeterministicAndInsideRoom) {
  MechanicDef m = make(Pattern::Rain);
  m.count = 8;
  m.radius = 300.f;
  m.areaRadius = 1500.f;
  WaveContext c;
  c.roomX = 1000.f;
  c.seed = 42;
  const auto a = buildWave(m, c);
  const auto b = buildWave(m, c);
  ASSERT_EQ(a.size(), 8u);
  for (size_t i = 0; i < a.size(); ++i) {
    EXPECT_FLOAT_EQ(a[i].x, b[i].x);
    const float d = std::hypot(a[i].x - 1000.f, a[i].y);
    EXPECT_LE(d, 1500.f);
  }
  c.waveIndex = 1;
  const auto next = buildWave(m, c);
  EXPECT_NE(next[0].x, a[0].x);  // outra onda, outros lugares
}

TEST(BossMechRoomSafe, SafeZoneProtects) {
  MechanicDef m = make(Pattern::RoomSafe);
  m.count = 1;
  m.radius = 350.f;
  m.areaRadius = 2000.f;
  WaveContext c;
  c.seed = 3;
  const auto s = buildWave(m, c);
  ASSERT_EQ(s.size(), 2u);
  const MechShape& safe = s[1];
  EXPECT_TRUE(safe.safe);
  EXPECT_LE(std::hypot(safe.x, safe.y) + safe.a, 2000.f * 0.65f + 1.f);
  EXPECT_FALSE(waveHits(s, safe.x, safe.y, 0.f));             // na zona segura
  // Do outro lado da sala (1700 uu do centro, oposto à zona segura): perigo.
  const float len = std::hypot(safe.x, safe.y);
  const float ox = len > 1.f ? -safe.x / len : 1.f, oy = len > 1.f ? -safe.y / len : 0.f;
  EXPECT_TRUE(waveHits(s, ox * 1700.f, oy * 1700.f, 0.f));
  EXPECT_FALSE(waveHits(s, 2500.f, 0.f, 0.f));                // fora da sala
  EXPECT_FALSE(waveHits(s, safe.x, safe.y, 900.f));           // outro andar
}

TEST(BossMechProtocol, RoundTrip162) {
  BossMechanicPayload p;
  p.npcId = 9001;
  p.runId = 77;
  p.wave = 1;
  p.waveCount = 3;
  p.telegraphMs = 1500;
  p.announce = "Mordrek prende vocês!";
  p.hitVfxPath = "/Game/VFX/X.X";
  p.shapes.push_back({1, 0, 10.f, 20.f, 30.f, 0.f, 900.f, 300.f});
  p.shapes.push_back({0, 1, -5.f, 6.f, 7.f, 45.f, 350.f, 0.f});
  const auto bytes = encodeBossMechanic(p);
  EXPECT_EQ(bytes[0], 162);
  BossMechanicPayload q;
  ASSERT_TRUE(decodeBossMechanic(bytes, q));
  EXPECT_EQ(q.npcId, 9001u);
  EXPECT_EQ(q.runId, 77);
  EXPECT_EQ(q.wave, 1);
  EXPECT_EQ(q.waveCount, 3);
  EXPECT_EQ(q.telegraphMs, 1500);
  EXPECT_EQ(q.announce, p.announce);
  EXPECT_EQ(q.hitVfxPath, p.hitVfxPath);
  ASSERT_EQ(q.shapes.size(), 2u);
  EXPECT_EQ(q.shapes[0].kind, 1);
  EXPECT_FLOAT_EQ(q.shapes[0].b, 300.f);
  EXPECT_EQ(q.shapes[1].safe, 1);
  EXPECT_FLOAT_EQ(q.shapes[1].yawDeg, 45.f);
  // Frame cortado: rejeita.
  std::vector<uint8_t> cut(bytes.begin(), bytes.end() - 5);
  EXPECT_FALSE(decodeBossMechanic(cut, q));
}
