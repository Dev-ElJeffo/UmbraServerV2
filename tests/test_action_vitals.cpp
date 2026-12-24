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

// ---- A10: golpe carregado e fúria ----

TEST(ActionCharge, LevelGrowsWithServerClockAndCapsAtOne) {
  AV::Tuning t;
  AV::State s = fresh(t);
  ASSERT_TRUE(AV::startCharge(s, 1000, 1200, 10.f, 100));
  EXPECT_TRUE(s.charge.active);
  EXPECT_NEAR(AV::chargeLevel(s.charge, 1600), 0.5f, 0.001f);
  EXPECT_FLOAT_EQ(AV::chargeLevel(s.charge, 5000), 1.f);
  EXPECT_NEAR(AV::endCharge(s, 1600), 0.5f, 0.001f);
  EXPECT_FALSE(s.charge.active);
  EXPECT_FLOAT_EQ(AV::chargeLevel(s.charge, 1700), 0.f);
}

TEST(ActionCharge, RefusedWithGuardOrWithoutChargeOnTheBasic) {
  AV::Tuning t;
  AV::State s = fresh(t);
  EXPECT_FALSE(AV::startCharge(s, 1000, 0, 10.f));  // básico sem carga
  ASSERT_TRUE(AV::raiseGuard(s, t, 1000));
  EXPECT_FALSE(AV::startCharge(s, 1100, 1200, 10.f));
}

TEST(ActionCharge, ChargeStopsSprintAndRefusesIt) {
  AV::Tuning t;
  AV::State s = fresh(t);
  ASSERT_TRUE(AV::setSprint(s, t, 1000, true));
  ASSERT_TRUE(AV::startCharge(s, 1100, 1200, 10.f));
  EXPECT_FALSE(s.sprinting);
  EXPECT_FALSE(AV::setSprint(s, t, 1200, true));
  AV::endCharge(s, 1300);
  EXPECT_TRUE(AV::setSprint(s, t, 1400, true));
}

TEST(ActionCharge, StaminaRunsOutAndDropsTheCharge) {
  AV::Tuning t;
  t.staminaMax = 10.f;
  AV::State s = fresh(t);
  s.lastTickMs = 1000;
  ASSERT_TRUE(AV::startCharge(s, 1000, 3000, 20.f));
  EXPECT_EQ(AV::tick(s, t, 1300) & AV::kTickChargeStopped, 0);
  EXPECT_NE(AV::tick(s, t, 1700) & AV::kTickChargeStopped, 0);
  EXPECT_FALSE(s.charge.active);
  EXPECT_FLOAT_EQ(s.stamina, 0.f);
}

TEST(ActionCharge, MultiplierIsLinearFromHundredPercent) {
  EXPECT_FLOAT_EQ(AV::chargeMult(0.f, 250), 1.f);
  EXPECT_FLOAT_EQ(AV::chargeMult(0.5f, 250), 1.75f);
  EXPECT_FLOAT_EQ(AV::chargeMult(1.f, 250), 2.5f);
  EXPECT_FLOAT_EQ(AV::chargeMult(1.f, 50), 1.f);  // abaixo de 100% vira 100%
}

TEST(ActionFury, GainsDecaysAndFeedsDamage) {
  AV::Tuning t;
  AV::State s = fresh(t);
  AV::FuryTuning f;
  f.enabled = true;
  f.max = 100.f;
  f.decayPerSec = 10.f;
  f.decayDelayMs = 1000;
  f.damagePctAtMax = 20;
  f.chargeBonusPctAtMax = 50;
  AV::setFuryTuning(s, f);
  s.lastTickMs = 1000;
  AV::gainFury(s, 150.f, 1000);  // passa do máximo
  EXPECT_FLOAT_EQ(s.fury, 100.f);
  EXPECT_EQ(AV::furyDamagePct(s), 20);
  AV::tick(s, t, 1500);  // ainda dentro do atraso
  EXPECT_FLOAT_EQ(s.fury, 100.f);
  AV::tick(s, t, 2500);  // 1 s depois do atraso começar (dt máx 1 s)
  EXPECT_LT(s.fury, 100.f);
  AV::gainFury(s, 100.f, 2500);
  EXPECT_EQ(AV::consumeFuryForCharge(s), 50);
  EXPECT_FLOAT_EQ(s.fury, 0.f);
}

TEST(ActionFury, ClassWithoutFuryStaysAtZero) {
  AV::Tuning t;
  AV::State s = fresh(t);
  AV::gainFury(s, 50.f, 1000);
  EXPECT_FLOAT_EQ(s.fury, 0.f);
  EXPECT_EQ(AV::furyDamagePct(s), 0);
}

