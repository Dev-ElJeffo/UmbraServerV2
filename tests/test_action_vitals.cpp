// test_action_vitals.cpp — combate action A2/A3: estamina, corrida, guarda, parry e opcodes 164-166.
#include <gtest/gtest.h>

#include "zone/ActionVitals.hpp"
#include "zone/MovementProtocol.hpp"

using namespace Umbra::Zone;
namespace AV = Umbra::Zone::ActionVitals;

namespace {
AV::State fresh(const AV::Tuning& t, int64_t now = 1000) {
  AV::State s;
  AV::ensureInit(s, t, now);
  return s;
}
}  // namespace

TEST(ActionVitals, DashSpendsStaminaAsCharges) {
  AV::Tuning t;  // 100 de estamina, dash 25 = 4 cargas
  AV::State s = fresh(t);
  int64_t now = 1000;
  for (int i = 0; i < 4; ++i) {
    now += t.dashMinIntervalMs;
    EXPECT_EQ(AV::tryDash(s, t, now), AV::DashCheck::Ok) << "dash " << i;
  }
  now += t.dashMinIntervalMs;
  EXPECT_EQ(AV::tryDash(s, t, now), AV::DashCheck::NoStamina);
  EXPECT_GT(AV::msUntilDash(s, t, now), static_cast<uint32_t>(t.staminaRegenDelayMs));
}

TEST(ActionVitals, DashMinInterval) {
  AV::Tuning t;
  AV::State s = fresh(t);
  EXPECT_EQ(AV::tryDash(s, t, 1000), AV::DashCheck::Ok);
  EXPECT_EQ(AV::tryDash(s, t, 1000 + t.dashMinIntervalMs - 1), AV::DashCheck::TooSoon);
}

TEST(ActionVitals, StaminaRegenAfterDelay) {
  AV::Tuning t;
  AV::State s = fresh(t);
  AV::tryDash(s, t, 1000);
  const float after = s.stamina;
  AV::tick(s, t, 1000 + t.staminaRegenDelayMs - 100);  // ainda na pausa
  EXPECT_FLOAT_EQ(s.stamina, after);
  AV::tick(s, t, 1000 + t.staminaRegenDelayMs + 1000);  // 1 s depois da pausa (dt limitado a 1 s)
  EXPECT_GT(s.stamina, after);
  EXPECT_LE(s.stamina, t.staminaMax);
}

TEST(ActionVitals, SprintDrainsAndStops) {
  AV::Tuning t;
  t.sprintCostPerSec = 60.f;
  AV::State s = fresh(t);
  ASSERT_TRUE(AV::setSprint(s, t, 1000, true));
  AV::tick(s, t, 2000);
  EXPECT_TRUE(s.sprinting);
  const uint8_t ev = AV::tick(s, t, 3000);  // 100 - 60 - 60 < 0
  EXPECT_TRUE(ev & AV::kTickSprintStopped);
  EXPECT_FALSE(s.sprinting);
  EXPECT_TRUE(AV::sprintSpeedAllowed(s, 3000 + AV::kSprintSpeedGraceMs - 1));
  EXPECT_FALSE(AV::sprintSpeedAllowed(s, 3000 + AV::kSprintSpeedGraceMs + 1));
  // Abaixo do mínimo não volta a correr.
  EXPECT_FALSE(AV::setSprint(s, t, 3100, true));
}

TEST(ActionVitals, GuardDrainsWhileHeld) {
  AV::Tuning t;
  t.guardHoldDrainPerSec = 50.f;
  AV::State s = fresh(t);
  ASSERT_TRUE(AV::raiseGuard(s, t, 1000));
  AV::tick(s, t, 2000);
  EXPECT_TRUE(s.blocking);
  EXPECT_NEAR(s.guard, 50.f, 0.01f);
  const uint8_t ev = AV::tick(s, t, 3000);
  EXPECT_TRUE(ev & AV::kTickGuardDrained);
  EXPECT_FALSE(s.blocking);
  // Esgotar por tempo não quebra a guarda (sem atordoamento), mas exige o mínimo para erguer.
  EXPECT_FALSE(AV::isGuardBroken(s, 3000));
  EXPECT_FALSE(AV::raiseGuard(s, t, 3001));
}

TEST(ActionVitals, RaiseGuardStopsSprint) {
  AV::Tuning t;
  AV::State s = fresh(t);
  AV::setSprint(s, t, 1000, true);
  ASSERT_TRUE(AV::raiseGuard(s, t, 1100));
  EXPECT_FALSE(s.sprinting);
  EXPECT_FALSE(AV::setSprint(s, t, 1200, true));  // em guarda não corre
}

TEST(ActionVitals, FrontalCone) {
  // Defensor na origem olhando para +X, cone de 120° (±60°).
  EXPECT_TRUE(AV::isFrontal(0.f, 0.f, 0.f, 100.f, 0.f, 120));
  EXPECT_TRUE(AV::isFrontal(0.f, 0.f, 0.f, 100.f, 150.f, 120));   // ~56°
  EXPECT_FALSE(AV::isFrontal(0.f, 0.f, 0.f, 100.f, 200.f, 120));  // ~63°
  EXPECT_FALSE(AV::isFrontal(0.f, 0.f, 0.f, -100.f, 0.f, 120));   // costas
  EXPECT_TRUE(AV::isFrontal(180.f, 0.f, 0.f, -100.f, 0.f, 120));
  EXPECT_TRUE(AV::isFrontal(-170.f, 0.f, 0.f, -100.f, -10.f, 120));  // volta do ±180
}

