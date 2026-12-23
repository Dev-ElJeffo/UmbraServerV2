// BossMechanicRules.hpp — mecânicas de chefe (E6b, opcode 162): formas de cada onda e teste de acerto.
// Funções puras (sem estado), testadas em tests/test_boss_mechanics.cpp. A config vem de
// npc_boss_phase_mechanics (www/umbra_api/scripts/create_npc_boss_mechanics.sql); o ritmo roda no
// BossController (combat worker).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "zone/SkillShape.hpp"

namespace Umbra {
namespace Zone {
namespace BossMech {

enum class Pattern : uint8_t {
  PlayerCircles = 1,  // círculo em cada jogador (ou um por onda, com o chefe saltando)
  Ring = 2,           // anel em volta do chefe; wave_step expande por onda
  CrossLines = 3,     // `count` linhas saindo do chefe, girando wave_step graus por onda
  RotatingCones = 4,  // `count` cones saindo do chefe, girando wave_step graus por onda
  Rain = 5,           // `count` círculos aleatórios na sala
  RoomSafe = 6,       // salão inteiro, menos `count` zonas seguras (mudam de lugar a cada onda)
};

enum class Trigger : uint8_t {
  Interval = 0,    // a cada interval_ms (o 1º depois de first_delay_ms)
  PhaseEnter = 1,  // uma vez, first_delay_ms depois de entrar na fase
  HealthPct = 2,   // uma vez, quando a vida do chefe fica <= trigger_hp_pct
};

/** Bits de flags. */
constexpr uint8_t kFlagLockBoss = 1;   // chefe não anda nem ataca durante a mecânica
constexpr uint8_t kFlagBossLeaps = 2;  // padrão 1: uma onda por jogador, o chefe salta no círculo

enum class ShapeKind : uint8_t { Circle = 0, Ring = 1, Rect = 2, Cone = 3 };

constexpr size_t kMaxShapesPerWave = 32;
constexpr uint8_t kMaxWaves = 20;
/** Até onde o chefe enxerga jogadores para as mecânicas (raio do leash dos chefes). */
constexpr float kPlayerRange = 3500.f;

struct MechanicDef {
  uint8_t order = 1;
  std::string name;
  uint8_t pattern = 1;
  uint32_t npcSkillId = 0;
  uint8_t rank = 1;
  uint8_t trigger = 0;
  uint32_t intervalMs = 20000;
  uint32_t firstDelayMs = 5000;
  uint8_t triggerHpPct = 0;
  uint32_t telegraphMs = 1500;
  uint8_t waves = 1;
  uint32_t waveIntervalMs = 1000;
  float waveStep = 0.f;
  uint8_t count = 0;
  float radius = 300.f;
  float innerRadius = 0.f;
  float length = 1200.f;
  float width = 200.f;
  float angleDeg = 60.f;
  float areaRadius = 1500.f;
  uint8_t flags = 0;
  std::string announce;
  std::string hitVfxPath;
};

/** Uma área de uma onda. safe = zona segura (quem está nela não toma o acerto da onda). */
struct MechShape {
  ShapeKind kind = ShapeKind::Circle;
  bool safe = false;
  float x = 0.f, y = 0.f, z = 0.f;
  float yawDeg = 0.f;
  /** Círculo/anel: raio (externo). Linha/cone: comprimento. */
  float a = 0.f;
  /** Anel: raio interno. Linha: largura. Cone: abertura (graus). */
  float b = 0.f;
};

struct MechTarget {
  uint32_t id = 0;
  float x = 0.f, y = 0.f, z = 0.f;
};

struct WaveContext {
  float bossX = 0.f, bossY = 0.f, bossZ = 0.f, bossYawDeg = 0.f;
  /** Centro da sala: posição do chefe quando a mecânica começou (chuva e salão). */
  float roomX = 0.f, roomY = 0.f, roomZ = 0.f;
  /** Jogadores vivos perto do chefe, em ordem de id (o chamador ordena). */
  std::vector<MechTarget> players;
  uint32_t waveIndex = 0;
  /** Semente da execução (mesma semente + onda = mesmas posições). */
  uint32_t seed = 1;
};

/** Mesmos limites do PHP (npc_boss_mechanic_fields em boss_mechanic_admin_helpers.php). */
inline void clampMechanic(MechanicDef& m) {
  m.pattern = static_cast<uint8_t>(std::clamp<int>(m.pattern, 1, 6));
  m.rank = static_cast<uint8_t>(std::max<int>(1, m.rank));
  m.trigger = static_cast<uint8_t>(std::clamp<int>(m.trigger, 0, 2));
  m.intervalMs = std::clamp<uint32_t>(m.intervalMs, 3000, 600000);
  m.firstDelayMs = std::min<uint32_t>(m.firstDelayMs, 600000);
  m.triggerHpPct = static_cast<uint8_t>(std::clamp<int>(m.triggerHpPct, m.trigger == 2 ? 1 : 0, 99));
  m.telegraphMs = std::clamp<uint32_t>(m.telegraphMs, 300, 10000);
  m.waves = static_cast<uint8_t>(std::clamp<int>(m.waves, 1, kMaxWaves));
  m.waveIntervalMs = std::clamp<uint32_t>(m.waveIntervalMs, 200, 10000);
  m.waveStep = std::clamp(m.waveStep, -3000.f, 3000.f);
  m.count = static_cast<uint8_t>(std::min<int>(m.count, static_cast<int>(kMaxShapesPerWave)));
  m.radius = std::clamp(m.radius, 50.f, 3000.f);
  m.innerRadius = std::clamp(m.innerRadius, 0.f, std::max(0.f, m.radius - 50.f));
  m.length = std::clamp(m.length, 100.f, 5000.f);
  m.width = std::clamp(m.width, 50.f, 2000.f);
  m.angleDeg = std::clamp(m.angleDeg, 10.f, 360.f);
  m.areaRadius = std::clamp(m.areaRadius, 200.f, 6000.f);
  m.flags = static_cast<uint8_t>(m.flags & (kFlagLockBoss | kFlagBossLeaps));
}

/** Do início da 1ª onda até o acerto da última. */
inline int64_t mechanicDurationMs(const MechanicDef& m) {
  return static_cast<int64_t>(m.waves > 0 ? m.waves - 1 : 0) * m.waveIntervalMs + m.telegraphMs;
}

/** Gatilho por vida: vida <= X% (X = 0 nunca). */
inline bool healthTriggerDue(uint8_t pct, int32_t currentHealth, int32_t maxHealth) {
  if (pct == 0 || maxHealth <= 0) return false;
  return static_cast<int64_t>(std::max(0, currentHealth)) * 100 <= static_cast<int64_t>(pct) * maxHealth;
}

/** Gerador pequeno e igual em qualquer plataforma (std::uniform_* muda entre bibliotecas). */
struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed) : s(seed ? seed : 0x9E3779B9u) {}
  uint32_t next() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
  }
  /** [0, 1) */
  float unit() { return static_cast<float>(next() >> 8) / 16777216.f; }
};

