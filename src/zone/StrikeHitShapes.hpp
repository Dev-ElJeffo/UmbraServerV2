// StrikeHitShapes.hpp — cápsulas de acerto dos golpes do combate action (docs_main/PLANO_COMBATE_ACTION_UE561.md, A1).
// Funções puras (sem estado), testadas em tests/test_lag_compensation.cpp.
//
// skills.hit_shapes_json guarda as cápsulas por etapa do combo, no espaço do atacante
// (x = frente, y = direita, em uu; a altura é medida a partir do pé do atacante):
//   [ [ {"a":[30,-60],"b":[170,40],"r":55,"h":160} ],   <- golpe 1 (até 3 cápsulas)
//     [ {"a":[30,0],"b":[190,0],"r":60} ],              <- golpe 2
//     ... ]
// Um objeto ou uma lista simples de cápsulas (sem a lista externa) vale para todos os golpes.
// Vazio/inválido = cápsula padrão gerada pelo alcance do básico.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "zone/SkillShape.hpp"

namespace Umbra {
namespace Zone {
namespace StrikeHit {

/** Limites (o JSON vem do Manager; nunca confiar cegamente). */
constexpr size_t kMaxSteps = 8;
constexpr size_t kMaxCapsulesPerStep = 3;
constexpr float kMaxReach = 1500.f;
constexpr float kMinRadius = 5.f;
constexpr float kMaxRadius = 600.f;
constexpr float kDefaultHalfHeight = 160.f;

struct Capsule {
  float ax = 30.f, ay = 0.f;  // início (frente, direita)
  float bx = 180.f, by = 0.f; // fim
  float radius = 60.f;
  /** Diferença de altura máxima (uu) entre o pé do atacante e o do alvo. */
  float halfHeight = kDefaultHalfHeight;
};

using Step = std::vector<Capsule>;

/** Cápsula padrão (sem JSON): reta à frente até o alcance do básico. */
inline Capsule defaultCapsule(float rangeMax) {
  Capsule c;
  c.ax = 30.f;
  c.ay = 0.f;
  c.bx = std::clamp(rangeMax, 80.f, kMaxReach);
  c.by = 0.f;
  c.radius = 70.f;
  return c;
}

namespace detail {
inline bool readPoint(const nlohmann::json& j, const char* key, float& x, float& y) {
  if (!j.contains(key)) return false;
  const auto& p = j.at(key);
  if (!p.is_array() || p.size() < 2 || !p[0].is_number() || !p[1].is_number()) return false;
  x = std::clamp(p[0].get<float>(), -kMaxReach, kMaxReach);
  y = std::clamp(p[1].get<float>(), -kMaxReach, kMaxReach);
  return true;
}

inline bool readCapsule(const nlohmann::json& j, Capsule& out) {
  if (!j.is_object()) return false;
  Capsule c;
  if (!readPoint(j, "a", c.ax, c.ay) || !readPoint(j, "b", c.bx, c.by)) return false;
  if (j.contains("r") && j["r"].is_number()) c.radius = j["r"].get<float>();
  if (j.contains("h") && j["h"].is_number()) c.halfHeight = j["h"].get<float>();
  c.radius = std::clamp(c.radius, kMinRadius, kMaxRadius);
  c.halfHeight = std::clamp(c.halfHeight, 20.f, 1000.f);
  out = c;
  return true;
}

inline bool readStep(const nlohmann::json& j, Step& out) {
  out.clear();
  if (j.is_object()) {
    Capsule c;
    if (readCapsule(j, c)) out.push_back(c);
  } else if (j.is_array()) {
    for (const auto& item : j) {
      if (out.size() >= kMaxCapsulesPerStep) break;
      Capsule c;
      if (readCapsule(item, c)) out.push_back(c);
    }
  }
  return !out.empty();
}
}  // namespace detail

/**
 * Lê o hit_shapes_json. Devolve as etapas (1 etapa = vale para todos os golpes).
 * JSON vazio ou inválido = lista vazia (quem chama usa a cápsula padrão).
 */
inline std::vector<Step> parseSteps(const std::string& text) {
  std::vector<Step> steps;
  if (text.empty()) return steps;
  const nlohmann::json j = nlohmann::json::parse(text, nullptr, /*allow_exceptions=*/false);
  if (j.is_discarded()) return steps;
  if (j.is_object()) {
    Step s;
    if (detail::readStep(j, s)) steps.push_back(std::move(s));
    return steps;
  }
  if (!j.is_array() || j.empty()) return steps;
  // Lista simples de cápsulas (objetos) = uma etapa para todos os golpes.
  if (j[0].is_object()) {
    Step s;
    if (detail::readStep(j, s)) steps.push_back(std::move(s));
    return steps;
  }
  for (const auto& stepJson : j) {
    if (steps.size() >= kMaxSteps) break;
    Step s;
    // Etapa inválida vira vazia: mantém o índice do golpe (quem chama usa o padrão nela).
    detail::readStep(stepJson, s);
    steps.push_back(std::move(s));
  }
  return steps;
}

/** Cápsulas do golpe `step` (combo); sem dado para ele = a cápsula padrão. */
inline Step stepCapsules(const std::vector<Step>& steps, size_t step, float rangeMax) {
  if (steps.size() == 1 && !steps[0].empty()) return steps[0];
  if (step < steps.size() && !steps[step].empty()) return steps[step];
  return Step{defaultCapsule(rangeMax)};
}

/** Maior alcance das cápsulas (uu, a partir do atacante): pré-filtro barato dos candidatos. */
inline float maxReach(const Step& caps) {
  float reach = 0.f;
  for (const Capsule& c : caps) {
    const float ra = std::sqrt(c.ax * c.ax + c.ay * c.ay);
    const float rb = std::sqrt(c.bx * c.bx + c.by * c.by);
    reach = std::max(reach, std::max(ra, rb) + c.radius);
  }
  return reach;
}

/**
 * Arco total (graus) coberto pelas cápsulas, visto do atacante: o maior desvio da frente de cada ponta
 * mais o raio. Só para o desenho do aviso no chão (cone do 99); o acerto continua sendo pelas cápsulas.
 */
inline float approxArcDeg(const Step& caps) {
  float half = 10.f;
  for (const Capsule& c : caps) {
    const float pts[2][2] = {{c.ax, c.ay}, {c.bx, c.by}};
    for (const auto& p : pts) {
      // Borda lateral da ponta (|y| + raio); x m�nimo = raio, para a ponta colada no corpo n�o abrir 180�.
      const float side = std::fabs(p[1]) + std::max(0.f, c.radius);
      const float fwd = std::max(p[0], std::max(1.f, c.radius));
      half = std::max(half, std::atan2(side, fwd) * 57.29578f);
    }
  }
  return std::clamp(half * 2.f, 20.f, 360.f);
}

/** Cápsula do espaço do atacante para o mundo (ox,oy = pé do atacante, yaw da mira). */
inline void toWorld(const Capsule& c, float ox, float oy, float yawDeg, float& wax, float& way, float& wbx,
                    float& wby) {
  float fx = 0.f, fy = 0.f;
  SkillShape::yawToDir(yawDeg, fx, fy);
  // Direita = (-fy, fx), igual ao SkillShape::inRect e ao UE (+Y à direita do +X).
  wax = ox + fx * c.ax - fy * c.ay;
  way = oy + fy * c.ax + fx * c.ay;
  wbx = ox + fx * c.bx - fy * c.by;
  wby = oy + fy * c.bx + fx * c.by;
}

/** O alvo (px,py,pz; raio do corpo targetRadius) está dentro de alguma cápsula do golpe? */
inline bool hitsAny(const Step& caps, float ox, float oy, float oz, float yawDeg, float px, float py, float pz,
                    float targetRadius = SkillShape::kTargetRadius) {
  for (const Capsule& c : caps) {
    if (std::fabs(pz - oz) > c.halfHeight) continue;
    float ax = 0.f, ay = 0.f, bx = 0.f, by = 0.f;
    toWorld(c, ox, oy, yawDeg, ax, ay, bx, by);
    const float r = c.radius + targetRadius;
    if (SkillShape::distSqPointSegment(px, py, ax, ay, bx, by) <= r * r) return true;
  }
  return false;
}

/** JSON compacto das cápsulas de um golpe (vai no 99 para o desenho de depuração no cliente). */
inline std::string stepToJson(const Step& caps) {
  nlohmann::json arr = nlohmann::json::array();
  for (const Capsule& c : caps) {
    arr.push_back({{"a", {std::round(c.ax), std::round(c.ay)}},
                   {"b", {std::round(c.bx), std::round(c.by)}},
                   {"r", std::round(c.radius)},
                   {"h", std::round(c.halfHeight)}});
  }
  return arr.dump();
}

}  // namespace StrikeHit
}  // namespace Zone
}  // namespace Umbra
