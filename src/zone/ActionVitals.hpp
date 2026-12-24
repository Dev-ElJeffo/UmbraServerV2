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

/**
 * A10: fúria da classe (Manager → Classes → Fúria). Sobe ao bloquear/aparar/apanhar, cai depois de um tempo sem
 * subir, dá dano extra proporcional e o golpe carregado no máximo a consome inteira para somar o bônus dela.
 */
struct FuryTuning {
  bool enabled = false;
  float max = 100.f;
  float perBlock = 4.f;          // por 10 pontos de guarda gastos no bloqueio
  float perParry = 20.f;
  float perHitTaken = 2.f;
  float decayPerSec = 8.f;
  int32_t decayDelayMs = 4000;
  int32_t damagePctAtMax = 15;   // dano extra com a fúria cheia (pontos de %)
  int32_t chargeBonusPctAtMax = 50;  // golpe carregado no máximo: dano extra consumindo a fúria cheia
};

/**
 * A10 (Templar/Martial): guarda e parry próprios da classe (Manager → Classes; colunas guard_move_speed_pct, block_reduction_bonus_pct e parry_* em classes).
 * Zero = usa as Fórmulas. O contra-golpe reaproveita o crítico da esquiva perfeita (A8).
 */
struct ClassGuardTuning {
  int32_t guardMoveSpeedPct = 0;       // velocidade andando com a guarda (0 = Fórmulas)
  int32_t blockReductionBonusPct = 0;  // pontos de % a mais de redução no bloqueio
  int32_t parryWindowBonusMs = 0;      // janela de parry a mais
  int32_t parryCounterMs = 0;          // depois do parry, janela do contra-golpe (0 = sem)
  int32_t parryCounterCritPct = 0;     // crítico extra do contra-golpe
  bool parryComboSkip = false;         // Martial: o próximo básico pula para a última etapa do combo
  // A10 (Assassin): esquiva perfeita mais longa e emboscada (atacar saindo da furtividade).
  int32_t perfectDodgeBonusMs = 0;     // janela da esquiva perfeita a mais
  int32_t ambushMs = 0;                // depois de quebrar a furtividade atacando, janela da emboscada (0 = sem)
  int32_t ambushCritPct = 0;           // crítico extra na emboscada (100 = garantido)
  int32_t ambushBackDamagePct = 0;     // dano a mais (%) na emboscada pelas costas
};

/**
 * A10 (Assassin): golpe dentro da emboscada. Soma o crítico (até 100) e, pelas costas, multiplica o dano
 * de posição (100 = normal) pelo bônus da classe.
 */
inline void applyAmbush(const ClassGuardTuning& c, bool fromBack, int32_t& damagePct, int32_t& critPct) {
  critPct = std::clamp(critPct + c.ambushCritPct, 0, 100);
  if (fromBack && c.ambushBackDamagePct > 0) {
    damagePct = static_cast<int32_t>(std::lround(static_cast<double>(damagePct) * (100 + c.ambushBackDamagePct) / 100.0));
  }
}

/** Ajustes globais com os da classe por cima (só os campos da guarda). */
inline Tuning withClassGuard(Tuning t, const ClassGuardTuning& c) {
  if (c.guardMoveSpeedPct > 0) t.guardMoveSpeedPct = std::clamp(c.guardMoveSpeedPct, 10, 100);
  t.blockReductionPct = std::clamp(t.blockReductionPct + c.blockReductionBonusPct, 0, 100);
  t.parryWindowMs = std::clamp(t.parryWindowMs + c.parryWindowBonusMs, 0, 2000);
  return t;
}

/** A10: golpe carregado em curso (parâmetros do básico da classe, copiados no começo da carga). */
struct ChargeState {
  bool active = false;
  int64_t startMs = 0;
  int32_t maxMs = 0;
  float staminaPerSec = 0.f;
  int32_t superArmorPct = 100;  // a partir de quanto da carga não cambaleia (0..100; >100 = nunca)
};

// Bits do estado no 165.
constexpr uint8_t kFlagSprinting = 0x01;
constexpr uint8_t kFlagBlocking = 0x02;
constexpr uint8_t kFlagGuardBroken = 0x04;
constexpr uint8_t kFlagCharging = 0x08;  // A10

