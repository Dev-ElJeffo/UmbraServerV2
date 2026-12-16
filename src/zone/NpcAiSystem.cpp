#include "zone/NpcAiSystem.hpp"
#include "zone/NpcManager.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "zone/CombatRange.hpp"
#include "zone/MovementServer.hpp"
#include "core/Logger.hpp"
#include "core/Timer.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

namespace Umbra {
namespace Zone {

namespace {
constexpr float kStateBroadcastHz = 8.f;
constexpr float kWanderPauseMinSec = 1.5f;
constexpr float kWanderPauseMaxSec = 4.0f;
constexpr float kArriveEpsilon = 40.f;
constexpr float kHomeArriveEpsilon = 60.f;
/** Ranged que tomou dano há menos que isso fica parado atacando (não recua para o stop range). */
constexpr auto kKiteHoldAfterHit = std::chrono::milliseconds(2000);
/** N2: perseguição recalcula o caminho no máximo a cada 300 ms (e só se o alvo andou 75 cm). */
constexpr int kChaseRepathMs = 300;
/** N2: destino fixo (home, ponto de passeio): só recalcula se bater numa borda. */
constexpr int kFixedGoalRepathMs = 2000;
/** N2: de quanto em quanto tempo a lista camada → malha é refeita. */
constexpr auto kNavContextRefresh = std::chrono::seconds(1);
/** Vagas (§11): só anda até a vaga se estiver mais longe que isso dela (evita tremer no lugar). */
constexpr float kSlotArriveEpsilon = 25.f;

/** Raio do corpo do mob (cápsula x escala), o mesmo de bodyMinDist sem a parte do jogador. */
float npcBodyRadius(const NpcRuntimeInstance& inst) {
  return std::max(10.f, inst.bodyMinDist() - 42.f);
}

/**
 * Distância da vaga de ataque: um pouco dentro do ponto de parada (para entrar em combate) e fora do corpo
 * do jogador (para a separação não empurrar de volta). Ranged fica quase no limite do alcance.
 */
float slotRingRadius(const NpcRuntimeInstance& inst, float stopR) {
  if (inst.combatStopRange > 0.f) return stopR * 0.95f;
  const float lo = std::min(inst.bodyMinDist() + 2.f, stopR - 5.f);
  return std::min(stopR - 5.f, std::max(stopR * 0.9f, lo));
}

thread_local std::mt19937 gNpcAiRng{std::random_device{}()};

float randFloat(float lo, float hi) {
  std::uniform_real_distribution<float> dist(lo, hi);
  return dist(gNpcAiRng);
}

float yawFromDir(float dx, float dy) {
  return std::atan2(dy, dx) * (180.f / 3.14159265358979323846f);
}

float dist2dSq(float x1, float y1, float x2, float y2) {
  const float dx = x2 - x1;
  const float dy = y2 - y1;
  return dx * dx + dy * dy;
}

/** Ponto do anel holdRadius na linha NPC→player (mais próximo) — sem órbita por hash. */
void chaseAimXY(float npcX, float npcY, float targetX, float targetY, float holdRadius,
                float& outX, float& outY) {
  const float r = std::max(40.f, holdRadius);
  const float dx = npcX - targetX;
  const float dy = npcY - targetY;
  const float len = std::sqrt(dx * dx + dy * dy);
  if (len > 0.001f) {
    outX = targetX + (dx / len) * r;
    outY = targetY + (dy / len) * r;
  } else {
    outX = targetX + r;
    outY = targetY;
  }
}

void forceBroadcast(CombatCoreEngine* combat, NpcManager* npcManager, NpcRuntimeInstance& inst,
                    const std::chrono::steady_clock::time_point& now) {
  if (!combat || !npcManager) return;
  combat->broadcastNpcStatePublic(npcManager->toStatePayload(inst), inst.instanceId);
  inst.lastBroadcastX = inst.x;
  inst.lastBroadcastY = inst.y;
  inst.lastBroadcastYaw = inst.yaw;
  inst.lastBroadcastAiState = static_cast<uint8_t>(inst.aiState);
  inst.lastBroadcastAt = now;
}

void enterReturn(NpcRuntimeInstance& inst) {
  inst.targetPlayerId = 0;
  inst.aiState = NpcAiState::Return;
  inst.hasWanderDest = false;
  inst.nav.clear();
}

// ---- N2: movimento pela navmesh (GUIA_NAVMESH_UE561.md §10) ----

/**
 * Altura do pivô do mob acima do chão da malha: homeZ - chão no home (o z gravado no banco é o do ator,
 * não o do pé). Sem chão no home, 0. Calculada uma vez por spawn.
 */
float navPivot(const Nav::NavContext& ctx, NpcRuntimeInstance& inst) {
  if (!inst.navPivotKnown) {
    float ground = 0.f;
    inst.navPivotZ = ctx.service->groundZ(ctx.level, inst.homeX, inst.homeY, inst.homeZ, ground, ctx.offset)
                         ? std::clamp(inst.homeZ - ground, 0.f, 250.f)
                         : 0.f;
    inst.navPivotKnown = true;
  }
  return inst.navPivotZ;
}

enum class NavMove { NotHandled, Moving, Arrived };

/** Anda `step` em direção a (gx, gy, gz) pela malha. NotHandled = sem malha: use a linha reta antiga. */
NavMove navMoveToward(const Nav::NavContext* ctx, NpcRuntimeInstance& inst, float gx, float gy, float gz, float step,
                      int repathMs, const std::chrono::steady_clock::time_point& now) {
  if (!ctx) return NavMove::NotHandled;
  const float pivot = navPivot(*ctx, inst);
  Nav::NavStepParams params;
  params.repathIntervalMs = repathMs;
  const Nav::NavStepResult r = Nav::advanceTowards(*ctx, inst.nav, Nav::NavVec3{inst.x, inst.y, inst.z - pivot},
                                                   Nav::NavVec3{gx, gy, gz - pivot}, step, now, params);
  if (!r.handled) return NavMove::NotHandled;
  inst.x = r.pos.x;
  inst.y = r.pos.y;
  inst.z = r.pos.z + pivot;
  if (r.dirX * r.dirX + r.dirY * r.dirY > 1.f) inst.yaw = yawFromDir(r.dirX, r.dirY);
  return r.arrived ? NavMove::Arrived : NavMove::Moving;
}

/** Empurrão curto pela malha (para na parede). false = sem malha: use o empurrão antigo. */
bool navSlide(const Nav::NavContext* ctx, NpcRuntimeInstance& inst, float tx, float ty) {
  if (!ctx) return false;
  const float pivot = navPivot(*ctx, inst);
  Nav::NavVec3 out;
  if (!Nav::slideTo(*ctx, Nav::NavVec3{inst.x, inst.y, inst.z - pivot}, Nav::NavVec3{tx, ty, inst.z - pivot}, out)) {
    return false;
  }
  inst.x = out.x;
  inst.y = out.y;
  inst.z = out.z + pivot;
  return true;
}

struct PendingNpcAttack {
  uint32_t npcInstanceId = 0;
  uint32_t npcSkillId = 0;  // 0 = basic attack
};

bool boundSkillReady(const NpcRuntimeInstance::NpcBoundSkill& b,
                     const std::chrono::steady_clock::time_point& now) {
  if (b.weight <= 0) return false;
  if (b.lastUsedAt.time_since_epoch().count() == 0) return true;
  return now >= b.lastUsedAt + std::chrono::milliseconds(b.cooldownMs);
}

uint32_t pickBoundSkillId(const NpcRuntimeInstance& inst, float distToTarget, bool includeBasic,
                           const std::chrono::steady_clock::time_point& now) {
  struct Cand {
    uint32_t id = 0;
    int32_t w = 0;
  };
  std::vector<Cand> cands;
  int32_t total = 0;
  for (const auto& b : inst.boundSkills) {
    if (!boundSkillReady(b, now)) continue;
    const float range = std::max(50.f, static_cast<float>(b.rangeMax));
    if (distToTarget > range * 1.05f) continue;
    const int32_t w = std::max(0, b.weight);
    if (w <= 0) continue;
    cands.push_back({b.npcSkillId, w});
    total += w;
  }
  if (includeBasic) {
    cands.push_back({0, 100});
    total += 100;
  }
  if (cands.empty() || total <= 0) return 0;
  std::uniform_int_distribution<int32_t> dist(1, total);
  int32_t roll = dist(gNpcAiRng);
  for (const auto& c : cands) {
    roll -= c.w;
    if (roll <= 0) return c.id;
  }
  return cands.back().id;
}
}  // namespace

NpcAiSystem::NpcAiSystem(NpcManager* npcManager, MovementServer* movementServer,
                           CombatCoreEngine* combat)
    : npcManager_(npcManager), movementServer_(movementServer), combat_(combat) {}

void NpcAiSystem::setNavigation(NavContextResolver resolver) {
  {
    std::lock_guard<std::mutex> lock(navMu_);
    navResolver_ = std::move(resolver);
  }
  navDirty_.store(true);
}

void NpcAiSystem::refreshNavContexts(const std::chrono::steady_clock::time_point& now) {
  const bool dirty = navDirty_.exchange(false);
  if (!dirty && navContextsAt_.time_since_epoch().count() != 0 && now - navContextsAt_ < kNavContextRefresh) return;
  navContextsAt_ = now;
  NavContextResolver resolver;
  {
    std::lock_guard<std::mutex> lock(navMu_);
    resolver = navResolver_;
  }
  navContexts_.clear();
  if (resolver) resolver(navContexts_);
}

void NpcAiSystem::tick(float deltaSeconds) {
  if (!npcManager_ || !movementServer_ || deltaSeconds <= 0.f) return;

  // Telemetria (ver CombatCoreEngine::tick): separa espera de lock de trabalho real.
  const int64_t cpu0 = Core::threadCpuMs();
  const int64_t t0 = Core::steadyNowMs();
  const auto players = movementServer_->getPlayerStates();  // trava MovementServer::mu_
  // R4: furtivos não puxam aggro e fazem o NPC perder o alvo (snapshot antes do forEachAlive).
  const auto stealthed =
      combat_ ? combat_->snapshotStealthedPlayers() : std::unordered_set<uint32_t>{};
  const int64_t tPlayers = Core::steadyNowMs() - t0;
  const auto now = std::chrono::steady_clock::now();
  int64_t npcLockWait = 0;
  size_t npcCount = 0;

  std::vector<PendingNpcAttack> attackQueue;
  attackQueue.reserve(8);
  // N2: contextos de navmesh por camada (fora do lock dos NPCs; o resolver lê canal e instâncias).
  refreshNavContexts(now);
  // Vagas (§11): posições do tick anterior → um ponto diferente para cada mob em volta do mesmo jogador.
  prevSlotInputs_.swap(slotInputs_);
  slotInputs_.clear();
  slots_ = Nav::computeMobSlots(prevSlotInputs_, [&players](uint32_t layer, uint32_t targetId, float& x, float& y) {
    const auto pit = players.find(targetId);
    if (pit == players.end() || pit->second.isDead || pit->second.instanceId != layer) return false;
    x = pit->second.x;
    y = pit->second.y;
    return true;
  });

  const int64_t tLoop0 = Core::steadyNowMs();
  npcManager_->forEachAlive([&](NpcRuntimeInstance& inst) {
    ++npcCount;
    // N2: malha desta camada (nullptr = sem navmesh: movimento antigo, em linha reta).
    const Nav::NavContext* nav = nullptr;
    if (!navContexts_.empty()) {
      const auto navIt = navContexts_.find(inst.instanceId);
      if (navIt != navContexts_.end() && navIt->second.ready) nav = &navIt->second;
    }
    // Usar overloads com `inst` — NÃO chamar findInstance aqui (forEachAlive já segura mu_).
    const bool npcCanMove = !combat_ || combat_->canNpcMove(inst);
    const bool npcCanAct = !combat_ || combat_->canNpcAct(inst, false);
    const float speedMultiplier =
        (combat_ ? combat_->getNpcMovementSpeedPercent(inst) / 100.f : 1.f) *
        std::clamp(inst.bossSpeedMult, 0.2f, 5.f);  // etapa 5b: fase do chefe
    // Etapa 5b: intervalo de ataque da fase do chefe (< 1 = mais rápido).
    const auto attackCd = std::chrono::milliseconds(static_cast<int64_t>(
        static_cast<float>(inst.attackCooldownMs) * std::clamp(inst.bossAttackCooldownMult, 0.2f, 5.f)));
    // --- Aggro por proximidade ---
    if (inst.isHostile && inst.aggroRadius > 0.f &&
        (inst.aiState == NpcAiState::Idle || inst.aiState == NpcAiState::Wander)) {
      const float aggroSq = inst.aggroRadius * inst.aggroRadius;
      uint32_t bestId = 0;
      float bestDist = aggroSq;
      for (const auto& kv : players) {
        const PlayerStateNet& p = kv.second;
        if (p.isDead || p.playerId == 0 || stealthed.count(p.playerId)) continue;
        if (p.instanceId != inst.instanceId) continue;  // etapa 4: só a mesma camada
        const float d = dist2dSq(inst.x, inst.y, p.x, p.y);
        if (d <= bestDist) {
          bestDist = d;
          bestId = p.playerId;
        }
      }
      if (bestId > 0) {
        inst.targetPlayerId = bestId;
        inst.aiState = NpcAiState::Chase;
        inst.hasWanderDest = false;
        inst.nextWanderAt = {};
        inst.nav.clear();
      }
    }

    // --- Resolve alvo / leash / deaggro ---
    if (inst.aiState == NpcAiState::Combat || inst.aiState == NpcAiState::Chase) {
      const auto it = players.find(inst.targetPlayerId);
      bool lost = (inst.targetPlayerId == 0 || it == players.end() || it->second.isDead ||
                   stealthed.count(inst.targetPlayerId) > 0 ||
                   it->second.instanceId != inst.instanceId);  // etapa 4: saiu da camada
      float tx = 0.f, ty = 0.f, tz = 0.f;
      if (!lost) {
        tx = it->second.x;
        ty = it->second.y;
        tz = it->second.z;
        const float leash = inst.effectiveLeashRadius();
        const float fromHome = std::sqrt(dist2dSq(inst.homeX, inst.homeY, inst.x, inst.y));
        if (fromHome > leash) {
          lost = true;
        } else {
          // Saiu do raio de interesse → volta ao spawn (não fica seguindo o player pelo mapa).
          const float deaggro = inst.effectiveDeaggroRadius();
          const float toPlayer = std::sqrt(dist2dSq(inst.x, inst.y, tx, ty));
          if (toPlayer > deaggro) {
            lost = true;
          }
        }
      }
      if (lost) {
        enterReturn(inst);
      } else {
        // Para de chase em combat_stop_range (capado ao melee reach) e ataca sem orbitar.
        const float stopR = inst.effectiveCombatStopRange();
        const float meleeReach = inst.effectiveNpcMeleeReach2D();
        float aimX = tx, aimY = ty;
        // Vagas (§11): com outros mobs no mesmo jogador, cada um mira a sua posição no anel.
        const auto slotIt = slots_.find(inst.npcInstanceId);
        const Nav::SlotAssign* slot = slotIt != slots_.end() ? &slotIt->second : nullptr;
        if (slot) {
          aimX = slot->x;
          aimY = slot->y;
        } else {
          chaseAimXY(inst.x, inst.y, tx, ty, stopR, aimX, aimY);
        }
        const float toPlayer2d = std::sqrt(dist2dSq(inst.x, inst.y, tx, ty));
        if (toPlayer2d <= stopR) {
          inst.aiState = NpcAiState::Combat;
          if (!nav) inst.z = inst.homeZ;  // com malha o z já segue o chão
          // Mantém distância de stop: se o player aproximou, o NPC recua até ~stopR.
          // Só ranged (combat_stop_range configurado); melee (0) não recua — a separação por
          // corpo fica no bodyMinDist abaixo. Tomando dano recente, o ranged segura e ataca.
          const float holdMin = stopR * 0.92f;
          const bool kites = inst.combatStopRange > 0.f;
          const bool recentlyHit = inst.lastDamagedAt.time_since_epoch().count() != 0 &&
                                   now - inst.lastDamagedAt < kKiteHoldAfterHit;
          const bool kiting = npcCanMove && kites && !recentlyHit && toPlayer2d < holdMin && toPlayer2d > 0.001f;
          if (kiting) {
            const float awayX = inst.x - tx;
            const float awayY = inst.y - ty;
            const float awayLen = std::sqrt(awayX * awayX + awayY * awayY);
            if (awayLen > 0.001f) {
              const float kiteMult = inst.effectiveKiteSpeedMult();
              const float step = inst.moveSpeed * kiteMult * speedMultiplier * deltaSeconds;
              const float need = stopR - toPlayer2d;
              const float move = std::min(need, step);
              const float kx = inst.x + (awayX / awayLen) * move;
              const float ky = inst.y + (awayY / awayLen) * move;
              // N2: recua pela malha (para na parede em vez de entrar nela).
              if (!navSlide(nav, inst, kx, ky)) {
                inst.x = kx;
                inst.y = ky;
                inst.z = inst.homeZ;
              }
            }
          }
          // Vagas (§11): em combate, se outro mob ocupa o lugar, vai andando até a própria vaga
          // (sem parar de atacar enquanto estiver no alcance).
          if (slot && npcCanMove && !kiting) {
            const float sdx = slot->x - inst.x;
            const float sdy = slot->y - inst.y;
            const float sd = std::sqrt(sdx * sdx + sdy * sdy);
            const float slotStep = inst.moveSpeed * speedMultiplier * deltaSeconds;
            if (sd > kSlotArriveEpsilon && slotStep > 0.f &&
                navMoveToward(nav, inst, slot->x, slot->y, tz, slotStep, kChaseRepathMs, now) == NavMove::NotHandled) {
              const float t = std::min(1.f, slotStep / sd);
              inst.x += sdx * t;
              inst.y += sdy * t;
            }
          }
          // Stop-and-attack: não orbita; face o player.
          const float dx = tx - inst.x;
          const float dy = ty - inst.y;
          if (dx * dx + dy * dy > 1.f) {
            inst.yaw = yawFromDir(dx, dy);
          }
          const auto readyAt =
              inst.lastAttackAt + attackCd;
          // Só enfileira basic/skills e consome CD se já estiver no reach de hit.
          if (npcCanAct && now >= readyAt && toPlayer2d <= meleeReach) {
            const uint32_t skillId = pickBoundSkillId(inst, toPlayer2d, true, now);
            attackQueue.push_back({inst.npcInstanceId, skillId});
            inst.lastAttackAt = now;
          }
        } else {
          inst.aiState = NpcAiState::Chase;
          const float chaseMult = inst.effectiveChaseSpeedMult();
          const float step = inst.moveSpeed * chaseMult * speedMultiplier * deltaSeconds;
          float dx = aimX - inst.x;
          float dy = aimY - inst.y;
          float dist = std::sqrt(dx * dx + dy * dy);
          // Dead zone do anel: se já no aim mas ainda fora do stop, fecha direto no player.
          if (!slot && dist <= 1.f && toPlayer2d > stopR) {
            dx = tx - inst.x;
            dy = ty - inst.y;
            dist = std::sqrt(dx * dx + dy * dy);
          }
          if (npcCanMove && dist > 1.f && step > 0.f) {
            // N2: caminho pela malha até o ponto de parada (contorna parede/pilar/morro).
            const float goalX = inst.x + dx;
            const float goalY = inst.y + dy;
            if (navMoveToward(nav, inst, goalX, goalY, tz, step, kChaseRepathMs, now) == NavMove::NotHandled) {
              const float t = std::min(1.f, step / dist);
              inst.x += dx * t;
              inst.y += dy * t;
              // Nunca copiar Z do player — evita flutuação / spawn deslocado.
              inst.z = inst.homeZ;
              inst.yaw = yawFromDir(tx - inst.x, ty - inst.y);
            }
          }
          if (npcCanAct &&
              now >= inst.lastAttackAt + attackCd) {
            const uint32_t skillId = pickBoundSkillId(inst, toPlayer2d, false, now);
            if (skillId > 0) {
              attackQueue.push_back({inst.npcInstanceId, skillId});
              inst.lastAttackAt = now;
            }
          }
          // Chase: leash um pouco mais folgado que o idle (senão kita e o mob “desiste”).
          const float leash = std::max(inst.effectiveLeashRadius(), inst.effectiveDeaggroRadius());
          const float fromHome = std::sqrt(dist2dSq(inst.homeX, inst.homeY, inst.x, inst.y));
          if (fromHome > leash && fromHome > 0.001f) {
            enterReturn(inst);
          }
        }
      }
    }

    // --- Return ao home ---
    if (inst.aiState == NpcAiState::Return) {
      const float dx = inst.homeX - inst.x;
      const float dy = inst.homeY - inst.y;
      const float dist = std::sqrt(dx * dx + dy * dy);
      // N2: pela malha; fim de caminho parcial (home inalcançável) conta como chegada.
      NavMove homeMove = NavMove::NotHandled;
      const float homeStep = inst.moveSpeed * speedMultiplier * deltaSeconds * 1.15f;
      if (dist > kHomeArriveEpsilon && npcCanMove && homeStep > 0.f) {
        homeMove = navMoveToward(nav, inst, inst.homeX, inst.homeY, inst.homeZ, homeStep, kFixedGoalRepathMs, now);
      }
      const float homeLeft = std::sqrt(dist2dSq(inst.x, inst.y, inst.homeX, inst.homeY));
      if (dist <= kHomeArriveEpsilon || homeLeft <= kHomeArriveEpsilon || homeMove == NavMove::Arrived) {
        inst.x = inst.homeX;
        inst.y = inst.homeY;
        inst.z = inst.homeZ;
        inst.aiState = NpcAiState::Idle;
        inst.targetPlayerId = 0;
        inst.hasWanderDest = false;
        inst.nav.clear();
        inst.nextWanderAt = now + std::chrono::milliseconds(
                                      static_cast<int>(randFloat(kWanderPauseMinSec, kWanderPauseMaxSec) * 1000.f));
        forceBroadcast(combat_, npcManager_, inst, now);
      } else if (homeMove == NavMove::NotHandled) {
        const float step =
            inst.moveSpeed * speedMultiplier * deltaSeconds * 1.15f;  // volta um pouco mais rápido
        if (npcCanMove && dist > 1.f && step > 0.f) {
          const float t = std::min(1.f, step / dist);
          inst.x += dx * t;
          inst.y += dy * t;
          inst.z = inst.homeZ;
          inst.yaw = yawFromDir(dx, dy);
        }
      }
    }

    // --- Wander ---
    if (inst.aiState == NpcAiState::Idle || inst.aiState == NpcAiState::Wander) {
      if (inst.roamRadius <= 0.f) {
        inst.aiState = NpcAiState::Idle;
        if (!nav) inst.z = inst.homeZ;
      } else {
        if (!inst.hasWanderDest) {
          if (inst.nextWanderAt.time_since_epoch().count() == 0 || now >= inst.nextWanderAt) {
            // N2: com malha, ponto andável e alcançável a partir do home (nunca atrás da parede).
            Nav::NavVec3 pick;
            if (nav && nav->service->randomPointAround(nav->level, Nav::NavVec3{inst.homeX, inst.homeY, inst.homeZ},
                                                       inst.roamRadius, pick, nav->offset)) {
              inst.wanderDestX = pick.x;
              inst.wanderDestY = pick.y;
              inst.wanderDestZ = pick.z + navPivot(*nav, inst);
            } else {
              const float angle = randFloat(0.f, 6.28318530718f);
              const float r = randFloat(inst.roamRadius * 0.25f, inst.roamRadius);
              inst.wanderDestX = inst.homeX + std::cos(angle) * r;
              inst.wanderDestY = inst.homeY + std::sin(angle) * r;
              inst.wanderDestZ = inst.homeZ;
            }
            inst.nav.clear();
            inst.hasWanderDest = true;
            inst.aiState = NpcAiState::Wander;
          }
        } else {
          const float dx = inst.wanderDestX - inst.x;
          const float dy = inst.wanderDestY - inst.y;
          const float dist = std::sqrt(dx * dx + dy * dy);
          NavMove wanderMove = NavMove::NotHandled;
          const float wanderStep = inst.moveSpeed * speedMultiplier * deltaSeconds;
          if (dist > kArriveEpsilon && npcCanMove && wanderStep > 0.f) {
            wanderMove = navMoveToward(nav, inst, inst.wanderDestX, inst.wanderDestY, inst.wanderDestZ, wanderStep,
                                       kFixedGoalRepathMs, now);
          }
          if (dist <= kArriveEpsilon || wanderMove == NavMove::Arrived) {
            inst.hasWanderDest = false;
            inst.aiState = NpcAiState::Idle;
            inst.nav.clear();
            if (!nav) inst.z = inst.homeZ;
            inst.nextWanderAt = now + std::chrono::milliseconds(
                                          static_cast<int>(randFloat(kWanderPauseMinSec, kWanderPauseMaxSec) * 1000.f));
          } else if (wanderMove != NavMove::NotHandled) {
            inst.aiState = NpcAiState::Wander;
          } else {
            const float step = inst.moveSpeed * speedMultiplier * deltaSeconds;
            if (npcCanMove && dist > 1.f && step > 0.f) {
              const float t = std::min(1.f, step / dist);
              inst.x += dx * t;
              inst.y += dy * t;
              inst.z = inst.homeZ;
              inst.yaw = yawFromDir(dx, dy);
            }
            const float fromHome = std::sqrt(dist2dSq(inst.homeX, inst.homeY, inst.x, inst.y));
            if (fromHome > inst.roamRadius && fromHome > 0.001f) {
              const float s = inst.roamRadius / fromHome;
              inst.x = inst.homeX + (inst.x - inst.homeX) * s;
              inst.y = inst.homeY + (inst.y - inst.homeY) * s;
              inst.z = inst.homeZ;
            }
            inst.aiState = NpcAiState::Wander;
          }
        }
      }
    }

    if (npcCanMove && inst.aiState != NpcAiState::Dying) {
      for (const auto& kv : players) {
        const PlayerStateNet& p = kv.second;
        if (p.isDead || p.playerId == 0) continue;
        if (p.instanceId != inst.instanceId) continue;  // etapa 4: só a mesma camada
        // Separação física só por body: o anel de stop fica no recuo limitado por kite_speed_mult.
        // Usar combat_stop_range aqui teleportava o ranged e impedia melee de fechar.
        const float minDist = inst.bodyMinDist();
        const float dx = inst.x - p.x;
        const float dy = inst.y - p.y;
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d < minDist) {
          const float px = d < 0.001f ? p.x + minDist : p.x + dx * (minDist / d);
          const float py = d < 0.001f ? p.y : p.y + dy * (minDist / d);
          // N2: o empurrão desliza pela malha (não joga o mob dentro da parede).
          if (!navSlide(nav, inst, px, py)) {
            inst.x = px;
            inst.y = py;
            inst.z = inst.homeZ;
          }
        }
      }
    }

    // --- Vagas (§11): mobs no mesmo jogador não se sobrepõem + registro para o cálculo do próximo tick ---
    if ((inst.aiState == NpcAiState::Chase || inst.aiState == NpcAiState::Combat) && inst.targetPlayerId != 0) {
      const float body = npcBodyRadius(inst);
      if (npcCanMove) {
        for (const auto& other : prevSlotInputs_) {
          if (other.npcId == inst.npcInstanceId || other.layer != inst.instanceId) continue;
          const float minD = body + other.bodyRadius;
          const float ox = inst.x - other.x;
          const float oy = inst.y - other.y;
          const float d = std::sqrt(ox * ox + oy * oy);
          if (d >= minD) continue;
          // Cada um sai metade da sobreposição (o outro faz o mesmo no turno dele).
          const float push = (minD - d) * 0.5f;
          const float nx = d > 0.001f ? ox / d : (inst.npcInstanceId > other.npcId ? 1.f : -1.f);
          const float ny = d > 0.001f ? oy / d : 0.f;
          const float px = inst.x + nx * push;
          const float py = inst.y + ny * push;
          if (!navSlide(nav, inst, px, py)) {
            inst.x = px;
            inst.y = py;
          }
        }
      }
      const auto pit = players.find(inst.targetPlayerId);
      if (pit != players.end()) {
        Nav::SlotInput in;
        in.npcId = inst.npcInstanceId;
        in.layer = inst.instanceId;
        in.targetId = inst.targetPlayerId;
        in.x = inst.x;
        in.y = inst.y;
        in.bodyRadius = body;
        in.ringRadius = slotRingRadius(inst, inst.effectiveCombatStopRange());
        slotInputs_.push_back(in);
      }
    }

    // --- Broadcast 102 throttle (Chase/Return: mais frequente para o cliente acompanhar) ---
    if (combat_) {
      const float dx = inst.x - inst.lastBroadcastX;
      const float dy = inst.y - inst.lastBroadcastY;
      float dyaw = inst.yaw - inst.lastBroadcastYaw;
      if (dyaw > 180.f) dyaw -= 360.f;
      if (dyaw < -180.f) dyaw += 360.f;
      const bool chasing = (inst.aiState == NpcAiState::Chase || inst.aiState == NpcAiState::Return);
      const float moveThreshSq = chasing ? 25.f : 100.f;  // ~5uu vs ~10uu
      const bool moved = (dx * dx + dy * dy) > moveThreshSq || std::fabs(dyaw) > 5.f;
      const float hz = chasing ? (kStateBroadcastHz * 2.f) : kStateBroadcastHz;
      const auto minInterval = std::chrono::milliseconds(static_cast<int>(1000.f / hz));
      // M5: parou de andar neste tick (com pose diferente da última enviada) ou mudou o aiState:
      // 102 na hora, para o cliente parar no ponto exato em vez de extrapolar.
      const float tdx = inst.x - inst.prevTickX;
      const float tdy = inst.y - inst.prevTickY;
      const bool movingNow = (tdx * tdx + tdy * tdy) > 0.25f;
      const bool stopped = inst.wasMovingLastTick && !movingNow && (dx * dx + dy * dy) > 1.f;
      const bool stateChanged = static_cast<uint8_t>(inst.aiState) != inst.lastBroadcastAiState;
      inst.prevTickX = inst.x;
      inst.prevTickY = inst.y;
      inst.wasMovingLastTick = movingNow;
      if (stopped || stateChanged ||
          (moved && (inst.lastBroadcastAt.time_since_epoch().count() == 0 ||
                     now - inst.lastBroadcastAt >= minInterval))) {
        forceBroadcast(combat_, npcManager_, inst, now);
      }
    }
  }, &npcLockWait);
  const int64_t tLoop = Core::steadyNowMs() - tLoop0;

