#pragma once

// PositionBonus.hpp — A6 (PLANO_MIGRACAO_ACTION_UE561): golpe pela frente, pelo flanco ou pelas costas.
//
// A zone mede o ângulo entre a frente do alvo e o atacante no momento do acerto. Pelas costas e
// pelos flancos o golpe ganha o multiplicador de dano e o crítico extra da classe do atacante
// (Manager → Classes). Os cones vêm das Fórmulas de combate. Chefe com "costas protegidas"
// (perfil de IA) não dá bônus. O resultado viaja no fim do 92/103 (positionFlag).

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Umbra {
namespace Zone {
namespace PositionBonus {

/** positionFlag no fim do 92/103: 0 = frente (ou sem cálculo), 1 = flanco, 2 = costas. */
enum class HitPosition : uint8_t { Front = 0, Flank = 1, Back = 2 };

/** Cones globais (combat_formula_settings): frente e costas; o que sobra é flanco. */
struct Arcs {
  int32_t frontArcDeg = 120;
  int32_t backArcDeg = 90;
};

/** Bônus de uma classe (classes.back_* / flank_*). Dano em % (100 = sem bônus), crítico em pontos de %. */
struct ClassBonus {
  int32_t backDamagePct = 110;
  int32_t backCritPct = 0;
  int32_t flankDamagePct = 100;
  int32_t flankCritPct = 0;
};

inline Arcs clampArcs(Arcs a) {
  a.frontArcDeg = std::clamp(a.frontArcDeg, 0, 300);
  a.backArcDeg = std::clamp(a.backArcDeg, 0, 300);
  // Os dois cones juntos não passam de 360°: a frente ganha, as costas encolhem.
  if (a.frontArcDeg + a.backArcDeg > 360) a.backArcDeg = 360 - a.frontArcDeg;
  return a;
}

inline ClassBonus clampBonus(ClassBonus b) {
  b.backDamagePct = std::clamp(b.backDamagePct, 50, 300);
  b.backCritPct = std::clamp(b.backCritPct, 0, 100);
  b.flankDamagePct = std::clamp(b.flankDamagePct, 50, 300);
  b.flankCritPct = std::clamp(b.flankCritPct, 0, 100);
  return b;
}

/**
 * Posição do atacante em relação à frente do alvo (yaw do alvo em graus, plano XY).
 * Colado (menos de 1 uu) vale como frente, igual ao ActionVitals::isFrontal.
 */
inline HitPosition classify(float targetYawDeg, float targetX, float targetY, float srcX, float srcY,
                            const Arcs& arcsIn) {
  const Arcs arcs = clampArcs(arcsIn);
  const float dx = srcX - targetX;
  const float dy = srcY - targetY;
  if (dx * dx + dy * dy < 1.f) return HitPosition::Front;
  const float toSrc = std::atan2(dy, dx) * 57.29578f;
  const float diff = std::fabs(std::fmod(toSrc - targetYawDeg + 540.f, 360.f) - 180.f);  // 0 = de frente
  if (diff <= static_cast<float>(arcs.frontArcDeg) * 0.5f) return HitPosition::Front;
  if (arcs.backArcDeg > 0 && diff >= 180.f - static_cast<float>(arcs.backArcDeg) * 0.5f) return HitPosition::Back;
  return HitPosition::Flank;
}

inline int32_t damagePctFor(HitPosition pos, const ClassBonus& b) {
  if (pos == HitPosition::Back) return b.backDamagePct;
  if (pos == HitPosition::Flank) return b.flankDamagePct;
  return 100;
}

inline int32_t critPctFor(HitPosition pos, const ClassBonus& b) {
  if (pos == HitPosition::Back) return b.backCritPct;
  if (pos == HitPosition::Flank) return b.flankCritPct;
  return 0;
}

/** Condições from_behind / from_flank do effects_json (valor != 0 exige a posição). */
inline bool conditionMet(bool wantBehind, bool wantFlank, HitPosition pos) {
  if (wantBehind && pos != HitPosition::Back) return false;
  if (wantFlank && pos == HitPosition::Front) return false;  // flanco aceita também as costas
  return true;
}

}  // namespace PositionBonus
}  // namespace Zone
}  // namespace Umbra
