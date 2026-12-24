// NpcStrike.hpp — golpe legível do NPC (A5 do docs_main/PLANO_MIGRACAO_ACTION_UE561.md).
// Regras puras: preparação, teste de alcance + arco no impacto e flags da guarda.
// Testadas em tests/test_npc_strike.cpp.
#pragma once

#include <algorithm>
#include <cstdint>

#include "SkillShape.hpp"

namespace Umbra {
namespace Zone {
namespace NpcStrike {

/** Flags do golpe (opcode 167 e npc_skills.guard_flags). */
enum StrikeFlags : uint8_t {
  kUnblockable = 0x01,  // a guarda não segura nada
  kUnparryable = 0x02   // a janela de parry vira bloqueio comum
};

/** Tipo do aviso (opcode 167). */
enum class StrikeKind : uint8_t { Basic = 0, Skill = 1 };

/** Preparação mínima/máxima aceitas do Manager. */
constexpr uint32_t kMinWindupMs = 0;
constexpr uint32_t kMaxWindupMs = 3000;

/**
 * Preparação efetiva: o valor do perfil, sem passar de 80% do intervalo de ataque (o próximo golpe
 * não pode começar antes de este acertar).
 */
inline uint32_t effectiveWindupMs(uint32_t profileWindupMs, uint32_t attackCooldownMs) {
  const uint32_t w = std::clamp(profileWindupMs, kMinWindupMs, kMaxWindupMs);
  if (attackCooldownMs == 0) return w;
  return std::min(w, attackCooldownMs * 4u / 5u);
}

/**
 * Acerto no impacto: o alvo (px,py,pz) dentro de reach + slack do NPC (ox,oy,oz) e dentro do arco
 * (graus, total) centrado no yaw travado no começo do golpe. Arco ≥ 360 = só a distância.
 * O alcance do NPC (effectiveNpcMeleeReach2D) já conta os corpos; aqui não soma o raio do alvo.
 */
inline bool hitsAtImpact(float px, float py, float pz, float ox, float oy, float oz, float lockedYawDeg,
                         float reach, float slack, float arcDeg) {
  if (!SkillShape::withinHeight(pz, oz)) return false;
  const float r = std::max(0.f, reach) + std::max(0.f, slack);
  const float arc = std::clamp(arcDeg, 0.f, 360.f);
  return SkillShape::inCone(px, py, ox, oy, lockedYawDeg, r, arc, /*targetRadius=*/0.f);
}

/** Sorteio do imbloqueável (roll em [0,100)). */
inline bool rollUnblockable(int32_t chancePct, int32_t roll0to99) {
  return chancePct > 0 && roll0to99 < std::clamp(chancePct, 0, 100);
}

/** Skill de alvo é corpo a corpo (testa o arco) quando o alcance é até meleeRange. */
inline bool isMeleeTargetSkill(int32_t skillRangeMax, int32_t meleeRange) {
  return meleeRange > 0 && skillRangeMax > 0 && skillRangeMax <= meleeRange;
}

/** Alcance aceito no fim do cast de skill de alvo: rangeMax × pct/100 (pct limitado a 100..300). */
inline float endOfCastRange(int32_t skillRangeMax, int32_t endRangePct) {
  const float base = std::max(50.f, static_cast<float>(skillRangeMax));
  return base * static_cast<float>(std::clamp(endRangePct, 100, 300)) / 100.f;
}

}  // namespace NpcStrike
}  // namespace Zone
}  // namespace Umbra