TEST(ActionFury, VitalsStateTrailingFury) {
  ActionVitalsStatePayload p;
  p.stamina10 = 500;
  p.guard10 = 900;
  p.flags = AV::kFlagCharging;
  const auto old = encodeActionVitalsState(p);
  ASSERT_EQ(old.size(), kActionVitalsStateSize);  // sem fúria = frame antigo
  p.fury10 = 425;
  p.furyMax = 100;
  const auto data = encodeActionVitalsState(p);
  ASSERT_EQ(data.size(), kActionVitalsStateSizeWithFury);
  ActionVitalsStatePayload out;
  ASSERT_TRUE(decodeActionVitalsState(data, out));
  EXPECT_EQ(out.fury10, 425);
  EXPECT_EQ(out.furyMax, 100);
  EXPECT_EQ(out.flags, AV::kFlagCharging);
  ASSERT_TRUE(decodeActionVitalsState(old, out));
  EXPECT_EQ(out.furyMax, 0);
}

TEST(ActionCharge, BasicBroadcastTrailingChargePct) {
  BasicAttackBroadcastPayload p;
  p.sourcePlayerId = 7;
  p.classId = 1;
  p.castAnimPath = "/Game/A.A";
  p.comboStep = 0;
  p.chargePct = 80;  // reach 0: com carga, reach/arc vão mesmo assim
  const auto data = encodeBasicAttackBroadcast(p);
  BasicAttackBroadcastPayload out;
  ASSERT_TRUE(decodeBasicAttackBroadcast(data, out));
  EXPECT_EQ(out.chargePct, 80);
  EXPECT_EQ(out.strikeReach, 0);
  p.chargePct = 0;
  ASSERT_TRUE(decodeBasicAttackBroadcast(encodeBasicAttackBroadcast(p), out));
  EXPECT_EQ(out.chargePct, 0);
}

TEST(ActionCharge, ActionInputAcceptsChargeKind) {
  ActionInputPayload in;
  in.kind = static_cast<uint8_t>(ActionInputKind::Charge);
  in.active = true;
  ActionInputPayload out;
  ASSERT_TRUE(decodeActionInput(encodeActionInput(in), out));
  EXPECT_EQ(out.kind, 2);
  EXPECT_TRUE(out.active);
  std::vector<uint8_t> bad = {164, 3, 1};
  EXPECT_FALSE(decodeActionInput(bad, out));
}

// ---- A10 (Templar/Martial): guarda e parry da classe ----

TEST(ActionClassGuard, ZeroKeepsTheFormulas) {
  AV::Tuning t;
  const AV::Tuning c = AV::withClassGuard(t, AV::ClassGuardTuning{});
  EXPECT_EQ(c.guardMoveSpeedPct, t.guardMoveSpeedPct);
  EXPECT_EQ(c.blockReductionPct, t.blockReductionPct);
  EXPECT_EQ(c.parryWindowMs, t.parryWindowMs);
}

TEST(ActionClassGuard, TemplarBlocksMoreAndWalksFaster) {
  AV::Tuning t;
  t.blockReductionPct = 60;
  t.guardMoveSpeedPct = 50;
  AV::ClassGuardTuning g;
  g.guardMoveSpeedPct = 80;
  g.blockReductionBonusPct = 50;  // passa de 100: trava em 100
  const AV::Tuning c = AV::withClassGuard(t, g);
  EXPECT_EQ(c.guardMoveSpeedPct, 80);
  EXPECT_EQ(c.blockReductionPct, 100);
}

TEST(ActionClassGuard, LongerParryWindowCatchesLaterHit) {
  AV::Tuning t;
  t.parryWindowMs = 150;
  AV::ClassGuardTuning g;
  g.parryWindowBonusMs = 60;
  const AV::Tuning c = AV::withClassGuard(t, g);
  AV::State a = fresh(t);
  AV::State b = fresh(t);
  ASSERT_TRUE(AV::raiseGuard(a, t, 1000));
  ASSERT_TRUE(AV::raiseGuard(b, c, 1000));
  EXPECT_EQ(AV::resolveIncoming(a, t, 1200, 100, true).result, AV::BlockResult::Blocked);
  EXPECT_EQ(AV::resolveIncoming(b, c, 1200, 100, true).result, AV::BlockResult::Parried);
}

TEST(ActionClassGuard, AmbushCritAndBackDamage) {
  AV::ClassGuardTuning c;
  c.ambushCritPct = 100;
  c.ambushBackDamagePct = 50;
  int32_t dmg = 130;  // costas da classe
  int32_t crit = 10;
  AV::applyAmbush(c, true, dmg, crit);
  EXPECT_EQ(crit, 100);
  EXPECT_EQ(dmg, 195);
  int32_t dmgFront = 100;
  int32_t critFront = 0;
  AV::applyAmbush(c, false, dmgFront, critFront);
  EXPECT_EQ(dmgFront, 100);
  EXPECT_EQ(critFront, 100);
}