TEST(ActionVitals, ParryInWindow) {
  AV::Tuning t;
  AV::State s = fresh(t);
  AV::raiseGuard(s, t, 1000);
  const auto out = AV::resolveIncoming(s, t, 1000 + t.parryWindowMs, 300, true);
  EXPECT_EQ(out.result, AV::BlockResult::Parried);
  EXPECT_EQ(out.damage, 0);
  EXPECT_FLOAT_EQ(s.guard, t.guardMax);  // parry não gasta guarda
}

TEST(ActionVitals, BlockReducesAndSpendsGuard) {
  AV::Tuning t;  // reduz 70%, gasta 50% do segurado
  AV::State s = fresh(t);
  AV::raiseGuard(s, t, 1000);
  const auto out = AV::resolveIncoming(s, t, 2000, 100, true);
  EXPECT_EQ(out.result, AV::BlockResult::Blocked);
  EXPECT_EQ(out.damage, 30);
  EXPECT_NEAR(s.guard, t.guardMax - 35.f, 0.01f);
  // Pelas costas: dano cheio, sem gastar guarda.
  const float g = s.guard;
  const auto back = AV::resolveIncoming(s, t, 2100, 100, false);
  EXPECT_EQ(back.result, AV::BlockResult::None);
  EXPECT_EQ(back.damage, 100);
  EXPECT_FLOAT_EQ(s.guard, g);
}

TEST(ActionVitals, GuardBreak) {
  AV::Tuning t;
  AV::State s = fresh(t);
  AV::raiseGuard(s, t, 1000);
  const auto out = AV::resolveIncoming(s, t, 2000, 1000, true);  // segura 700, gasta 350
  EXPECT_EQ(out.result, AV::BlockResult::Broken);
  EXPECT_EQ(out.damage, 300);
  EXPECT_FALSE(s.blocking);
  EXPECT_TRUE(AV::isGuardBroken(s, 2000 + t.guardBreakStunMs - 1));
  EXPECT_FALSE(AV::raiseGuard(s, t, 2500));
  // Quebrada: não regenera até o fim do atordoamento.
  AV::tick(s, t, 2000 + t.guardBreakStunMs - 1);
  EXPECT_FLOAT_EQ(s.guard, 0.f);
}

TEST(ActionVitals, SendOnlyWhenChanged) {
  AV::Tuning t;
  AV::State s = fresh(t);
  EXPECT_TRUE(AV::shouldSend(s, 1000));
  AV::markSent(s, 1000);
  EXPECT_FALSE(AV::shouldSend(s, 1300));
  AV::raiseGuard(s, t, 1300);
  EXPECT_TRUE(AV::shouldSend(s, 1300));  // bit mudou: na hora
  AV::markSent(s, 1300);
  AV::tick(s, t, 1400);
  EXPECT_FALSE(AV::shouldSend(s, 1400));  // valor mudou, mas < 200 ms
  AV::tick(s, t, 1600);
  EXPECT_TRUE(AV::shouldSend(s, 1600));
}

TEST(ActionVitalsProtocol, InputRoundTrip) {
  ActionInputPayload in;
  in.kind = static_cast<uint8_t>(ActionInputKind::Guard);
  in.active = true;
  const auto data = encodeActionInput(in);
  ASSERT_EQ(data.size(), kActionInputSize);
  EXPECT_EQ(data[0], 164);
  ActionInputPayload out;
  ASSERT_TRUE(decodeActionInput(data, out));
  EXPECT_EQ(out.kind, in.kind);
  EXPECT_TRUE(out.active);
  auto bad = data;
  bad[1] = 7;
  EXPECT_FALSE(decodeActionInput(bad, out));
}

TEST(ActionVitalsProtocol, StateAndConfigRoundTrip) {
  ActionVitalsStatePayload st;
  st.stamina10 = 755;
  st.guard10 = 1000;
  st.flags = AV::kFlagBlocking | AV::kFlagSprinting;
  auto data = encodeActionVitalsState(st);
  ASSERT_EQ(data.size(), kActionVitalsStateSize);
  EXPECT_EQ(data[0], 165);
  ActionVitalsStatePayload st2;
  ASSERT_TRUE(decodeActionVitalsState(data, st2));
  EXPECT_EQ(st2.stamina10, 755);
  EXPECT_EQ(st2.guard10, 1000);
  EXPECT_EQ(st2.flags, st.flags);

  ActionVitalsConfigPayload cfg;
  cfg.staminaMax = 120;
  cfg.parryWindowMs = 222;
  cfg.guardMoveSpeedPct = 40;
  data = encodeActionVitalsConfig(cfg);
  ASSERT_EQ(data.size(), kActionVitalsConfigSize);
  ActionVitalsConfigPayload cfg2;
  ASSERT_TRUE(decodeActionVitalsConfig(data, cfg2));
  EXPECT_EQ(cfg2.staminaMax, 120);
  EXPECT_EQ(cfg2.parryWindowMs, 222);
  EXPECT_EQ(cfg2.guardMoveSpeedPct, 40);
  EXPECT_FALSE(decodeActionVitalsState(data, st2));  // kind 1 não é estado
}

