// MobSlots.cpp — vagas em anel em volta do alvo (GUIA_NAVMESH_UE561.md §11).
#include "zone/nav/MobSlots.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace Umbra {
namespace Zone {
namespace Nav {

namespace {

constexpr float kTwoPi = 6.28318530718f;

float wrapAngle(float a) {
  while (a < 0.f) a += kTwoPi;
  while (a >= kTwoPi) a -= kTwoPi;
  return a;
}

/** Ângulo que um corpo de raio `body` (+ folga) ocupa num anel de raio `r`. */
float angularSize(float body, float r) {
  const float half = std::min(1.f, (body + kSlotBodyGap * 0.5f) / std::max(1.f, r));
  return 2.f * std::asin(half);
}

struct Member {
  const SlotInput* in = nullptr;
  float angle = 0.f;
  float dist = 0.f;
};

/** Espalha os ângulos (ordenados) até cada vizinho ficar a pelo menos `gap`. */
void spreadAngles(std::vector<Member>& ring, float gap) {
  const size_t n = ring.size();
  if (n < 2) return;
  std::sort(ring.begin(), ring.end(), [](const Member& a, const Member& b) { return a.angle < b.angle; });
  if (gap * static_cast<float>(n) >= kTwoPi) {
    // Não cabe com folga: distribui igual, mantendo a ordem e o 1º ângulo.
    const float step = kTwoPi / static_cast<float>(n);
    for (size_t i = 1; i < n; ++i) ring[i].angle = wrapAngle(ring[0].angle + step * static_cast<float>(i));
    return;
  }
  // Relaxação: cada par vizinho perto demais é afastado meio a meio (o anel é circular).
  for (int iter = 0; iter < 24; ++iter) {
    bool moved = false;
    for (size_t i = 0; i < n; ++i) {
      Member& a = ring[i];
      Member& b = ring[(i + 1) % n];
      float diff = b.angle - a.angle;
      if (i + 1 == n) diff += kTwoPi;
      if (diff < gap) {
        const float push = (gap - diff) * 0.5f;
        a.angle -= push;
        b.angle += push;
        moved = true;
      }
    }
    if (!moved) break;
  }
  for (auto& m : ring) m.angle = wrapAngle(m.angle);
}

}  // namespace

std::unordered_map<uint32_t, SlotAssign> computeMobSlots(
    const std::vector<SlotInput>& mobs,
    const std::function<bool(uint32_t layer, uint32_t targetId, float& x, float& y)>& targetPos) {
  std::unordered_map<uint32_t, SlotAssign> out;
  if (mobs.empty() || !targetPos) return out;

  // Grupo = mesma camada, mesmo alvo e mesmo tipo de anel (corpo a corpo < 300 cm; distância à parte).
  using Key = std::tuple<uint32_t, uint32_t, bool>;
  std::map<Key, std::vector<const SlotInput*>> groups;
  for (const auto& m : mobs) {
    if (m.targetId == 0) continue;
    groups[Key{m.layer, m.targetId, m.ringRadius >= 300.f}].push_back(&m);
  }

  for (const auto& [key, list] : groups) {
    float tx = 0.f;
    float ty = 0.f;
    if (!targetPos(std::get<0>(key), std::get<1>(key), tx, ty)) continue;

    float body = 0.f;
    // O menor raio do grupo: assim a vaga de ataque fica dentro do alcance de todos.
    float ringR = 1e9f;
    std::vector<Member> members;
    members.reserve(list.size());
    for (const SlotInput* in : list) {
      body = std::max(body, std::max(10.f, in->bodyRadius));
      ringR = std::min(ringR, std::max(40.f, in->ringRadius));
      const float dx = in->x - tx;
      const float dy = in->y - ty;
      Member m;
      m.in = in;
      m.dist = std::sqrt(dx * dx + dy * dy);
      m.angle = m.dist > 0.001f ? wrapAngle(std::atan2(dy, dx)) : 0.f;
      members.push_back(m);
    }
    // Quem está mais perto ganha o anel de ataque.
    std::sort(members.begin(), members.end(), [](const Member& a, const Member& b) {
      return a.dist != b.dist ? a.dist < b.dist : a.in->npcId < b.in->npcId;
    });

    size_t next = 0;
    for (int ring = 0; ring < kSlotMaxRings && next < members.size(); ++ring) {
      const float r = ringR + static_cast<float>(ring) * (2.f * body + kSlotBodyGap);
      const float gap = angularSize(body, r);
      const size_t capacity = std::max<size_t>(1, static_cast<size_t>(std::floor(kTwoPi / gap)));
      const bool last = ring + 1 == kSlotMaxRings;
      const size_t take = last ? members.size() - next : std::min(capacity, members.size() - next);
      std::vector<Member> ringMembers(members.begin() + static_cast<std::ptrdiff_t>(next),
                                      members.begin() + static_cast<std::ptrdiff_t>(next + take));
      next += take;
      spreadAngles(ringMembers, gap);
      for (const auto& m : ringMembers) {
        SlotAssign a;
        a.angle = m.angle;
        a.radius = r;
        a.ring = static_cast<uint8_t>(ring);
        a.x = tx + std::cos(m.angle) * r;
        a.y = ty + std::sin(m.angle) * r;
        out[m.in->npcId] = a;
      }
    }
  }
  return out;
}

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
