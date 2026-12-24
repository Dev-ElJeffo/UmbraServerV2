#pragma once
// BotBrainRules.hpp — regras puras do cérebro dos bots da arena (etapa D2), sem rede e sem banco.
// Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §5.3. Guia: docs_main/GUIA_ARENA_BOTS_UE561.md §2.
// Testado em tests/test_arena_bots.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "zone/SkillShape.hpp"

namespace Umbra {
namespace Zone {
namespace BotBrain {

enum class TargetPolicy : uint8_t { Nearest = 0, LowestHp = 1, HealerFirst = 2, Threat = 3 };

/** Inimigo visível para a escolha de alvo. */
struct TargetCandidate {
  uint32_t id = 0;
  float dist = 0.f;      // cm, no plano
  float hpPct = 1.f;     // 0..1
  bool isHealer = false;
  uint32_t threat = 0;   // golpes recentes dele no bot
};

/** Menor = melhor. Cada política desempata pela distância. */
inline float targetScore(TargetPolicy policy, const TargetCandidate& c) {
  switch (policy) {
    case TargetPolicy::LowestHp:
      return c.hpPct * 100000.f + c.dist;
    case TargetPolicy::HealerFirst:
      return (c.isHealer ? 0.f : 1000000.f) + c.dist;
    case TargetPolicy::Threat:
      return -static_cast<float>(c.threat) * 100000.f + c.dist;
    case TargetPolicy::Nearest:
    default:
      return c.dist;
  }
}

/**
 * Escolhe o alvo com histerese. O alvo atual (se ainda é candidato) só é trocado quando o melhor é
 * claramente melhor: a folga exigida cresce com `focusDiscipline` (0 = troca sempre pelo melhor,
 * 1 = só troca se o melhor for 2x melhor). Com `roll01` < focusDiscipline * 0.5 o bot nem reavalia.
 * 0 = sem candidato.
 */
inline uint32_t pickTarget(TargetPolicy policy, const std::vector<TargetCandidate>& cands, uint32_t currentId,
                           float focusDiscipline, float roll01) {
  if (cands.empty()) return 0;
  const TargetCandidate* best = &cands[0];
  const TargetCandidate* current = nullptr;
  for (const auto& c : cands) {
    if (targetScore(policy, c) < targetScore(policy, *best)) best = &c;
    if (c.id == currentId) current = &c;
  }
  if (!current) return best->id;
  if (current == best) return current->id;
  const float focus = std::clamp(focusDiscipline, 0.f, 1.f);
  if (roll01 < focus * 0.5f) return current->id;
  const float cur = targetScore(policy, *current);
  const float bst = targetScore(policy, *best);
  // Folga relativa sobre o módulo (a política threat tem score negativo).
  const float margin = std::fabs(cur) * focus * 0.5f + 1.f;
  return (cur - bst > margin) ? best->id : current->id;
}

/**
 * Ponto de mira com predição: onde o alvo estará quando o golpe chegar.
 * speed = velocidade do projétil/investida (0 = instantâneo); delaySec = tempo de cast.
 * Duas iterações bastam (a distância muda pouco entre elas).
 */
inline void leadPoint(float sx, float sy, float tx, float ty, float vx, float vy, float speed, float delaySec,
                      float& outX, float& outY) {
  float px = tx, py = ty;
  for (int i = 0; i < 2; ++i) {
    const float dist = std::sqrt((px - sx) * (px - sx) + (py - sy) * (py - sy));
    const float t = std::max(0.f, delaySec) + (speed > 1.f ? dist / speed : 0.f);
    px = tx + vx * t;
    py = ty + vy * t;
  }
  outX = px;
  outY = py;
}

/** Forma travada de um cast inimigo (o mesmo dado do telegraph do 97/148). */
struct Threat {
  uint32_t sourceId = 0;
  uint32_t skillId = 0;
  uint8_t aimMode = 0;  // AimMode do SkillTypes (0 = alvo clássico: não dá para esquivar pela forma)
  float ox = 0.f, oy = 0.f;
  float yawDeg = 0.f;
  float length = 0.f, width = 0.f, angleDeg = 0.f, radius = 0.f;
  int64_t seenAtMs = 0;
  int64_t hitAtMs = 0;  // quando o golpe chega (cast + viagem)
};

/** O ponto (x,y) com o corpo do bot está dentro da forma? */
inline bool threatCovers(const Threat& t, float x, float y, float bodyRadius = SkillShape::kTargetRadius) {
  switch (t.aimMode) {
    case 1:  // GROUND_CIRCLE
    case 2:  // SELF_CIRCLE
    case 7:  // LEAP
      return SkillShape::inCircle(x, y, t.ox, t.oy, t.radius, bodyRadius);
    case 3:  // LINE
    case 4:  // DASH
    case 6:  // PROJECTILE
      return SkillShape::inRect(x, y, t.ox, t.oy, t.yawDeg, t.length, t.width, bodyRadius);
    case 5:  // CONE
      return SkillShape::inCone(x, y, t.ox, t.oy, t.yawDeg, t.length, t.angleDeg, bodyRadius);
    default:
      return false;
  }
}

/**
 * Direção (yaw) para sair da forma: linha/projétil/investida = perpendicular, para o lado em que o
 * bot já está; círculo/cone = para longe do centro (ou do vértice).
 */
inline float dodgeYaw(const Threat& t, float x, float y) {
  switch (t.aimMode) {
    case 3:
    case 4:
    case 6: {
      float fx = 0.f, fy = 0.f;
      SkillShape::yawToDir(t.yawDeg, fx, fy);
      const float side = -(x - t.ox) * fy + (y - t.oy) * fx;
      return t.yawDeg + (side >= 0.f ? 90.f : -90.f);
    }
    default:
      return SkillShape::yawFromTo(t.ox, t.oy, x, y, t.yawDeg + 90.f);
  }
}

/** Papel de posicionamento: ranged mantém distância e faz kite; melee cola no alvo. */
inline bool isRangedKit(float basicRange, const std::vector<float>& damageSkillRanges) {
  if (basicRange >= 400.f) return true;
  if (damageSkillRanges.empty()) return false;
  std::vector<float> r = damageSkillRanges;
  std::sort(r.begin(), r.end());
  return r[r.size() / 2] >= 500.f;
}

/** Distância que o bot tenta manter do alvo. */
inline float desiredRange(bool ranged, float basicRange, const std::vector<float>& damageSkillRanges,
                          float preferredRange) {
  if (preferredRange > 0.f) return std::clamp(preferredRange, 80.f, 2000.f);
  if (!ranged) return std::max(100.f, basicRange * 0.7f);
  float reach = basicRange;
  for (float r : damageSkillRanges) reach = std::max(reach, r);
  return std::clamp(reach * 0.8f, 300.f, 900.f);
}

/** A12: plano de guarda do bot contra um golpe anunciado (básico ou skill). */
struct GuardPlan {
  bool go = false;
  bool parry = false;  // planejado para cair na janela do parry
  int64_t raiseAtMs = 0;
  int64_t releaseAtMs = 0;
};

/**
 * A12 (combate action): quando erguer e baixar a guarda.
 * seenAtMs/hitAtMs: quando o golpe foi anunciado e quando acerta. reactMs: reação já sorteada.
 * precise = a hora do impacto é conhecida (básico corpo a corpo, skill de alvo); projétil, forma
 * e básico à distância chegam numa hora estimada: o bot ergue assim que reage e segura mais.
 * Parry: ergue entre 25% e 75% da janela antes do impacto. Bloqueio: 200-450 ms antes.
 * A reação manda: se ela não alcança o golpe (menos de 30 ms de folga), o bot não ergue.
 * roll* em [0,1).
 */
inline GuardPlan planGuard(int64_t seenAtMs, int64_t hitAtMs, int64_t reactMs, bool precise, float guardChance,
                           float parryChance, int32_t parryWindowMs, float rollGuard, float rollParry,
                           float rollLead) {
  GuardPlan g;
  if (rollGuard >= std::clamp(guardChance, 0.f, 1.f)) return g;
  const int64_t earliest = seenAtMs + std::max<int64_t>(0, reactMs);
  if (earliest > hitAtMs - 30) return g;
  const float lead01 = std::clamp(rollLead, 0.f, 1.f);
  int64_t raise = earliest;
  if (precise) {
    const bool wantParry = parryWindowMs > 20 && rollParry < std::clamp(parryChance, 0.f, 1.f);
    const int64_t lead = wantParry ? static_cast<int64_t>(static_cast<float>(parryWindowMs) * (0.25f + 0.5f * lead01))
                                   : 200 + static_cast<int64_t>(250.f * lead01);
    raise = std::max(earliest, hitAtMs - lead);
    g.parry = wantParry && hitAtMs - raise <= parryWindowMs;
  }
  g.go = true;
  g.raiseAtMs = raise;
  g.releaseAtMs = hitAtMs + (precise ? 250 : 400);
  return g;
}

/** Variação de ±30% no tempo de reação (roll01 em [0,1)). */
inline int64_t jitteredReactionMs(uint32_t reactionMs, float roll01) {
  const float f = 0.7f + 0.6f * std::clamp(roll01, 0.f, 1.f);
  return static_cast<int64_t>(static_cast<float>(reactionMs) * f);
}

}  // namespace BotBrain
}  // namespace Zone
}  // namespace Umbra