TEST(ActionVitalsProtocol, GuardEventRoundTrip) {
  GuardEventPayload ev;
  ev.playerId = 123456;
  ev.event = static_cast<uint8_t>(GuardEventKind::Parried);
  ev.sourceType = 2;
  ev.sourceId = 987654;
  const auto data = encodeGuardEvent(ev);
  ASSERT_EQ(data.size(), kGuardEventSize);
  GuardEventPayload out;
  ASSERT_TRUE(decodeGuardEvent(data, out));
  EXPECT_EQ(out.playerId, 123456u);
  EXPECT_EQ(out.event, ev.event);
  EXPECT_EQ(out.sourceType, 2);
  EXPECT_EQ(out.sourceId, 987654u);
}

// --- A8: defesa expandida (guarda frontal de skill, esquiva perfeita, 166 com duração) ---

TEST(ActionDefense, SkillGuardReducesOnlyFrontal) {
  AV::SkillGuard g;
  g.untilMs = 2000;
  g.pct = 60;
  EXPECT_EQ(AV::applySkillGuard(g, 1000, 100, true, 0), 40);
  EXPECT_EQ(AV::applySkillGuard(g, 1000, 100, false, 0), 100);  // costas/flanco passam
  EXPECT_EQ(AV::applySkillGuard(g, 1000, 100, true, AV::kGuardFlagUnblockable), 100);
  EXPECT_EQ(AV::applySkillGuard(g, 2000, 100, true, 0), 100);  // acabou
  AV::SkillGuard none;
  EXPECT_FALSE(AV::skillGuardActive(none, 0));
}

TEST(ActionDefense, PerfectDodgeWindow) {
  EXPECT_TRUE(AV::isPerfectDodge(1000, 1000, 120));
  EXPECT_TRUE(AV::isPerfectDodge(1000, 1120, 120));
  EXPECT_FALSE(AV::isPerfectDodge(1000, 1121, 120));
  EXPECT_FALSE(AV::isPerfectDodge(1000, 999, 120));
  EXPECT_FALSE(AV::isPerfectDodge(0, 50, 120));     // nunca deu dash
  EXPECT_FALSE(AV::isPerfectDodge(1000, 1000, 0));  // janela desligada
}

TEST(ActionDefense, RefundStaminaCapsAtMax) {
  AV::Tuning t;
  AV::State s = fresh(t);
  s.stamina = 30.f;
  AV::refundStamina(s, t, 25.f);
  EXPECT_FLOAT_EQ(s.stamina, 55.f);
  AV::refundStamina(s, t, 500.f);
  EXPECT_FLOAT_EQ(s.stamina, t.staminaMax);
}

TEST(ActionDefense, GuardEventTrailingDuration) {
  GuardEventPayload ev;
  ev.playerId = 9;
  ev.event = static_cast<uint8_t>(GuardEventKind::SkillGuard);
  ev.durationMs = 4000;
  const auto data = encodeGuardEvent(ev);
  ASSERT_EQ(data.size(), kGuardEventSizeWithDuration);
  GuardEventPayload out;
  ASSERT_TRUE(decodeGuardEvent(data, out));
  EXPECT_EQ(out.event, static_cast<uint8_t>(GuardEventKind::SkillGuard));
  EXPECT_EQ(out.durationMs, 4000);
  // Sem duração: frame antigo de 11 bytes, decodifica com 0.
  ev.durationMs = 0;
  const auto old = encodeGuardEvent(ev);
  ASSERT_EQ(old.size(), kGuardEventSize);
  ASSERT_TRUE(decodeGuardEvent(old, out));
  EXPECT_EQ(out.durationMs, 0);
}

TEST(ActionPoise, PoiseStateRoundTrip) {
  PoiseStatePayload p;
  p.targetType = 1;
  p.targetId = 123456;
  p.current = 40;
  p.max = 60;
  p.regenPerSec = 25;
  p.regenDelayMs = 3000;
  const auto data = encodePoiseState(p);
  ASSERT_EQ(data.size(), kPoiseStateSize);
  EXPECT_EQ(data[0], 168);
  PoiseStatePayload out;
  ASSERT_TRUE(decodePoiseState(data, out));
  EXPECT_EQ(out.targetType, 1);
  EXPECT_EQ(out.targetId, 123456u);
  EXPECT_EQ(out.current, 40);
  EXPECT_EQ(out.max, 60);
  EXPECT_EQ(out.regenPerSec, 25);
  EXPECT_EQ(out.regenDelayMs, 3000);
  // Frame curto é rejeitado.
  std::vector<uint8_t> shortFrame(data.begin(), data.begin() + 10);
  EXPECT_FALSE(decodePoiseState(shortFrame, out));
}