/** Ponto uniforme num disco de raio r em volta de (cx, cy). */
inline void randomPointInDisk(Rng& rng, float cx, float cy, float r, float& outX, float& outY) {
  const float rad = r * std::sqrt(rng.unit());
  const float ang = rng.unit() * 2.f * SkillShape::kPi;
  outX = cx + rad * std::cos(ang);
  outY = cy + rad * std::sin(ang);
}

/** Formas de uma onda. Vazio = nada a fazer (ex.: ninguém perto no padrão 1). */
inline std::vector<MechShape> buildWave(const MechanicDef& m, const WaveContext& ctx) {
  std::vector<MechShape> out;
  const auto pattern = static_cast<Pattern>(m.pattern);
  const uint32_t wave = ctx.waveIndex;
  Rng rng(ctx.seed * 2654435761u + (wave + 1) * 40503u);
  auto push = [&out](const MechShape& s) {
    if (out.size() < kMaxShapesPerWave) out.push_back(s);
  };
  switch (pattern) {
    case Pattern::PlayerCircles: {
      const size_t n = ctx.players.size();
      if (n == 0) break;
      const size_t start = ctx.seed % n;
      if (m.flags & kFlagBossLeaps) {
        // Uma onda por alvo, girando pela lista (jogadores diferentes em sequência).
        const MechTarget& t = ctx.players[(start + wave) % n];
        push({ShapeKind::Circle, false, t.x, t.y, t.z, 0.f, m.radius, 0.f});
        break;
      }
      const size_t take = m.count == 0 ? n : std::min<size_t>(n, m.count);
      for (size_t i = 0; i < take; ++i) {
        const MechTarget& t = ctx.players[(start + i) % n];
        push({ShapeKind::Circle, false, t.x, t.y, t.z, 0.f, m.radius, 0.f});
      }
      break;
    }
    case Pattern::Ring: {
      const float grow = m.waveStep * static_cast<float>(wave);
      const float outer = std::max(50.f, m.radius + grow);
      const float inner = std::clamp(m.innerRadius + grow, 0.f, outer - 50.f);
      push({ShapeKind::Ring, false, ctx.bossX, ctx.bossY, ctx.bossZ, 0.f, outer, inner});
      break;
    }
    case Pattern::CrossLines:
    case Pattern::RotatingCones: {
      const int lines = std::max(1, static_cast<int>(m.count == 0 ? 4 : m.count));
      const float base = ctx.bossYawDeg + m.waveStep * static_cast<float>(wave);
      const bool cone = pattern == Pattern::RotatingCones;
      for (int i = 0; i < lines; ++i) {
        const float yaw = base + 360.f * static_cast<float>(i) / static_cast<float>(lines);
        push({cone ? ShapeKind::Cone : ShapeKind::Rect, false, ctx.bossX, ctx.bossY, ctx.bossZ, yaw, m.length,
              cone ? m.angleDeg : m.width});
      }
      break;
    }
    case Pattern::Rain: {
      const int drops = std::max(1, static_cast<int>(m.count == 0 ? 6 : m.count));
      for (int i = 0; i < drops; ++i) {
        float px = 0.f, py = 0.f;
        randomPointInDisk(rng, ctx.roomX, ctx.roomY, std::max(0.f, m.areaRadius - m.radius * 0.5f), px, py);
        push({ShapeKind::Circle, false, px, py, ctx.roomZ, 0.f, m.radius, 0.f});
      }
      break;
    }
    case Pattern::RoomSafe: {
      push({ShapeKind::Circle, false, ctx.roomX, ctx.roomY, ctx.roomZ, 0.f, m.areaRadius, 0.f});
      const int safes = std::max(1, static_cast<int>(m.count == 0 ? 1 : m.count));
      // A zona segura fica longe da borda (dá para chegar nela) e muda de lugar a cada onda.
      const float maxR = std::max(0.f, m.areaRadius * 0.65f - m.radius);
      for (int i = 0; i < safes; ++i) {
        float px = 0.f, py = 0.f;
        randomPointInDisk(rng, ctx.roomX, ctx.roomY, maxR, px, py);
        push({ShapeKind::Circle, true, px, py, ctx.roomZ, 0.f, m.radius, 0.f});
      }
      break;
    }
  }
  return out;
}

