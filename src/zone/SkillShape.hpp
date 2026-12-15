// SkillShape.hpp — geometria 2D das skills com mira (docs_main/PLANO_SKILL_SHOT.md §5).
// Funções puras (sem estado), testadas em tests/test_skill_shape.cpp.
#pragma once

#include <algorithm>
#include <cmath>

namespace Umbra {
namespace Zone {
namespace SkillShape {

constexpr float kPi = 3.14159265358979f;
constexpr float kDegToRad = kPi / 180.f;
/** Raio somado ao teste de forma (cápsula média de player/NPC). */
constexpr float kTargetRadius = 40.f;
/** Diferença de altura máxima entre a forma e o alvo (evita atravessar andares). */
constexpr float kMaxHeightDelta = 400.f;

inline void yawToDir(float yawDeg, float& dx, float& dy) {
  dx = std::cos(yawDeg * kDegToRad);
  dy = std::sin(yawDeg * kDegToRad);
}

/** Yaw (graus) de (ox,oy) para (tx,ty); devolve fallback se os pontos coincidem. */
inline float yawFromTo(float ox, float oy, float tx, float ty, float fallbackYaw) {
  const float dx = tx - ox;
  const float dy = ty - oy;
  if (dx * dx + dy * dy < 1.f) return fallbackYaw;
  return std::atan2(dy, dx) / kDegToRad;
}

inline bool withinHeight(float z, float refZ) { return std::fabs(z - refZ) <= kMaxHeightDelta; }

/** Limita (px,py) a maxRange de (ox,oy). Devolve true se precisou limitar. */
inline bool clampPointToRange(float ox, float oy, float& px, float& py, float maxRange) {
  const float dx = px - ox;
  const float dy = py - oy;
  const float distSq = dx * dx + dy * dy;
  if (maxRange <= 0.f || distSq <= maxRange * maxRange) return false;
  const float dist = std::sqrt(distSq);
  px = ox + dx / dist * maxRange;
  py = oy + dy / dist * maxRange;
  return true;
}

inline bool inCircle(float px, float py, float cx, float cy, float radius,
                     float targetRadius = kTargetRadius) {
  const float r = radius + targetRadius;
  const float dx = px - cx;
  const float dy = py - cy;
  return dx * dx + dy * dy <= r * r;
}

/**
 * Retângulo orientado: começa em (ox,oy), vai `length` na direção yawDeg, largura total `width`.
 * O alvo conta se a cápsula dele (targetRadius) encosta no retângulo.
 */
inline bool inRect(float px, float py, float ox, float oy, float yawDeg, float length, float width,
                   float targetRadius = kTargetRadius) {
  float fx = 0.f, fy = 0.f;
  yawToDir(yawDeg, fx, fy);
  const float rx = px - ox;
  const float ry = py - oy;
  const float along = rx * fx + ry * fy;
  const float side = -rx * fy + ry * fx;
  return along >= -targetRadius && along <= length + targetRadius &&
         std::fabs(side) <= width * 0.5f + targetRadius;
}

/** Cone com vértice em (ox,oy), raio `radius`, abertura total `angleDeg` centrada em yawDeg. */
inline bool inCone(float px, float py, float ox, float oy, float yawDeg, float radius, float angleDeg,
                   float targetRadius = kTargetRadius) {
  const float dx = px - ox;
  const float dy = py - oy;
  const float distSq = dx * dx + dy * dy;
  const float r = radius + targetRadius;
  if (distSq > r * r) return false;
  // Colado no vértice: sempre dentro.
  if (distSq <= targetRadius * targetRadius) return true;
  if (angleDeg >= 359.f) return true;
  const float dist = std::sqrt(distSq);
  float fx = 0.f, fy = 0.f;
  yawToDir(yawDeg, fx, fy);
  const float cosToTarget = (dx * fx + dy * fy) / dist;
  // Folga angular do raio do alvo (alvo largo perto da borda ainda conta).
  const float halfRad = angleDeg * 0.5f * kDegToRad + std::asin(std::min(1.f, targetRadius / dist));
  if (halfRad >= kPi) return true;
  return cosToTarget >= std::cos(halfRad);
}

/** Distância² do ponto ao segmento AB (varredura do projétil entre dois ticks). */
inline float distSqPointSegment(float px, float py, float ax, float ay, float bx, float by) {
  const float abx = bx - ax;
  const float aby = by - ay;
  const float lenSq = abx * abx + aby * aby;
  float t = 0.f;
  if (lenSq > 1e-4f) {
    t = std::clamp(((px - ax) * abx + (py - ay) * aby) / lenSq, 0.f, 1.f);
  }
  const float cx = ax + abx * t - px;
  const float cy = ay + aby * t - py;
  return cx * cx + cy * cy;
}

/** Posição ao longo do segmento AB (0..1) mais próxima do ponto: ordena os hits do projétil. */
inline float projectOnSegment(float px, float py, float ax, float ay, float bx, float by) {
  const float abx = bx - ax;
  const float aby = by - ay;
  const float lenSq = abx * abx + aby * aby;
  if (lenSq <= 1e-4f) return 0.f;
  return std::clamp(((px - ax) * abx + (py - ay) * aby) / lenSq, 0.f, 1.f);
}

}  // namespace SkillShape
}  // namespace Zone
}  // namespace Umbra
