// ActionVitals.hpp — estamina, corrida e guarda do combate action (A2/A3, opcodes 164-166).
// Regras puras (sem rede nem banco), para o CombatCoreEngine e os testes. PLANO_COMBATE_ACTION_UE561 §4.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Umbra {
namespace Zone {
namespace ActionVitals {

/** Manager → Fórmulas de combate → Estamina / Guarda (combat_formula_settings). */
struct Tuning {
  float staminaMax = 100.f;
  float staminaRegenPerSec = 20.f;
  int32_t staminaRegenDelayMs = 800;
  float dashCost = 25.f;
  int32_t dashMinIntervalMs = 350;
  float sprintCostPerSec = 12.f;
  float sprintMinStamina = 10.f;
  int32_t sprintSpeedPct = 150;
  float guardMax = 100.f;
  float guardMinToRaise = 20.f;
  float guardHoldDrainPerSec = 5.f;
  int32_t blockReductionPct = 70;
  int32_t blockAngleDeg = 120;
  int32_t guardDamageFactorPct = 50;
  float guardRegenPerSec = 15.f;
  int32_t guardRegenDelayMs = 1500;
  int32_t guardBreakStunMs = 1200;
  int32_t parryWindowMs = 150;
  int32_t parryStunMs = 800;
  int32_t guardMoveSpeedPct = 50;
  // A8: esquiva perfeita (golpe que cai nos primeiros N ms do dash).
  int32_t perfectDodgeWindowMs = 120;
  float perfectDodgeStamina = 25.f;   // estamina devolvida
  int32_t perfectDodgeCritPct = 100;  // chance de crítico a mais no próximo golpe (100 = garantido)
  int32_t perfectDodgeBonusMs = 2000; // quanto tempo o próximo golpe ainda leva o bônus
};

/** Depois de parar a corrida, o teto de velocidade da zone ainda aceita a corrida por este tempo. */
constexpr int64_t kSprintSpeedGraceMs = 600;

// Bits do estado no 165.
constexpr uint8_t kFlagSprinting = 0x01;
constexpr uint8_t kFlagBlocking = 0x02;
constexpr uint8_t kFlagGuardBroken = 0x04;

// O que o tick mudou (o engine avisa o cliente/AOI).
constexpr uint8_t kTickSprintStopped = 0x01;
constexpr uint8_t kTickGuardDrained = 0x02;

struct State {
  bool init = false;
  float stamina = 0.f;
  float guard = 0.f;
  bool sprinting = false;
  int64_t sprintEndMs = 0;
  bool blocking = false;
  int64_t blockStartMs = 0;
  int64_t lastStaminaUseMs = 0;
  int64_t lastGuardUseMs = 0;
  int64_t guardBrokenUntilMs = 0;
  int64_t lastDashMs = 0;
  int64_t lastTickMs = 0;
  // Último 165 enviado (quantizado), para mandar só quando muda.
  uint16_t sentStamina10 = 0xFFFF;
  uint16_t sentGuard10 = 0xFFFF;
  uint8_t sentFlags = 0xFF;
  int64_t lastSentMs = 0;
};

inline void ensureInit(State& s, const Tuning& t, int64_t now) {
  if (!s.init) {
    s.init = true;
    s.stamina = t.staminaMax;
    s.guard = t.guardMax;
    s.lastTickMs = now;
  }
  // Máximo reduzido no Manager: corta o excedente.
  s.stamina = std::min(s.stamina, t.staminaMax);
  s.guard = std::min(s.guard, t.guardMax);
}

inline bool isGuardBroken(const State& s, int64_t now) { return now < s.guardBrokenUntilMs; }

inline uint8_t flagsOf(const State& s, int64_t now) {
  uint8_t f = 0;
  if (s.sprinting) f |= kFlagSprinting;
  if (s.blocking) f |= kFlagBlocking;
  if (isGuardBroken(s, now)) f |= kFlagGuardBroken;
  return f;
}

inline void stopSprint(State& s, int64_t now) {
  if (!s.sprinting) return;
  s.sprinting = false;
  s.sprintEndMs = now;
}

/** Corrida (164 kind 0). Liga só com estamina mínima e sem guarda erguida. */
inline bool setSprint(State& s, const Tuning& t, int64_t now, bool on) {
  if (!on) {
    stopSprint(s, now);
    return true;
  }
  if (s.sprinting) return true;
  if (s.blocking || s.stamina < t.sprintMinStamina) return false;
  s.sprinting = true;
  s.lastStaminaUseMs = now;
  return true;
}

/** Correndo agora, ou parou há pouco (o cliente ainda desacelera). */
inline bool sprintSpeedAllowed(const State& s, int64_t now) {
  return s.sprinting || (s.sprintEndMs > 0 && now - s.sprintEndMs < kSprintSpeedGraceMs);
}

/** Avança o tempo: a corrida e a guarda erguida gastam; a regeneração vem depois da pausa. */
inline uint8_t tick(State& s, const Tuning& t, int64_t now) {
  uint8_t events = 0;
  const float dt = static_cast<float>(std::clamp<int64_t>(now - s.lastTickMs, 0, 1000)) / 1000.f;
  s.lastTickMs = now;
  if (s.sprinting) {
    s.stamina -= t.sprintCostPerSec * dt;
    s.lastStaminaUseMs = now;
    if (s.stamina <= 0.f) {
      s.stamina = 0.f;
      stopSprint(s, now);
      events |= kTickSprintStopped;
    }
  } else if (now - s.lastStaminaUseMs >= t.staminaRegenDelayMs) {
    s.stamina = std::min(t.staminaMax, s.stamina + t.staminaRegenPerSec * dt);
  }
  if (s.blocking) {
    // A guarda erguida se esgota sozinha: ninguém fica em guarda para sempre.
    s.guard -= t.guardHoldDrainPerSec * dt;
    s.lastGuardUseMs = now;
    if (s.guard <= 0.f) {
      s.guard = 0.f;
      s.blocking = false;
      events |= kTickGuardDrained;
    }
  } else if (!isGuardBroken(s, now) && now - s.lastGuardUseMs >= t.guardRegenDelayMs) {
    s.guard = std::min(t.guardMax, s.guard + t.guardRegenPerSec * dt);
  }
  return events;
}

enum class DashCheck : uint8_t { Ok = 0, TooSoon = 1, NoStamina = 2 };

/** Dash (149): gasta estamina; o intervalo mínimo evita dois dashes no mesmo instante. */
inline DashCheck tryDash(State& s, const Tuning& t, int64_t now) {
  if (s.lastDashMs > 0 && now - s.lastDashMs < t.dashMinIntervalMs) return DashCheck::TooSoon;
  if (s.stamina + 0.001f < t.dashCost) return DashCheck::NoStamina;
  s.stamina = std::max(0.f, s.stamina - t.dashCost);
  s.lastStaminaUseMs = now;
  s.lastDashMs = now;
  return DashCheck::Ok;
}

/** Tempo (ms) até ter estamina para um dash, contando a pausa antes da regeneração. */
inline uint32_t msUntilDash(const State& s, const Tuning& t, int64_t now) {
  const float missing = t.dashCost - s.stamina;
  if (missing <= 0.f) return 0;
  if (t.staminaRegenPerSec <= 0.f) return 60000;
  const int64_t waitDelay = std::max<int64_t>(0, t.staminaRegenDelayMs - (now - s.lastStaminaUseMs));
  return static_cast<uint32_t>(waitDelay + static_cast<int64_t>(std::ceil(missing / t.staminaRegenPerSec * 1000.f)));
}

/** Ergue a guarda (164 kind 1). Recusa com a guarda quebrada ou abaixo do mínimo. */
inline bool raiseGuard(State& s, const Tuning& t, int64_t now) {
  if (s.blocking) return true;
  if (isGuardBroken(s, now) || s.guard < t.guardMinToRaise) return false;
  s.blocking = true;
  s.blockStartMs = now;
  s.lastGuardUseMs = now;
  stopSprint(s, now);
  return true;
}

/** Baixa a guarda. true se estava erguida. */
inline bool lowerGuard(State& s, int64_t now) {
  if (!s.blocking) return false;
  s.blocking = false;
  s.lastGuardUseMs = now;
  return true;
}

/** Atacante dentro do cone frontal do defensor (yaw em graus; o cone total é angleDeg). */
inline bool isFrontal(float defYawDeg, float defX, float defY, float srcX, float srcY, int32_t angleDeg) {
  const float dx = srcX - defX;
  const float dy = srcY - defY;
  if (dx * dx + dy * dy < 1.f) return true;  // colado: vale como frontal
  const float toSrc = std::atan2(dy, dx) * 57.29578f;
  float diff = std::fmod(toSrc - defYawDeg + 540.f, 360.f) - 180.f;
  return std::fabs(diff) <= static_cast<float>(std::clamp(angleDeg, 0, 360)) * 0.5f;
}

enum class BlockResult : uint8_t { None = 0, Blocked = 1, Parried = 2, Broken = 3 };

struct BlockOutcome {
  BlockResult result = BlockResult::None;
  int32_t damage = 0;  // dano que sobra (positivo)
};

/** A5: flags do golpe recebido (iguais a NpcStrike::StrikeFlags). */
constexpr uint8_t kGuardFlagUnblockable = 0x01;
constexpr uint8_t kGuardFlagUnparryable = 0x02;

/**
 * Golpe recebido (dano positivo). Guarda erguida + frontal: no início do bloqueio é parry (dano zero,
 * sem gastar guarda); depois reduz o dano e gasta guarda pelo que segurou. Guarda zerada = quebra.
 * A5: imbloqueável passa direto (sem gastar guarda); inaparável trata a janela de parry como bloqueio.
 */
inline BlockOutcome resolveIncoming(State& s, const Tuning& t, int64_t now, int32_t damage, bool frontal,
                                    uint8_t guardFlags = 0) {
  BlockOutcome out;
  out.damage = damage;
  if (!s.blocking || !frontal || damage <= 0) return out;
  if (guardFlags & kGuardFlagUnblockable) return out;
  if (!(guardFlags & kGuardFlagUnparryable) && now - s.blockStartMs <= t.parryWindowMs) {
    out.result = BlockResult::Parried;
    out.damage = 0;
    return out;
  }
  const int32_t pct = std::clamp(t.blockReductionPct, 0, 100);
  out.damage = static_cast<int32_t>(std::lround(static_cast<double>(damage) * (100 - pct) / 100.0));
  const int32_t held = damage - out.damage;
  s.guard -= static_cast<float>(held) * static_cast<float>(std::max(0, t.guardDamageFactorPct)) / 100.f;
  s.lastGuardUseMs = now;
  out.result = BlockResult::Blocked;
  if (s.guard <= 0.f) {
    s.guard = 0.f;
    s.blocking = false;
    s.guardBrokenUntilMs = now + std::max(0, t.guardBreakStunMs);
    out.result = BlockResult::Broken;
  }
  return out;
}

// ---------------------------------------------------------------------------
// A8 — defesa expandida: guarda frontal de skill e esquiva perfeita.
// ---------------------------------------------------------------------------

/** Guarda frontal ligada por skill (skills.frontal_guard_ms/pct): sem RMB, sem gastar a guarda, sem parry. */
struct SkillGuard {
  int64_t untilMs = 0;
  int32_t pct = 0;
};

inline bool skillGuardActive(const SkillGuard& g, int64_t now) { return g.pct > 0 && now < g.untilMs; }

/** Dano (positivo) depois da guarda da skill. Imbloqueável e golpe pelas costas/flanco passam direto. */
inline int32_t applySkillGuard(const SkillGuard& g, int64_t now, int32_t damage, bool frontal, uint8_t guardFlags) {
  if (damage <= 0 || !frontal || !skillGuardActive(g, now) || (guardFlags & kGuardFlagUnblockable)) return damage;
  const int32_t pct = std::clamp(g.pct, 0, 100);
  return static_cast<int32_t>(std::lround(static_cast<double>(damage) * (100 - pct) / 100.0));
}

/** Golpe que caiu nos i-frames do dash: perfeita se veio nos primeiros windowMs do dash. */
inline bool isPerfectDodge(int64_t dashStartMs, int64_t now, int32_t windowMs) {
  return dashStartMs > 0 && windowMs > 0 && now >= dashStartMs && now - dashStartMs <= windowMs;
}

/** Devolve estamina (esquiva perfeita), sem passar do máximo. */
inline void refundStamina(State& s, const Tuning& t, float amount) {
  if (amount <= 0.f) return;
  s.stamina = std::min(t.staminaMax, s.stamina + amount);
}

inline uint16_t quantize10(float v) {
  return static_cast<uint16_t>(std::clamp(std::lround(v * 10.f), 0L, 65535L));
}

/** Manda o 165? Bits mudaram (na hora) ou valores mudaram (no máximo a cada 200 ms). */
inline bool shouldSend(const State& s, int64_t now) {
  const uint8_t flags = flagsOf(s, now);
  if (flags != s.sentFlags) return true;
  const bool changed = quantize10(s.stamina) != s.sentStamina10 || quantize10(s.guard) != s.sentGuard10;
  return changed && now - s.lastSentMs >= 200;
}

inline void markSent(State& s, int64_t now) {
  s.sentFlags = flagsOf(s, now);
  s.sentStamina10 = quantize10(s.stamina);
  s.sentGuard10 = quantize10(s.guard);
  s.lastSentMs = now;
}

}  // namespace ActionVitals
}  // namespace Zone
}  // namespace Umbra