/** O ponto (com a cápsula do alvo) está na forma? Zona segura usa a cápsula inteira dentro. */
inline bool shapeContains(const MechShape& s, float px, float py) {
  namespace SS = SkillShape;
  switch (s.kind) {
    case ShapeKind::Ring: {
      const float dx = px - s.x, dy = py - s.y;
      const float d = std::sqrt(dx * dx + dy * dy);
      return d + SS::kTargetRadius >= s.b && d - SS::kTargetRadius <= s.a;
    }
    case ShapeKind::Rect:
      return SS::inRect(px, py, s.x, s.y, s.yawDeg, s.a, s.b);
    case ShapeKind::Cone:
      return SS::inCone(px, py, s.x, s.y, s.yawDeg, s.a, s.b);
    case ShapeKind::Circle:
    default:
      // Segura: basta o centro do jogador estar dentro (generoso com quem chegou a tempo).
      return s.safe ? SS::inCircle(px, py, s.x, s.y, s.a, 0.f) : SS::inCircle(px, py, s.x, s.y, s.a);
  }
}

/** A onda acerta quem está em alguma área de perigo e fora de todas as zonas seguras. */
inline bool waveHits(const std::vector<MechShape>& shapes, float px, float py, float pz) {
  bool danger = false;
  for (const MechShape& s : shapes) {
    if (s.safe || !SkillShape::withinHeight(pz, s.z)) continue;
    if (shapeContains(s, px, py)) {
      danger = true;
      break;
    }
  }
  if (!danger) return false;
  for (const MechShape& s : shapes) {
    if (s.safe && shapeContains(s, px, py)) return false;
  }
  return true;
}

}  // namespace BossMech
}  // namespace Zone
}  // namespace Umbra
