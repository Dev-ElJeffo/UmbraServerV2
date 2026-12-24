// test_poise.cpp — A7 (equilíbrio): consumo, recuperação, cambaleio; estado no chão do CC KNOCKDOWN e i-frames.
#include <gtest/gtest.h>

#include "zone/PoiseRules.hpp"

namespace P = Umbra::Zone::Poise;

TEST(Poise, StaggerWhenBroken) {
  P::Config cfg;
  P::State s;
  EXPECT_EQ(P::applyHit(s, 1000, cfg, 40), P::Outcome::None);
  EXPECT_EQ(s.current, 60);
  EXPECT_EQ(P::applyHit(s, 1100, cfg, 40), P::Outcome::None);
  EXPECT_EQ(P::applyHit(s, 1200, cfg, 40), P::Outcome::Stagger);
  EXPECT_TRUE(P::isStaggered(s, 1300));
  EXPECT_FALSE(P::isStaggered(s, 1200 + cfg.staggerMs));
  EXPECT_EQ(s.current, s.max);
  // Imune logo depois de quebrar.
  EXPECT_EQ(P::applyHit(s, 1300, cfg, 500), P::Outcome::None);
}

TEST(Poise, KnockdownThenIframes) {
  P::Config cfg;
  P::State s;
  P::startKnockdown(s, 0, cfg, 0);  // 0 = cfg.knockdownMs
  EXPECT_EQ(s.current, s.max);      // derrubada não mexe no equilíbrio
  EXPECT_TRUE(P::isDowned(s, 100));
  EXPECT_FALSE(P::hasIframes(s, 100));
  EXPECT_EQ(P::adjustIncomingDamage(s, 100, cfg, 100), 70);
  const int64_t up = cfg.knockdownMs;
  EXPECT_FALSE(P::isDowned(s, up));
  EXPECT_TRUE(P::hasIframes(s, up));
  EXPECT_FALSE(P::hasIframes(s, up + cfg.getupIframesMs));
  EXPECT_EQ(P::ccBits(s, 100), P::kCcBitDowned);
  EXPECT_EQ(P::ccBits(s, up), P::kCcBitIframes);
  EXPECT_EQ(P::adjustIncomingDamage(s, up, cfg, 100), 100);
  // No chão o golpe não tira equilíbrio nem cambaleia.
  EXPECT_EQ(P::applyHit(s, 100, cfg, 9999), P::Outcome::None);
}

TEST(Poise, BreakOnlyStaggers) {
  P::Config cfg;
  P::State s;
  EXPECT_EQ(P::applyHit(s, 0, cfg, 9999), P::Outcome::Stagger);
  EXPECT_FALSE(P::isDowned(s, 10));
}

TEST(Poise, KnockdownCustomDuration) {
  P::Config cfg;
  P::State s;
  P::startKnockdown(s, 1000, cfg, 800);
  EXPECT_TRUE(P::isDowned(s, 1799));
  EXPECT_FALSE(P::isDowned(s, 1800));
  EXPECT_TRUE(P::hasIframes(s, 1800));
}

TEST(Poise, RegenAfterDelay) {
  P::Config cfg;
  P::State s;
  P::applyHit(s, 0, cfg, 50);
  P::regen(s, 2000, cfg);
  EXPECT_EQ(s.current, 50);  // ainda no atraso
  P::regen(s, 4000, cfg);    // 1 s depois do atraso: +25
  EXPECT_EQ(s.current, 75);
  P::regen(s, 10000, cfg);
  EXPECT_EQ(s.current, 100);
}

TEST(Poise, ImmuneWhenMaxZero) {
  P::Config cfg;
  P::State s;
  s.max = 0;
  EXPECT_EQ(P::applyHit(s, 0, cfg, 9999), P::Outcome::None);
  EXPECT_EQ(P::ccBits(s, 0), 0);
}

TEST(Poise, ConfigClamps) {
  P::Config c;
  c.staggerMs = 5;
  c.knockdownMs = 99999;
  c.downedDamagePct = -3;
  c = P::clampConfig(c);
  EXPECT_EQ(c.staggerMs, 100u);
  EXPECT_EQ(c.knockdownMs, 6000u);
  EXPECT_EQ(c.downedDamagePct, 0);
}