// O que o tick mudou (o engine avisa o cliente/AOI).
constexpr uint8_t kTickSprintStopped = 0x01;
constexpr uint8_t kTickGuardDrained = 0x02;
constexpr uint8_t kTickChargeStopped = 0x04;  // A10: estamina acabou durante a carga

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
  // A10: golpe carregado e fúria (tuning da classe copiado em setFuryTuning).
  ChargeState charge;
  FuryTuning furyTuning;
  ClassGuardTuning classGuard;  // A10: guarda/parry da classe (applyClassTuningForPlayer)
  float fury = 0.f;
  int64_t lastFuryGainMs = 0;
  // Último 165 enviado (quantizado), para mandar só quando muda.
  uint16_t sentStamina10 = 0xFFFF;
  uint16_t sentGuard10 = 0xFFFF;
  uint16_t sentFury10 = 0xFFFF;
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
  if (s.charge.active) f |= kFlagCharging;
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
  // A10: carregando o golpe não corre (a carga já andava devagar).
  if (s.blocking || s.charge.active || s.stamina < t.sprintMinStamina) return false;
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
  // A10: carregar o golpe gasta estamina; sem estamina a carga cai (o golpe não sai).
  if (s.charge.active && s.charge.staminaPerSec > 0.f) {
    s.stamina -= s.charge.staminaPerSec * dt;
    s.lastStaminaUseMs = now;
    if (s.stamina <= 0.f) {
      s.stamina = 0.f;
      s.charge = ChargeState{};
      events |= kTickChargeStopped;
    }
  }
  // A10: a fúria cai depois de um tempo sem subir.
  if (s.fury > 0.f && s.furyTuning.enabled && now - s.lastFuryGainMs >= s.furyTuning.decayDelayMs) {
    s.fury = std::max(0.f, s.fury - s.furyTuning.decayPerSec * dt);
  }
  return events;
}

// ---------------------------------------------------------------------------
// A10 — golpe carregado e fúria.
// ---------------------------------------------------------------------------

/** Começa a carga (164 kind 2). Recusa com guarda erguida ou sem estamina; para a corrida. */
inline bool startCharge(State& s, int64_t now, int32_t maxMs, float staminaPerSec, int32_t superArmorPct = 101) {
  if (maxMs <= 0 || s.blocking || s.stamina <= 0.f) return false;
  if (s.charge.active) return true;
  stopSprint(s, now);
  s.charge.active = true;
  s.charge.startMs = now;
  s.charge.maxMs = maxMs;
  s.charge.staminaPerSec = std::max(0.f, staminaPerSec);
  s.charge.superArmorPct = superArmorPct;
  return true;
}

/** Nível da carga (0..1) agora: tempo segurado (relógio da zone) sobre o máximo. */
inline float chargeLevel(const ChargeState& c, int64_t now) {
  if (!c.active || c.maxMs <= 0) return 0.f;
  return std::clamp(static_cast<float>(now - c.startMs) / static_cast<float>(c.maxMs), 0.f, 1.f);
}

/** Termina a carga e devolve o nível na soltura (0 se não estava carregando). */
inline float endCharge(State& s, int64_t now) {
  const float level = chargeLevel(s.charge, now);
  s.charge = ChargeState{};
  return level;
}

/** 100% → maxPct conforme o nível (linear). Ex.: 250% e nível 0,5 = 175%. */
inline float chargeMult(float level, int32_t maxPct) {
  const float top = static_cast<float>(std::clamp(maxPct, 100, 1000)) / 100.f;
  return 1.f + (top - 1.f) * std::clamp(level, 0.f, 1.f);
}

/** Troca o tuning de fúria (classe do player). Classe sem fúria zera o medidor. */
inline void setFuryTuning(State& s, const FuryTuning& f) {
  s.furyTuning = f;
  if (!f.enabled) {
    s.fury = 0.f;
  } else {
    s.fury = std::min(s.fury, std::max(1.f, f.max));
  }
}

inline void gainFury(State& s, float amount, int64_t now) {
  if (!s.furyTuning.enabled || amount <= 0.f) return;
  s.fury = std::min(std::max(1.f, s.furyTuning.max), s.fury + amount);
  s.lastFuryGainMs = now;
}

/** Fração da fúria (0..1). */
inline float furyFraction(const State& s) {
  if (!s.furyTuning.enabled || s.furyTuning.max <= 0.f) return 0.f;
  return std::clamp(s.fury / s.furyTuning.max, 0.f, 1.f);
}

/** Dano extra (pontos de %) da fúria atual. */
inline int32_t furyDamagePct(const State& s) {
  return static_cast<int32_t>(std::lround(furyFraction(s) * static_cast<float>(std::max(0, s.furyTuning.damagePctAtMax))));
}

/** Golpe carregado no máximo: consome a fúria e devolve o dano extra dela (pontos de %). */
inline int32_t consumeFuryForCharge(State& s) {
  const int32_t bonus = static_cast<int32_t>(
      std::lround(furyFraction(s) * static_cast<float>(std::max(0, s.furyTuning.chargeBonusPctAtMax))));
  s.fury = 0.f;
  return bonus;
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
  const bool changed = quantize10(s.stamina) != s.sentStamina10 || quantize10(s.guard) != s.sentGuard10 ||
                       quantize10(s.fury) != s.sentFury10;
  return changed && now - s.lastSentMs >= 200;
}

inline void markSent(State& s, int64_t now) {
  s.sentFlags = flagsOf(s, now);
  s.sentStamina10 = quantize10(s.stamina);
  s.sentGuard10 = quantize10(s.guard);
  s.sentFury10 = quantize10(s.fury);
  s.lastSentMs = now;
}

}  // namespace ActionVitals
}  // namespace Zone
}  // namespace Umbra
