// NpcNavigator.cpp — seguidor de caminho dos mobs (N2). Guia: docs_main/GUIA_NAVMESH_UE561.md §10.
#include "zone/nav/NpcNavigator.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Umbra {
namespace Zone {
namespace Nav {

namespace {

float dist2d(const NavVec3& a, const NavVec3& b) {
  const float dx = b.x - a.x;
  const float dy = b.y - a.y;
  return std::sqrt(dx * dx + dy * dy);
}

/** Monta o caminho de `from` a `goal`. Linha de visão livre = reta (sem A*). false = sem malha/caminho. */
bool computePath(const NavContext& ctx, NpcNavState& st, const NavVec3& from, const NavVec3& goal,
                 std::chrono::steady_clock::time_point now, const NavStepParams& params) {
  st.path.clear();
  st.next = 0;
  st.partial = false;
  if (ctx.service->hasLineOfSight(ctx.level, from, goal, ctx.offset)) {
    st.path.push_back(from);
    st.path.push_back(goal);
  } else {
    auto r = ctx.service->findPath(ctx.level, from, goal, ctx.offset, 64);
    if (!r.ok || r.points.empty()) return false;
    st.path = std::move(r.points);
    st.partial = r.partial;
  }
  // O 1º canto é a própria posição: começa a andar para o 2º.
  st.next = st.path.size() > 1 ? 1 : st.path.size();
  st.goal = goal;
  st.hasGoal = true;
  st.repathAt = now + std::chrono::milliseconds(std::max(0, params.repathIntervalMs));
  return true;
}

}  // namespace

NavStepResult advanceTowards(const NavContext& ctx, NpcNavState& st, const NavVec3& from, const NavVec3& goal,
                             float step, std::chrono::steady_clock::time_point now, const NavStepParams& params) {
  NavStepResult r;
  if (!ctx.ready || ctx.service == nullptr || ctx.level.empty()) return r;

  bool need = !st.hasGoal || st.path.empty();
  if (!need && dist2d(goal, st.goal) > params.repathGoalDrift && now >= st.repathAt) need = true;
  if (need && !computePath(ctx, st, from, goal, now, params)) {
    st.clear();
    return r;
  }

  // Percorre os cantos consumindo o passo do tick (pode passar por mais de um canto num tick).
  NavVec3 pos = from;
  float remaining = std::max(0.f, step);
  while (remaining > 0.001f && st.next < st.path.size()) {
    const NavVec3& c = st.path[st.next];
    const float d = dist2d(pos, c);
    if (d <= remaining) {
      pos = c;
      remaining -= d;
      ++st.next;
    } else {
      const float t = remaining / d;
      pos.x += (c.x - pos.x) * t;
      pos.y += (c.y - pos.y) * t;
      pos.z += (c.z - pos.z) * t;
      remaining = 0.f;
    }
  }

  // Confere o passo na malha: dá o z do chão e impede atravessar parede.
  NavVec3 out;
  if (!ctx.service->moveAlongSurface(ctx.level, from, pos, out, ctx.offset)) {
    st.clear();
    return r;
  }
  const float wanted = dist2d(from, pos);
  const float got = dist2d(from, out);
  if (wanted > 1.f && got < wanted * 0.5f) {
    // Bateu numa borda que o caminho não previa (ex.: a malha mudou): recalcula no próximo tick.
    st.path.clear();
  }

  r.handled = true;
  r.pos = out;
  r.partial = st.partial;
  r.arrived = !st.path.empty() && st.next >= st.path.size();
  r.dirX = out.x - from.x;
  r.dirY = out.y - from.y;
  return r;
}

bool slideTo(const NavContext& ctx, const NavVec3& from, const NavVec3& to, NavVec3& out) {
  if (!ctx.ready || ctx.service == nullptr || ctx.level.empty()) return false;
  return ctx.service->moveAlongSurface(ctx.level, from, to, out, ctx.offset);
}

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