  const int64_t tAtk0 = Core::steadyNowMs();
  const size_t attackCount = attackQueue.size();
  for (const PendingNpcAttack& atk : attackQueue) {
    if (!combat_) break;
    uint32_t targetId = 0;
    npcManager_->mutateInstance(atk.npcInstanceId, [&](NpcRuntimeInstance& inst) {
      targetId = inst.targetPlayerId;
    });
    if (targetId == 0) continue;
    if (atk.npcSkillId > 0) {
      combat_->processNpcSkillCast(atk.npcInstanceId, targetId, atk.npcSkillId);
    } else {
      combat_->processNpcBasicAttack(atk.npcInstanceId, targetId);
    }
  }
  const int64_t tAttacks = Core::steadyNowMs() - tAtk0;

  const int64_t total = Core::steadyNowMs() - t0;
  if (total >= 30) {
    static Core::LogThrottle slowAiThrottle(2000);
    if (slowAiThrottle.allow()) {
      Core::Logger::getInstance().warn(
          "[NpcAi] tick lento {}ms cpu={}ms (players={}ms [{} jogadores], npcLoop={}ms [lockWait={}ms, "
          "{} NPCs vivos], ataques={}ms [{}]) +{} omitidos",
          total, Core::threadCpuMs() - cpu0, tPlayers, players.size(), tLoop, npcLockWait, npcCount, tAttacks, attackCount,
          slowAiThrottle.takeSuppressed());
    }
  }
}

}  // namespace Zone
}  // namespace Umbra
