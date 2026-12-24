// PoiseRules.hpp — A7 (combate action): equilíbrio (poise) e cambaleio; estado "no chão" da derrubada (CC KNOCKDOWN). Regra pura.
#pragma once

#include <algorithm>
#include <cstdint>

namespace Umbra {
namespace Zone {
namespace Poise {

/** Ajustes globais (Manager → Fórmulas de combate → Equilíbrio). */
struct Config {
  int32_t regenPerSec = 25;         // equilíbrio recuperado por segundo depois do atraso
  uint32_t regenDelayMs = 3000;     // sem apanhar por este tempo, começa a recuperar
  uint32_t staggerMs = 500;         // cambaleio (atordoamento curto)
  uint32_t knockdownMs = 1500;      // tempo no chão
  uint32_t getupIframesMs = 600;    // invulnerável ao levantar
  int32_t downedDamagePct = 70;     // dano recebido no chão (%)
  uint32_t breakImmunityMs = 1500;  // depois de quebrar, não quebra de novo por este tempo (anti-trava)
  bool pvpEnabled = true;           // derrubada/cambaleio entre players (duelo/arena)
};

/** Equilíbrio de um alvo. max 0 = nunca cambaleia (imune). */
struct State {
  int32_t max = 100;
  int32_t current = 100;
  int64_t lastHitMs = 0;
  int64_t lastRegenMs = 0;
  int64_t immuneUntilMs = 0;   // pós-quebra
  int64_t staggerUntilMs = 0;
  int64_t downedUntilMs = 0;   // no chão
  int64_t iframesUntilMs = 0;  // levantando
};

enum class Outcome : uint8_t { None = 0, Stagger = 1, Knockdown = 2 };

inline Config clampConfig(Config c) {
  c.regenPerSec = std::clamp(c.regenPerSec, 0, 1000);
  c.regenDelayMs = std::clamp<uint32_t>(c.regenDelayMs, 0, 30000);
  c.staggerMs = std::clamp<uint32_t>(c.staggerMs, 100, 3000);
  c.knockdownMs = std::clamp<uint32_t>(c.knockdownMs, 300, 6000);
  c.getupIframesMs = std::clamp<uint32_t>(c.getupIframesMs, 0, 3000);
  c.downedDamagePct = std::clamp(c.downedDamagePct, 0, 200);
  c.breakImmunityMs = std::clamp<uint32_t>(c.breakImmunityMs, 0, 10000);
  return c;
}

inline int32_t clampMax(int32_t v) { return std::clamp(v, 0, 10000); }
inline int32_t clampDamage(int32_t v) { return std::clamp(v, 0, 10000); }

/** Recupera o equilíbrio até agora (chamar antes de ler ou bater). */
inline void regen(State& s, int64_t nowMs, const Config& cfg) {
  if (s.max <= 0) {
    s.current = 0;
    return;
  }
  if (s.current > s.max) s.current = s.max;
  if (s.current >= s.max) {
    s.lastRegenMs = nowMs;
    return;
  }
  const int64_t startMs = std::max(s.lastHitMs + static_cast<int64_t>(cfg.regenDelayMs), s.lastRegenMs);
  if (nowMs <= startMs) return;
  const int64_t gained = (nowMs - startMs) * cfg.regenPerSec / 1000;
  if (gained <= 0) return;
  s.current = static_cast<int32_t>(std::min<int64_t>(s.max, s.current + gained));
  s.lastRegenMs = nowMs;
}

inline bool isDowned(const State& s, int64_t nowMs) { return nowMs < s.downedUntilMs; }
inline bool hasIframes(const State& s, int64_t nowMs) { return nowMs >= s.downedUntilMs && nowMs < s.iframesUntilMs; }
inline bool isStaggered(const State& s, int64_t nowMs) { return nowMs < s.staggerUntilMs; }

/** Dano recebido ajustado pelo estado (no chão = downedDamagePct). */
inline int32_t adjustIncomingDamage(const State& s, int64_t nowMs, const Config& cfg, int32_t damage) {
  if (damage <= 0 || !isDowned(s, nowMs)) return damage;
  return std::max(1, damage * cfg.downedDamagePct / 100);
}

/**
 * Golpe acertou: tira equilíbrio e diz se cambaleia. Quebrar o equilíbrio só cambaleia; a derrubada é o
 * efeito KNOCKDOWN (CC com resistência própria, ver startKnockdown). Já no chão ou levantando, não acumula.
 */
inline Outcome applyHit(State& s, int64_t nowMs, const Config& cfg, int32_t poiseDamage) {
  regen(s, nowMs, cfg);
  if (s.max <= 0 || poiseDamage <= 0) return Outcome::None;
  if (isDowned(s, nowMs) || nowMs < s.iframesUntilMs || nowMs < s.immuneUntilMs) return Outcome::None;
  s.lastHitMs = nowMs;
  s.lastRegenMs = nowMs;
  s.current -= clampDamage(poiseDamage);
  if (s.current > 0) return Outcome::None;
  // Quebrou: volta cheio e fica imune por um tempo (não trava o alvo em cambaleio infinito).
  s.current = s.max;
  s.staggerUntilMs = nowMs + cfg.staggerMs;
  s.immuneUntilMs = s.staggerUntilMs + cfg.breakImmunityMs;
  return Outcome::Stagger;
}

/**
 * CC KNOCKDOWN aplicado (já passou chance, resistência e retorno decrescente): no chão por durationMs
 * (0 = cfg.knockdownMs) e depois i-frames ao levantar (cfg.getupIframesMs). Não mexe no equilíbrio.
 */
inline void startKnockdown(State& s, int64_t nowMs, const Config& cfg, uint32_t durationMs) {
  const uint32_t dur = durationMs > 0 ? durationMs : cfg.knockdownMs;
  s.downedUntilMs = nowMs + static_cast<int64_t>(dur);
  s.iframesUntilMs = s.downedUntilMs + static_cast<int64_t>(cfg.getupIframesMs);
  s.staggerUntilMs = 0;
}

/** Bits do 118 (A7): bit5 cambaleando, bit6 no chão, bit7 i-frames ao levantar. */
constexpr uint8_t kCcBitStagger = 1u << 5;
constexpr uint8_t kCcBitDowned = 1u << 6;
constexpr uint8_t kCcBitIframes = 1u << 7;

inline uint8_t ccBits(const State& s, int64_t nowMs) {
  uint8_t b = 0;
  if (isStaggered(s, nowMs)) b |= kCcBitStagger;
  if (isDowned(s, nowMs)) b |= kCcBitDowned;
  if (hasIframes(s, nowMs)) b |= kCcBitIframes;
  return b;
}

}  // namespace Poise
}  // namespace Zone
}  // namespace Umbra
