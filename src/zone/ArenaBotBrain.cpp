// ArenaBotBrain.cpp — cérebro dos bots da arena (etapa D2). Ver ArenaBotBrain.hpp.
#include "zone/ArenaBotBrain.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>

#include "core/Logger.hpp"
#include "core/Timer.hpp"
#include "services/SkillService.hpp"
#include "zone/ArenaService.hpp"
#include "zone/CharacterStateLoader.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "zone/MovementServer.hpp"
#include "zone/SkillShape.hpp"

namespace Umbra {
namespace Zone {

namespace {

using Combat::AimMode;
using Combat::EffectType;
using Combat::SkillData;
using Combat::SkillType;
using Combat::TargetType;

/** Telegraph guardado além do golpe (margem para o último tick). */
constexpr int64_t kThreatKeepMs = 600;
/** Deslocamento entre dois ticks que só um knockback/puxão/dash explica. */
constexpr float kDisplacedJump = 140.f;
constexpr int64_t kDisplacedPauseMs = 350;
/** O dash só sai se a malha deixa andar ao menos esta fração da distância. */
constexpr float kDashMinFreeFraction = 0.7f;
/** Corpo do bot no teste de telegraph (cápsula do personagem + folga). */
constexpr float kBodyRadius = 55.f;
constexpr int64_t kStatsLogMs = 30000;

float dist2(float ax, float ay, float bx, float by) {
  return std::sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
}

bool hasEffect(const SkillData& s, std::initializer_list<EffectType> types) {
  for (const auto& e : s.effects) {
    for (EffectType t : types) {
      if (e.effectType == t) return true;
    }
  }
  return false;
}

bool isHealish(const SkillData& s) { return hasEffect(s, {EffectType::HEAL, EffectType::HOT, EffectType::SHIELD}); }
bool isControl(const SkillData& s) {
  return s.isInterrupt || hasEffect(s, {EffectType::STUN, EffectType::SILENCE, EffectType::INTERRUPT});
}

/** Alcance útil da skill contra um alvo (cm, no plano). */
float reachOf(const SkillData& s) {
  switch (s.aimMode) {
    case AimMode::GROUND_CIRCLE:
    case AimMode::LEAP:
    case AimMode::LOB:
      return s.effectiveAimRange() + s.effectiveAreaRadius() * 0.5f;
    case AimMode::SELF_CIRCLE:
      return s.effectiveAreaRadius();
    case AimMode::LINE:
    case AimMode::DASH:
    case AimMode::CONE:
    case AimMode::PROJECTILE:
    case AimMode::BEAM:  // A10: o feixe sai do bot na direção do alvo
      return s.effectiveShapeLength() * 0.9f;
    case AimMode::TARGET:
    default:
      return static_cast<float>(s.rangeMax > 0 ? s.rangeMax : 100);
  }
}

float travelSpeedOf(const SkillData& s) {
  switch (s.aimMode) {
    case AimMode::PROJECTILE:
    case AimMode::DASH:
    case AimMode::LEAP:
      return s.effectiveTravelSpeed();
    default:
      return 0.f;
  }
}

float normYaw(float y) {
  while (y > 180.f) y -= 360.f;
  while (y < -180.f) y += 360.f;
  return y;
}

}  // namespace

ArenaBotBrain::ArenaBotBrain(MovementServer* movement, CombatCoreEngine* combat, ArenaService* arena,
                             BotService* bots)
    : movement_(movement), combat_(combat), arena_(arena), bots_(bots) {}

float ArenaBotBrain::roll01() { return std::uniform_real_distribution<float>(0.f, 1.f)(rng_); }

float ArenaBotBrain::gaussian(float sigma) {
  if (sigma <= 0.f) return 0.f;
  return std::normal_distribution<float>(0.f, sigma)(rng_);
}

void ArenaBotBrain::onCastObserved(const SkillCastBroadcastPayload& cast) {
  if (cast.sourceType != static_cast<uint8_t>(CombatTargetType::Player)) return;
  if (cast.aimMode == 0) {
    // A12: skill de alvo num player (talvez um bot): não dá para sair da forma, mas dá para erguer a guarda.
    if (cast.targetId == 0 || cast.targetId == cast.sourcePlayerId ||
        cast.targetType != static_cast<uint8_t>(CombatTargetType::Player)) {
      return;
    }
    StrikeThreat s;
    s.sourceId = cast.sourcePlayerId;
    s.targetId = cast.targetId;
    s.seenAtMs = Core::steadyNowMs();
    s.hitAtMs = s.seenAtMs + static_cast<int64_t>(cast.castTimeMs);
    std::lock_guard<std::mutex> lock(threatMu_);
    if (strikes_.size() > 256) strikes_.erase(strikes_.begin(), strikes_.begin() + 128);
    strikes_.push_back(s);
    return;
  }
  BotBrain::Threat t;
  t.sourceId = cast.sourcePlayerId;
  t.skillId = cast.skillId;
  t.aimMode = cast.aimMode;
  t.ox = cast.aimX;
  t.oy = cast.aimY;
  t.yawDeg = cast.aimYawDeg;
  t.length = cast.shapeLength;
  t.width = cast.shapeWidth;
  t.angleDeg = cast.shapeAngleDeg;
  t.radius = cast.areaRadius;
  t.seenAtMs = Core::steadyNowMs();
  // Projétil/investida: o golpe atravessa a forma depois do cast; 1,2 s cobre a viagem típica.
  const int64_t travelMs = (cast.aimMode == 4 || cast.aimMode == 6 || cast.aimMode == 7) ? 1200 : 0;
  t.hitAtMs = t.seenAtMs + static_cast<int64_t>(cast.castTimeMs) + travelMs;
  std::lock_guard<std::mutex> lock(threatMu_);
  if (threats_.size() > 256) threats_.erase(threats_.begin(), threats_.begin() + 128);
  threats_.push_back(t);
}

void ArenaBotBrain::onBasicObserved(const BasicAttackBroadcastPayload& basic) {
  if (basic.sourceType != static_cast<uint8_t>(CombatTargetType::Player) || !combat_) return;
  uint16_t range = 250;
  uint32_t cd = 800;
  combat_->getBasicAttackInfo(basic.classId, range, cd);
  StrikeThreat s;
  s.sourceId = basic.sourcePlayerId;
  s.targetId = basic.targetId;  // golpe action: 0 (vale o alcance)
  s.reach = static_cast<float>(range);
  s.ranged = range >= 400;
  s.seenAtMs = Core::steadyNowMs();
  s.hitAtMs = s.seenAtMs + static_cast<int64_t>(basic.hitWindowMs);
  std::lock_guard<std::mutex> lock(threatMu_);
  if (strikes_.size() > 256) strikes_.erase(strikes_.begin(), strikes_.begin() + 128);
  strikes_.push_back(s);
}

bool ArenaBotBrain::planGuardAgainst(uint32_t botId, BotState& st, uint32_t sourceId, int64_t seenAtMs,
                                     int64_t hitAtMs, bool precise) {
  // Erguer a guarda cancela o cast em curso: o bot não troca a skill pela guarda.
  if (st.guardAtMs != 0 || st.dashAtMs != 0 || !combat_ || combat_->isPlayerCasting(botId)) return false;
  const auto& prof = st.loadout.profile;
  // Erguer a guarda é mais rápido que decidir um alvo: 60% da reação sorteada.
  const int64_t react = BotBrain::jitteredReactionMs(prof.reactionMs, roll01()) * 6 / 10;
  const BotBrain::GuardPlan g =
      BotBrain::planGuard(seenAtMs, hitAtMs, react, precise, prof.guardChance, prof.parryChance,
                          combat_->getParryWindowMs(), roll01(), roll01(), roll01());
  if (!g.go) return false;
  st.guardAtMs = g.raiseAtMs;
  st.guardReleaseMs = g.releaseAtMs;
  st.guardSourceId = sourceId;
  if (g.parry) ++st.parriesPlanned;
  return true;
}

bool ArenaBotBrain::isHealerClass(uint32_t classId) {
  auto it = healerByClass_.find(classId);
  if (it != healerByClass_.end()) return it->second;
  bool healer = false;
  if (auto* skills = combat_ ? combat_->getSkillService() : nullptr) {
    for (const SkillData* s : skills->getSkillsByClass(classId)) {
      if (s && (s->target == TargetType::ALLY || s->target == TargetType::PARTY ||
                s->target == TargetType::AREA_ALLY) &&
          hasEffect(*s, {EffectType::HEAL, EffectType::HOT})) {
        healer = true;
        break;
      }
    }
  }
  healerByClass_[classId] = healer;
  return healer;
}

void ArenaBotBrain::loadBot(uint32_t botId, BotState& st) {
  if (!bots_ || !bots_->loadoutOf(botId, st.loadout)) return;
  uint16_t range = 250;
  uint32_t cd = 800;
  if (combat_ && combat_->getBasicAttackInfo(st.loadout.classId, range, cd)) {
    st.basicRange = range;
    st.basicCooldownMs = cd;
  }
  std::vector<float> damageRanges;
  if (auto* skills = combat_ ? combat_->getSkillService() : nullptr) {
    for (const auto& r : st.loadout.rules) {
      const SkillData* s = skills->getSkillData(r.skillId);
      if (s && hasEffect(*s, {EffectType::DAMAGE, EffectType::DOT})) damageRanges.push_back(reachOf(*s));
    }
  }
  const auto& p = st.loadout.profile;
  st.ranged = p.role == 2 || p.role == 3 ||
              (p.role == 0 && BotBrain::isRangedKit(static_cast<float>(st.basicRange), damageRanges));
  st.keepRange = BotBrain::desiredRange(st.ranged, static_cast<float>(st.basicRange), damageRanges, p.preferredRange);
  if (!st.ranged) st.keepRange = std::min(st.keepRange, static_cast<float>(st.basicRange) * 0.9f);
  st.loaded = true;
  Core::Logger::getInstance().info(
      "[BotBrain] bot {}: {} skill(s) ({}), básica {} cm / {} ms, {} a {:.0f} cm, reação {} ms, mira {:.1f}°",
      botId, st.loadout.rules.size(), st.loadout.rulesFromProfile ? "lista do perfil" : "automática",
      st.basicRange, st.basicCooldownMs, st.ranged ? "ranged" : "melee", st.keepRange, p.reactionMs, p.aimErrorDeg);
}

void ArenaBotBrain::tick() {
  if (!movement_ || !combat_ || !arena_ || !bots_) return;
  const int64_t now = Core::steadyNowMs();
  const float dt = lastTickMs_ == 0 ? 0.1f : std::clamp(static_cast<float>(now - lastTickMs_) / 1000.f, 0.02f, 0.3f);
  lastTickMs_ = now;

  const auto matches = arena_->snapshotBotMatches();
  if (matches.empty()) {
    states_.clear();
    tracks_.clear();
    std::lock_guard<std::mutex> lock(threatMu_);
    threats_.clear();
    strikes_.clear();
    return;
  }
  {
    std::lock_guard<std::mutex> lock(threatMu_);
    threats_.erase(std::remove_if(threats_.begin(), threats_.end(),
                                  [now](const BotBrain::Threat& t) { return now > t.hitAtMs + kThreatKeepMs; }),
                   threats_.end());
    // A12: básico à distância soma a viagem do projétil; a folga cobre ela.
    strikes_.erase(std::remove_if(strikes_.begin(), strikes_.end(),
                                  [now](const StrikeThreat& s) { return now > s.hitAtMs + 2000; }),
                   strikes_.end());
  }
  std::unordered_map<uint32_t, Nav::NavContext> navs;
  if (navResolver_) navResolver_(navs);
  auto* loader = combat_->getCharacterStateLoader();

  std::unordered_set<uint32_t> seen;
  for (const auto& m : matches) {
    std::vector<MemberView> members;
    for (const auto& mb : m.members) {
      MemberView v;
      v.id = mb.playerId;
      v.team = mb.team;
      v.alive = mb.alive;
      v.isBot = mb.isBot;
      PlayerBrief b;
      if (movement_->tryGetPlayerBrief(mb.playerId, b)) {
        v.online = true;
        v.x = b.x;
        v.y = b.y;
        v.z = b.z;
        v.layer = b.layer;
        v.classId = b.classId;
        if (b.isDead) v.alive = false;
      }
      Combat::CharacterState cs;
      if (loader && loader->tryGetCachedState(mb.playerId, cs) && cs.buffedStats.maxHealth > 0) {
        v.hpPct = std::clamp(static_cast<float>(cs.buffedStats.currentHealth) /
                                 static_cast<float>(cs.buffedStats.maxHealth),
                             0.f, 1.f);
      }
      // Velocidade suavizada (predição da mira).
      Track& tr = tracks_[mb.playerId];
      // Amostra a cada >= 90 ms: com o cérebro a 30 Hz, o frame do jogador real ainda não chegou
      // em todo tick e a velocidade cairia a zero entre um frame e outro.
      const bool sample = tr.atMs == 0 || now - tr.atMs >= 90;
      if (v.online && sample && tr.atMs > 0 && now > tr.atMs) {
        const float tdt = static_cast<float>(now - tr.atMs) / 1000.f;
        const float jump = dist2(v.x, v.y, tr.x, tr.y);
        if (jump < 600.f) {
          tr.vx = tr.vx * 0.5f + (v.x - tr.x) / tdt * 0.5f;
          tr.vy = tr.vy * 0.5f + (v.y - tr.y) / tdt * 0.5f;
        } else {
          tr.vx = tr.vy = 0.f;  // teleporte/respawn
        }
      }
      if (v.online && sample) {
        tr.x = v.x;
        tr.y = v.y;
        tr.z = v.z;
        tr.atMs = now;
      }
      v.vx = tr.vx;
      v.vy = tr.vy;
      members.push_back(v);
    }

    auto navIt = navs.find(m.instanceId);
    const Nav::NavContext* nav = (navIt != navs.end() && navIt->second.ready) ? &navIt->second : nullptr;
    const bool fighting = m.phase == ArenaPhase::Fight || m.phase == ArenaPhase::SuddenDeath;

    for (const auto& self : members) {
      if (!self.isBot) continue;
      seen.insert(self.id);
      BotState& st = states_[self.id];
      if (st.matchId != m.matchId) {
        st = BotState{};
        st.matchId = m.matchId;
      }
      if (!st.loaded) loadBot(self.id, st);
      if (!st.loaded || !self.online || self.layer != m.instanceId) continue;
      // Arma na mão (119): saca na contagem, com a animação, e guarda no resultado. Se a luta já
      // começou (bot sem contagem), entra armado sem a animação. Entre rodadas segue como está.
      if (self.alive && (fighting || m.phase == ArenaPhase::Countdown)) {
        movement_->setVirtualPlayerStance(self.id, true, fighting);
      } else if (self.alive && m.phase == ArenaPhase::Result) {
        movement_->setVirtualPlayerStance(self.id, false, false);
      }
      if (fighting && self.alive) {
        thinkBot(self.id, st, members, m.recentHits, nav, now, dt);
      } else {
        st.nav.clear();
        st.targetId = 0;
        st.hasLast = false;
        st.dashAtMs = 0;
        // A12: fim da luta com a guarda erguida: baixa (o 164 do jogador faria o mesmo).
        if (st.guardRaised) combat_->enqueueActionInput(self.id, 1, false);
        st.guardAtMs = 0;
        st.guardRaised = false;
        // Fora da luta o bot também fica no chão do navmesh: o z do spawn (Manager) pode estar
        // acima do piso, e o cliente tocava a queda em loop na preparação e na contagem.
        MemberView grounded = self;
        grounded.z = snapToGround(self.id, st, self, nav, now);
        // Preparação e contagem: olha para o inimigo mais perto.
        if (self.alive && (m.phase == ArenaPhase::Prep || m.phase == ArenaPhase::Countdown)) {
          const MemberView* nearest = nullptr;
          float best = 1e9f;
          for (const auto& o : members) {
            if (o.team == self.team || !o.online || o.layer != self.layer) continue;
            const float d = dist2(self.x, self.y, o.x, o.y);
            if (d < best) {
              best = d;
              nearest = &o;
            }
          }
          faceTarget(self.id, st, grounded, nearest);
          if (m.phase == ArenaPhase::Countdown) preBuff(self.id, st, grounded, now);
          else st.prebuffed.clear();  // preparação: o reset da rodada limpa os buffs
        }
      }
    }
  }
  for (auto it = states_.begin(); it != states_.end();) {
    it = seen.count(it->first) ? std::next(it) : states_.erase(it);
  }

  if (now - lastStatsLogMs_ >= kStatsLogMs) {
    lastStatsLogMs_ = now;
    for (const auto& [id, st] : states_) {
      Core::Logger::getInstance().info(
          "[BotBrain] bot {}: {} skill(s), {} básica(s), {} dash(es), {} guarda(s) ({} no tempo do parry) na partida {}",
          id, st.skillsCast, st.basicsCast, st.dashes, st.guards, st.parriesPlanned, st.matchId);
    }
  }
}

void ArenaBotBrain::thinkBot(uint32_t botId, BotState& st, const std::vector<MemberView>& members,
                             const std::vector<std::pair<uint32_t, uint32_t>>& hits, const Nav::NavContext* nav,
                             int64_t now, float dtSec) {
  const MemberView* selfPtr = nullptr;
  for (const auto& m : members) {
    if (m.id == botId) selfPtr = &m;
  }
  if (!selfPtr) return;
  const MemberView& self = *selfPtr;
  const auto& prof = st.loadout.profile;

  // Deslocado por fora (knockback, puxão, o próprio dash): espera a animação acabar.
  if (st.hasLast && dist2(self.x, self.y, st.lastX, st.lastY) > kDisplacedJump) {
    st.pauseUntilMs = std::max(st.pauseUntilMs, now + kDisplacedPauseMs);
    st.nav.clear();
  }
  st.hasLast = true;
  st.lastX = self.x;
  st.lastY = self.y;
  st.lastZ = self.z;

  std::vector<const MemberView*> enemies;
  for (const auto& m : members) {
    if (m.team != self.team && m.alive && m.online && m.layer == self.layer) enemies.push_back(&m);
  }

  // ---- Esquiva: dentro de um telegraph inimigo → dash para fora ----
  {
    std::vector<BotBrain::Threat> threats;
    {
      std::lock_guard<std::mutex> lock(threatMu_);
      threats = threats_;
    }
    for (const auto& t : threats) {
      if (t.hitAtMs < now) continue;
      const bool fromEnemy = std::any_of(enemies.begin(), enemies.end(),
                                         [&](const MemberView* e) { return e->id == t.sourceId; });
      if (!fromEnemy || !BotBrain::threatCovers(t, self.x, self.y, kBodyRadius)) continue;
      const uint64_t key = (static_cast<uint64_t>(t.sourceId) << 32) ^ static_cast<uint64_t>(t.seenAtMs);
      if (std::find(st.rolledThreats.begin(), st.rolledThreats.end(), key) != st.rolledThreats.end()) continue;
      st.rolledThreats.push_back(key);
      if (st.rolledThreats.size() > 32) st.rolledThreats.erase(st.rolledThreats.begin());
      const bool dashOk = st.dashAtMs == 0 && combat_->getDashReadyAtMs(botId) <= now;
      if (!dashOk || roll01() >= prof.dodgeChance) {
        // A12: sem dash (cooldown ou o sorteio): tenta a guarda. A hora do golpe é estimada.
        planGuardAgainst(botId, st, t.sourceId, t.seenAtMs, t.hitAtMs, false);
        continue;
      }
      // Reage em metade do tempo de reação (desviar é instintivo), mas antes do golpe chegar.
      const int64_t react = BotBrain::jitteredReactionMs(prof.reactionMs, roll01()) / 2;
      st.dashAtMs = std::min(t.seenAtMs + react, std::max(now, t.hitAtMs - 50));
      st.dashYaw = BotBrain::dodgeYaw(t, self.x, self.y);
      st.guardAtMs = 0;  // o dash vence a guarda planejada
    }
    if (st.dashAtMs != 0 && now >= st.dashAtMs) {
      st.dashAtMs = 0;
      const float dist = combat_->getDashDistance();
      // A malha precisa deixar andar: tenta o lado escolhido e depois o oposto.
      float yaw = st.dashYaw;
      bool ok = !nav;
      if (nav) {
        for (float candidate : {st.dashYaw, st.dashYaw + 180.f}) {
          float dx = 0.f, dy = 0.f;
          SkillShape::yawToDir(candidate, dx, dy);
          Nav::NavVec3 out;
          const float ground = self.z - pivotZ_;
          if (Nav::slideTo(*nav, Nav::NavVec3{self.x, self.y, ground},
                           Nav::NavVec3{self.x + dx * dist, self.y + dy * dist, ground}, out) &&
              dist2(self.x, self.y, out.x, out.y) >= dist * kDashMinFreeFraction) {
            yaw = candidate;
            ok = true;
            break;
          }
        }
      }
      if (ok) {
        combat_->enqueuePlayerDash(botId, normYaw(yaw));
        st.pauseUntilMs = now + kDisplacedPauseMs;
        st.nav.clear();
        ++st.dashes;
      }
    }
  }

  // ---- A12: guarda contra golpe anunciado (básico ou skill de alvo) ----
  {
    std::vector<StrikeThreat> strikes;
    {
      std::lock_guard<std::mutex> lock(threatMu_);
      strikes = strikes_;
    }
    for (const auto& s : strikes) {
      if (st.guardAtMs != 0 || st.dashAtMs != 0) break;
      const MemberView* src = nullptr;
      for (const auto* e : enemies) {
        if (e->id == s.sourceId) src = e;
      }
      if (!src) continue;
      const float d = dist2(self.x, self.y, src->x, src->y);
      const bool aimedAtMe = s.targetId == botId || (s.targetId == 0 && d <= s.reach + kBodyRadius + 60.f);
      if (!aimedAtMe) continue;
      const uint64_t key = (static_cast<uint64_t>(s.sourceId) << 32) ^ static_cast<uint64_t>(s.seenAtMs) ^ 0x5A5Au;
      if (std::find(st.rolledThreats.begin(), st.rolledThreats.end(), key) != st.rolledThreats.end()) continue;
      st.rolledThreats.push_back(key);
      if (st.rolledThreats.size() > 32) st.rolledThreats.erase(st.rolledThreats.begin());
      // Básico à distância: o projétil viaja ~2000 cm/s depois da antecipação.
      const int64_t hitAt = s.hitAtMs + (s.ranged ? static_cast<int64_t>(d / 2000.f * 1000.f) : 0);
      if (hitAt < now) continue;
      planGuardAgainst(botId, st, s.sourceId, s.seenAtMs, hitAt, !s.ranged);
    }
    if (st.guardAtMs != 0) {
      const MemberView* src = nullptr;
      for (const auto* e : enemies) {
        if (e->id == st.guardSourceId) src = e;
      }
      if (!st.guardRaised && now >= st.guardAtMs) {
        if (st.dashAtMs != 0 || combat_->isPlayerCasting(botId) || !src) {
          st.guardAtMs = 0;  // o plano caducou (dash, cast ou a origem sumiu)
        } else {
          faceTarget(botId, st, self, src);  // a guarda é frontal
          combat_->enqueueActionInput(botId, 1, true);
          st.guardRaised = true;
          ++st.guards;
        }
      }
      if (st.guardRaised) {
        if (now >= st.guardReleaseMs || !src || st.dashAtMs != 0) {
          combat_->enqueueActionInput(botId, 1, false);
          st.guardRaised = false;
          st.guardAtMs = 0;
        } else {
          faceTarget(botId, st, self, src);
          return;  // guarda erguida: parado de frente, sem atacar (atacar baixaria a guarda)
        }
      }
    }
  }

  // ---- Alvo (no tempo de reação) ----
  const MemberView* target = nullptr;
  for (const auto* e : enemies) {
    if (e->id == st.targetId) target = e;
  }
  const bool decide = now >= st.nextDecisionMs;
  if (decide) {
    st.nextDecisionMs = now + BotBrain::jitteredReactionMs(prof.reactionMs, roll01());
    std::vector<BotBrain::TargetCandidate> cands;
    for (const auto* e : enemies) {
      BotBrain::TargetCandidate c;
      c.id = e->id;
      c.dist = dist2(self.x, self.y, e->x, e->y);
      c.hpPct = e->hpPct;
      c.isHealer = isHealerClass(e->classId);
      for (const auto& h : hits) {
        if (h.first == e->id && h.second == botId) ++c.threat;
      }
      cands.push_back(c);
    }
    st.targetId = BotBrain::pickTarget(static_cast<BotBrain::TargetPolicy>(prof.targetPolicy), cands, st.targetId,
                                       prof.focusDiscipline, roll01());
    target = nullptr;
    for (const auto* e : enemies) {
      if (e->id == st.targetId) target = e;
    }
  }

  // ---- Ações ----
  const bool casting = combat_->isPlayerCasting(botId);
  bool acted = false;
  if (!casting && decide && roll01() < prof.skillUsageRate) {
    acted = tryCastSkill(botId, st, self, members, target, now);
  }
  if (!acted && !casting && target && now >= st.nextBasicMs &&
      dist2(self.x, self.y, target->x, target->y) <= static_cast<float>(st.basicRange) * 0.92f) {
    // A12: golpe action, como o do jogador: cápsula (ou projétil, no básico à distância) na direção
    // da mira, com o erro de mira do perfil. O ranged mira onde o alvo vai estar.
    float lx = target->x, ly = target->y;
    if (st.ranged) {
      BotBrain::leadPoint(self.x, self.y, target->x, target->y, target->vx, target->vy, 2000.f, 0.25f, lx, ly);
    }
    faceTarget(botId, st, self, target);
    BasicAttackPayload ba;
    ba.sourcePlayerId = botId;
    ba.targetType = static_cast<uint8_t>(CombatTargetType::Player);
    ba.targetId = target->id;
    ba.actionFlags = kBasicAttackFlagAction;
    ba.aimYawDeg =
        normYaw(SkillShape::yawFromTo(self.x, self.y, lx, ly, st.lastYaw) + gaussian(prof.aimErrorDeg * 0.5f));
    combat_->enqueueBasicAttack(botId, ba);
    st.nextBasicMs = now + static_cast<int64_t>(st.basicCooldownMs) + 40;
    ++st.basicsCast;
  }

  // ---- Movimento ----
  const bool canMove = combat_->canPlayerMove(botId);
  if (canMove && !casting && now >= st.castLockUntilMs && now >= st.pauseUntilMs) {
    moveBot(botId, st, self, target, nav, now, dtSec);
  } else if (st.lastMoveMs != 0) {
    // Parou (cast, CC): um frame com velocidade 0 encerra a animação de corrida.
    movement_->moveVirtualPlayer(botId, self.x, self.y, self.z, st.lastYaw, 0.f);
    st.lastMoveMs = 0;
  }
}

bool ArenaBotBrain::tryCastSkill(uint32_t botId, BotState& st, const MemberView& self,
                                 const std::vector<MemberView>& members, const MemberView* target, int64_t now) {
  auto* skills = combat_->getSkillService();
  if (!skills || st.loadout.rules.empty()) return false;
  const auto& prof = st.loadout.profile;

  float mana = 1e9f, maxMana = 0.f;
  if (auto* loader = combat_->getCharacterStateLoader()) {
    Combat::CharacterState cs;
    if (loader->tryGetCachedState(botId, cs)) {
      mana = static_cast<float>(cs.buffedStats.currentMana);
      maxMana = static_cast<float>(cs.buffedStats.maxMana);
    }
  }
  const MemberView* hurtAlly = nullptr;  // aliado (ou o próprio bot) com menos HP
  for (const auto& m : members) {
    if (m.team != self.team || !m.alive || !m.online || m.layer != self.layer) continue;
    if (!hurtAlly || m.hpPct < hurtAlly->hpPct) hurtAlly = &m;
  }
  const float healBelow = static_cast<float>(prof.healAllyBelowPct) / 100.f;
  const bool targetCasting = target && combat_->isPlayerCasting(target->id);
  const float targetDist = target ? dist2(self.x, self.y, target->x, target->y) : 1e9f;

  // Ordem: a lista do perfil como está; a automática por situação (cura → controle → dano → buff).
  struct Option {
    const BotService::SkillRule* rule;
    const SkillData* skill;
    float order;
  };
  std::vector<Option> options;
  for (size_t i = 0; i < st.loadout.rules.size(); ++i) {
    const auto& rule = st.loadout.rules[i];
    const SkillData* s = skills->getSkillData(rule.skillId);
    if (!s || s->type == SkillType::PASSIVE || s->type == SkillType::REACTION) continue;
    float order = static_cast<float>(i);
    if (!st.loadout.rulesFromProfile) {
      if (isHealish(*s)) {
        order = (hurtAlly && hurtAlly->hpPct < healBelow) ? 0.f : 1e6f;
      } else if (isControl(*s)) {
        order = targetCasting ? 1.f : 30.f + static_cast<float>(i);
      } else if (hasEffect(*s, {EffectType::DAMAGE, EffectType::DOT})) {
        order = 10.f - std::min(9.f, static_cast<float>(s->powerCoef) / 100.f);
      } else {
        order = 40.f + static_cast<float>(i);
      }
    }
    if (order >= 1e6f) continue;
    options.push_back({&rule, s, order});
  }
  std::stable_sort(options.begin(), options.end(), [](const Option& a, const Option& b) { return a.order < b.order; });

  for (const auto& opt : options) {
    const SkillData& s = *opt.skill;
    const BotService::SkillRule& rule = *opt.rule;
    if (skills->getCooldownRemainingMs(botId, s.skillId) > 0) continue;
    if (s.resourceType == Combat::ResourceType::MANA) {
      const float cost = static_cast<float>(s.resourceCost) + static_cast<float>(s.resourceCostPercent) * maxMana / 100.f;
      if (cost > mana) continue;
    }
    // Condições da regra.
    if (rule.targetHpBelow > 0 && (!target || target->hpPct * 100.f >= static_cast<float>(rule.targetHpBelow))) continue;
    if (rule.selfHpBelow > 0 && self.hpPct * 100.f >= static_cast<float>(rule.selfHpBelow)) continue;
    if (rule.allyHpBelow > 0 && (!hurtAlly || hurtAlly->hpPct * 100.f >= static_cast<float>(rule.allyHpBelow))) continue;
    if (rule.targetCasting && !targetCasting) continue;
    if (rule.enemiesInRadius > 0) {
      const float r = rule.radius > 0.f ? rule.radius : s.effectiveAreaRadius();
      uint32_t n = 0;
      for (const auto& m : members) {
        if (m.team != self.team && m.alive && m.online && m.layer == self.layer &&
            dist2(self.x, self.y, m.x, m.y) <= r) {
          ++n;
        }
      }
      if (n < rule.enemiesInRadius) continue;
    }

    SkillCastPayload p;
    p.sourcePlayerId = botId;
    p.skillId = s.skillId;
    p.targetType = static_cast<uint8_t>(CombatTargetType::Player);
    const bool allySkill =
        s.target == TargetType::ALLY || s.target == TargetType::PARTY || s.target == TargetType::AREA_ALLY;
    const bool selfCentered = s.aimMode == AimMode::SELF_CIRCLE ||
                              (s.target == TargetType::AREA && s.aimMode == AimMode::TARGET && !s.requiresTarget);

    if (s.target == TargetType::SELF || allySkill) {
      const MemberView* who = &self;
      if (isHealish(s)) {
        if (!hurtAlly || hurtAlly->hpPct >= healBelow) continue;
        who = s.target == TargetType::SELF ? &self : hurtAlly;
        if (who->hpPct >= healBelow) continue;
        if (who != &self && dist2(self.x, self.y, who->x, who->y) > reachOf(s)) continue;
      }
      // Buff: só com inimigo por perto (a luta está acontecendo).
      if (!isHealish(s) && targetDist > 1200.f) continue;
      p.targetId = who->id;
      p.targetX = who->x;
      p.targetY = who->y;
      p.targetZ = who->z;
    } else if (selfCentered) {
      const float r = s.effectiveAreaRadius();
      uint32_t n = 0;
      for (const auto& m : members) {
        if (m.team != self.team && m.alive && m.online && m.layer == self.layer &&
            dist2(self.x, self.y, m.x, m.y) <= r) {
          ++n;
        }
      }
      if (n < std::max<uint32_t>(1, rule.enemiesInRadius)) continue;
      p.targetId = target ? target->id : 0;
      p.targetX = self.x;
      p.targetY = self.y;
      p.targetZ = self.z;
      if (s.aimMode != AimMode::TARGET) {
        p.aimFlags = 0x01;
        p.aimYawDeg = target ? SkillShape::yawFromTo(self.x, self.y, target->x, target->y, st.lastYaw) : st.lastYaw;
      }
    } else {
      // Inimigo: alcance pela forma e mira com predição.
      if (!target || targetDist > reachOf(s)) continue;
      p.targetId = target->id;
      p.targetZ = target->z;
      if (s.aimMode == AimMode::TARGET) {
        p.targetX = target->x;
        p.targetY = target->y;
      } else {
        float lx = 0.f, ly = 0.f;
        BotBrain::leadPoint(self.x, self.y, target->x, target->y, target->vx, target->vy, travelSpeedOf(s),
                            static_cast<float>(s.castTimeMs) / 1000.f, lx, ly);
        if (s.aimMode == AimMode::GROUND_CIRCLE || s.aimMode == AimMode::LEAP || s.aimMode == AimMode::LOB) {
          lx += gaussian(prof.aimErrorUu);
          ly += gaussian(prof.aimErrorUu);
        }
        p.targetX = lx;
        p.targetY = ly;
        p.aimFlags = 0x01;
        p.aimYawDeg =
            normYaw(SkillShape::yawFromTo(self.x, self.y, lx, ly, st.lastYaw) + gaussian(prof.aimErrorDeg));
      }
    }

    combat_->enqueueSkillCast(botId, p);
    ++st.skillsCast;
    if (s.castTimeMs > 0 && !s.canMoveWhileCasting) {
      st.castLockUntilMs = now + static_cast<int64_t>(s.castTimeMs) + 100;
    }
    st.nextBasicMs = std::max(st.nextBasicMs, now + static_cast<int64_t>(s.castTimeMs) + 150);
    if (p.targetId != botId && target) faceTarget(botId, st, self, target);
    Core::Logger::getInstance().debug("[BotBrain] bot {} usa skill {} em {} (dist {:.0f})", botId, s.skillId,
                                      p.targetId, targetDist);
    return true;
  }
  return false;
}

void ArenaBotBrain::moveBot(uint32_t botId, BotState& st, const MemberView& self, const MemberView* target,
                            const Nav::NavContext* nav, int64_t now, float dtSec) {
  if (!target) {
    if (st.lastMoveMs != 0) {
      movement_->moveVirtualPlayer(botId, self.x, self.y, self.z, st.lastYaw, 0.f);
      st.lastMoveMs = 0;
    }
    snapToGround(botId, st, self, nav, now);
    return;
  }
  const float speed = moveSpeed_ * std::clamp(combat_->getPlayerMovementSpeedPercent(botId), 0.f, 300.f) / 100.f;
  float step = speed * dtSec;
  if (step < 1.f) {
    snapToGround(botId, st, self, nav, now);
    return;
  }

  st.pivotZ = pivotZ_;
  st.pivotKnown = true;
  const float pivot = nav ? pivotZ_ : 0.f;
  const float d = dist2(self.x, self.y, target->x, target->y);
  const float awayX = d > 1.f ? (self.x - target->x) / d : 1.f;
  const float awayY = d > 1.f ? (self.y - target->y) / d : 0.f;

  enum class Mode { Hold, Approach, Slide } mode = Mode::Hold;
  float gx = self.x, gy = self.y;
  if (d > st.keepRange * (st.ranged ? 1.15f : 1.f)) {
    mode = Mode::Approach;
    step = std::min(step, d - st.keepRange * 0.85f);
    gx = target->x;
    gy = target->y;
  } else if (st.ranged && d < st.keepRange * 0.55f) {
    // Kite: recua (a malha para na parede; sem espaço atrás, vai de lado).
    mode = Mode::Slide;
    gx = self.x + awayX * step;
    gy = self.y + awayY * step;
  } else if (st.ranged) {
    if (now >= st.nextStrafeMs) {
      st.strafeSign = roll01() < 0.5f ? -1.f : 1.f;
      st.strafeUntilMs = now + 600 + static_cast<int64_t>(roll01() * 600.f);
      st.nextStrafeMs = st.strafeUntilMs + 1500 + static_cast<int64_t>(roll01() * 2000.f);
    }
    if (now < st.strafeUntilMs) {
      mode = Mode::Slide;
      gx = self.x + (-awayY) * st.strafeSign * step * 0.7f;
      gy = self.y + awayX * st.strafeSign * step * 0.7f;
    }
  }

  float nx = self.x, ny = self.y, nz = self.z;
  if (mode == Mode::Approach) {
    bool done = false;
    if (nav) {
      const auto r = Nav::advanceTowards(*nav, st.nav, Nav::NavVec3{self.x, self.y, self.z - pivot},
                                         Nav::NavVec3{gx, gy, target->z - pivot}, step,
                                         std::chrono::steady_clock::now());
      if (r.handled) {
        nx = r.pos.x;
        ny = r.pos.y;
        nz = r.pos.z + pivot;
        done = true;
      }
    }
    if (!done) {
      nx = self.x + (gx - self.x) / std::max(d, 1.f) * step;
      ny = self.y + (gy - self.y) / std::max(d, 1.f) * step;
    }
  } else if (mode == Mode::Slide) {
    st.nav.clear();
    Nav::NavVec3 out;
    if (nav && Nav::slideTo(*nav, Nav::NavVec3{self.x, self.y, self.z - pivot}, Nav::NavVec3{gx, gy, self.z - pivot},
                            out)) {
      if (dist2(self.x, self.y, out.x, out.y) < step * 0.3f && st.ranged && d < st.keepRange * 0.55f) {
        // Encurralado: tenta de lado.
        const float sx = self.x + (-awayY) * st.strafeSign * step;
        const float sy = self.y + awayX * st.strafeSign * step;
        if (Nav::slideTo(*nav, Nav::NavVec3{self.x, self.y, self.z - pivot}, Nav::NavVec3{sx, sy, self.z - pivot},
                         out)) {
          st.strafeSign = -st.strafeSign;
        }
      }
      nx = out.x;
      ny = out.y;
      nz = out.z + pivot;
    } else if (!nav) {
      nx = gx;
      ny = gy;
    }
  }

  const float moved = dist2(self.x, self.y, nx, ny);
  if (moved < 1.f) {
    if (st.lastMoveMs != 0) {
      movement_->moveVirtualPlayer(botId, self.x, self.y, self.z, st.lastYaw, 0.f);
      st.lastMoveMs = 0;
    }
    faceTarget(botId, st, self, target);
    snapToGround(botId, st, self, nav, now);
    return;
  }
  // Andando: olha para onde vai (a animação do personagem é de corrida para a frente).
  const float yaw = SkillShape::yawFromTo(self.x, self.y, nx, ny, st.lastYaw);
  movement_->moveVirtualPlayer(botId, nx, ny, nz, yaw, moved / std::max(dtSec, 0.02f));
  st.lastYaw = yaw;
  st.lastMoveMs = now;
  st.lastX = nx;
  st.lastY = ny;
  st.lastZ = nz;
}

void ArenaBotBrain::preBuff(uint32_t botId, BotState& st, const MemberView& self, int64_t now) {
  auto* skills = combat_->getSkillService();
  if (!skills || st.loadout.rules.empty() || now < st.nextPrebuffMs || combat_->isPlayerCasting(botId)) return;
  float mana = 1e9f, maxMana = 0.f;
  if (auto* loader = combat_->getCharacterStateLoader()) {
    Combat::CharacterState cs;
    if (loader->tryGetCachedState(botId, cs)) {
      mana = static_cast<float>(cs.buffedStats.currentMana);
      maxMana = static_cast<float>(cs.buffedStats.maxMana);
    }
  }
  for (const auto& rule : st.loadout.rules) {
    const SkillData* s = skills->getSkillData(rule.skillId);
    if (!s || s->type == SkillType::PASSIVE || s->type == SkillType::REACTION) continue;
    const bool selfish = s->target == TargetType::SELF || s->target == TargetType::ALLY ||
                         s->target == TargetType::PARTY || s->target == TargetType::AREA_ALLY;
    if (!selfish || isHealish(*s) || hasEffect(*s, {EffectType::DAMAGE, EffectType::DOT})) continue;
    if (!hasEffect(*s, {EffectType::BUFF_STAT})) continue;
    if (std::find(st.prebuffed.begin(), st.prebuffed.end(), s->skillId) != st.prebuffed.end()) continue;
    if (skills->getCooldownRemainingMs(botId, s->skillId) > 0) continue;
    if (s->resourceType == Combat::ResourceType::MANA) {
      const float cost = static_cast<float>(s->resourceCost) + static_cast<float>(s->resourceCostPercent) * maxMana / 100.f;
      if (cost > mana) continue;
    }
    SkillCastPayload p;
    p.sourcePlayerId = botId;
    p.skillId = s->skillId;
    p.targetType = static_cast<uint8_t>(CombatTargetType::Player);
    p.targetId = botId;
    p.targetX = self.x;
    p.targetY = self.y;
    p.targetZ = self.z;
    combat_->enqueueSkillCast(botId, p);
    st.prebuffed.push_back(s->skillId);
    ++st.skillsCast;
    // Tempo de reação do perfil (±30%) + a conjuração: não solta tudo no mesmo tick.
    const float react = static_cast<float>(st.loadout.profile.reactionMs) * (0.7f + 0.6f * roll01());
    st.nextPrebuffMs = now + static_cast<int64_t>(s->castTimeMs) + static_cast<int64_t>(react) + 250;
    Core::Logger::getInstance().debug("[BotBrain] bot {} buff pré-luta: skill {}", botId, s->skillId);
    return;
  }
}

float ArenaBotBrain::snapToGround(uint32_t botId, BotState& st, const MemberView& self, const Nav::NavContext* nav,
                                  int64_t now) {
  if (!nav || !nav->service || now < st.nextGroundCheckMs) return self.z;
  st.nextGroundCheckMs = now + 500;
  float ground = 0.f;
  if (!nav->service->groundZ(nav->level, self.x, self.y, self.z - pivotZ_, ground, nav->offset)) return self.z;
  const float want = ground + pivotZ_;
  if (std::fabs(self.z - want) < 5.f) return self.z;
  movement_->moveVirtualPlayer(botId, self.x, self.y, want, st.lastYaw, 0.f);
  return want;
}

void ArenaBotBrain::faceTarget(uint32_t botId, BotState& st, const MemberView& self, const MemberView* target) {
  if (!target) return;
  const float yaw = SkillShape::yawFromTo(self.x, self.y, target->x, target->y, st.lastYaw);
  if (std::fabs(normYaw(yaw - st.lastYaw)) < 4.f) return;
  if (movement_->moveVirtualPlayer(botId, self.x, self.y, self.z, yaw, 0.f)) st.lastYaw = yaw;
  st.lastMoveMs = 0;
}

}  // namespace Zone
}  // namespace Umbra
