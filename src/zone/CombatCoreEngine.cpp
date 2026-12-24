#include "zone/CombatCoreEngine.hpp"
#include "zone/CombatEffectRuntime.hpp"
#include "zone/MovementServer.hpp"
#include "zone/CombatRange.hpp"
#include "zone/QuestProgressService.hpp"
#include "zone/BossController.hpp"
#include "zone/DuelService.hpp"
#include "zone/ArenaService.hpp"
#include "zone/SkillShape.hpp"
#include "zone/CombatImpactFeel.hpp"
#include "core/Timer.hpp"
#include "SkillTypes.hpp"
#include "StatKeyMapping.hpp"
#include "core/Logger.hpp"
#include "core/ConfigManager.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <tuple>
#include <unordered_set>
#include <unordered_map>

namespace Umbra {
namespace Zone {

namespace {

// true enquanto um NPC aplica efeitos de skill em um player (processNpcSkillCast →
// applySkillEffects, que recebe o npcInstanceId no lugar de sourcePlayerId).
thread_local bool g_npcSourceEffects = false;

struct NpcSourceScope {
  NpcSourceScope() { g_npcSourceEffects = true; }
  ~NpcSourceScope() { g_npcSourceEffects = false; }
};

// true dentro de um efeito já despachado por applySkillEffects (evita re-despachar).
thread_local bool g_effectDispatchChild = false;

struct EffectDispatchChildScope {
  bool prev;
  EffectDispatchChildScope() : prev(g_effectDispatchChild) { g_effectDispatchChild = true; }
  ~EffectDispatchChildScope() { g_effectDispatchChild = prev; }
};

// Centro da área (ponto no chão do cast AREA) para o despacho dos efeitos de área.
thread_local bool g_hasAreaCenter = false;
thread_local float g_areaCenterX = 0.f;
thread_local float g_areaCenterY = 0.f;
thread_local float g_areaCenterZ = 0.f;

struct AreaCenterScope {
  AreaCenterScope(float x, float y, float z) {
    g_hasAreaCenter = true;
    g_areaCenterX = x;
    g_areaCenterY = y;
    g_areaCenterZ = z;
  }
  ~AreaCenterScope() { g_hasAreaCenter = false; }
};

// Skill shot: alvos já resolvidos pela forma (linha, cone, investida...). Os efeitos AREA usam
// esta lista em vez de uma esfera no centro da área.
thread_local const std::vector<std::pair<uint8_t, uint32_t>>* g_shapeTargets = nullptr;

struct ShapeTargetsScope {
  explicit ShapeTargetsScope(const std::vector<std::pair<uint8_t, uint32_t>>* targets)
      : prev(g_shapeTargets) {
    g_shapeTargets = targets;
  }
  ~ShapeTargetsScope() { g_shapeTargets = prev; }
  const std::vector<std::pair<uint8_t, uint32_t>>* prev;
};

// Skill shot só vale para skills hostis (ENEMY/AREA); cura e buff seguem o caminho clássico.
bool isShapedHostileSkill(const Combat::SkillData& skill) {
  return skill.isShapedAim() &&
         (skill.target == Combat::TargetType::ENEMY || skill.target == Combat::TargetType::AREA);
}

bool skillHasDamageEffect(const Combat::SkillData& skill) {
  return std::any_of(skill.effects.begin(), skill.effects.end(), [](const Combat::SkillEffect& e) {
    return e.effectType == Combat::EffectType::DAMAGE;
  });
}

// R4: o caster estava furtivo quando a skill resolveu (condição crit_if_stealthed).
thread_local bool g_casterWasStealthed = false;

struct CasterStealthScope {
  explicit CasterStealthScope(bool wasStealthed) : prev(g_casterWasStealthed) {
    g_casterWasStealthed = wasStealthed;
  }
  ~CasterStealthScope() { g_casterWasStealthed = prev; }
  bool prev;
};

// Conjuntos: dentro de um efeito de conjunto nenhum outro ativa. O efeito roda como se fosse uma
// skill nova, então o contexto do golpe que o ativou (fonte NPC, centro de área, forma) sai de cena.
thread_local bool g_inSetProc = false;
// A10: golpe carregado/fúria do básico em resolução (resolveActionBasicHit → applyBasicHitToTarget).
thread_local float g_basicBoostDamage = 1.f;
// A10 (aim_mode 8): resolução no pouso do arremesso (não lança de novo; cura mede o raio no ponto).
thread_local bool g_lobLanded = false;
thread_local float g_basicBoostPoise = 1.f;

struct SetProcScope {
  SetProcScope()
      : npcSource(g_npcSourceEffects), dispatchChild(g_effectDispatchChild), areaCenter(g_hasAreaCenter),
        shapeTargets(g_shapeTargets) {
    g_inSetProc = true;
    g_npcSourceEffects = false;
    g_effectDispatchChild = false;
    g_hasAreaCenter = false;
    g_shapeTargets = nullptr;
  }
  ~SetProcScope() {
    g_inSetProc = false;
    g_npcSourceEffects = npcSource;
    g_effectDispatchChild = dispatchChild;
    g_hasAreaCenter = areaCenter;
    g_shapeTargets = shapeTargets;
  }
  bool npcSource;
  bool dispatchChild;
  bool areaCenter;
  const std::vector<std::pair<uint8_t, uint32_t>>* shapeTargets;
};

// Máximo de alvos atingidos por skill de área (dano e efeitos).
constexpr size_t kMaxAreaTargets = 10;

int32_t healthPercentOf(const Combat::CharacterState& state) {
  return state.buffedStats.currentHealth * 100 / std::max(1, state.buffedStats.maxHealth);
}

/**
 * Condições de um efeito DAMAGE. Chaves conhecidas: health_below_percent /
 * target_health_below_percent / health_above_percent (alvo), caster_health_below_percent
 * e guaranteed_crit (modificador). Qualquer outra (ex.: target_type) = não aplica.
 */
/** A6: from_behind / from_flank aceitam true/false ou número (≠ 0 = exige). */
bool positionConditionValue(const nlohmann::json& conditions, const char* key) {
  if (!conditions.is_object() || !conditions.contains(key)) return false;
  const auto& v = conditions[key];
  if (v.is_boolean()) return v.get<bool>();
  if (v.is_number()) return v.get<double>() != 0.0;
  return false;
}

bool damageEffectConditionsMet(const Combat::SkillEffect& eff, const Combat::CharacterState& source,
                               const Combat::CharacterState& defender,
                               PositionBonus::HitPosition hitPos = PositionBonus::HitPosition::Front) {
  if (!eff.conditions.is_object()) return true;
  for (auto it = eff.conditions.begin(); it != eff.conditions.end(); ++it) {
    const std::string& key = it.key();
    if (key == "guaranteed_crit" || key == "crit_if_stealthed") continue;
    if (key == "from_behind" || key == "from_flank") {
      if (!PositionBonus::conditionMet(key == "from_behind" && positionConditionValue(eff.conditions, "from_behind"),
                                       key == "from_flank" && positionConditionValue(eff.conditions, "from_flank"),
                                       hitPos)) {
        return false;
      }
      continue;
    }
    if (!it.value().is_number()) return false;
    const int32_t v = it.value().get<int32_t>();
    if (key == "health_below_percent" || key == "target_health_below_percent") {
      if (healthPercentOf(defender) >= v) return false;
    } else if (key == "health_above_percent") {
      if (healthPercentOf(defender) <= v) return false;
    } else if (key == "caster_health_below_percent") {
      if (healthPercentOf(source) >= v) return false;
    } else {
      return false;
    }
  }
  return true;
}

/**
 * source_player_id para active_buffs/active_dots. Fonte NPC → NULL: a coluna tem FK para
 * players(id); gravar o npcInstanceId falhava (fk_buff_source) ou, pior, atribuía o
 * buff a um jogador que por acaso tivesse esse id.
 */
std::string sourcePlayerSql(uint32_t sourcePlayerId) {
  return (g_npcSourceEffects || sourcePlayerId == 0) ? std::string("NULL")
                                                     : std::to_string(sourcePlayerId);
}

/** Fila de combate estourou (worker não acompanha): job antigo descartado em silêncio. */
void warnCombatQueueOverflow() {
  static Core::LogThrottle throttle(5000);
  if (throttle.allow()) {
    Core::Logger::getInstance().warn(
        "[CombatCoreEngine] fila de combate cheia — job antigo descartado (+{} omitidos)",
        throttle.takeSuppressed());
  }
}

int32_t rollPercent() {
  thread_local std::mt19937 rng(std::random_device{}());
  return std::uniform_int_distribution<int32_t>(0, 99)(rng);
}
// Regeneracao passiva: intervalo do tick e fracao do maximo regenerada por tick.
constexpr float kRegenIntervalSeconds = 2.0f;
constexpr float kRegenHealthFraction = 0.02f;  // ~2% do max HP por tick
constexpr float kRegenManaFraction = 0.03f;    // ~3% do max MP por tick

SkillCastRejectReason rejectReasonFromErrorCode(const std::string& code) {
  if (code == "NO_MANA") return SkillCastRejectReason::NoMana;
  if (code == "ON_COOLDOWN") return SkillCastRejectReason::OnCooldown;
  if (code == "CANNOT_CAST") return SkillCastRejectReason::CannotCast;
  if (code == "SKILL_NOT_FOUND") return SkillCastRejectReason::SkillNotFound;
  return SkillCastRejectReason::Unknown;
}

const char* effectTypeToWireName(Combat::EffectType type) {
  switch (type) {
    case Combat::EffectType::DAMAGE: return "DAMAGE";
    case Combat::EffectType::HEAL: return "HEAL";
    case Combat::EffectType::BUFF_STAT: return "BUFF_STAT";
    case Combat::EffectType::DEBUFF_STAT: return "DEBUFF_STAT";
    case Combat::EffectType::SHIELD: return "SHIELD";
    case Combat::EffectType::DOT: return "DOT";
    case Combat::EffectType::HOT: return "HOT";
    case Combat::EffectType::CLEANSE: return "CLEANSE";
    case Combat::EffectType::DISPEL: return "DISPEL";
    case Combat::EffectType::STUN: return "STUN";
    case Combat::EffectType::SILENCE: return "SILENCE";
    case Combat::EffectType::SLOW: return "SLOW";
    case Combat::EffectType::ROOT: return "ROOT";
    case Combat::EffectType::KNOCKBACK: return "KNOCKBACK";
    case Combat::EffectType::TAUNT: return "TAUNT";
    case Combat::EffectType::STEALTH: return "STEALTH";
    case Combat::EffectType::INVULNERABLE: return "INVULNERABLE";
    case Combat::EffectType::LIFESTEAL: return "LIFESTEAL";
    case Combat::EffectType::MANASTEAL: return "MANASTEAL";
    case Combat::EffectType::SUMMON: return "SUMMON";
    case Combat::EffectType::TELEPORT: return "TELEPORT";
    case Combat::EffectType::EXECUTE: return "EXECUTE";
    case Combat::EffectType::REFLECT: return "REFLECT";
    case Combat::EffectType::COOLDOWN_RESET: return "COOLDOWN_RESET";
    case Combat::EffectType::RESOURCE_RESTORE: return "RESOURCE_RESTORE";
    case Combat::EffectType::INTERRUPT: return "INTERRUPT";
    case Combat::EffectType::KNOCKDOWN: return "KNOCKDOWN";
    default: return "UNKNOWN";
  }
}

Combat::EffectType effectTypeFromWireName(const std::string& name) {
  static const std::unordered_map<std::string, Combat::EffectType> types = {
      {"BUFF_STAT", Combat::EffectType::BUFF_STAT},
      {"DEBUFF_STAT", Combat::EffectType::DEBUFF_STAT},
      {"SHIELD", Combat::EffectType::SHIELD},
      {"STUN", Combat::EffectType::STUN},
      {"SILENCE", Combat::EffectType::SILENCE},
      {"SLOW", Combat::EffectType::SLOW},
      {"ROOT", Combat::EffectType::ROOT},
      {"KNOCKDOWN", Combat::EffectType::KNOCKDOWN},
      {"TAUNT", Combat::EffectType::TAUNT},
      {"STEALTH", Combat::EffectType::STEALTH},
      {"INVULNERABLE", Combat::EffectType::INVULNERABLE},
      {"REFLECT", Combat::EffectType::REFLECT},
  };
  auto it = types.find(name);
  return it == types.end() ? Combat::EffectType::BUFF_STAT : it->second;
}

std::string resolveBuffTargetStat(const Combat::SkillEffect& effect) {
  if (!effect.targetStat.empty()) return effect.targetStat;
  switch (effect.effectType) {
    case Combat::EffectType::STUN: return "stun";
    case Combat::EffectType::SILENCE: return "silence";
    case Combat::EffectType::ROOT: return "root";
    case Combat::EffectType::SLOW: return "slow";
    case Combat::EffectType::KNOCKDOWN: return "knockdown";
    default: return {};
  }
}

void inferEffectTypeFromTargetStat(SkillBuffSyncPayload& payload) {
  if (!payload.effectType.empty()) return;
  std::string ts = payload.targetStat;
  for (char& c : ts) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  if (ts == "stun") payload.effectType = "STUN";
  else if (ts == "silence") payload.effectType = "SILENCE";
  else if (ts == "root") payload.effectType = "ROOT";
  else if (ts == "slow") payload.effectType = "SLOW";
  else if (ts == "knockdown") payload.effectType = "KNOCKDOWN";
}

int32_t ccResistFromStats(const Combat::CharacterStats& stats, Combat::EffectType type) {
  return CombatEffectRuntime::crowdControlResistance(stats, type);
}

int32_t ccChanceFromStats(const Combat::CharacterStats& stats, Combat::EffectType type) {
  return CombatEffectRuntime::crowdControlChance(stats, type);
}

int32_t computeCcApplyChance(const Combat::SkillEffect& effect, int32_t targetResist,
                             int32_t casterCcChance) {
  return CombatEffectRuntime::finalCrowdControlChance(
      effect.chancePercent, casterCcChance, targetResist, effect.resistPenetration);
}

uint8_t buffTypeFromDbString(const std::string& value) {
  if (value == "DEBUFF") return static_cast<uint8_t>(Combat::BuffType::DEBUFF);
  if (value == "AURA") return static_cast<uint8_t>(Combat::BuffType::AURA);
  if (value == "DOT") return static_cast<uint8_t>(Combat::BuffType::DOT);
  if (value == "HOT") return static_cast<uint8_t>(Combat::BuffType::HOT);
  if (value == "SHIELD") return static_cast<uint8_t>(Combat::BuffType::SHIELD);
  return static_cast<uint8_t>(Combat::BuffType::BUFF);
}

std::string defaultRejectMessage(SkillCastRejectReason reason) {
  switch (reason) {
    case SkillCastRejectReason::RangeExceeded:
      return "Alvo muito distante";
    case SkillCastRejectReason::NoMana:
      return "Mana insuficiente";
    case SkillCastRejectReason::OnCooldown:
      return "Skill em cooldown";
    case SkillCastRejectReason::CannotCast:
      return "Nao e possivel usar skills agora";
    case SkillCastRejectReason::NoTarget:
      return "Alvo invalido";
    case SkillCastRejectReason::SkillNotFound:
      return "Skill nao encontrada";
    default:
      return "Skill rejeitada";
  }
}
}  // namespace

bool CombatCoreEngine::initialize(uint32_t zoneId,
                                  std::shared_ptr<Database::MySQLConnector> db,
                                  MovementServer* movementServer) {
  zoneId_ = zoneId;
  db_ = std::move(db);
  movementServer_ = movementServer;

  skillService_ = std::make_unique<Combat::SkillService>(db_);
  npcManager_ = std::make_unique<NpcManager>(db_, zoneId_);
  stateLoader_ = std::make_unique<CharacterStateLoader>(db_);
  itemSets_ = std::make_unique<ItemSetService>(db_);
  itemSets_->reload();
  stateLoader_->setItemSetService(itemSets_.get());
  reactionEngine_ = std::make_unique<ReactionEngine>();
  reactionEngine_->setDatabase(db_);
  reactionEngine_->setCombatEngine(this);
  questProgressService_ = std::make_unique<QuestProgressService>(db_, zoneId_);
  questProgressService_->start();  // thread própria: eventos de quest só enfileiram

  loadPositionBonus();
  loadClassFury();
  loadPoiseTuning();
  if (!loadBasicAttacks()) {
    Core::Logger::getInstance().warn("[CombatCoreEngine] basic_attacks não carregadas (tabela ausente?)");
  } else {
    Core::Logger::getInstance().info("[CombatCoreEngine] basic_attacks carregadas: {}",
                                       basicAttacksByClass_.size());
  }

  reloadCombatFormulas();  // inclui o dash (loadDashTuning)
  skillService_->loadSkillsFromDatabase();
  skillService_->loadNpcSkillsFromDatabase();
  preloadSkillAnimPaths();
  npcManager_->reloadFromDatabase();

  if (!dbWriterRunning_.exchange(true)) {
    dbWriter_ = std::thread([this]() { dbWriterLoop(); });
    Core::Logger::getInstance().info("[CombatCoreEngine] db writer (write-behind) iniciado");
  }

  if (npcManager_) {
    npcManager_->setAsyncDbWrite([this](std::string sql) { enqueueDbWrite(std::move(sql)); });
  }

  npcAi_ = std::make_unique<NpcAiSystem>(npcManager_.get(), movementServer_, this);

  if (!workerRunning_.exchange(true)) {
    combatWorker_ = std::thread([this]() { combatWorkerLoop(); });
    Core::Logger::getInstance().info("[CombatCoreEngine] combat worker iniciado (fila FIFO)");
  }

  return movementServer_ != nullptr;
}

CombatCoreEngine::~CombatCoreEngine() {
  shutdown();
}

void CombatCoreEngine::shutdown() {
  if (questProgressService_) questProgressService_->stop();
  if (!workerRunning_.exchange(false)) {
    return;
  }
  combatQueueCv_.notify_all();
  if (combatWorker_.joinable()) {
    combatWorker_.join();
  }
  {
    std::lock_guard<std::mutex> lock(combatQueueMu_);
    combatQueue_.clear();
  }
  Core::Logger::getInstance().info("[CombatCoreEngine] combat worker parado");

  // Drenar as escritas pendentes ANTES de sair para não perder HP/mana/logs no shutdown.
  if (dbWriterRunning_.exchange(false)) {
    dbWriteCv_.notify_all();
    if (dbWriter_.joinable()) {
      dbWriter_.join();
    }
    Core::Logger::getInstance().info("[CombatCoreEngine] db writer parado (fila drenada)");
  }
}

void CombatCoreEngine::enqueueDbWrite(std::string sql) {
  if (sql.empty()) return;
  // Fallback síncrono se o writer não estiver ativo (ex.: shutdown em progresso).
  if (!dbWriterRunning_) {
    if (db_ && db_->isConnected()) db_->executeQuery(sql);
    return;
  }
  {
    std::lock_guard<std::mutex> lock(dbWriteMu_);
    // E09: nunca descartar (loot/ouro/EXP sumiam e viravam dupe com trade/correio).
    // Fila grande = MySQL lento/fora; só avisa, no máximo a cada 10 s.
    if (dbWriteQueue_.size() >= kDbWriteQueueCap) {
      const int64_t now = Core::steadyNowMs();
      if (now - lastDbQueueWarnMs_ >= 10000) {
        lastDbQueueWarnMs_ = now;
        Core::Logger::getInstance().warn("[CombatCoreEngine] fila de gravação com {} itens (MySQL lento ou fora)",
                                         dbWriteQueue_.size());
      }
    }
    dbWriteQueue_.push_back(DbWriteItem{std::move(sql), nullptr});
  }
  dbWriteCv_.notify_one();
}

void CombatCoreEngine::enqueuePlayerBarrier(std::function<void()> onFlushed) {
  if (!onFlushed) return;
  // 1º estágio: passa pela fila do combat worker (jobs do jogador que ainda vão gerar SQL).
  // 2º estágio: marcador no fim da fila de gravação; o escritor é único e FIFO.
  auto pushMarker = [this, cb = std::move(onFlushed)]() mutable {
    if (!dbWriterRunning_) {
      cb();  // sem escritor: as escritas já foram síncronas
      return;
    }
    {
      std::lock_guard<std::mutex> lock(dbWriteMu_);
      dbWriteQueue_.push_back(DbWriteItem{std::string(), std::move(cb)});
    }
    dbWriteCv_.notify_one();
  };
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.worldOp = std::move(pushMarker);
  enqueueJob(std::move(job));
}

void CombatCoreEngine::markPlayerInCombat(uint32_t playerId) {
  if (playerId == 0) return;
  const int64_t until = Core::epochNowMs() + kCombatTagMs;
  std::lock_guard<std::mutex> lock(combatTagMu_);
  combatUntilMs_[playerId] = until;
}

int64_t CombatCoreEngine::getPlayerCombatUntilMs(uint32_t playerId) const {
  std::lock_guard<std::mutex> lock(combatTagMu_);
  auto it = combatUntilMs_.find(playerId);
  return it != combatUntilMs_.end() ? it->second : 0;
}

void CombatCoreEngine::restorePlayerCombatUntilMs(uint32_t playerId, int64_t untilEpochMs) {
  if (playerId == 0 || untilEpochMs <= Core::epochNowMs()) return;
  std::lock_guard<std::mutex> lock(combatTagMu_);
  int64_t& cur = combatUntilMs_[playerId];
  if (untilEpochMs > cur) cur = untilEpochMs;
}

std::string CombatCoreEngine::exportSkillCooldownsJson(uint32_t playerId) {
  nlohmann::json arr = nlohmann::json::array();
  if (skillService_ && playerId != 0) {
    const int64_t now = Core::epochNowMs();
    for (const auto& [skillId, remainingMs] : skillService_->getActiveCooldowns(playerId)) {
      if (remainingMs > 0) arr.push_back({skillId, now + remainingMs});
    }
  }
  return arr.dump();
}

void CombatCoreEngine::importSkillCooldownsJson(uint32_t playerId, const std::string& json) {
  if (!skillService_ || playerId == 0 || json.empty()) return;
  try {
    const auto arr = nlohmann::json::parse(json);
    if (!arr.is_array()) return;
    const int64_t now = Core::epochNowMs();
    size_t restored = 0;
    for (const auto& e : arr) {
      if (!e.is_array() || e.size() < 2 || !e[0].is_number_integer() || !e[1].is_number_integer()) continue;
      const uint32_t skillId = e[0].get<uint32_t>();
      const int64_t remaining = e[1].get<int64_t>() - now;
      // Teto de 24 h: valor absurdo no banco não trava a skill para sempre.
      if (skillId == 0 || remaining <= 0 || remaining > 86400000) continue;
      if (skillService_->getCooldownRemainingMs(playerId, skillId) >= remaining) continue;
      skillService_->startCooldown(playerId, skillId, static_cast<uint32_t>(remaining));
      ++restored;
    }
    if (restored > 0) {
      Core::Logger::getInstance().info("[CombatCoreEngine] player {}: {} cooldown(s) restaurado(s)", playerId,
                                       restored);
    }
  } catch (const std::exception& e) {
    Core::Logger::getInstance().warn("[CombatCoreEngine] cooldowns_json inválido (player {}): {}", playerId,
                                     e.what());
  }
}

void CombatCoreEngine::enqueueDbWriteFront(std::string sql) {
  if (sql.empty()) return;
  if (!dbWriterRunning_) {
    if (db_ && db_->isConnected()) db_->executeQuery(sql);
    return;
  }
  {
    std::lock_guard<std::mutex> lock(dbWriteMu_);
    // E09: sem descarte também aqui (a de morte só passa na frente).
    dbWriteQueue_.push_front(DbWriteItem{std::move(sql), nullptr});
  }
  dbWriteCv_.notify_one();
}

void CombatCoreEngine::dbWriterLoop() {
  bool dbDownOnShutdown = false;
  while (true) {
    std::string sql;
    std::function<void()> onDone;
    {
      std::unique_lock<std::mutex> lock(dbWriteMu_);
      dbWriteCv_.wait(lock, [this]() {
        return !dbWriterRunning_ || !dbWriteQueue_.empty();
      });
      if (dbWriteQueue_.empty()) {
        if (!dbWriterRunning_) break;
        continue;
      }
      sql = std::move(dbWriteQueue_.front().sql);
      onDone = std::move(dbWriteQueue_.front().onDone);
      dbWriteQueue_.pop_front();
    }
    if (sql.empty()) {
      // Marcador de barreira: tudo o que veio antes já foi gravado.
      if (onDone) {
        try {
          onDone();
        } catch (const std::exception& e) {
          Core::Logger::getInstance().error("[CombatCoreEngine] barreira: exceção no callback: {}", e.what());
        }
      }
      continue;
    }
    // E09: falha temporária (MySQL caiu, lock) tenta de novo com espera crescente, sem
    // passar a próxima na frente (a ordem importa: is_dead antes do HP, loot antes do gasto).
    // Erro permanente (SQL inválido) é logado e segue, para não travar a fila.
    for (int attempt = 1;; ++attempt) {
      Database::MySQLConnector::WriteResult result = Database::MySQLConnector::WriteResult::Transient;
      try {
        if (db_) result = db_->executeWrite(sql);
      } catch (const std::exception& e) {
        Core::Logger::getInstance().error("[CombatCoreEngine] db writer exceção: {}", e.what());
        result = Database::MySQLConnector::WriteResult::Permanent;
      } catch (...) {
        Core::Logger::getInstance().error("[CombatCoreEngine] db writer exceção desconhecida");
        result = Database::MySQLConnector::WriteResult::Permanent;
      }
      if (result == Database::MySQLConnector::WriteResult::Ok) break;
      if (result == Database::MySQLConnector::WriteResult::Permanent) {
        Core::Logger::getInstance().error("[CombatCoreEngine] escrita recusada pelo MySQL (erro permanente): {}",
                                          sql.substr(0, 300));
        break;
      }
      // Desligando: poucas tentativas, depois registra o SQL para recuperação manual.
      if (!dbWriterRunning_ && (attempt >= 3 || dbDownOnShutdown)) {
        dbDownOnShutdown = true;  // as próximas tentam uma vez só: o desligamento não trava
        Core::Logger::getInstance().error("[CombatCoreEngine] escrita PERDIDA no desligamento (MySQL fora): {}",
                                          sql);
        break;
      }
      if (attempt == 1 || attempt % 20 == 0) {
        size_t pending = 0;
        {
          std::lock_guard<std::mutex> lock(dbWriteMu_);
          pending = dbWriteQueue_.size();
        }
        Core::Logger::getInstance().warn(
            "[CombatCoreEngine] MySQL indisponível; escrita aguardando (tentativa {}, fila={})", attempt, pending);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds((std::min)(200 * attempt, 5000)));
    }
  }
}

void CombatCoreEngine::enqueueJob(CombatJob job) {
  if (!workerRunning_) {
    // Fallback síncrono se o worker ainda não subiu / já parou.
    if (job.kind == CombatJobKind::SkillCast) {
      processSkillCast(job.sourcePlayerId, job.skill);
    } else if (job.kind == CombatJobKind::SkillCastHitOnly) {
      finalizeSkillCastHit(job.sourcePlayerId, job.skill);
    } else if (job.kind == CombatJobKind::ForeignVitals) {
      processForeignVitals(job.sourcePlayerId, job.vitals);
    } else if (job.kind == CombatJobKind::ConsumableEffect) {
      processConsumableEffect(job.consumable);
    } else if (job.kind == CombatJobKind::WorldOp) {
      if (job.worldOp) job.worldOp();
    } else {
      processBasicAttack(job.sourcePlayerId, job.basic);
    }
    return;
  }

  {
    std::lock_guard<std::mutex> lock(combatQueueMu_);
    while (combatQueue_.size() >= kCombatQueueCap) {
      // WorldOp (clones de instância) nunca é descartado: derruba o job de combate mais antigo.
      auto victim = std::find_if(combatQueue_.begin(), combatQueue_.end(),
                                 [](const CombatJob& j) { return j.kind != CombatJobKind::WorldOp; });
      if (victim == combatQueue_.end()) break;
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] fila de combate cheia ({}), dropando job antigo kind={}",
          combatQueue_.size(), static_cast<int>(victim->kind));
      combatQueue_.erase(victim);
    }
    combatQueue_.push_back(std::move(job));
  }
  combatQueueCv_.notify_one();
}

void CombatCoreEngine::enqueueSkillCastHitOnly(uint32_t sourcePlayerId,
                                               const SkillCastPayload& payload) {
  if (sourcePlayerId == 0 || payload.skillId == 0) return;
  CombatJob job;
  job.kind = CombatJobKind::SkillCastHitOnly;
  job.sourcePlayerId = sourcePlayerId;
  job.skill = payload;
  enqueueJob(std::move(job));
}

void CombatCoreEngine::enqueueSkillCast(uint32_t sourcePlayerId, const SkillCastPayload& payload) {
  if (sourcePlayerId == 0 || payload.skillId == 0 || !skillService_) return;

  const Combat::SkillData* skill = skillService_->getSkillData(payload.skillId);
  if (!skill) return;

  // Cooldown de um cast JÁ processado: descarta spam.
  if (skillService_->isSkillOnCooldown(sourcePlayerId, payload.skillId)) {
    sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::OnCooldown);
    return;
  }

  CombatJob job;
  job.kind = CombatJobKind::SkillCast;
  job.sourcePlayerId = sourcePlayerId;
  job.skill = payload;

  if (!workerRunning_) {
    processSkillCast(sourcePlayerId, payload);
    return;
  }

  const uint64_t key = skillCastKey(sourcePlayerId, payload.skillId);
  size_t queueSize = 0;
  bool droppedDup = false;
  {
    std::lock_guard<std::mutex> lock(combatQueueMu_);
    if (skillCastInFlight_.count(key) > 0) {
      droppedDup = true;
      queueSize = combatQueue_.size();
    } else {
      // Só dropa a MESMA skill já pendente/in-flight (spam). Combos com skills
      // diferentes entram na fila — sem latest-wins (isso engolia o combo).
      for (const auto& existing : combatQueue_) {
        if (existing.kind == CombatJobKind::SkillCast &&
            existing.sourcePlayerId == sourcePlayerId &&
            existing.skill.skillId == payload.skillId) {
          droppedDup = true;
          break;
        }
      }
      if (droppedDup) {
        queueSize = combatQueue_.size();
      } else {
        while (combatQueue_.size() >= kCombatQueueCap) {
          combatQueue_.pop_front();
          warnCombatQueueOverflow();
        }
        combatQueue_.push_back(std::move(job));
        queueSize = combatQueue_.size();
      }
    }
  }
  if (droppedDup) {
    sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::CannotCast,
                          "cast_pending");
    return;
  }
  combatQueueCv_.notify_one();
}

void CombatCoreEngine::enqueuePlayerDash(uint32_t playerId, float yawDeg) {
  if (playerId == 0 || !std::isfinite(yawDeg)) return;
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.sourcePlayerId = playerId;
  job.worldOp = [this, playerId, yawDeg]() { processPlayerDash(playerId, yawDeg); };
  enqueueJob(std::move(job));
}

void CombatCoreEngine::enqueueBasicAttack(uint32_t sourcePlayerId, const BasicAttackPayload& payload) {
  if (sourcePlayerId == 0) return;

  CombatJob job;
  job.kind = CombatJobKind::BasicAttack;
  job.sourcePlayerId = sourcePlayerId;
  job.basic = payload;

  if (!workerRunning_) {
    processBasicAttack(sourcePlayerId, payload);
    return;
  }

  bool droppedDup = false;
  {
    std::lock_guard<std::mutex> lock(combatQueueMu_);
    for (const auto& existing : combatQueue_) {
      if (existing.kind == CombatJobKind::BasicAttack &&
          existing.sourcePlayerId == sourcePlayerId) {
        droppedDup = true;
        break;
      }
    }
    if (!droppedDup) {
      while (combatQueue_.size() >= kCombatQueueCap) {
        combatQueue_.pop_front();
        warnCombatQueueOverflow();
      }
      combatQueue_.push_back(std::move(job));
    }
  }
  if (droppedDup) {
    return;
  }
  combatQueueCv_.notify_one();
}

void CombatCoreEngine::enqueueForeignVitals(uint32_t senderPlayerId,
                                            const PlayerVitalsPayload& payload) {
  if (senderPlayerId == 0 || payload.playerId == 0) return;
  // O source é sempre quem enviou o frame; source divergente no payload é spoof.
  if (payload.sourcePlayerId != 0 && payload.sourcePlayerId != senderPlayerId) {
    Core::Logger::getInstance().warn(
        "[CombatCoreEngine] ForeignVitalsNotify rejeitado: sender={} source_payload={} target={}",
        senderPlayerId, payload.sourcePlayerId, payload.playerId);
    return;
  }

  CombatJob job;
  job.kind = CombatJobKind::ForeignVitals;
  job.sourcePlayerId = senderPlayerId;
  job.vitals = payload;
  job.vitals.sourcePlayerId = senderPlayerId;

  if (!workerRunning_) {
    processForeignVitals(senderPlayerId, job.vitals);
    return;
  }

  {
    std::lock_guard<std::mutex> lock(combatQueueMu_);
    // Latest-wins por (sender, alvo): o worker relê o DB, então só o último frame importa.
    for (auto& existing : combatQueue_) {
      if (existing.kind == CombatJobKind::ForeignVitals &&
          existing.sourcePlayerId == senderPlayerId &&
          existing.vitals.playerId == payload.playerId) {
        existing.vitals.reason = job.vitals.reason;
        existing.vitals.deltaAppliedHealth += job.vitals.deltaAppliedHealth;
        return;
      }
    }
    while (combatQueue_.size() >= kCombatQueueCap) {
      combatQueue_.pop_front();
      warnCombatQueueOverflow();
    }
    combatQueue_.push_back(std::move(job));
  }
  combatQueueCv_.notify_one();
}

void CombatCoreEngine::processForeignVitals(uint32_t senderPlayerId,
                                            const PlayerVitalsPayload& payload) {
  if (!movementServer_ || !db_ || !db_->isConnected() || senderPlayerId == 0 ||
      payload.playerId == 0) {
    return;
  }
  const uint32_t targetPlayerId = payload.playerId;
  const std::string tid = std::to_string(targetPlayerId);

  // Fonte da verdade: o apply_vitals.php acabou de gravar no DB (o cache da zone está stale).
  auto healthOpt = db_->executePreparedScalar("SELECT health FROM players WHERE id = ? LIMIT 1", {tid});
  auto manaOpt = db_->executePreparedScalar("SELECT mana FROM players WHERE id = ? LIMIT 1", {tid});
  if (!healthOpt || !manaOpt) {
    Core::Logger::getInstance().warn(
        "[CombatCoreEngine] ForeignVitalsNotify: alvo {} não encontrado (sender={})", targetPlayerId,
        senderPlayerId);
    return;
  }
  int32_t curHealth = 0;
  int32_t curMana = 0;
  try {
    curHealth = std::stoi(*healthOpt);
    curMana = std::stoi(*manaOpt);
  } catch (...) {
    return;
  }

  int32_t maxHealth = 100;
  int32_t maxMana = 50;
  Combat::CharacterState st;
  if (stateLoader_ && (stateLoader_->tryGetCachedState(targetPlayerId, st) ||
                       stateLoader_->loadPlayerState(targetPlayerId, st))) {
    maxHealth = std::max(1, st.buffedStats.maxHealth);
    maxMana = std::max(1, st.buffedStats.maxMana);
  }
  curHealth = std::clamp(curHealth, 0, maxHealth);
  curMana = std::clamp(curMana, 0, maxMana);
  if (stateLoader_) {
    stateLoader_->patchCachedHealth(targetPlayerId, curHealth);
    stateLoader_->patchCachedMana(targetPlayerId, curMana);
  }

  PlayerVitalsPayload vitals;
  vitals.playerId = targetPlayerId;
  vitals.currentHealth = curHealth;
  vitals.maxHealth = maxHealth;
  vitals.currentMana = curMana;
  vitals.maxMana = maxMana;
  vitals.sourcePlayerId = senderPlayerId;
  vitals.reason = payload.reason;
  vitals.deltaAppliedHealth = std::clamp(payload.deltaAppliedHealth, -maxHealth, maxHealth);
  movementServer_->broadcastForeignVitals(targetPlayerId, vitals, senderPlayerId);
}

void CombatCoreEngine::combatWorkerLoop() {
  while (workerRunning_) {
    CombatJob job;
    uint64_t inFlightKey = 0;
    {
      std::unique_lock<std::mutex> lock(combatQueueMu_);
      combatQueueCv_.wait(lock, [this]() {
        return !workerRunning_ || !combatQueue_.empty();
      });
      if (!workerRunning_ && combatQueue_.empty()) {
        break;
      }
      if (combatQueue_.empty()) {
        continue;
      }
      job = std::move(combatQueue_.front());
      combatQueue_.pop_front();
      if (job.kind == CombatJobKind::SkillCast) {
        inFlightKey = skillCastKey(job.sourcePlayerId, job.skill.skillId);
        skillCastInFlight_.insert(inFlightKey);
      }
    }

    try {
      if (job.kind == CombatJobKind::SkillCast) {
        processSkillCast(job.sourcePlayerId, job.skill);
      } else if (job.kind == CombatJobKind::SkillCastHitOnly) {
        finalizeSkillCastHit(job.sourcePlayerId, job.skill);
      } else if (job.kind == CombatJobKind::ForeignVitals) {
        processForeignVitals(job.sourcePlayerId, job.vitals);
      } else if (job.kind == CombatJobKind::ConsumableEffect) {
        processConsumableEffect(job.consumable);
      } else if (job.kind == CombatJobKind::WorldOp) {
        if (job.worldOp) job.worldOp();
      } else {
        processBasicAttack(job.sourcePlayerId, job.basic);
      }
    } catch (const std::exception& e) {
      Core::Logger::getInstance().error(
          "[CombatCoreEngine] exceção no combat worker: {}", e.what());
    } catch (...) {
      Core::Logger::getInstance().error("[CombatCoreEngine] exceção desconhecida no combat worker");
    }
    if (inFlightKey != 0) {
      std::lock_guard<std::mutex> lock(combatQueueMu_);
      skillCastInFlight_.erase(inFlightKey);
    }
  }
}

bool CombatCoreEngine::loadBasicAttacks() {
  if (!db_ || !db_->isConnected()) return false;
  basicAttacksByClass_.clear();

  auto rows = db_->executePreparedQuery(
      "SELECT class_id, power_coef, cooldown_ms, range_max, "
      "COALESCE(cast_anim_path,''), COALESCE(vfx_path,''), COALESCE(sfx_path,''), "
      "COALESCE(damage_type,'PHYSICAL') "
      "FROM basic_attacks",
      {});

  for (const auto& row : rows) {
    if (row.size() < 5) continue;
    try {
      BasicAttackDef def;
      def.classId = static_cast<uint32_t>(std::stoul(row[0]));
      def.powerCoef = static_cast<uint16_t>(std::stoul(row[1]));
      def.cooldownMs = static_cast<uint32_t>(std::stoul(row[2]));
      def.rangeMax = static_cast<uint16_t>(std::stoul(row[3]));
      def.castAnimPath = row[4];
      if (row.size() > 5) def.vfxPath = row[5];
      if (row.size() > 6) def.sfxPath = row[6];
      if (row.size() > 7) {
        const std::string& dt = row[7];
        def.damageType = (dt == "TRUE" || dt == "true")
                             ? 2u
                             : ((dt == "MAGIC" || dt == "magic") ? 1u : 0u);
      }
      basicAttacksByClass_[def.classId] = def;
    } catch (...) {
    }
  }

  // Manager grava path/VFX em skills (Ataque Básico). Overlay em cima de basic_attacks.
  auto skillRows = db_->executePreparedQuery(
      "SELECT class_id, COALESCE(cast_anim_path,''), COALESCE(vfx_path,''), "
      "COALESCE(sfx_path,''), COALESCE(hit_vfx_path,''), COALESCE(damage_type,'PHYSICAL') "
      "FROM skills WHERE is_basic_attack = 1 AND is_enabled = 1",
      {});
  for (const auto& row : skillRows) {
    if (row.size() < 2) continue;
    try {
      const uint32_t cid = static_cast<uint32_t>(std::stoul(row[0]));
      auto it = basicAttacksByClass_.find(cid);
      if (it == basicAttacksByClass_.end()) continue;
      if (!row[1].empty()) it->second.castAnimPath = row[1];
      if (row.size() > 2 && !row[2].empty()) it->second.vfxPath = row[2];
      if (row.size() > 3 && !row[3].empty()) it->second.sfxPath = row[3];
      if (row.size() > 4 && !row[4].empty()) it->second.hitVfxPath = row[4];
      if (row.size() > 5) {
        const std::string& dt = row[5];
        if (dt == "TRUE" || dt == "true") {
          it->second.damageType = 2;
        } else if (dt == "MAGIC" || dt == "magic") {
          it->second.damageType = 1;
        } else if (dt == "PHYSICAL" || dt == "physical") {
          it->second.damageType = 0;
        }
      }
    } catch (...) {
    }
  }
  // F1 (PLANO_FLUIDEZ_COMBATE_UE561): tremor, hit-stop e momento do impacto do básico (Manager → Skills).
  if (!db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'impact_shake'").empty()) {
    const bool hasWindow = !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'hit_window_ms'").empty();
    const auto feelRows = db_->executePreparedQuery(
        std::string("SELECT class_id, COALESCE(impact_shake,-1), COALESCE(hit_stop_ms,-1)") +
            (hasWindow ? ", COALESCE(hit_window_ms,0)" : "") +
            " FROM skills WHERE is_basic_attack = 1 AND is_enabled = 1",
        {});
    for (const auto& row : feelRows) {
      if (row.size() < 3) continue;
      try {
        auto it = basicAttacksByClass_.find(static_cast<uint32_t>(std::stoul(row[0])));
        if (it == basicAttacksByClass_.end()) continue;
        const double shake = std::stod(row[1]);
        it->second.impactShake = shake < 0.0 ? -1.f : static_cast<float>(std::min(shake, 5.0));
        const int stop = std::stoi(row[2]);
        it->second.hitStopMs = stop < 0 ? -1 : std::min(stop, kImpactHitStopMaxMs);
        if (hasWindow && row.size() >= 4) {
          it->second.hitWindowMs = static_cast<uint32_t>(std::clamp(std::stoi(row[3]), 0, 3000));
        }
      } catch (...) {
      }
    }
  }
  // F2: fases do golpe do básico (ligação / cancelamento, ms do início do clipe; 0 = automático).
  if (!db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'link_ms'").empty()) {
    const auto strikeRows = db_->executePreparedQuery(
        "SELECT class_id, COALESCE(link_ms,0), COALESCE(cancel_ms,0) FROM skills "
        "WHERE is_basic_attack = 1 AND is_enabled = 1",
        {});
    for (const auto& row : strikeRows) {
      if (row.size() < 3) continue;
      try {
        auto it = basicAttacksByClass_.find(static_cast<uint32_t>(std::stoul(row[0])));
        if (it == basicAttacksByClass_.end()) continue;
        it->second.linkMs = static_cast<uint16_t>(std::clamp(std::stoi(row[1]), 0, 5000));
        it->second.cancelMs = static_cast<uint16_t>(std::clamp(std::stoi(row[2]), 0, 5000));
      } catch (...) {
      }
    }
  }
  // F3: contato por etapa do combo ("380,330,360,360,500"); vazio = hit_window_ms em todas.
  if (!db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'combo_hit_ms'").empty()) {
    const auto comboRows = db_->executePreparedQuery(
        "SELECT class_id, COALESCE(combo_hit_ms,'') FROM skills WHERE is_basic_attack = 1 AND is_enabled = 1", {});
    for (const auto& row : comboRows) {
      if (row.size() < 2) continue;
      try {
        auto it = basicAttacksByClass_.find(static_cast<uint32_t>(std::stoul(row[0])));
        if (it == basicAttacksByClass_.end()) continue;
        it->second.comboHitMs = parseComboHitList(row[1]);
      } catch (...) {
      }
    }
  }
  // A9: básico à distância como projétil (aim_mode 6 no básico da classe).
  if (!db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'aim_mode'").empty()) {
    const auto aimRows = db_->executePreparedQuery(
        "SELECT class_id, skill_id, COALESCE(aim_mode,0), COALESCE(shape_length,0), COALESCE(shape_width,0), "
        "COALESCE(travel_speed,0), COALESCE(NULLIF(projectile_vfx_path,''), vfx_path, '') FROM skills "
        "WHERE is_basic_attack = 1 AND is_enabled = 1",
        {});
    for (const auto& row : aimRows) {
      if (row.size() < 7) continue;
      try {
        auto it = basicAttacksByClass_.find(static_cast<uint32_t>(std::stoul(row[0])));
        if (it == basicAttacksByClass_.end()) continue;
        BasicAttackDef& b = it->second;
        b.skillId = static_cast<uint32_t>(std::stoul(row[1]));
        b.projectile = std::stoi(row[2]) == static_cast<int>(Combat::AimMode::PROJECTILE);
        const float range = static_cast<float>(b.rangeMax);
        b.projectileLength = std::clamp(std::stof(row[3]) > 0.f ? std::stof(row[3]) : range, 100.f, 5000.f);
        b.projectileWidth = std::clamp(std::stof(row[4]) > 0.f ? std::stof(row[4]) : 100.f, 20.f, 600.f);
        b.projectileSpeed = std::clamp(std::stof(row[5]) > 0.f ? std::stof(row[5]) : 2000.f, 300.f, 8000.f);
        b.projectileVfxPath = row[6];
        if (b.projectile) {
          Core::Logger::getInstance().info(
              "[CombatCoreEngine] básico da classe {} = projétil (alcance {:.0f}, largura {:.0f}, {:.0f} cm/s)",
              it->first, b.projectileLength, b.projectileWidth, b.projectileSpeed);
        }
      } catch (...) {
      }
    }
  }
  // A10: golpe carregado (add_action_charge_fury.sql). charge_max_ms 0 = o básico não carrega.
  if (!db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'charge_max_ms'").empty()) {
    const auto chargeRows = db_->executePreparedQuery(
        "SELECT class_id, COALESCE(charge_max_ms,0), COALESCE(charge_damage_pct,250), COALESCE(charge_poise_pct,300), "
        "COALESCE(charge_stamina_per_sec,10), COALESCE(charge_move_speed_pct,40), COALESCE(charge_super_armor_pct,100) "
        "FROM skills WHERE is_basic_attack = 1 AND is_enabled = 1",
        {});
    for (const auto& row : chargeRows) {
      if (row.size() < 7) continue;
      try {
        auto it = basicAttacksByClass_.find(static_cast<uint32_t>(std::stoul(row[0])));
        if (it == basicAttacksByClass_.end()) continue;
        BasicAttackDef& b = it->second;
        b.chargeMaxMs = static_cast<uint32_t>(std::clamp(std::stoi(row[1]), 0, 5000));
        b.chargeDamagePct = static_cast<uint16_t>(std::clamp(std::stoi(row[2]), 100, 1000));
        b.chargePoisePct = static_cast<uint16_t>(std::clamp(std::stoi(row[3]), 100, 1000));
        b.chargeStaminaPerSec = std::clamp(std::stof(row[4]), 0.f, 1000.f);
        b.chargeMoveSpeedPct = static_cast<uint16_t>(std::clamp(std::stoi(row[5]), 0, 100));
        b.chargeSuperArmorPct = static_cast<uint16_t>(std::clamp(std::stoi(row[6]), 0, 101));
        if (b.chargeMaxMs > 0) {
          Core::Logger::getInstance().info(
              "[CombatCoreEngine] golpe carregado (A10) classe {}: {}ms, dano {}%, equilíbrio {}%, {:.0f} estamina/s, "
              "andar {}%, super armor a partir de {}%",
              it->first, b.chargeMaxMs, b.chargeDamagePct, b.chargePoisePct, b.chargeStaminaPerSec,
              b.chargeMoveSpeedPct, b.chargeSuperArmorPct);
        }
      } catch (...) {
      }
    }
  }
  // A1 (PLANO_COMBATE_ACTION_UE561): cápsulas de acerto por golpe do combo; vazio = padrão pelo alcance.
  basicHitShapesByClass_.clear();
  if (!db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'hit_shapes_json'").empty()) {
    const auto shapeRows = db_->executePreparedQuery(
        "SELECT class_id, COALESCE(hit_shapes_json,'') FROM skills WHERE is_basic_attack = 1 AND is_enabled = 1", {});
    for (const auto& row : shapeRows) {
      if (row.size() < 2 || row[1].empty()) continue;
      try {
        const uint32_t cid = static_cast<uint32_t>(std::stoul(row[0]));
        auto steps = StrikeHit::parseSteps(row[1]);
        if (steps.empty()) {
          Core::Logger::getInstance().warn(
              "[CombatCoreEngine] hit_shapes_json inválido no básico da classe {} (usa a cápsula padrão)", cid);
          continue;
        }
        basicHitShapesByClass_[cid] = std::move(steps);
      } catch (...) {
      }
    }
  }
  {
    std::lock_guard<std::mutex> lock(basicInfoMu_);
    basicInfoByClass_.clear();
    for (const auto& [cid, def] : basicAttacksByClass_) basicInfoByClass_[cid] = {def.rangeMax, def.cooldownMs};
  }
  return !basicAttacksByClass_.empty();
}

bool CombatCoreEngine::getBasicAttackInfo(uint32_t classId, uint16_t& rangeMax, uint32_t& cooldownMs) const {
  std::lock_guard<std::mutex> lock(basicInfoMu_);
  auto it = basicInfoByClass_.find(classId);
  if (it == basicInfoByClass_.end()) return false;
  rangeMax = it->second.first;
  cooldownMs = it->second.second;
  return true;
}

int64_t CombatCoreEngine::getDashReadyAtMs(uint32_t playerId) {
  std::lock_guard<std::mutex> lock(dashMu_);
  auto it = dashReadyAtMs_.find(playerId);
  return it == dashReadyAtMs_.end() ? 0 : it->second;
}

float CombatCoreEngine::getDashDistance() {
  std::lock_guard<std::mutex> lock(dashMu_);
  return dashTuning_.distance;
}

void CombatCoreEngine::setPlayerCastObserver(std::function<void(const SkillCastBroadcastPayload&)> cb) {
  std::lock_guard<std::mutex> lock(castObserverMu_);
  castObserver_ = std::move(cb);
}

void CombatCoreEngine::setPlayerBasicObserver(std::function<void(const BasicAttackBroadcastPayload&)> cb) {
  std::lock_guard<std::mutex> lock(castObserverMu_);
  basicObserver_ = std::move(cb);
}

int32_t CombatCoreEngine::getParryWindowMs() {
  std::lock_guard<std::mutex> lock(actionMu_);
  return actionTuning_.parryWindowMs;
}

void CombatCoreEngine::tick(float deltaSeconds) {
  // Telemetria por fase (steady_clock, sem I/O): só loga tick lento (>= 30ms). Investiga
  // o pico de 69-88ms que aparece ~5-8s após o 1º join, sem log nenhum no intervalo.
  const int64_t cpu0 = Core::threadCpuMs();
  const int64_t t0 = Core::steadyNowMs();
  int64_t tDespawn = 0, tRespawn = 0, tHits = 0, tDots = 0, tBuffs = 0, tAi = 0;

  if (npcManager_) {
    const int64_t a = Core::steadyNowMs();
    const auto deathReady = npcManager_->tickPendingDeathDespawns();
    for (const uint32_t id : deathReady) {
      broadcastNpcDespawnToAll(id, 1);
    }
    tDespawn = Core::steadyNowMs() - a;
  }

  respawnTickAccum_ += deltaSeconds;
  if (respawnTickAccum_ >= 1.f && npcManager_) {
    const int64_t a = Core::steadyNowMs();
    const auto respawned = npcManager_->tickRespawns(respawnTickAccum_);
    for (const uint32_t id : respawned) {
      if (const NpcRuntimeInstance* inst = npcManager_->findInstance(id)) {
        broadcastNpcSpawnToAll(*inst, true);
      }
    }
    respawnTickAccum_ = 0.f;
    tRespawn = Core::steadyNowMs() - a;
  }

  // Hits adiados por castTimeMs (antes dos DOTs).
  {
    const int64_t a = Core::steadyNowMs();
    tickPendingSkillHits();
    tHits = Core::steadyNowMs() - a;
  }

  // DOT/HOT + expiração de buffs de player/NPC (in-memory) — sem poll MySQL.
  {
    const int64_t a = Core::steadyNowMs();
    tickNpcDots();
    tickPlayerDots();
    tDots = Core::steadyNowMs() - a;
  }
  {
    const int64_t a = Core::steadyNowMs();
    tickNpcBuffExpirations();
    tickBuffExpirations();
    tickSummonExpirations();
    tBuffs = Core::steadyNowMs() - a;
  }

  if (npcAi_) {
    const int64_t a = Core::steadyNowMs();
    npcAi_->tick(deltaSeconds);
    tAi = Core::steadyNowMs() - a;
  }

  const int64_t total = Core::steadyNowMs() - t0;
  if (total >= 30) {
    static Core::LogThrottle slowTickThrottle(2000);
    if (slowTickThrottle.allow()) {
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] tick lento {}ms cpu={}ms (despawn={} respawn={} hits={} dots={} "
          "buffs={} ai={}) +{} omitidos",
          total, Core::threadCpuMs() - cpu0, tDespawn, tRespawn, tHits, tDots, tBuffs, tAi,
          slowTickThrottle.takeSuppressed());
    }
  }
}

void CombatCoreEngine::cancelPendingSkillHit(uint32_t sourcePlayerId) {
  if (sourcePlayerId == 0) return;
  size_t removed = 0;
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    const auto before = pendingSkillHits_.size();
    pendingSkillHits_.erase(
        std::remove_if(pendingSkillHits_.begin(), pendingSkillHits_.end(),
                       [sourcePlayerId](const PendingSkillHit& h) {
                         return h.sourcePlayerId == sourcePlayerId;
                       }),
        pendingSkillHits_.end());
    removed = before - pendingSkillHits_.size();
  }
  if (removed > 0) {
  }
}

void CombatCoreEngine::commitPendingSkillHitsNow(uint32_t sourcePlayerId) {
  if (sourcePlayerId == 0) return;
  std::vector<PendingSkillHit> due;
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    for (auto it = pendingSkillHits_.begin(); it != pendingSkillHits_.end();) {
      if (it->sourcePlayerId == sourcePlayerId) {
        due.push_back(*it);
        it = pendingSkillHits_.erase(it);
      } else {
        ++it;
      }
    }
  }
  for (const PendingSkillHit& hit : due) {
    enqueueSkillCastHitOnly(hit.sourcePlayerId, hit.payload);
  }
}

void CombatCoreEngine::scheduleSkillHit(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                                        uint32_t delayMs, int32_t manaCharged,
                                        bool canMoveWhileCasting, uint32_t leapTakeoffMs) {
  PendingSkillHit hit;
  hit.sourcePlayerId = sourcePlayerId;
  hit.payload = payload;
  hit.startedAtMs = Core::steadyNowMs();
  hit.executeAtMs = hit.startedAtMs + static_cast<int64_t>(delayMs);
  hit.manaCharged = std::max(0, manaCharged);
  hit.canMoveWhileCasting = canMoveWhileCasting;
  if (leapTakeoffMs > 0 && leapTakeoffMs < delayMs) {
    hit.leapTakeoffAtMs = hit.startedAtMs + static_cast<int64_t>(leapTakeoffMs);
  }
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    pendingSkillHits_.push_back(hit);
  }
}

void CombatCoreEngine::launchPlayerLeap(uint32_t sourcePlayerId, uint32_t skillId, uint32_t airMs) {
  SkillCastPayload payload{};
  bool found = false;
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    for (const PendingSkillHit& hit : pendingSkillHits_) {
      if (hit.sourcePlayerId == sourcePlayerId && hit.payload.skillId == skillId) {
        payload = hit.payload;
        found = true;
        break;
      }
    }
  }
  if (!found || !movementServer_) return;  // cast cancelado antes da decolagem
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return;
  float ex = payload.targetX;
  float ey = payload.targetY;
  float ez = sz;
  // Bot: o pouso para antes da parede/pilar.
  clampPlayerDisplacement(sourcePlayerId, sx, sy, sz, ex, ey, ez);
  const float dist = std::sqrt((ex - sx) * (ex - sx) + (ey - sy) * (ey - sy));
  if (dist > 1.f) {
    ActorDisplacedPayload displaced;
    displaced.targetType = static_cast<uint8_t>(CombatTargetType::Player);
    displaced.targetId = sourcePlayerId;
    displaced.kind = static_cast<uint8_t>(ActorDisplaceKind::Leap);
    displaced.fromX = sx;
    displaced.fromY = sy;
    displaced.fromZ = sz;
    displaced.toX = ex;
    displaced.toY = ey;
    displaced.toZ = ez;
    // Voo até o fim do cast: o pouso coincide com o dano (e com o contato do clipe).
    displaced.durationMs = static_cast<uint16_t>(std::clamp<uint32_t>(airMs, 150, 1500));
    broadcastActorDisplaced(displaced, 0);
    movementServer_->teleportPlayer(sourcePlayerId, ex, ey, ez, /*sweepFromCurrent=*/true);
  }
  // O círculo de dano sai do ponto de pouso corrigido (o LEAP do fim do cast não desloca de novo).
  std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
  for (PendingSkillHit& hit : pendingSkillHits_) {
    if (hit.sourcePlayerId == sourcePlayerId && hit.payload.skillId == skillId) {
      hit.payload.targetX = ex;
      hit.payload.targetY = ey;
      hit.payload.targetZ = ez;
    }
  }
}

bool CombatCoreEngine::hasPendingPlayerCast(uint32_t playerId) {
  if (playerId == 0) return false;
  std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
  for (const PendingSkillHit& hit : pendingSkillHits_) {
    if (hit.sourcePlayerId == playerId) return true;
  }
  return false;
}

void CombatCoreEngine::broadcastSkillCastInterrupted(uint8_t sourceType, uint32_t sourceId,
                                                     uint32_t skillId,
                                                     SkillCastInterruptReason reason) {
  if (!movementServer_ || sourceId == 0) return;
  SkillCastInterruptedPayload p;
  p.sourceType = sourceType;
  p.sourceId = sourceId;
  p.skillId = skillId;
  p.reason = static_cast<uint8_t>(reason);
  const auto frame = encodeSkillCastInterrupted(p);
  if (sourceType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    float x = 0.f, y = 0.f;
    uint32_t layer = 0;
    bool found = false;
    if (npcManager_) {
      if (const NpcRuntimeInstance* inst = npcManager_->findInstance(sourceId)) {
        x = inst->x;
        y = inst->y;
        layer = inst->instanceId;
        found = true;
      }
    }
    if (found) {
      movementServer_->broadcastNearWorldXY(x, y, frame, 8000.f, layer);
    } else {
      movementServer_->broadcastToAll(frame);
    }
    return;
  }
  movementServer_->broadcastNearPlayer(sourceId, frame);
}

void CombatCoreEngine::broadcastActorDisplaced(const ActorDisplacedPayload& p, uint32_t npcLayer) {
  if (!movementServer_ || p.targetId == 0) return;
  const auto frame = encodeActorDisplaced(p);
  if (p.targetType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    movementServer_->broadcastNearWorldXY(p.fromX, p.fromY, frame, 8000.f, npcLayer);
    return;
  }
  movementServer_->broadcastNearPlayer(p.targetId, frame);
}

bool CombatCoreEngine::clampDisplacementToNav(uint32_t layer, float fromX, float fromY, float fromZ, float& toX,
                                              float& toY, float& toZ) {
  Nav::NavContext ctx;
  {
    const int64_t now = Core::steadyNowMs();
    NpcAiSystem::NavContextResolver resolver;
    {
      std::lock_guard<std::mutex> lock(displaceNavMu_);
      if (!displaceNavResolver_) return false;
      if (displaceNavAtMs_ == 0 || now - displaceNavAtMs_ >= 1000) resolver = displaceNavResolver_;
    }
    // O resolver trava canal/instâncias: roda fora do displaceNavMu_.
    if (resolver) {
      std::unordered_map<uint32_t, Nav::NavContext> fresh;
      resolver(fresh);
      std::lock_guard<std::mutex> lock(displaceNavMu_);
      displaceNavContexts_ = std::move(fresh);
      displaceNavAtMs_ = now;
    }
    std::lock_guard<std::mutex> lock(displaceNavMu_);
    const auto it = displaceNavContexts_.find(layer);
    if (it == displaceNavContexts_.end() || !it->second.ready || !it->second.service) return false;
    ctx = it->second;
  }
  // O z do ator é o do pivô (acima do pé): anda no chão da malha e devolve a mesma altura acima dele.
  float ground = 0.f;
  if (!ctx.service->groundZ(ctx.level, fromX, fromY, fromZ, ground, ctx.offset)) return false;
  const float pivot = std::clamp(fromZ - ground, 0.f, 250.f);
  Nav::NavVec3 out;
  if (!ctx.service->clampStraightMove(ctx.level, Nav::NavVec3{fromX, fromY, ground}, Nav::NavVec3{toX, toY, ground},
                                      out, ctx.offset)) {
    return false;
  }
  toX = out.x;
  toY = out.y;
  toZ = out.z + pivot;
  return true;
}

void CombatCoreEngine::clampPlayerDisplacement(uint32_t playerId, float fromX, float fromY, float fromZ, float& toX,
                                               float& toY, float& toZ) {
  if (!movementServer_ || !movementServer_->isVirtualPlayer(playerId)) return;
  PlayerBrief brief;
  if (!movementServer_->tryGetPlayerBrief(playerId, brief)) return;
  clampDisplacementToNav(brief.layer, fromX, fromY, fromZ, toX, toY, toZ);
}

bool CombatCoreEngine::interruptPlayerCast(uint32_t playerId, SkillCastInterruptReason reason) {
  if (playerId == 0) return false;
  std::vector<PendingSkillHit> removed;
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    for (auto it = pendingSkillHits_.begin(); it != pendingSkillHits_.end();) {
      if (it->sourcePlayerId == playerId) {
        removed.push_back(*it);
        it = pendingSkillHits_.erase(it);
      } else {
        ++it;
      }
    }
  }
  if (removed.empty()) return false;
  for (const PendingSkillHit& hit : removed) {
    // Cancelar andando devolve mana e CD; interrupt/CC/morte não devolvem nada.
    if (reason == SkillCastInterruptReason::Moved) {
      if (hit.manaCharged > 0) restorePlayerMana(playerId, hit.manaCharged);
      if (skillService_) skillService_->resetCooldown(playerId, hit.payload.skillId);
    }
    broadcastSkillCastInterrupted(static_cast<uint8_t>(CombatTargetType::Player), playerId,
                                  hit.payload.skillId, reason);
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] SkillCastInterrupted player={} skill={} motivo={} refund_mana={}",
        playerId, hit.payload.skillId, static_cast<int>(reason),
        reason == SkillCastInterruptReason::Moved ? hit.manaCharged : 0);
  }
  return true;
}

namespace {
/** R3: categoria do retorno decrescente (0 = sem DR). */
uint8_t ccDiminishingCategory(Combat::EffectType type) {
  switch (type) {
    case Combat::EffectType::STUN: return 1;
    case Combat::EffectType::SILENCE: return 2;  // inclui o lockout do INTERRUPT
    case Combat::EffectType::ROOT:
    case Combat::EffectType::SLOW: return 3;
    case Combat::EffectType::KNOCKDOWN: return 4;  // derrubada: retorno decrescente próprio
    default: return 0;
  }
}
}  // namespace

int32_t CombatCoreEngine::consumeCcDiminishing(bool targetIsNpc, uint32_t targetId,
                                               Combat::EffectType type) {
  const uint8_t category = ccDiminishingCategory(type);
  if (category == 0 || targetId == 0) return 100;
  const uint64_t key = (static_cast<uint64_t>(targetIsNpc ? 1 : 0) << 40) |
                       (static_cast<uint64_t>(category) << 32) | targetId;
  const int64_t now = Core::steadyNowMs();
  std::lock_guard<std::mutex> lock(ccDrMu_);
  if (ccDr_.size() > 4096) {
    for (auto it = ccDr_.begin(); it != ccDr_.end();) {
      if (it->second.windowEndMs < now && it->second.immuneUntilMs < now) {
        it = ccDr_.erase(it);
      } else {
        ++it;
      }
    }
  }
  CcDrState& st = ccDr_[key];
  if (now < st.immuneUntilMs) return 0;
  if (now > st.windowEndMs) st.count = 0;
  st.count = static_cast<uint8_t>(std::min<int>(st.count + 1, 3));
  st.windowEndMs = now + kCcDrWindowMs;
  if (st.count == 1) return 100;
  if (st.count == 2) return 50;
  // 3º CC da mesma categoria na janela: não aplica e abre a imunidade.
  st.count = 0;
  st.immuneUntilMs = now + kCcDrImmuneMs;
  return 0;
}

bool CombatCoreEngine::isNpcCcImmune(uint32_t npcInstanceId) const {
  if (!npcManager_ || npcInstanceId == 0) return false;
  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  return inst && inst->ccImmune;
}

void CombatCoreEngine::broadcastCcImmune(bool targetIsNpc, uint32_t targetId, uint32_t sourceId) {
  if (!movementServer_ || targetId == 0) return;
  if (targetIsNpc) {
    NpcCombatEventPayload evt;
    evt.npcId = targetId;
    evt.sourcePlayerId = g_npcSourceEffects ? 0 : sourceId;
    evt.delta = 0;
    evt.reason = static_cast<uint8_t>(CombatReason::Immune);
    evt.isCrit = 0;
    broadcastNpcCombatEvent(evt);
    return;
  }
  CombatEventPayload combat;
  combat.targetId = targetId;
  combat.sourceId = sourceId;
  combat.delta = 0;
  combat.reason = static_cast<uint8_t>(CombatReason::Immune);
  combat.isCrit = 0;
  movementServer_->broadcastNearPlayer(targetId, encodeCombatEventNotify(combat));
}

bool CombatCoreEngine::interruptCastOf(bool isNpc, uint32_t id, SkillCastInterruptReason reason) {
  if (id == 0) return false;
  if (isNpc) return interruptNpcCast(id, reason);
  // A10: stun/silêncio/derrubada/interrupção também cortam o feixe canalizado.
  const bool channel = endChannel(id, ChannelEndReason::Interrupted);
  return interruptPlayerCast(id, reason) || channel;
}

void CombatCoreEngine::checkCastMovementCancels(int64_t nowMs) {
  if (!movementServer_) return;
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    if (pendingSkillHits_.empty()) return;
  }
  const auto players = movementServer_->getPlayerStates();
  std::vector<std::pair<uint32_t, SkillCastInterruptReason>> cancels;
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    for (PendingSkillHit& hit : pendingSkillHits_) {
      const auto it = players.find(hit.sourcePlayerId);
      if (it == players.end()) continue;
      if (it->second.isDead) {
        cancels.emplace_back(hit.sourcePlayerId, SkillCastInterruptReason::Died);
        continue;
      }
      // No ar (salto já decolou): o deslocamento é do próprio cast.
      if (hit.canMoveWhileCasting || hit.leapLaunched) continue;
      // Folga inicial: frames de movimento ainda em trânsito no início do cast.
      if (nowMs - hit.startedAtMs < kCastMoveGraceMs) continue;
      if (!hit.hasBaseline) {
        hit.baseX = it->second.x;
        hit.baseY = it->second.y;
        hit.hasBaseline = true;
        continue;
      }
      const float dx = it->second.x - hit.baseX;
      const float dy = it->second.y - hit.baseY;
      if (dx * dx + dy * dy > kCastMoveCancelUu * kCastMoveCancelUu) {
        cancels.emplace_back(hit.sourcePlayerId, SkillCastInterruptReason::Moved);
      }
    }
  }
  for (const auto& [playerId, reason] : cancels) {
    interruptPlayerCast(playerId, reason);
  }
}

bool CombatCoreEngine::isNpcCasting(uint32_t npcInstanceId) const {
  if (npcInstanceId == 0) return false;
  std::lock_guard<std::mutex> lock(pendingNpcCastsMu_);
  for (const PendingNpcCast& c : pendingNpcCasts_) {
    if (c.npcInstanceId == npcInstanceId) return true;
  }
  return false;
}

bool CombatCoreEngine::interruptNpcCast(uint32_t npcInstanceId, SkillCastInterruptReason reason) {
  if (npcInstanceId == 0) return false;
  std::vector<PendingNpcCast> removed;
  {
    std::lock_guard<std::mutex> lock(pendingNpcCastsMu_);
    for (auto it = pendingNpcCasts_.begin(); it != pendingNpcCasts_.end();) {
      if (it->npcInstanceId == npcInstanceId) {
        removed.push_back(*it);
        it = pendingNpcCasts_.erase(it);
      } else {
        ++it;
      }
    }
  }
  if (removed.empty()) return false;
  for (const PendingNpcCast& c : removed) {
    broadcastSkillCastInterrupted(static_cast<uint8_t>(CombatTargetType::Npc), npcInstanceId,
                                  c.npcSkillId, reason);
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] SkillCastInterrupted npc={} skill={} motivo={}", npcInstanceId,
        c.npcSkillId, static_cast<int>(reason));
  }
  return true;
}

void CombatCoreEngine::tickPendingNpcCasts() {
  const int64_t now = Core::steadyNowMs();
  std::vector<PendingNpcCast> due;
  {
    std::lock_guard<std::mutex> lock(pendingNpcCastsMu_);
    if (pendingNpcCasts_.empty()) return;
    for (auto it = pendingNpcCasts_.begin(); it != pendingNpcCasts_.end();) {
      if (it->executeAtMs <= now) {
        due.push_back(*it);
        it = pendingNpcCasts_.erase(it);
      } else {
        ++it;
      }
    }
  }
  for (const PendingNpcCast& c : due) {
    if (npcManager_) {
      const NpcRuntimeInstance* inst = npcManager_->findInstance(c.npcInstanceId);
      if (!inst || inst->isDead) continue;
    }
    resolveNpcSkillCast(c.npcInstanceId, c.targetPlayerId, c.npcSkillId, c.rank,
                        /*fromPendingCast=*/true, c.aim.mode != 0 ? &c.aim : nullptr, &c.lockedYawDeg);
  }
}

void CombatCoreEngine::appendLegacyInterruptEffect(Combat::SkillData& skill) {
  // Checkbox legado "is_interrupt" no Manager: sem efeito INTERRUPT próprio, vira 50%.
  if (!skill.isInterrupt) return;
  if (skill.target != Combat::TargetType::ENEMY && skill.target != Combat::TargetType::AREA) return;
  for (const auto& e : skill.effects) {
    if (e.effectType == Combat::EffectType::INTERRUPT) return;
  }
  Combat::SkillEffect interrupt;
  interrupt.effectOrder = 250;
  interrupt.effectType = Combat::EffectType::INTERRUPT;
  interrupt.chancePercent = kLegacyInterruptChance;
  interrupt.durationMs = 0;
  interrupt.conditions = nlohmann::json::object();
  skill.effects.push_back(interrupt);
}

bool CombatCoreEngine::isPlayerCasting(uint32_t playerId) {
  if (playerId == 0) return false;
  // Folga para a latência: a barra do cliente pode terminar um pouco antes do hit no servidor.
  constexpr int64_t kCastGraceMs = 150;
  const int64_t now = Core::steadyNowMs();
  std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
  for (const PendingSkillHit& hit : pendingSkillHits_) {
    if (hit.sourcePlayerId == playerId && hit.executeAtMs - now > kCastGraceMs) {
      return true;
    }
  }
  return false;
}

void CombatCoreEngine::tickPendingSkillHits() {
  const int64_t now = Core::steadyNowMs();
  // Fase B: andar sem move cast / morrer cancela o cast antes do hit vencer.
  checkCastMovementCancels(now);
  tickPendingNpcCasts();
  tickProjectiles(now);
  tickChannels(now);  // A10: feixe canalizado
  // E6b: mecânicas de chefe (só enfileira no worker a cada ~50 ms enquanto há chefe com mecânica).
  if (bossController_) bossController_->tickMechanics(now);
  // A1: histórico de posições para a compensação de latência (no worker, a cada ~50 ms).
  if (now - lastLagRecordMs_ >= 50) {
    lastLagRecordMs_ = now;
    enqueueWorldOp([this]() {
      recordLagCompSnapshot();
      tickActionVitals();  // A2/A3: estamina/guarda no mesmo passo de ~50 ms
      tickPoise();         // A7: fim da derrubada / dos i-frames (118)
    });
  }
  tickPendingBasicHits(now);
  tickPendingNpcStrikes(now);  // A5: golpe básico de NPC no impacto
  std::vector<PendingSkillHit> due;
  // Salto com cast time: decola no meio do cast (worker) e o hit abaixo sai no pouso.
  std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> leaps;
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    for (PendingSkillHit& hit : pendingSkillHits_) {
      if (hit.leapTakeoffAtMs > 0 && !hit.leapLaunched && hit.leapTakeoffAtMs <= now) {
        hit.leapLaunched = true;
        leaps.emplace_back(hit.sourcePlayerId, hit.payload.skillId,
                           static_cast<uint32_t>(std::max<int64_t>(hit.executeAtMs - now, 0)));
      }
    }
  }
  for (const auto& [pid, skillId, airMs] : leaps) {
    enqueueWorldOp([this, pid = pid, skillId = skillId, airMs = airMs]() { launchPlayerLeap(pid, skillId, airMs); });
  }
  {
    std::lock_guard<std::mutex> lock(pendingSkillHitsMu_);
    // Stagger: no máximo 1 hit overdue por jogador por tick (~3ms). Se o tick
    // atrasar, vários hits vencem juntos; disparar todos de uma vez = cascata.
    // Os restantes ficam para o próximo pumpInbound.
    std::unordered_set<uint32_t> firedPlayer;
    for (auto it = pendingSkillHits_.begin(); it != pendingSkillHits_.end();) {
      if (it->executeAtMs <= now) {
        if (firedPlayer.count(it->sourcePlayerId) > 0) {
          ++it;
          continue;
        }
        firedPlayer.insert(it->sourcePlayerId);
        due.push_back(*it);
        it = pendingSkillHits_.erase(it);
      } else {
        ++it;
      }
    }
  }
  for (const PendingSkillHit& hit : due) {
    enqueueSkillCastHitOnly(hit.sourcePlayerId, hit.payload);
  }
}

namespace {
thread_local bool g_skillCastHitOnly = false;
// A9: direção da mira do cast em curso (trailing do 96). O TELEPORT sem destino fixo usa ela
// em vez de para onde o personagem olha (no action o corpo segue o movimento, não a câmera).
thread_local bool g_castHasAimYaw = false;
thread_local float g_castAimYawDeg = 0.f;
}

void CombatCoreEngine::tickRegen(float deltaSeconds) {
  regenTickAccum_ += deltaSeconds;
  if (regenTickAccum_ < kRegenIntervalSeconds) return;
  regenTickAccum_ = 0.f;

  if (!movementServer_ || !stateLoader_) return;

  const auto players = movementServer_->getPlayerStates();
  for (const auto& [playerId, state] : players) {
    if (state.isDead) continue;

    Combat::CharacterState st;
    // NUNCA loadPlayerState/DB aqui: um cache miss no Proxmox mediu 2829ms e congelou o tick.
    // Sem cache → pula este tick; onPlayerJoinedZone / combate reaquecem o estado.
    if (!stateLoader_->tryGetCachedState(playerId, st)) {
      continue;
    }

    const int32_t curHealth = st.buffedStats.currentHealth;
    const int32_t curMana = st.buffedStats.currentMana;
    const int32_t maxHealth = std::max(1, st.buffedStats.maxHealth);
    const int32_t maxMana = std::max(1, st.buffedStats.maxMana);

    // Mortos (health<=0) nao regeneram; respawn cuida disso.
    if (curHealth <= 0) continue;

    const int32_t healthRegen = std::max(1, static_cast<int32_t>(maxHealth * kRegenHealthFraction));
    const int32_t manaRegen = std::max(1, static_cast<int32_t>(maxMana * kRegenManaFraction));
    const int32_t newHealth = std::min(maxHealth, curHealth + healthRegen);
    const int32_t newMana = std::min(maxMana, curMana + manaRegen);

    if (newHealth == curHealth && newMana == curMana) continue;  // nada mudou

    // Cache imediato + write-behind (não bloqueia o tick da zone no MySQL remoto).
    stateLoader_->patchCachedHealth(playerId, newHealth);
    stateLoader_->patchCachedMana(playerId, newMana);
    enqueueDbWrite("UPDATE players SET health = " + std::to_string(newHealth) +
                   ", mana = " + std::to_string(newMana) +
                   " WHERE id = " + std::to_string(playerId));
    broadcastPlayerVitals(playerId, newHealth, newMana);
  }
}

bool CombatCoreEngine::breakPlayerStealth(uint32_t playerId) {
  if (playerId == 0) return false;
  bool any = false;
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    for (PlayerBuffInstance& b : playerBuffs_) {
      if (b.targetPlayerId == playerId && b.effectTypeStr == "STEALTH") {
        b.expiresAtMs = 1;  // vence já: tickBuffExpirations remove, apaga do DB e manda 104/118
        any = true;
      }
    }
  }
  if (any) {
    tickBuffExpirations();
    Core::Logger::getInstance().debug("[CombatCoreEngine] furtividade quebrada player={}", playerId);
  }
  return any;
}

void CombatCoreEngine::tickBuffExpirations() {
  std::vector<PlayerBuffInstance> expired;
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    if (playerBuffs_.empty()) return;
    auto it = playerBuffs_.begin();
    while (it != playerBuffs_.end()) {
      if (it->expiresAtMs > 0 && it->expiresAtMs <= nowMs) {
        if (it->targetStat == kArenaSpawnProtectTag) arenaSpawnProtected_.erase(it->targetPlayerId);
        expired.push_back(*it);
        it = playerBuffs_.erase(it);
      } else {
        ++it;
      }
    }
  }
  for (const auto& entry : expired) {
    const char* buffTypeStr = "BUFF";
    if (entry.buffType == static_cast<uint8_t>(Combat::BuffType::DEBUFF)) buffTypeStr = "DEBUFF";
    else if (entry.buffType == static_cast<uint8_t>(Combat::BuffType::SHIELD)) buffTypeStr = "SHIELD";
    else if (entry.buffType == static_cast<uint8_t>(Combat::BuffType::AURA)) buffTypeStr = "AURA";
    auto escapeSql = [](std::string s) {
      std::string out;
      for (char c : s) {
        if (c == '\\' || c == '\'') out.push_back('\\');
        out.push_back(c);
      }
      return out;
    };
    const std::string statKey = entry.targetStat.empty() ? "_default" : entry.targetStat;
    enqueueDbWrite(
        "DELETE FROM active_buffs WHERE target_player_id = " + std::to_string(entry.targetPlayerId) +
        " AND skill_id = " + std::to_string(entry.skillId) + " AND buff_type = '" + buffTypeStr +
        "' AND COALESCE(JSON_UNQUOTE(JSON_EXTRACT(snapshot_json, '$.target_stat')), '_default') = '" +
        escapeSql(statKey) + "'");
    SkillBuffSyncPayload sync;
    sync.action = 1;
    sync.targetPlayerId = entry.targetPlayerId;
    sync.buffId = entry.buffId;
    sync.skillId = entry.skillId;
    sync.buffType = entry.buffType;
    sync.skillName = entry.skillName;
    sync.iconPath = entry.iconPath;
    sync.targetStat = entry.targetStat;
    sync.effectType = entry.effectTypeStr;
    enrichSkillBuffSyncPayload(sync);
    broadcastSkillBuffSync(sync);
  }
}

uint32_t CombatCoreEngine::effectiveBuffDurationMs(uint32_t sourcePlayerId,
                                                   const Combat::SkillEffect& effect,
                                                   const Combat::SkillData& skill,
                                                   uint8_t buffTypeCode) {
  uint32_t durationMs = effect.durationMs > 0 ? effect.durationMs : skill.durationMs;
  if (durationMs == 0) durationMs = 5000;
  // buff_duration do caster (ex.: Preparo Avançado) estende só buffs/escudos que ele aplica.
  const bool positive = buffTypeCode == static_cast<uint8_t>(Combat::BuffType::BUFF) ||
                        buffTypeCode == static_cast<uint8_t>(Combat::BuffType::SHIELD);
  if (positive && !g_npcSourceEffects && sourcePlayerId > 0 && stateLoader_) {
    Combat::CharacterState source;
    if (stateLoader_->tryGetCachedState(sourcePlayerId, source)) {
      const int32_t bonus = std::clamp(source.buffedStats.buffDurationBonus, 0, 200);
      if (bonus > 0) {
        durationMs = static_cast<uint32_t>(static_cast<uint64_t>(durationMs) * (100 + bonus) / 100);
      }
    }
  }
  return durationMs;
}

uint64_t CombatCoreEngine::applyPlayerBuffInMemory(uint32_t targetPlayerId, uint32_t sourcePlayerId,
                                                   uint32_t skillId,
                                                   const Combat::SkillEffect& effect,
                                                   const Combat::SkillData& skill,
                                                   uint8_t buffTypeCode) {
  if (targetPlayerId == 0) return 0;

  const uint32_t durationMs =
      effectiveBuffDurationMs(sourcePlayerId, effect, skill, buffTypeCode);
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  const std::string targetStat = resolveBuffTargetStat(effect);
  int32_t valueSnapshot = effect.valueFlat != 0 ? effect.valueFlat : effect.valuePercent;
  // SHIELD: flat + opcional % do max HP (ex.: Barreira Rúnica 300 + 20%).
  int32_t shieldStoredFlat = effect.valueFlat;
  if (buffTypeCode == static_cast<uint8_t>(Combat::BuffType::SHIELD)) {
    int32_t fromPct = 0;
    if (effect.valuePercent > 0 && stateLoader_) {
      Combat::CharacterState st;
      if (stateLoader_->tryGetCachedState(targetPlayerId, st) ||
          stateLoader_->getCachedOrWarm(targetPlayerId, st)) {
        fromPct = std::max(1, st.buffedStats.maxHealth * effect.valuePercent / 100);
      }
    }
    shieldStoredFlat = std::max(effect.valueFlat, fromPct);
    if (shieldStoredFlat <= 0) shieldStoredFlat = 1;
    valueSnapshot = shieldStoredFlat;
  }

  const char* buffTypeStr = "BUFF";
  if (buffTypeCode == static_cast<uint8_t>(Combat::BuffType::DEBUFF)) buffTypeStr = "DEBUFF";
  else if (buffTypeCode == static_cast<uint8_t>(Combat::BuffType::SHIELD)) buffTypeStr = "SHIELD";
  else if (buffTypeCode == static_cast<uint8_t>(Combat::BuffType::AURA)) buffTypeStr = "AURA";

  const char* effectTypeStr = effectTypeToWireName(effect.effectType);

  uint64_t buffId = 0;
  uint8_t stacks = 1;
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    // Refresh mesma skill+stat no alvo.
    for (auto& existing : playerBuffs_) {
      if (existing.targetPlayerId == targetPlayerId && existing.skillId == skillId &&
          existing.effectOrder == effect.effectOrder &&
          existing.targetStat == targetStat && existing.buffType == buffTypeCode) {
        buffId = existing.buffId;
        if (skill.isStackable && existing.stacks < skill.maxStacks) {
          existing.stacks =
              static_cast<uint8_t>(std::min<int>(existing.stacks + 1, skill.maxStacks));
        }
        stacks = existing.stacks;
        existing.valueFlat =
            (buffTypeCode == static_cast<uint8_t>(Combat::BuffType::SHIELD)) ? shieldStoredFlat
                                                                              : effect.valueFlat;
        existing.valuePercent = effect.valuePercent;
        existing.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
        existing.durationMs = durationMs;
        existing.sourcePlayerId = sourcePlayerId;
        existing.effectTypeStr = effectTypeStr;
        break;
      }
    }
    if (buffId == 0) {
      buffId = (static_cast<uint64_t>(targetPlayerId) << 32) |
               static_cast<uint64_t>(playerBuffIdSeq_.fetch_add(1, std::memory_order_relaxed));
      PlayerBuffInstance inst;
      inst.targetPlayerId = targetPlayerId;
      inst.sourcePlayerId = sourcePlayerId;
      inst.skillId = skillId;
      inst.effectOrder = effect.effectOrder;
      inst.buffId = buffId;
      inst.buffType = buffTypeCode;
      inst.stacks = 1;
      inst.valueFlat =
          (buffTypeCode == static_cast<uint8_t>(Combat::BuffType::SHIELD)) ? shieldStoredFlat
                                                                            : effect.valueFlat;
      inst.valuePercent = effect.valuePercent;
      inst.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
      inst.durationMs = durationMs;
      inst.targetStat = targetStat;
      inst.skillName = skill.skillName;
      inst.iconPath = skill.iconPath;
      inst.effectTypeStr = effectTypeStr;
      playerBuffs_.push_back(inst);
    }
  }

  // Efeito de conjunto: só em memória (active_buffs.skill_id tem FK para skills).
  if (ItemSetRules::isProcSkillId(skillId)) return buffId;

  // Persistência write-behind (não bloqueia combat worker / zone).
  auto escapeSql = [](std::string s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
      if (c == '\\' || c == '\'') out.push_back('\\');
      out.push_back(c);
    }
    return out;
  };
  const std::string snapshotJson =
      std::string("{\"target_stat\":\"") + escapeSql(targetStat) +
      "\",\"value_flat\":" + std::to_string(effect.valueFlat) +
      ",\"value_percent\":" + std::to_string(effect.valuePercent) +
      ",\"effect_order\":" + std::to_string(effect.effectOrder) +
      ",\"effect_type\":\"" + effectTypeStr + "\"}";

  enqueueDbWrite(
      "DELETE FROM active_buffs WHERE target_player_id = " + std::to_string(targetPlayerId) +
      " AND skill_id = " + std::to_string(skillId) +
      " AND buff_type = '" + buffTypeStr +
      "' AND COALESCE(JSON_EXTRACT(snapshot_json, '$.effect_order'), 0) = " +
      std::to_string(effect.effectOrder) +
      " AND COALESCE(JSON_UNQUOTE(JSON_EXTRACT(snapshot_json, '$.target_stat')), '_default') = '" +
      escapeSql(targetStat.empty() ? "_default" : targetStat) + "'");
  enqueueDbWrite(
      "INSERT INTO active_buffs (target_player_id, source_player_id, skill_id, buff_type, "
      "current_stacks, value_snapshot, expires_at, snapshot_json) VALUES (" +
      std::to_string(targetPlayerId) + ", " + sourcePlayerSql(sourcePlayerId) + ", " +
      std::to_string(skillId) + ", '" + buffTypeStr + "', " + std::to_string(static_cast<unsigned>(stacks)) +
      ", " + std::to_string(valueSnapshot) +
      ", DATE_ADD(NOW(3), INTERVAL " + std::to_string(static_cast<uint64_t>(durationMs) * 1000ULL) +
      " MICROSECOND), '" + escapeSql(snapshotJson) + "')");

  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] buff player (mem): target={} skill={} type={} stacks={} id={}",
      targetPlayerId, skillId, buffTypeStr, static_cast<unsigned>(stacks), buffId);
  return buffId;
}

void CombatCoreEngine::overlayRuntimeBuffs(uint32_t playerId, Combat::CharacterState& state) {
  if (playerId == 0) return;
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

  std::vector<PlayerBuffInstance> copy;
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    for (const auto& b : playerBuffs_) {
      if (b.targetPlayerId != playerId) continue;
      if (b.expiresAtMs > 0 && b.expiresAtMs <= nowMs) continue;
      copy.push_back(b);
    }
  }
  std::vector<RuntimeStatEffect> effects;
  effects.reserve(copy.size());
  for (const auto& b : copy) {
    RuntimeStatEffect effect;
    effect.type = effectTypeFromWireName(b.effectTypeStr);
    effect.targetStat = b.targetStat;
    effect.valueFlat = b.valueFlat;
    effect.valuePercent = b.valuePercent;
    effect.stacks = b.stacks;
    effects.push_back(std::move(effect));
  }
  CombatEffectRuntime::recompose(state, effects);
  // A10: fúria = dano extra proporcional (PvE e PvP), por cima dos buffs.
  if (const int32_t fury = furyDamageBonusPct(playerId); fury > 0) {
    state.buffedStats.pveDamagePercent += fury;
    state.buffedStats.pvpDamagePercent += fury;
  }
}

void CombatCoreEngine::overlayNpcRuntimeBuffs(uint32_t npcInstanceId,
                                               Combat::CharacterState& state) {
  if (npcInstanceId == 0) return;
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  std::vector<RuntimeStatEffect> effects;
  {
    std::lock_guard<std::mutex> lock(npcBuffsMu_);
    for (const auto& b : npcBuffs_) {
      if (b.npcInstanceId != npcInstanceId ||
          (b.expiresAtMs > 0 && b.expiresAtMs <= nowMs)) {
        continue;
      }
      effects.push_back({effectTypeFromWireName(b.effectTypeStr), b.targetStat, b.valueFlat,
                         b.valuePercent, b.stacks});
    }
  }
  CombatEffectRuntime::recompose(state, effects);
}

void CombatCoreEngine::hydratePlayerEffects(uint32_t playerId) {
  if (playerId == 0 || !db_ || !db_->isConnected()) return;
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    if (std::any_of(playerBuffs_.begin(), playerBuffs_.end(),
                    [playerId](const PlayerBuffInstance& b) {
                      return b.targetPlayerId == playerId;
                    })) {
      return;
    }
  }

  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  auto rows = db_->executePreparedQuery(
      "SELECT buff_id, source_player_id, skill_id, buff_type, current_stacks, value_snapshot, "
      "COALESCE(snapshot_json,''), "
      "GREATEST(0, TIMESTAMPDIFF(MICROSECOND, NOW(3), expires_at) / 1000), is_permanent "
      "FROM active_buffs WHERE target_player_id = ? AND (expires_at > NOW(3) OR is_permanent = 1)",
      {std::to_string(playerId)});
  std::vector<PlayerBuffInstance> hydrated;
  for (const auto& row : rows) {
    if (row.size() < 9) continue;
    try {
      PlayerBuffInstance effect;
      effect.targetPlayerId = playerId;
      effect.buffId = std::stoull(row[0]);
      effect.sourcePlayerId = static_cast<uint32_t>(std::stoul(row[1]));
      effect.skillId = static_cast<uint32_t>(std::stoul(row[2]));
      effect.buffType = buffTypeFromDbString(row[3]);
      effect.stacks = static_cast<uint8_t>(std::max(1, std::stoi(row[4])));
      effect.valueFlat = std::stoi(row[5]);
      const nlohmann::json snapshot = nlohmann::json::parse(row[6], nullptr, false);
      if (snapshot.is_object()) {
        effect.effectOrder =
            static_cast<uint8_t>(std::clamp(snapshot.value("effect_order", 0), 0, 255));
        effect.targetStat = snapshot.value("target_stat", std::string{});
        effect.valuePercent = static_cast<int16_t>(snapshot.value("value_percent", 0));
        effect.effectTypeStr = snapshot.value("effect_type", std::string{});
        if (effect.buffType != static_cast<uint8_t>(Combat::BuffType::SHIELD)) {
          effect.valueFlat = snapshot.value("value_flat", effect.valueFlat);
        }
      }
      const bool permanent = row[8] == "1";
      const int64_t remainingMs = std::max<int64_t>(0, std::stoll(row[7]));
      effect.durationMs =
          permanent ? 0 : static_cast<uint32_t>(std::min<int64_t>(UINT32_MAX, remainingMs));
      effect.expiresAtMs = permanent ? 0 : nowMs + remainingMs;
      if (skillService_) {
        if (const Combat::SkillData* skill = skillService_->getSkillData(effect.skillId)) {
          effect.skillName = skill->skillName;
          effect.iconPath = skill->iconPath;
        }
      }
      hydrated.push_back(std::move(effect));
    } catch (...) {
    }
  }
  if (!hydrated.empty()) {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    playerBuffs_.insert(playerBuffs_.end(), hydrated.begin(), hydrated.end());
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] {} efeito(s) reidratados para player={}", hydrated.size(), playerId);
  }

  {
    std::lock_guard<std::mutex> lock(playerDotsMu_);
    if (std::any_of(playerDots_.begin(), playerDots_.end(),
                    [playerId](const PlayerDotInstance& dot) {
                      return dot.targetPlayerId == playerId;
                    })) {
      return;
    }
  }
  auto dotRows = db_->executePreparedQuery(
      "SELECT dot_id, source_player_id, skill_id, dot_type, target_resource, tick_value, "
      "tick_interval_ms, ticks_remaining, "
      "GREATEST(0, TIMESTAMPDIFF(MICROSECOND, NOW(3), expires_at) / 1000) "
      "FROM active_dots WHERE target_player_id = ? AND expires_at > NOW(3)",
      {std::to_string(playerId)});
  std::vector<PlayerDotInstance> hydratedDots;
  for (const auto& row : dotRows) {
    if (row.size() < 9) continue;
    try {
      PlayerDotInstance dot;
      dot.targetPlayerId = playerId;
      dot.dotBuffId = std::stoull(row[0]);
      dot.sourcePlayerId = static_cast<uint32_t>(std::stoul(row[1]));
      dot.skillId = static_cast<uint32_t>(std::stoul(row[2]));
      dot.isHeal = row[3] == "HEAL";
      dot.restoresMana = row[4] == "mana";
      dot.tickValue = std::max(1, std::stoi(row[5]));
      dot.intervalMs = std::max<uint32_t>(200, static_cast<uint32_t>(std::stoul(row[6])));
      dot.ticksRemaining =
          static_cast<uint8_t>(std::clamp(std::stoi(row[7]), 1, 255));
      const int64_t remainingMs = std::max<int64_t>(0, std::stoll(row[8]));
      dot.durationMs =
          static_cast<uint32_t>(std::min<int64_t>(UINT32_MAX, remainingMs));
      dot.expiresAtMs = nowMs + remainingMs;
      dot.nextTickAt = std::chrono::steady_clock::now() +
                       std::chrono::milliseconds(std::min<int64_t>(dot.intervalMs, remainingMs));
      hydratedDots.push_back(std::move(dot));
    } catch (...) {
    }
  }
  if (!hydratedDots.empty()) {
    std::lock_guard<std::mutex> lock(playerDotsMu_);
    playerDots_.insert(playerDots_.end(), hydratedDots.begin(), hydratedDots.end());
  }
}

bool CombatCoreEngine::hasNpcCrowdControl(uint32_t npcInstanceId, Combat::EffectType type) {
  if (!npcManager_) return false;
  const NpcRuntimeInstance* npc = npcManager_->findInstance(npcInstanceId);
  if (!npc) return false;
  return hasNpcCrowdControl(*npc, type);
}

bool CombatCoreEngine::hasNpcCrowdControl(const NpcRuntimeInstance& npc, Combat::EffectType type) {
  Combat::CharacterState state = CharacterStateLoader::makeNpcDefenderState(npc);
  overlayNpcRuntimeBuffs(npc.npcInstanceId, state);
  if (type == Combat::EffectType::STUN) return state.isStunned;
  if (type == Combat::EffectType::ROOT) return state.isRooted;
  if (type == Combat::EffectType::SILENCE) return state.isSilenced;
  return false;
}

bool CombatCoreEngine::hasPlayerCrowdControl(uint32_t playerId, Combat::EffectType type) {
  if (!stateLoader_ || playerId == 0) return false;
  Combat::CharacterState state;
  if (!stateLoader_->tryGetCachedState(playerId, state)) return false;
  overlayRuntimeBuffs(playerId, state);
  if (type == Combat::EffectType::STUN) return state.isStunned;
  if (type == Combat::EffectType::ROOT) return state.isRooted;
  if (type == Combat::EffectType::SILENCE) return state.isSilenced;
  return false;
}

void CombatCoreEngine::consumePlayerShield(uint32_t playerId, int32_t absorbed) {
  if (playerId == 0 || absorbed <= 0) return;

  int32_t remaining = absorbed;
  std::vector<PlayerBuffInstance> toSync;
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    for (auto it = playerBuffs_.begin(); it != playerBuffs_.end() && remaining > 0;) {
      if (it->targetPlayerId != playerId ||
          it->buffType != static_cast<uint8_t>(Combat::BuffType::SHIELD)) {
        ++it;
        continue;
      }
      int32_t shieldVal = it->valueFlat;
      if (shieldVal <= 0) {
        it = playerBuffs_.erase(it);
        continue;
      }
      const int32_t take = std::min(shieldVal, remaining);
      it->valueFlat = shieldVal - take;
      remaining -= take;
      if (it->valueFlat <= 0) {
        toSync.push_back(*it);
        toSync.back().valueFlat = 0;
        it = playerBuffs_.erase(it);
      } else {
        toSync.push_back(*it);
        ++it;
      }
    }
  }

  for (const auto& entry : toSync) {
    if (entry.valueFlat <= 0) {
      enqueueDbWrite(
          "DELETE FROM active_buffs WHERE target_player_id = " + std::to_string(playerId) +
          " AND skill_id = " + std::to_string(entry.skillId) + " AND buff_type = 'SHIELD'");
      SkillBuffSyncPayload sync;
      sync.action = 1;
      sync.targetPlayerId = playerId;
      sync.buffId = entry.buffId;
      sync.skillId = entry.skillId;
      sync.buffType = static_cast<uint8_t>(Combat::BuffType::SHIELD);
      enrichSkillBuffSyncPayload(sync);
      broadcastSkillBuffSync(sync);
    } else {
      enqueueDbWrite(
          "UPDATE active_buffs SET value_snapshot = " + std::to_string(entry.valueFlat) +
          " WHERE target_player_id = " + std::to_string(playerId) +
          " AND skill_id = " + std::to_string(entry.skillId) + " AND buff_type = 'SHIELD'");
      SkillBuffSyncPayload sync;
      sync.action = 0;
      sync.targetPlayerId = playerId;
      sync.buffId = entry.buffId;
      sync.skillId = entry.skillId;
      sync.buffType = static_cast<uint8_t>(Combat::BuffType::SHIELD);
      sync.stacks = entry.stacks;
      sync.valueFlat = entry.valueFlat;
      sync.valuePercent = entry.valuePercent;
      sync.expiresAtMs = entry.expiresAtMs;
      sync.durationMs = entry.durationMs;
      sync.skillName = entry.skillName;
      sync.iconPath = entry.iconPath;
      sync.effectType = "SHIELD";
      enrichSkillBuffSyncPayload(sync);
      broadcastSkillBuffSync(sync);
    }
  }
}

void CombatCoreEngine::applySkillEffects(uint32_t sourcePlayerId, uint8_t targetType,
                                         uint32_t targetId, const Combat::SkillData& skill,
                                         const Combat::CharacterState& attacker, bool haveAttacker,
                                         int32_t appliedDamage) {
  if (skill.effects.empty()) return;

  // Alvo efetivo por efeito. Fonte NPC: o próprio processNpcSkillCast já trata os
  // efeitos no NPC (SELF); aqui só chega o que vai para o player atingido.
  auto effectTargetOf = [&](const Combat::SkillEffect& effect) {
    if (g_npcSourceEffects && effect.targetOverride == 0) return skill.target;
    return Combat::resolveEffectTarget(skill, effect);
  };

  const bool requiresDispatch =
      !g_effectDispatchChild &&
      (skill.effects.size() > 1 || skill.target == Combat::TargetType::PARTY ||
       skill.target == Combat::TargetType::AREA || skill.target == Combat::TargetType::AREA_ALLY ||
       (skill.target == Combat::TargetType::ALLY && skill.includeCaster) ||
       std::any_of(skill.effects.begin(), skill.effects.end(),
                   [&](const Combat::SkillEffect& effect) {
                     return effect.targetOverride != 0 || effect.includeCaster != -1 ||
                            effectTargetOf(effect) != skill.target;
                   }));
  if (requiresDispatch) {
    for (const auto& originalEffect : skill.effects) {
      const Combat::TargetType effectiveTarget = effectTargetOf(originalEffect);
      // Efeito redirecionado sem override (ex.: buff de golpe hostil indo para o caster).
      const bool autoRouted =
          originalEffect.targetOverride == 0 && effectiveTarget != skill.target;
      // include_caster só decide ALLY (aliado + caster). PARTY/AREA_ALLY sempre incluem
      // o caster: ele é membro do próprio grupo (solo = só ele).
      const bool includeCaster =
          originalEffect.includeCaster >= 0 ? originalEffect.includeCaster != 0
                                            : skill.includeCaster;
      std::vector<std::pair<uint8_t, uint32_t>> targets;
      auto pushPlayer = [&](uint32_t id) {
        if (id > 0) targets.emplace_back(static_cast<uint8_t>(CombatTargetType::Player), id);
      };

      if (effectiveTarget == Combat::TargetType::SELF) {
        pushPlayer(sourcePlayerId);
      } else if (effectiveTarget == Combat::TargetType::ALLY) {
        // Sem player como alvo (nada selecionado ou NPC): o caster recebe (self-cast).
        const uint32_t primary =
            (targetType == static_cast<uint8_t>(CombatTargetType::Player) && targetId > 0)
                ? targetId
                : sourcePlayerId;
        pushPlayer(primary);
        if (includeCaster && primary != sourcePlayerId) pushPlayer(sourcePlayerId);
      } else if (effectiveTarget == Combat::TargetType::PARTY ||
                 effectiveTarget == Combat::TargetType::AREA_ALLY) {
        std::vector<uint32_t> members = resolveFriendlyGroup(sourcePlayerId);
        if (std::find(members.begin(), members.end(), sourcePlayerId) == members.end()) {
          members.push_back(sourcePlayerId);
        }
        // AREA_ALLY sempre mede o raio; PARTY só quando a skill tem area_radius (0 = grupo todo).
        const bool useRadius =
            effectiveTarget == Combat::TargetType::AREA_ALLY || skill.areaRadius > 0;
        float centerX = attacker.posX, centerY = attacker.posY, centerZ = attacker.posZ;
        if (useRadius) {
          tryGetPlayerPosition(sourcePlayerId, centerX, centerY, centerZ);
        }
        const float radius = skill.areaRadius > 0 ? static_cast<float>(skill.areaRadius) : 500.f;
        for (const uint32_t memberId : members) {
          // Etapa 6: membro do grupo duelando com outra pessoa não recebe cura/buff de fora.
          if (!g_npcSourceEffects && !canAffectPlayer(sourcePlayerId, memberId, false)) continue;
          if (useRadius && memberId != sourcePlayerId) {
            float x = 0.f, y = 0.f, z = 0.f;
            if (!tryGetPlayerPosition(memberId, x, y, z) ||
                distanceSquared3D(centerX, centerY, centerZ, x, y, z) > radius * radius) {
              continue;
            }
          }
          pushPlayer(memberId);
        }
      } else if (effectiveTarget == Combat::TargetType::AREA) {
        float centerX = attacker.posX, centerY = attacker.posY, centerZ = attacker.posZ;
        if (g_hasAreaCenter) {
          centerX = g_areaCenterX;
          centerY = g_areaCenterY;
          centerZ = g_areaCenterZ;
        } else if (targetId > 0) {
          tryGetTargetPosition(targetType, targetId, centerX, centerY, centerZ);
        }
        const float radius = skill.areaRadius > 0 ? static_cast<float>(skill.areaRadius) : 500.f;
        if (g_shapeTargets) {
          targets = *g_shapeTargets;  // skill shot: forma já resolvida
        } else {
          targets = collectAreaEnemies(sourcePlayerId, centerX, centerY, centerZ, radius,
                                       kMaxAreaTargets);
        }
      } else if (targetId > 0) {
        targets.emplace_back(targetType, targetId);
      }

      std::unordered_set<uint64_t> seen;
      for (const auto& [resolvedType, resolvedId] : targets) {
        const uint64_t key = (static_cast<uint64_t>(resolvedType) << 32) | resolvedId;
        if (!seen.insert(key).second) continue;
        Combat::SkillData single = skill;
        single.effects = {originalEffect};
        // power_coef de uma skill de dano não escala a cura/buff redirecionado ao caster.
        if (autoRouted) single.powerCoef = 0;
        if ((originalEffect.targetOverride != 0 || originalEffect.includeCaster != -1 ||
             autoRouted) &&
            single.effects[0].effectType == Combat::EffectType::HEAL) {
          if (!single.effects[0].conditions.is_object()) {
            single.effects[0].conditions = nlohmann::json::object();
          }
          single.effects[0].conditions["_runtime_dispatched_heal"] = true;
        }
        single.effects[0].targetOverride = 0;
        single.effects[0].includeCaster = -1;
        single.includeCaster = false;
        single.target = resolvedId == sourcePlayerId &&
                                resolvedType == static_cast<uint8_t>(CombatTargetType::Player)
                            ? Combat::TargetType::SELF
                            : (resolvedType == static_cast<uint8_t>(CombatTargetType::Player)
                                   ? Combat::TargetType::ALLY
                                   : Combat::TargetType::ENEMY);
        EffectDispatchChildScope childScope;
        applySkillEffects(sourcePlayerId, resolvedType, resolvedId, single, attacker, haveAttacker,
                          appliedDamage);
      }
    }
    return;
  }

  const bool targetIsNpc = (targetType == static_cast<uint8_t>(CombatTargetType::Npc));
  bool targetIsPlayer = (targetType == static_cast<uint8_t>(CombatTargetType::Player));
  uint32_t effectPlayerId = targetId;
  const bool effectOnSelf = (skill.target == Combat::TargetType::SELF ||
                             skill.target == Combat::TargetType::PARTY);

  if (effectOnSelf) {
    effectPlayerId = sourcePlayerId;
    targetIsPlayer = true;
  } else if (targetIsPlayer && effectPlayerId == 0) {
    effectPlayerId = sourcePlayerId;
  }
  if (!targetIsNpc && !targetIsPlayer && effectPlayerId > 0) {
    targetIsPlayer = true;
  }
  if (!effectOnSelf && !targetIsNpc && !targetIsPlayer && effectPlayerId == 0) return;

  // Golpe fatal: o dano já matou o NPC antes dos efeitos rodarem. Efeitos no ALVO
  // (buff/debuff/DOT/CC/knockback...) eram aplicados no cadáver e iam no snapshot.
  // Efeitos no CASTER (lifesteal, manasteal, summon, reset de cooldown...) continuam.
  bool targetNpcDead = false;
  if (targetIsNpc && !effectOnSelf && npcManager_) {
    const NpcRuntimeInstance* npc = npcManager_->findInstance(targetId);
    targetNpcDead = (npc == nullptr) || npc->isDead;
  }
  // Skill hostil (ENEMY/AREA) resolvida no próprio caster (alvo 0 ou colisão de id):
  // efeitos no alvo são descartados; só os do lado do caster (lifesteal etc.) seguem.
  // Fonte NPC fica de fora: o id do NPC pode coincidir com o do player atingido.
  const bool hostileOnCaster =
      !g_npcSourceEffects && !effectOnSelf && targetIsPlayer &&
      effectPlayerId == sourcePlayerId &&
      (skill.target == Combat::TargetType::ENEMY || skill.target == Combat::TargetType::AREA);
  auto isCasterSideEffect = [](Combat::EffectType type) {
    switch (type) {
      case Combat::EffectType::LIFESTEAL:
      case Combat::EffectType::MANASTEAL:
      case Combat::EffectType::SUMMON:
      case Combat::EffectType::TELEPORT:
      case Combat::EffectType::COOLDOWN_RESET:
      case Combat::EffectType::RESOURCE_RESTORE:
        return true;
      default:
        return false;
    }
  };

  auto adjustMana = [&](uint32_t playerId, int32_t delta) {
    if (!stateLoader_ || playerId == 0 || delta == 0) return;
    Combat::CharacterState state;
    if (!stateLoader_->tryGetCachedState(playerId, state) &&
        !stateLoader_->getCachedOrWarm(playerId, state)) {
      return;
    }
    const int32_t next =
        std::clamp(state.buffedStats.currentMana + delta, 0, state.buffedStats.maxMana);
    stateLoader_->patchCachedMana(playerId, next);
    enqueueDbWrite("UPDATE players SET mana = " + std::to_string(next) +
                   " WHERE id = " + std::to_string(playerId));
    broadcastPlayerVitals(playerId, state.buffedStats.currentHealth, next);
  };

  for (const auto& eff : skill.effects) {
    if (eff.conditions.is_object() && eff.conditions.contains("trigger")) continue;
    if (targetNpcDead && !isCasterSideEffect(eff.effectType)) {
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] efeito {} da skill {} ignorado: NPC {} já morreu no golpe",
          static_cast<int>(eff.effectType), skill.skillId, targetId);
      continue;
    }
    if (hostileOnCaster && !isCasterSideEffect(eff.effectType)) {
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] efeito {} da skill hostil {} ignorado: alvo resolvido no caster {}",
          static_cast<int>(eff.effectType), skill.skillId, sourcePlayerId);
      continue;
    }
    nlohmann::json conditions =
        eff.conditions.is_object() ? eff.conditions : nlohmann::json::object();
    // A6: efeito só pelas costas / pelo flanco (ex.: sangramento do Assassin). A posição é a do
    // caster em relação ao alvo da skill, mesmo quando o efeito cai no próprio caster.
    if (eff.effectType != Combat::EffectType::DAMAGE &&
        (conditions.contains("from_behind") || conditions.contains("from_flank"))) {
      PositionBonus::ClassBonus unusedBonus;
      const PositionBonus::HitPosition pos = resolveHitPosition(
          sourcePlayerId, haveAttacker ? static_cast<uint32_t>(attacker.classId) : 0u, targetType, targetId,
          nullptr, unusedBonus);
      if (!PositionBonus::conditionMet(positionConditionValue(conditions, "from_behind"),
                                       positionConditionValue(conditions, "from_flank"), pos)) {
        continue;
      }
    }
    if (conditions.contains("caster_health_below_percent") && haveAttacker) {
      const int32_t healthPct =
          attacker.buffedStats.currentHealth * 100 /
          std::max(1, attacker.buffedStats.maxHealth);
      if (healthPct >= conditions.value("caster_health_below_percent", 101)) continue;
    }
    // Alias: target_health_below_percent == health_below_percent (vida do alvo).
    if (conditions.contains("target_health_below_percent") &&
        !conditions.contains("health_below_percent")) {
      conditions["health_below_percent"] = conditions["target_health_below_percent"];
    }
    if (conditions.contains("health_below_percent") ||
        conditions.contains("health_above_percent")) {
      Combat::CharacterState conditionTarget;
      bool conditionTargetIsPlayer = false;
      if (!buildDefenderState(targetIsNpc ? static_cast<uint8_t>(CombatTargetType::Npc)
                                          : static_cast<uint8_t>(CombatTargetType::Player),
                              targetIsNpc ? targetId : effectPlayerId, conditionTarget,
                              conditionTargetIsPlayer)) {
        continue;
      }
      const int32_t healthPct =
          conditionTarget.buffedStats.currentHealth * 100 /
          std::max(1, conditionTarget.buffedStats.maxHealth);
      if (conditions.contains("health_below_percent") &&
          healthPct >= conditions.value("health_below_percent", 101)) {
        continue;
      }
      if (conditions.contains("health_above_percent") &&
          healthPct <= conditions.value("health_above_percent", -1)) {
        continue;
      }
    }
    if (eff.effectType == Combat::EffectType::KNOCKBACK ||
        eff.effectType == Combat::EffectType::TAUNT) {
      Combat::CharacterState controlTarget;
      bool controlTargetIsPlayer = false;
      int32_t resistance = 0;
      // Cada CC com resistência/chance próprias; puxão = KNOCKBACK com valor negativo.
      const bool isPullEffect =
          eff.effectType == Combat::EffectType::KNOCKBACK && eff.valueFlat < 0;
      if (buildDefenderState(targetIsNpc ? static_cast<uint8_t>(CombatTargetType::Npc)
                                         : static_cast<uint8_t>(CombatTargetType::Player),
                             targetIsNpc ? targetId : effectPlayerId, controlTarget,
                             controlTargetIsPlayer)) {
        resistance = isPullEffect ? controlTarget.buffedStats.pullResist
                                  : ccResistFromStats(controlTarget.buffedStats, eff.effectType);
      }
      const int32_t casterChance =
          haveAttacker ? (isPullEffect ? attacker.buffedStats.pullChance
                                       : ccChanceFromStats(attacker.buffedStats, eff.effectType))
                       : 0;
      const int32_t chance = CombatEffectRuntime::finalCrowdControlChance(
          eff.chancePercent, casterChance, resistance, eff.resistPenetration);
      const int32_t roll = rollPercent();
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] CC skill={} effect={} chance={} roll={} resistance={} penetration={}",
          skill.skillId, effectTypeToWireName(eff.effectType), chance, roll, resistance,
          eff.resistPenetration);
      if (roll >= chance) continue;
      // Knockback que pegou derruba o cast em curso do alvo (opcode 122, motivo CC).
      if (eff.effectType == Combat::EffectType::KNOCKBACK && !effectOnSelf) {
        interruptCastOf(targetIsNpc, targetIsNpc ? targetId : effectPlayerId,
                        SkillCastInterruptReason::CrowdControl);
      }
    }

    // INTERRUPT: chance de cancelar o cast em curso do alvo. Chance = chance_percent
    // (ou value_percent; vazio = 100%), com interrupt_chance do caster e interrupt_resist do
    // alvo. Se interromper e duration_ms > 0, o alvo fica silenciado por esse tempo.
    if (eff.effectType == Combat::EffectType::INTERRUPT) {
      if (effectOnSelf) continue;
      const uint32_t victimId = targetIsNpc ? targetId : effectPlayerId;
      if (victimId == 0 || (!targetIsNpc && victimId == sourcePlayerId && !g_npcSourceEffects)) {
        continue;
      }
      const bool victimCasting =
          targetIsNpc ? isNpcCasting(victimId) : hasPendingPlayerCast(victimId);
      if (!victimCasting) continue;
      int32_t resist = 0;
      Combat::CharacterState victim;
      bool victimIsPlayer = false;
      if (buildDefenderState(targetIsNpc ? static_cast<uint8_t>(CombatTargetType::Npc)
                                         : static_cast<uint8_t>(CombatTargetType::Player),
                             victimId, victim, victimIsPlayer)) {
        resist = ccResistFromStats(victim.buffedStats, Combat::EffectType::INTERRUPT);
      }
      const int32_t casterChance =
          haveAttacker ? ccChanceFromStats(attacker.buffedStats, Combat::EffectType::INTERRUPT) : 0;
      Combat::SkillEffect rollEffect = eff;
      if (rollEffect.chancePercent == 0) {
        rollEffect.chancePercent = static_cast<decltype(rollEffect.chancePercent)>(
            eff.valuePercent > 0 ? std::min<int32_t>(100, eff.valuePercent) : 100);
      }
      const int32_t chance = computeCcApplyChance(rollEffect, resist, casterChance);
      const int32_t roll = rollPercent();
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] INTERRUPT skill={} alvo={} npc={} chance={} roll={} resist={}",
          skill.skillId, victimId, targetIsNpc ? 1 : 0, chance, roll, resist);
      if (roll >= chance) continue;
      if (!interruptCastOf(targetIsNpc, victimId, SkillCastInterruptReason::Interrupted)) continue;
      if (eff.durationMs > 0) {
        // Lockout: SILENCE garantido pelo duration_ms do INTERRUPT (mesmo caminho do CC).
        Combat::SkillData lockout = skill;
        lockout.target = Combat::TargetType::ENEMY;
        lockout.includeCaster = false;
        Combat::SkillEffect silence = eff;
        silence.effectType = Combat::EffectType::SILENCE;
        silence.targetStat.clear();
        silence.chancePercent = 100;
        silence.resistPenetration = 100;
        silence.targetOverride = 0;
        silence.includeCaster = -1;
        silence.conditions = nlohmann::json::object();
        lockout.effects = {silence};
        EffectDispatchChildScope childScope;
        applySkillEffects(sourcePlayerId, targetType, targetId, lockout, attacker, haveAttacker, 0);
      }
      continue;
    }

    if (eff.effectType == Combat::EffectType::HEAL) {
      if (!conditions.value("_runtime_dispatched_heal", false) || effectPlayerId == 0) continue;
      Combat::CharacterState targetState;
      if (!stateLoader_ || !stateLoader_->getCachedOrWarm(effectPlayerId, targetState)) continue;
      if (targetState.buffedStats.currentHealth >= targetState.buffedStats.maxHealth) continue;
      const int32_t baseAmount =
          eff.valueFlat > 0
              ? eff.valueFlat
              : std::max(1, targetState.buffedStats.maxHealth * eff.valuePercent / 100);
      const int32_t amount = scaleHealAmount(baseAmount, skill, attacker, haveAttacker);
      applyPlayerDamage(sourcePlayerId, effectPlayerId, amount,
                        static_cast<uint8_t>(CombatReason::Heal));
      continue;
    }

    if (eff.effectType == Combat::EffectType::CLEANSE ||
        eff.effectType == Combat::EffectType::DISPEL) {
      const bool removeDebuffs = eff.effectType == Combat::EffectType::CLEANSE;
      std::vector<SkillBuffSyncPayload> removed;
      if (targetIsNpc) {
        std::lock_guard<std::mutex> lock(npcBuffsMu_);
        npcBuffs_.erase(std::remove_if(npcBuffs_.begin(), npcBuffs_.end(),
                                       [&](const NpcBuffInstance& b) {
                                         const bool debuff =
                                             b.buffType == static_cast<uint8_t>(Combat::BuffType::DEBUFF);
                                         if (b.npcInstanceId != targetId ||
                                             debuff != removeDebuffs) {
                                           return false;
                                         }
                                         SkillBuffSyncPayload sync;
                                         sync.action = 1;
                                         sync.targetType = 1;
                                         sync.targetPlayerId = targetId;
                                         sync.buffId = b.buffId;
                                         sync.skillId = b.skillId;
                                         sync.buffType = b.buffType;
                                         removed.push_back(std::move(sync));
                                         return true;
                                       }),
                        npcBuffs_.end());
      } else if (effectPlayerId > 0) {
        std::lock_guard<std::mutex> lock(playerBuffsMu_);
        playerBuffs_.erase(std::remove_if(playerBuffs_.begin(), playerBuffs_.end(),
                                          [&](const PlayerBuffInstance& b) {
                                            const bool debuff =
                                                b.buffType == static_cast<uint8_t>(Combat::BuffType::DEBUFF);
                                            if (b.targetPlayerId != effectPlayerId ||
                                                debuff != removeDebuffs) {
                                              return false;
                                            }
                                            SkillBuffSyncPayload sync;
                                            sync.action = 1;
                                            sync.targetPlayerId = effectPlayerId;
                                            sync.buffId = b.buffId;
                                            sync.skillId = b.skillId;
                                            sync.buffType = b.buffType;
                                            removed.push_back(std::move(sync));
                                            return true;
                                          }),
                           playerBuffs_.end());
        enqueueDbWrite("DELETE FROM active_buffs WHERE target_player_id = " +
                       std::to_string(effectPlayerId) +
                       (removeDebuffs ? " AND buff_type = 'DEBUFF'"
                                      : " AND buff_type IN ('BUFF','AURA','SHIELD')"));
      }
      for (const auto& sync : removed) broadcastSkillBuffSync(sync);
      continue;
    }

    if (eff.effectType == Combat::EffectType::COOLDOWN_RESET) {
      if (skillService_ && effectPlayerId > 0) {
        const uint32_t resetSkillId = conditions.value("skill_id", 0U);
        if (resetSkillId > 0) skillService_->resetCooldown(effectPlayerId, resetSkillId);
        else skillService_->resetAllCooldowns(effectPlayerId);
      }
      continue;
    }

    if (eff.effectType == Combat::EffectType::RESOURCE_RESTORE) {
      if (effectPlayerId == 0) continue;
      Combat::CharacterState targetState;
      if (!stateLoader_ || !stateLoader_->getCachedOrWarm(effectPlayerId, targetState)) continue;
      const std::string resource = Combat::StatKeyMapping::mapTargetStatToCanonical(eff.targetStat);
      if (resource == "mana_bonus" || eff.targetStat == "mana") {
        const int32_t amount = eff.valueFlat != 0
                                   ? eff.valueFlat
                                   : targetState.buffedStats.maxMana * eff.valuePercent / 100;
        adjustMana(effectPlayerId, std::max(0, amount));
      } else {
        const int32_t amount = eff.valueFlat != 0
                                   ? eff.valueFlat
                                   : targetState.buffedStats.maxHealth * eff.valuePercent / 100;
        applyPlayerDamage(sourcePlayerId, effectPlayerId, std::max(0, amount),
                          static_cast<uint8_t>(CombatReason::Heal));
      }
      continue;
    }

    if (eff.effectType == Combat::EffectType::LIFESTEAL) {
      const int32_t amount = eff.valueFlat > 0
                                 ? eff.valueFlat
                                 : appliedDamage * std::max<int32_t>(0, eff.valuePercent) / 100;
      if (amount > 0) {
        applyPlayerDamage(sourcePlayerId, sourcePlayerId, amount,
                          static_cast<uint8_t>(CombatReason::Heal));
      }
      continue;
    }

    if (eff.effectType == Combat::EffectType::MANASTEAL) {
      const int32_t amount = eff.valueFlat > 0
                                 ? eff.valueFlat
                                 : appliedDamage * std::max<int32_t>(0, eff.valuePercent) / 100;
      if (targetIsPlayer && effectPlayerId > 0) adjustMana(effectPlayerId, -amount);
      adjustMana(sourcePlayerId, amount);
      continue;
    }

    if (eff.effectType == Combat::EffectType::EXECUTE) {
      // Abaixo do limiar de vida do alvo: dano bônus = value_percent% do dano do golpe
      // (ou value_flat). Instakill só com conditions.instakill = true.
      const int32_t threshold = std::clamp(
          conditions.value("health_below_percent", conditions.value("target_health_below_percent", 20)),
          1, 100);
      const bool instakill = conditions.value("instakill", false);
      auto executeBonus = [&](int32_t currentHealth) {
        if (instakill) return currentHealth;
        if (eff.valuePercent > 0) {
          return std::max(0, appliedDamage) * static_cast<int32_t>(eff.valuePercent) / 100;
        }
        return std::max(0, eff.valueFlat);
      };
      if (targetIsNpc && npcManager_) {
        const NpcRuntimeInstance* npc = npcManager_->findInstance(targetId);
        if (npc && npc->currentHealth > 0 &&
            npc->currentHealth * 100 <= npc->maxHealth * threshold) {
          const int32_t bonus = executeBonus(npc->currentHealth);
          if (bonus <= 0) continue;
          bool crit = false, died = false;
          const int32_t applied = npcManager_->applyDamage(targetId, -bonus, crit, &died);
          NpcCombatEventPayload event;
          event.npcId = targetId;
          event.sourcePlayerId = sourcePlayerId;
          event.delta = applied;
          event.reason = static_cast<uint8_t>(CombatReason::Skill);
          broadcastNpcCombatEvent(event);
          handleNpcDamageResult(targetId, applied, died, sourcePlayerId);
        }
      } else if (effectPlayerId > 0 && effectPlayerId != sourcePlayerId && stateLoader_) {
        Combat::CharacterState targetState;
        if (stateLoader_->getCachedOrWarm(effectPlayerId, targetState) &&
            targetState.buffedStats.currentHealth > 0 &&
            targetState.buffedStats.currentHealth * 100 <=
                targetState.buffedStats.maxHealth * threshold) {
          const int32_t bonus = executeBonus(targetState.buffedStats.currentHealth);
          if (bonus > 0) {
            applyPlayerDamage(sourcePlayerId, effectPlayerId, -bonus,
                              static_cast<uint8_t>(CombatReason::Skill));
          }
        }
      }
      continue;
    }

    if (eff.effectType == Combat::EffectType::TAUNT) {
      // E5: em mob com ai_brain, provocar põe o jogador no topo da tabela de ameaça.
      if (targetIsNpc && npcManager_) npcManager_->setAggroTarget(targetId, sourcePlayerId, 0.f, /*taunt=*/true);
      continue;
    }

    if (eff.effectType == Combat::EffectType::KNOCKBACK) {
      const float distance = static_cast<float>(std::max(1, eff.valueFlat != 0 ? std::abs(eff.valueFlat)
                                                                              : 300));
      // R4: value_flat negativo PUXA o alvo até kPullStopUu do caster (Arremesso de Corrente).
      const bool pull = eff.valueFlat < 0;
      constexpr float kPullStopUu = 150.f;
      auto displacement = [&](float length) -> float {
        if (!pull) return distance;
        return -std::min(distance, std::max(0.f, length - kPullStopUu));
      };
      float sourceX = attacker.posX, sourceY = attacker.posY, sourceZ = attacker.posZ;
      tryGetPlayerPosition(sourcePlayerId, sourceX, sourceY, sourceZ);
      // Opcode 147: duracao do deslize visual (duration_ms do efeito; 0 = 450 ms).
      ActorDisplacedPayload displaced;
      displaced.kind = static_cast<uint8_t>(pull ? ActorDisplaceKind::Pull : ActorDisplaceKind::Knockback);
      displaced.durationMs = static_cast<uint16_t>(
          eff.durationMs > 0 ? std::clamp<uint32_t>(eff.durationMs, 150, 1500) : 450);
      uint32_t displacedLayer = 0;
      if (targetIsNpc && npcManager_) {
        // 1) Lê a posição; 2) para na parede/pilar pela navmesh FORA do lock dos NPCs (o resolver trava
        // as instâncias); 3) aplica.
        bool found = false;
        npcManager_->mutateInstance(targetId, [&](NpcRuntimeInstance& npc) {
          const float dx = npc.x - sourceX;
          const float dy = npc.y - sourceY;
          const float length = std::max(1.f, std::sqrt(dx * dx + dy * dy));
          const float move = displacement(length);
          displaced.fromX = npc.x;
          displaced.fromY = npc.y;
          displaced.fromZ = npc.z;
          displaced.toX = npc.x + dx / length * move;
          displaced.toY = npc.y + dy / length * move;
          displaced.toZ = npc.z;
          displacedLayer = npc.instanceId;
          found = true;
        });
        if (found) {
          clampDisplacementToNav(displacedLayer, displaced.fromX, displaced.fromY, displaced.fromZ, displaced.toX,
                                 displaced.toY, displaced.toZ);
          npcManager_->mutateInstance(targetId, [&](NpcRuntimeInstance& npc) {
            npc.x = displaced.toX;
            npc.y = displaced.toY;
            npc.z = displaced.toZ;
            npc.nav.clear();  // caminho antigo não vale mais
            broadcastNpcState(npcManager_->toStatePayload(npc), npc.instanceId);
          });
        }
        if (std::fabs(displaced.toX - displaced.fromX) + std::fabs(displaced.toY - displaced.fromY) > 1.f) {
          displaced.targetType = static_cast<uint8_t>(CombatTargetType::Npc);
          displaced.targetId = targetId;
          broadcastActorDisplaced(displaced, displacedLayer);
        }
      } else if (effectPlayerId > 0 && movementServer_) {
        float x = 0.f, y = 0.f, z = 0.f;
        if (tryGetPlayerPosition(effectPlayerId, x, y, z)) {
          const float dx = x - sourceX;
          const float dy = y - sourceY;
          const float length = std::max(1.f, std::sqrt(dx * dx + dy * dy));
          const float move = displacement(length);
          // Varre o trajeto no cliente: o knockback para na parede (opcode 123 mode 1).
          if (std::fabs(move) > 1.f) {
            float toX = x + dx / length * move;
            float toY = y + dy / length * move;
            float toZ = z;
            // Bot não tem cliente para varrer: o servidor para na parede/pilar.
            clampPlayerDisplacement(effectPlayerId, x, y, z, toX, toY, toZ);
            // 147 antes do 123: o cliente ja sabe que o teleporte e um deslize de repulsao/puxao.
            displaced.targetType = static_cast<uint8_t>(CombatTargetType::Player);
            displaced.targetId = effectPlayerId;
            displaced.fromX = x;
            displaced.fromY = y;
            displaced.fromZ = z;
            displaced.toX = toX;
            displaced.toY = toY;
            displaced.toZ = toZ;
            broadcastActorDisplaced(displaced, 0);
            movementServer_->teleportPlayer(effectPlayerId, toX, toY, toZ, true);
          }
        }
      }
      continue;
    }

    if (eff.effectType == Combat::EffectType::TELEPORT) {
      if (effectPlayerId > 0 && movementServer_) {
        if (conditions.contains("x") || conditions.contains("y")) {
          // Destino fixo (conditions x/y/z).
          const float x = conditions.value("x", attacker.posX);
          const float y = conditions.value("y", attacker.posY);
          const float z = conditions.value("z", attacker.posZ);
          movementServer_->teleportPlayer(effectPlayerId, x, y, z);
        } else if (eff.valueFlat != 0) {
          // Blink: value_flat uu na direção em que o personagem olha (negativo = para trás).
          const auto states = movementServer_->getPlayerStates();
          const auto it = states.find(effectPlayerId);
          if (it != states.end()) {
            constexpr float kDegToRad = 3.14159265f / 180.f;
            const float yawRad = (g_castHasAimYaw ? g_castAimYawDeg : it->second.yaw) * kDegToRad;
            const float distance = static_cast<float>(std::clamp(eff.valueFlat, -3000, 3000));
            float toX = it->second.x + std::cos(yawRad) * distance;
            float toY = it->second.y + std::sin(yawRad) * distance;
            float toZ = it->second.z;
            clampPlayerDisplacement(effectPlayerId, it->second.x, it->second.y, it->second.z, toX, toY, toZ);
            movementServer_->teleportPlayer(effectPlayerId, toX, toY, toZ, /*sweepFromCurrent=*/true);
          }
        }
      }
      continue;
    }

    if (eff.effectType == Combat::EffectType::SUMMON) {
      const uint32_t instanceId = conditions.value("npc_instance_id", 0U);
      if (instanceId > 0) {
        std::vector<uint32_t> replaced;
        {
          std::lock_guard<std::mutex> lock(summonsMu_);
          activeSummons_.erase(
              std::remove_if(activeSummons_.begin(), activeSummons_.end(),
                             [&](const ActiveSummon& summon) {
                               if (summon.ownerPlayerId == sourcePlayerId &&
                                   summon.skillId == skill.skillId) {
                                 replaced.push_back(summon.instanceId);
                                 return true;
                               }
                               return false;
                             }),
              activeSummons_.end());
        }
        for (const uint32_t oldInstanceId : replaced) despawnNpcInstance(oldInstanceId, 2);
        if (spawnNpcInstance(instanceId)) {
          const uint32_t duration =
              eff.durationMs > 0 ? eff.durationMs : std::max<uint32_t>(1000, skill.durationMs);
          std::lock_guard<std::mutex> lock(summonsMu_);
          activeSummons_.push_back(
              {instanceId, sourcePlayerId, skill.skillId,
               std::chrono::steady_clock::now() + std::chrono::milliseconds(duration)});
        }
      }
      continue;
    }

    const bool isDot = (eff.effectType == Combat::EffectType::DOT);
    const bool isHot = (eff.effectType == Combat::EffectType::HOT);
    const bool isBuffStat = (eff.effectType == Combat::EffectType::BUFF_STAT);
    const bool isDebuffStat = (eff.effectType == Combat::EffectType::DEBUFF_STAT);
    const bool isShield = (eff.effectType == Combat::EffectType::SHIELD);
    const bool isPersistentUtility =
        eff.effectType == Combat::EffectType::INVULNERABLE ||
        eff.effectType == Combat::EffectType::STEALTH ||
        eff.effectType == Combat::EffectType::REFLECT;
    const bool isCcDebuff = (eff.effectType == Combat::EffectType::STUN ||
                             eff.effectType == Combat::EffectType::SILENCE ||
                             eff.effectType == Combat::EffectType::ROOT ||
                             eff.effectType == Combat::EffectType::SLOW ||
                             eff.effectType == Combat::EffectType::KNOCKDOWN);
    const bool isKnockdown = eff.effectType == Combat::EffectType::KNOCKDOWN;
    // O alvo vem exclusivamente da política da skill/override; não há roteamento
    // oculto por nome de stat.
    const bool casterResistBuff = false;

    if (isBuffStat || isDebuffStat || isShield || isCcDebuff || isPersistentUtility) {
      if (!casterResistBuff && effectPlayerId == 0) continue;
      int32_t applyChance = static_cast<int32_t>(eff.chancePercent);
      if (isCcDebuff) {
        int32_t targetResist = 0;
        int32_t casterCcChance = 0;
        if (haveAttacker) {
          casterCcChance = ccChanceFromStats(attacker.buffedStats, eff.effectType);
        }
        Combat::CharacterState defender;
        bool defenderIsPlayer = false;
        if (effectOnSelf) {
          if (haveAttacker) {
            targetResist = ccResistFromStats(attacker.buffedStats, eff.effectType);
          }
        } else if (buildDefenderState(targetIsNpc ? static_cast<uint8_t>(CombatTargetType::Npc)
                                                  : static_cast<uint8_t>(CombatTargetType::Player),
                                      targetIsNpc ? targetId : effectPlayerId, defender,
                                      defenderIsPlayer)) {
          targetResist = ccResistFromStats(defender.buffedStats, eff.effectType);
        }
        applyChance = computeCcApplyChance(eff, targetResist, casterCcChance);
      }
      if (applyChance < 100) {
        const int32_t roll = rollPercent();
        Core::Logger::getInstance().debug(
            "[CombatCoreEngine] CC skill={} effect={} chance={} roll={} target={} resistChecked=1",
            skill.skillId, effectTypeToWireName(eff.effectType), applyChance, roll,
            targetIsNpc ? targetId : effectPlayerId);
        if (roll >= applyChance) continue;
      }

      // R3: imunidade de chefe (npc_templates.cc_immune) + retorno decrescente por categoria
      // (stun / silence+interrupt / root+slow): 2º CC em 15s dura 50%; o 3º vira imunidade.
      Combat::SkillEffect drEffect;
      bool useDrEffect = false;
      if (isCcDebuff && !effectOnSelf) {
        const uint32_t ccVictim = targetIsNpc ? targetId : effectPlayerId;
        if (targetIsNpc && isNpcCcImmune(ccVictim)) {
          broadcastCcImmune(true, ccVictim, sourcePlayerId);
          continue;
        }
        const int32_t drPercent = consumeCcDiminishing(targetIsNpc, ccVictim, eff.effectType);
        if (drPercent <= 0) {
          Core::Logger::getInstance().debug(
              "[CombatCoreEngine] CC {} imune (retorno decrescente) alvo={} npc={}",
              effectTypeToWireName(eff.effectType), ccVictim, targetIsNpc ? 1 : 0);
          broadcastCcImmune(targetIsNpc, ccVictim, sourcePlayerId);
          continue;
        }
        if (drPercent < 100) {
          drEffect = eff;
          uint32_t baseDuration = eff.durationMs > 0 ? eff.durationMs
                                                     : (isKnockdown ? knockdownDefaultMs() : skill.durationMs);
          if (baseDuration == 0) baseDuration = 5000;
          drEffect.durationMs = std::max<uint32_t>(1, baseDuration * static_cast<uint32_t>(drPercent) / 100);
          useDrEffect = true;
        }
      }
      // Derrubada sem duration_ms: tempo no chão padrão das Fórmulas (não o duration da skill).
      if (isKnockdown && !useDrEffect && eff.durationMs == 0) {
        drEffect = eff;
        drEffect.durationMs = knockdownDefaultMs();
        useDrEffect = true;
      }
      const Combat::SkillEffect& appliedEff = useDrEffect ? drEffect : eff;

      // Stun/silence/derrubada que pegou cancela o cast em curso do alvo (opcode 122, motivo CC).
      if (!effectOnSelf && (eff.effectType == Combat::EffectType::STUN ||
                            eff.effectType == Combat::EffectType::SILENCE || isKnockdown)) {
        interruptCastOf(targetIsNpc, targetIsNpc ? targetId : effectPlayerId,
                        SkillCastInterruptReason::CrowdControl);
      }
      // Derrubada: estado no chão + i-frames ao levantar (bits 6/7 do 118, animação no cliente).
      if (isKnockdown && !effectOnSelf) {
        startKnockdownState(targetIsNpc, targetIsNpc ? targetId : effectPlayerId, appliedEff.durationMs);
      }

      if (!effectOnSelf && targetIsNpc && !casterResistBuff) {
        uint32_t durationMs = appliedEff.durationMs > 0 ? appliedEff.durationMs : skill.durationMs;
        if (durationMs == 0) durationMs = 5000;
        uint8_t buffTypeCode = static_cast<uint8_t>(Combat::BuffType::BUFF);
        if (isShield) {
          buffTypeCode = static_cast<uint8_t>(Combat::BuffType::SHIELD);
        } else if (isDebuffStat || isCcDebuff) {
          buffTypeCode = static_cast<uint8_t>(Combat::BuffType::DEBUFF);
        }
        const uint64_t buffId = applyNpcSkillBuff(targetId, sourcePlayerId, skill.skillId,
                                                  buffTypeCode, appliedEff, skill);
        if (buffId > 0) {
          const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                    std::chrono::system_clock::now().time_since_epoch())
                                    .count();
          SkillBuffSyncPayload sync;
          sync.action = 0;
          sync.targetType = 1;
          sync.targetPlayerId = targetId;
          sync.buffId = buffId;
          sync.skillId = skill.skillId;
          sync.buffType = buffTypeCode;
          sync.stacks = 1;
          sync.valueFlat = eff.valueFlat;
          sync.valuePercent = eff.valuePercent;
          sync.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
          sync.durationMs = durationMs;
          sync.targetStat = resolveBuffTargetStat(eff);
          sync.effectType = effectTypeToWireName(eff.effectType);
          sync.skillName = skill.skillName;
          sync.iconPath = skill.iconPath;
          enrichSkillBuffSyncPayload(sync);
          broadcastSkillBuffSync(sync);
        }
        continue;
      }

      if (!skillService_) continue;
      uint8_t buffTypeCode = static_cast<uint8_t>(Combat::BuffType::BUFF);
      if (isShield) {
        buffTypeCode = static_cast<uint8_t>(Combat::BuffType::SHIELD);
      } else if (isDebuffStat || isCcDebuff) {
        buffTypeCode = static_cast<uint8_t>(Combat::BuffType::DEBUFF);
      }
      const uint32_t buffPlayerId = casterResistBuff ? sourcePlayerId : effectPlayerId;
      if (buffPlayerId == 0) continue;
      // Alvo já morto (ex.: golpe que mata e atordoa): não aplica CC/buff, senão o fim
      // do CC no cliente devolve o movimento ao pawn morto.
      if (buffPlayerId == effectPlayerId && stateLoader_) {
        Combat::CharacterState deadCheck;
        if (stateLoader_->tryGetCachedState(buffPlayerId, deadCheck) &&
            deadCheck.buffedStats.currentHealth <= 0) {
          continue;
        }
      }
      const uint64_t buffId =
          applyPlayerBuffInMemory(buffPlayerId, sourcePlayerId, skill.skillId, appliedEff, skill,
                                  buffTypeCode);
      if (buffId > 0) {
        const uint32_t durationMs =
            effectiveBuffDurationMs(sourcePlayerId, appliedEff, skill, buffTypeCode);
        const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                  std::chrono::system_clock::now().time_since_epoch())
                                  .count();
        SkillBuffSyncPayload sync;
        sync.targetPlayerId = buffPlayerId;
        sync.buffId = buffId;
        sync.skillId = skill.skillId;
        sync.buffType = buffTypeCode;
        sync.stacks = 1;
        sync.valueFlat = eff.valueFlat;
        sync.valuePercent = eff.valuePercent;
        sync.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
        sync.durationMs = durationMs;
        sync.targetStat = resolveBuffTargetStat(eff);
        sync.effectType = effectTypeToWireName(eff.effectType);
        sync.skillName = skill.skillName;
        sync.iconPath = skill.iconPath;
        broadcastPlayerSkillBuffApply(sync);
        // Conjunto: controle recebido de um inimigo (fonte NPC: o id é de instância).
        if (isCcDebuff && (g_npcSourceEffects || buffPlayerId != sourcePlayerId)) {
          fireSetProcs(SetTrigger::OnCcTaken, buffPlayerId,
                       static_cast<uint8_t>(g_npcSourceEffects ? CombatTargetType::Npc
                                                               : CombatTargetType::Player),
                       sourcePlayerId);
        }
      } else {
        Core::Logger::getInstance().warn(
            "[CombatCoreEngine] applyPlayerBuffInMemory retornou 0: skill={} target={} effectType={}",
            skill.skillId, buffPlayerId, static_cast<int>(eff.effectType));
      }
      continue;
    }

    if (!isDot && !isHot) continue;

    if (!targetIsNpc && !targetIsPlayer) continue;

    // Chance de aplicar.
    if (eff.chancePercent < 100) {
      const int32_t roll = rollPercent();
      if (roll >= eff.chancePercent) continue;
    }

    // Valor de cada tick: flat tem prioridade; senao percentual do atk relevante.
    int32_t tickValue = eff.valueFlat;
    if (tickValue <= 0 && eff.valuePercent > 0) {
      int32_t base = 0;
      if (haveAttacker) {
        base = Combat::isTrueDamage(skill.damageType)
                   ? std::max(attacker.buffedStats.physicalAttack, attacker.buffedStats.magicAttack)
                   : (Combat::damageTypeUsesPhysicalAttack(skill.damageType)
                          ? attacker.buffedStats.physicalAttack
                          : attacker.buffedStats.magicAttack);
      }
      if (base <= 0) base = std::max<uint16_t>(1, skill.powerCoef);
      tickValue = std::max(1, base * eff.valuePercent / 100);
    }
    if (tickValue <= 0) tickValue = 1;

    const uint32_t interval = std::max<uint32_t>(200, eff.tickIntervalMs);
    uint32_t ticksTotal = (eff.durationMs > 0) ? (eff.durationMs / interval) : 1;
    if (ticksTotal == 0) ticksTotal = 1;
    ticksTotal = std::min<uint32_t>(255, ticksTotal);

    if (targetIsPlayer) {
      // HOT cura (positivo); DOT dano. active_dots usa tick_value positivo + dot_type.
      const char* dotType = isHot ? "HEAL" : "DAMAGE";
      insertPlayerDot(sourcePlayerId, targetId, skill.skillId, dotType, tickValue, interval, ticksTotal,
                      skill, isHot && (eff.targetStat == "mana" || eff.targetStat == "max_mana"));
    } else {  // NPC -> in-memory
      NpcDotInstance inst;
      inst.npcInstanceId = targetId;
      inst.sourcePlayerId = sourcePlayerId;
      inst.skillId = skill.skillId;
      inst.dotBuffId =
          (static_cast<uint64_t>(targetId) << 32) |
          static_cast<uint64_t>(npcDotIdSeq_.fetch_add(1, std::memory_order_relaxed));
      inst.tickValue = isHot ? tickValue : -tickValue;
      inst.restoresMana =
          isHot && (eff.targetStat == "mana" || eff.targetStat == "max_mana");
      inst.intervalMs = interval;
      inst.ticksRemaining = static_cast<uint8_t>(ticksTotal);
      inst.durationMs = interval * ticksTotal;
      const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::system_clock::now().time_since_epoch())
                                .count();
      inst.expiresAtMs = nowMs + static_cast<int64_t>(inst.durationMs);
      inst.nextTickAt = std::chrono::steady_clock::now() + std::chrono::milliseconds(interval);
      {
        std::lock_guard<std::mutex> lock(npcDotsMu_);
        npcDots_.erase(std::remove_if(npcDots_.begin(), npcDots_.end(),
                                      [&](const NpcDotInstance& existing) {
                                        return existing.npcInstanceId == targetId &&
                                               existing.skillId == skill.skillId;
                                      }),
                         npcDots_.end());
        npcDots_.push_back(inst);
      }
      SkillBuffSyncPayload sync;
      sync.action = 0;
      sync.targetType = 1;
      sync.targetPlayerId = targetId;
      sync.buffId = inst.dotBuffId;
      sync.skillId = skill.skillId;
      sync.buffType = static_cast<uint8_t>(isHot ? Combat::BuffType::HOT : Combat::BuffType::DOT);
      sync.stacks = static_cast<uint8_t>(ticksTotal);
      sync.valueFlat = tickValue;
      sync.expiresAtMs = inst.expiresAtMs;
      sync.durationMs = inst.durationMs;
      sync.skillName = skill.skillName;
      sync.iconPath = skill.iconPath;
      enrichSkillBuffSyncPayload(sync);
      broadcastSkillBuffSync(sync);
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] DOT/HOT NPC aplicado: npc={} src={} skill={} tick={} ticks={} interval={}ms",
          targetId, sourcePlayerId, skill.skillId, inst.tickValue, ticksTotal, interval);
    }
  }
}

void CombatCoreEngine::insertPlayerDot(uint32_t sourcePlayerId, uint32_t targetPlayerId,
                                       uint32_t skillId, const char* dotType, int32_t tickValue,
                                       uint32_t tickIntervalMs, uint32_t ticksTotal,
                                       const Combat::SkillData& skill, bool restoresMana) {
  if (targetPlayerId == 0 || tickValue <= 0 || ticksTotal == 0) return;

  const uint32_t interval = std::max<uint32_t>(200, tickIntervalMs);
  const uint8_t ticks = static_cast<uint8_t>(std::min<uint32_t>(255, ticksTotal));
  const uint32_t durationMs = interval * ticks;
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  const bool isHeal = (dotType && std::strcmp(dotType, "HEAL") == 0);
  const uint64_t dotBuffId =
      (static_cast<uint64_t>(targetPlayerId) << 32) |
      static_cast<uint64_t>(playerDotIdSeq_.fetch_add(1, std::memory_order_relaxed));

  PlayerDotInstance inst;
  inst.targetPlayerId = targetPlayerId;
  inst.sourcePlayerId = sourcePlayerId;
  inst.skillId = skillId;
  inst.dotBuffId = dotBuffId;
  inst.tickValue = tickValue;
  inst.isHeal = isHeal;
  inst.restoresMana = restoresMana;
  inst.intervalMs = interval;
  inst.ticksRemaining = ticks;
  inst.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
  inst.durationMs = durationMs;
  inst.nextTickAt = std::chrono::steady_clock::now() + std::chrono::milliseconds(interval);

  {
    std::lock_guard<std::mutex> lock(playerDotsMu_);
    // Substitui DOT/HOT da mesma skill no mesmo alvo (refresh).
    playerDots_.erase(std::remove_if(playerDots_.begin(), playerDots_.end(),
                                     [&](const PlayerDotInstance& existing) {
                                       return existing.targetPlayerId == targetPlayerId &&
                                              existing.skillId == skillId;
                                     }),
                      playerDots_.end());
    playerDots_.push_back(inst);
  }

  // Persistência write-behind (ZoneCombatService não faz mais poll no tick).
  const uint32_t intervalSec = std::max<uint32_t>(1, (interval + 999) / 1000);
  const uint32_t totalDurationSec = intervalSec * ticks;
  // Efeito de conjunto: só em memória (active_dots.skill_id tem FK para skills).
  if (!ItemSetRules::isProcSkillId(skillId)) enqueueDbWrite(
      "INSERT INTO active_dots ("
      "target_player_id, source_player_id, skill_id, dot_type, target_resource, tick_value, tick_interval_ms, "
      "ticks_remaining, next_tick_at, expires_at) VALUES (" +
      std::to_string(targetPlayerId) + ", " + sourcePlayerSql(sourcePlayerId) + ", " +
      std::to_string(skillId) + ", '" + (isHeal ? "HEAL" : "DAMAGE") + "', '" +
      (restoresMana ? "mana" : "health") + "', " +
      std::to_string(tickValue) + ", " + std::to_string(interval) + ", " +
      std::to_string(static_cast<unsigned>(ticks)) +
      ", DATE_ADD(NOW(3), INTERVAL " + std::to_string(static_cast<uint64_t>(interval) * 1000ULL) +
      " MICROSECOND), DATE_ADD(NOW(3), INTERVAL " + std::to_string(totalDurationSec) +
      " SECOND))");

  if (movementServer_) {
    SkillBuffSyncPayload sync;
    sync.targetPlayerId = targetPlayerId;
    sync.buffId = dotBuffId;
    sync.skillId = skillId;
    sync.buffType = static_cast<uint8_t>(isHeal ? Combat::BuffType::HOT : Combat::BuffType::DOT);
    sync.stacks = ticks;
    sync.valueFlat = tickValue;
    sync.expiresAtMs = inst.expiresAtMs;
    sync.durationMs = durationMs;
    sync.skillName = skill.skillName;
    sync.iconPath = skill.iconPath;
    sync.targetStat = restoresMana ? "mana" : "health";
    sync.effectType = isHeal ? "HOT" : "DOT";
    broadcastPlayerSkillBuffApply(sync);
  }

  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] DOT/HOT player (mem): target={} src={} skill={} type={} tick={} ticks={} id={}",
      targetPlayerId, sourcePlayerId, skillId, isHeal ? "HEAL" : "DAMAGE", tickValue,
      static_cast<unsigned>(ticks), dotBuffId);
}

void CombatCoreEngine::tickPlayerDots() {
  if (!movementServer_) return;

  std::vector<PlayerDotInstance> due;
  std::vector<PlayerDotInstance> expiredDots;
  const auto now = std::chrono::steady_clock::now();
  {
    std::lock_guard<std::mutex> lock(playerDotsMu_);
    if (playerDots_.empty()) return;
    for (auto& inst : playerDots_) {
      while (inst.ticksRemaining > 0 && inst.nextTickAt <= now) {
        due.push_back(inst);
        inst.ticksRemaining--;
        inst.nextTickAt += std::chrono::milliseconds(inst.intervalMs);
        if (inst.ticksRemaining == 0) {
          expiredDots.push_back(inst);
        }
      }
    }
    playerDots_.erase(std::remove_if(playerDots_.begin(), playerDots_.end(),
                                     [](const PlayerDotInstance& i) { return i.ticksRemaining == 0; }),
                      playerDots_.end());
  }

  for (const auto& inst : expiredDots) {
    if (inst.dotBuffId == 0) continue;
    SkillBuffSyncPayload sync;
    sync.action = 1;
    sync.targetType = 0;
    sync.targetPlayerId = inst.targetPlayerId;
    sync.buffId = inst.dotBuffId;
    sync.skillId = inst.skillId;
    sync.buffType =
        static_cast<uint8_t>(inst.isHeal ? Combat::BuffType::HOT : Combat::BuffType::DOT);
    sync.expiresAtMs = inst.expiresAtMs;
    sync.durationMs = inst.durationMs;
    enrichSkillBuffSyncPayload(sync);
    broadcastSkillBuffSync(sync);
  }

  for (const auto& inst : due) {
    if (inst.restoresMana) {
      restorePlayerMana(inst.targetPlayerId, inst.tickValue);
      continue;
    }
    const int32_t delta = inst.isHeal ? inst.tickValue : -inst.tickValue;
    applyPlayerDamage(inst.sourcePlayerId, inst.targetPlayerId, delta,
                      static_cast<uint8_t>(CombatReason::Dot), false, false);
  }
}

void CombatCoreEngine::tickNpcDots() {
  if (!npcManager_ || !movementServer_) return;

  std::vector<NpcDotInstance> due;
  std::vector<NpcDotInstance> expiredDots;
  const auto now = std::chrono::steady_clock::now();
  {
    std::lock_guard<std::mutex> lock(npcDotsMu_);
    if (npcDots_.empty()) return;
    for (auto& inst : npcDots_) {
      while (inst.ticksRemaining > 0 && inst.nextTickAt <= now) {
        due.push_back(inst);
        inst.ticksRemaining--;
        inst.nextTickAt += std::chrono::milliseconds(inst.intervalMs);
        if (inst.ticksRemaining == 0) {
          expiredDots.push_back(inst);
        }
      }
    }
    // Remove esgotados.
    npcDots_.erase(std::remove_if(npcDots_.begin(), npcDots_.end(),
                                  [](const NpcDotInstance& i) { return i.ticksRemaining == 0; }),
                   npcDots_.end());
  }

  for (const auto& inst : expiredDots) {
    if (inst.dotBuffId == 0) continue;
    SkillBuffSyncPayload sync;
    sync.action = 1;
    sync.targetType = 1;
    sync.targetPlayerId = inst.npcInstanceId;
    sync.buffId = inst.dotBuffId;
    sync.skillId = inst.skillId;
    sync.buffType = static_cast<uint8_t>(inst.tickValue >= 0 ? Combat::BuffType::HOT
                                                             : Combat::BuffType::DOT);
    sync.expiresAtMs = inst.expiresAtMs;
    sync.durationMs = inst.durationMs;
    enrichSkillBuffSyncPayload(sync);
    broadcastSkillBuffSync(sync);
  }

  for (const auto& inst : due) {
    if (inst.restoresMana) {
      npcManager_->mutateInstance(inst.npcInstanceId, [&](NpcRuntimeInstance& npc) {
        npc.currentMana = std::min(npc.maxMana, npc.currentMana + inst.tickValue);
      });
      continue;
    }
    bool dummyCrit = false;
    bool npcDied = false;
    const int32_t applied = npcManager_->applyDamage(inst.npcInstanceId, inst.tickValue, dummyCrit, &npcDied);
    if (applied != 0 || npcDied) {
      NpcCombatEventPayload evt;
      evt.npcId = inst.npcInstanceId;
      evt.sourcePlayerId = inst.sourcePlayerId;
      evt.delta = applied;
      evt.reason = static_cast<uint8_t>(CombatReason::Dot);
      evt.isCrit = 0;
      broadcastNpcCombatEvent(evt);
      handleNpcDamageResult(inst.npcInstanceId, applied, npcDied, inst.sourcePlayerId);
    }
    if (npcDied) {
      // Remove DOTs restantes deste NPC.
      std::lock_guard<std::mutex> lock(npcDotsMu_);
      npcDots_.erase(std::remove_if(npcDots_.begin(), npcDots_.end(),
                                    [&](const NpcDotInstance& i) {
                                      return i.npcInstanceId == inst.npcInstanceId;
                                    }),
                     npcDots_.end());
    }
  }
}

uint64_t CombatCoreEngine::applyNpcSkillBuff(uint32_t npcInstanceId, uint32_t sourcePlayerId,
                                             uint32_t skillId, uint8_t buffType,
                                             const Combat::SkillEffect& eff,
                                             const Combat::SkillData& skill) {
  if (npcInstanceId == 0) return 0;

  uint32_t durationMs = eff.durationMs > 0 ? eff.durationMs : skill.durationMs;
  if (durationMs == 0) durationMs = 5000;

  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  const uint64_t buffId =
      (static_cast<uint64_t>(npcInstanceId) << 32) |
      static_cast<uint64_t>(npcBuffIdSeq_.fetch_add(1, std::memory_order_relaxed));

  NpcBuffInstance inst;
  inst.npcInstanceId = npcInstanceId;
  inst.buffId = buffId;
  inst.sourcePlayerId = sourcePlayerId;
  inst.skillId = skillId;
  inst.effectOrder = eff.effectOrder;
  inst.buffType = buffType;
  inst.stacks = 1;
  inst.valueFlat = eff.valueFlat;
  inst.valuePercent = eff.valuePercent;
  inst.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
  inst.durationMs = durationMs;
  inst.targetStat = resolveBuffTargetStat(eff);
  inst.skillName = skill.skillName;
  inst.iconPath = skill.iconPath;
  inst.effectTypeStr = effectTypeToWireName(eff.effectType);

  std::vector<NpcBuffInstance> replaced;
  {
    std::lock_guard<std::mutex> lock(npcBuffsMu_);
    for (const auto& existing : npcBuffs_) {
      if (existing.npcInstanceId == npcInstanceId && existing.skillId == skillId &&
          existing.effectOrder == eff.effectOrder &&
          existing.buffType == buffType && existing.targetStat == inst.targetStat) {
        replaced.push_back(existing);
      }
    }
    npcBuffs_.erase(std::remove_if(npcBuffs_.begin(), npcBuffs_.end(),
                                   [&](const NpcBuffInstance& existing) {
                                     return existing.npcInstanceId == npcInstanceId &&
                                            existing.skillId == skillId &&
                                            existing.effectOrder == eff.effectOrder &&
                                            existing.buffType == buffType &&
                                            existing.targetStat == inst.targetStat;
                                   }),
                    npcBuffs_.end());
    npcBuffs_.push_back(inst);
  }

  for (const auto& old : replaced) {
    SkillBuffSyncPayload sync;
    sync.action = 1;
    sync.targetType = 1;
    sync.targetPlayerId = old.npcInstanceId;
    sync.buffId = old.buffId;
    sync.skillId = old.skillId;
    sync.buffType = old.buffType;
    sync.stacks = old.stacks;
    sync.valueFlat = old.valueFlat;
    sync.valuePercent = old.valuePercent;
    sync.expiresAtMs = old.expiresAtMs;
    sync.durationMs = old.durationMs;
    sync.targetStat = old.targetStat;
    sync.skillName = old.skillName;
    sync.iconPath = old.iconPath;
    sync.effectType = old.effectTypeStr;
    enrichSkillBuffSyncPayload(sync);
    broadcastSkillBuffSync(sync);
  }

  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] buff NPC aplicado: npc={} src={} skill={} buffType={} duration={}ms",
      npcInstanceId, sourcePlayerId, skillId, static_cast<int>(buffType), durationMs);
  return buffId;
}

void CombatCoreEngine::tickNpcBuffExpirations() {
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

  std::vector<NpcBuffInstance> expired;
  {
    std::lock_guard<std::mutex> lock(npcBuffsMu_);
    for (const auto& inst : npcBuffs_) {
      if (inst.expiresAtMs > 0 && inst.expiresAtMs <= nowMs) {
        expired.push_back(inst);
      }
    }
    npcBuffs_.erase(std::remove_if(npcBuffs_.begin(), npcBuffs_.end(),
                                   [&](const NpcBuffInstance& inst) {
                                     return inst.expiresAtMs > 0 && inst.expiresAtMs <= nowMs;
                                   }),
                    npcBuffs_.end());
  }

  for (const auto& inst : expired) {
    SkillBuffSyncPayload sync;
    sync.action = 1;
    sync.targetType = 1;
    sync.targetPlayerId = inst.npcInstanceId;
    sync.buffId = inst.buffId;
    sync.skillId = inst.skillId;
    sync.buffType = inst.buffType;
    sync.stacks = inst.stacks;
    sync.valueFlat = inst.valueFlat;
    sync.valuePercent = inst.valuePercent;
    sync.expiresAtMs = inst.expiresAtMs;
    sync.durationMs = inst.durationMs;
    sync.targetStat = inst.targetStat;
    sync.skillName = inst.skillName;
    sync.iconPath = inst.iconPath;
    sync.effectType = inst.effectTypeStr;
    enrichSkillBuffSyncPayload(sync);
    broadcastSkillBuffSync(sync);
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] buff NPC expirado npc={} buff_id={} skill={}", inst.npcInstanceId,
        inst.buffId, inst.skillId);
  }
}

bool CombatCoreEngine::reloadCombatFormulas() {
  Combat::CombatFormulaSettings s;
  bool ok = false;
  if (db_ && db_->isConnected() && !db_->executeQuery("SHOW TABLES LIKE 'combat_formula_settings'").empty()) {
    const auto rows = db_->executeQuery(
        "SELECT crit_base_pct, crit_bonus_max_pct, crit_k, crit_resist_k, crit_cap_pct, double_max_pct, double_k, "
        "double_resist_k, double_damage_pct, hit_base_pct, hit_accuracy_bonus_pct, hit_accuracy_k, "
        "hit_dodge_max_pct, hit_dodge_k, hit_min_pct, hit_max_pct, defense_k_base, defense_k_per_level, "
        "defense_cap_pct, attribute_scaling_k, damage_variance_pct FROM combat_formula_settings WHERE id = 1");
    if (!rows.empty() && rows[0].size() >= 21) {
      const auto& r = rows[0];
      auto f = [&r](size_t i, double def) {
        try {
          return r[i].empty() ? def : std::stod(r[i]);
        } catch (...) {
          return def;
        }
      };
      s.critBasePct = f(0, s.critBasePct);
      s.critBonusMaxPct = f(1, s.critBonusMaxPct);
      s.critK = f(2, s.critK);
      s.critResistK = f(3, s.critResistK);
      s.critCapPct = f(4, s.critCapPct);
      s.doubleMaxPct = f(5, s.doubleMaxPct);
      s.doubleK = f(6, s.doubleK);
      s.doubleResistK = f(7, s.doubleResistK);
      s.doubleDamagePct = static_cast<int32_t>(f(8, s.doubleDamagePct));
      s.hitBasePct = f(9, s.hitBasePct);
      s.hitAccuracyBonusPct = f(10, s.hitAccuracyBonusPct);
      s.hitAccuracyK = f(11, s.hitAccuracyK);
      s.hitDodgeMaxPct = f(12, s.hitDodgeMaxPct);
      s.hitDodgeK = f(13, s.hitDodgeK);
      s.hitMinPct = f(14, s.hitMinPct);
      s.hitMaxPct = f(15, s.hitMaxPct);
      s.defenseKBase = f(16, s.defenseKBase);
      s.defenseKPerLevel = f(17, s.defenseKPerLevel);
      s.defenseCapPct = f(18, s.defenseCapPct);
      s.attributeScalingK = f(19, s.attributeScalingK);
      s.damageVariancePct = f(20, s.damageVariancePct);
      ok = true;
    }
  } else {
    Core::Logger::getInstance().warn(
        "[CombatCoreEngine] combat_formula_settings ausente: rode www/umbra_api/scripts/add_combat_formula_settings.sql "
        "(usando padrões)");
  }
  Combat::CombatFormulas::setSettings(s);
  loadDashTuning();
  loadFeelTuning();
  loadActionVitalsTuning();
  loadPositionBonus();
  loadClassFury();
  loadPoiseTuning();
  const auto applied = Combat::CombatFormulas::settings();
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] fórmulas de combate: crit {}+{}%/K{} resistK{} teto {}% | duplo {}%/K{} +{}% | "
      "DEF K {}+{}/nível teto {}% | atributo K{} | variação ±{}% | PvP x{}",
      applied.critBasePct, applied.critBonusMaxPct, applied.critK, applied.critResistK, applied.critCapPct,
      applied.doubleMaxPct, applied.doubleK, applied.doubleDamagePct, applied.defenseKBase,
      applied.defenseKPerLevel, applied.defenseCapPct, applied.attributeScalingK, applied.damageVariancePct,
      applied.pvpDamageMult);
  return ok;
}

bool CombatCoreEngine::reloadItemSets() {
  if (!itemSets_ || !itemSets_->reload()) return false;
  if (movementServer_) {
    for (const auto& entry : movementServer_->getPlayerStates()) enqueueStatsReload(entry.first);
  }
  return true;
}

bool CombatCoreEngine::canAffectPlayer(uint32_t sourcePlayerId, uint32_t targetPlayerId, bool hostile) const {
  if (sourcePlayerId == 0 || targetPlayerId == 0 || sourcePlayerId == targetPlayerId) return true;
  // Arena (etapa B): dentro de partida valem só os times (e a fase); fora dela segue o duelo.
  if (arenaService_) {
    const ArenaRelation rel = arenaService_->relation(sourcePlayerId, targetPlayerId);
    if (rel != ArenaRelation::None) return ArenaRules::canAffect(rel, hostile);
  }
  if (!duelService_) return true;  // sem serviço (sem DB): comportamento antigo
  // Futuro: facção (mesma facção só em duelo) e safezones entram aqui.
  return DuelRules::canAffect(duelService_->relation(sourcePlayerId, targetPlayerId), hostile,
                              duelService_->openWorldPvp());
}

std::vector<uint32_t> CombatCoreEngine::resolveFriendlyGroup(uint32_t sourcePlayerId) const {
  if (sourcePlayerId == 0) return {};
  // Arena: o time da partida (o grupo da arena só existe no cliente; o do banco é o de fora).
  if (arenaService_) {
    std::vector<uint32_t> team = arenaService_->teammatesOf(sourcePlayerId);
    if (!team.empty()) return team;
  }
  if (!resolvePartyMembers_) return {};
  const int64_t now = Core::steadyNowMs();
  {
    std::lock_guard<std::mutex> lock(friendlyGroupCacheMu_);
    auto it = friendlyGroupCache_.find(sourcePlayerId);
    if (it != friendlyGroupCache_.end() && now - it->second.atMs < kFriendlyGroupCacheMs) {
      return it->second.members;
    }
  }
  std::vector<uint32_t> members = resolvePartyMembers_(sourcePlayerId);
  std::lock_guard<std::mutex> lock(friendlyGroupCacheMu_);
  if (friendlyGroupCache_.size() > 4096) friendlyGroupCache_.clear();
  friendlyGroupCache_[sourcePlayerId] = FriendlyGroupCacheEntry{now, members};
  return members;
}

void CombatCoreEngine::enqueueDuelCleanup(uint32_t playerA, uint32_t playerB, bool restore, int32_t hpA,
                                          int32_t mpA, int32_t hpB, int32_t mpB) {
  auto isPair = [playerA, playerB](uint32_t target, uint32_t source) {
    return (target == playerA && source == playerB) || (target == playerB && source == playerA);
  };
  // DOTs de um no outro saem JÁ (o tick de DOT não espera o worker): o perdedor com 1 de HP não morre
  // por um tick que chegue entre o golpe final e a limpeza.
  std::vector<SkillBuffSyncPayload> removed;
  {
    std::lock_guard<std::mutex> lock(playerDotsMu_);
    playerDots_.erase(std::remove_if(playerDots_.begin(), playerDots_.end(),
                                     [&](const PlayerDotInstance& d) {
                                       if (d.isHeal || !isPair(d.targetPlayerId, d.sourcePlayerId)) return false;
                                       if (d.dotBuffId != 0) {
                                         SkillBuffSyncPayload sync;
                                         sync.action = 1;
                                         sync.targetPlayerId = d.targetPlayerId;
                                         sync.buffId = d.dotBuffId;
                                         sync.skillId = d.skillId;
                                         sync.buffType = static_cast<uint8_t>(Combat::BuffType::DOT);
                                         removed.push_back(std::move(sync));
                                       }
                                       return true;
                                     }),
                      playerDots_.end());
  }
  enqueueWorldOp([this, playerA, playerB, restore, isPair, removed, hpA, mpA, hpB, mpB]() mutable {
    // Debuffs de um no outro: expiram já; tickBuffExpirations apaga do DB e avisa os clientes.
    {
      std::lock_guard<std::mutex> lock(playerBuffsMu_);
      for (auto& b : playerBuffs_) {
        if (b.buffType == static_cast<uint8_t>(Combat::BuffType::DEBUFF) && isPair(b.targetPlayerId, b.sourcePlayerId)) {
          b.expiresAtMs = 1;
        }
      }
    }
    for (auto& sync : removed) {
      enrichSkillBuffSyncPayload(sync);
      broadcastSkillBuffSync(sync);
    }
    tickBuffExpirations();
    for (uint32_t pid : {playerA, playerB}) {
      broadcastCombatControlState(0, pid);
      if (!restore || !stateLoader_) continue;
      Combat::CharacterState st;
      if (!stateLoader_->tryGetCachedState(pid, st) || st.buffedStats.currentHealth <= 0) continue;
      const int32_t snapHp = pid == playerA ? hpA : hpB;
      const int32_t snapMp = pid == playerA ? mpA : mpB;
      if (snapHp > 0) {
        const int32_t missingHp = std::min(st.buffedStats.maxHealth, snapHp) - st.buffedStats.currentHealth;
        if (missingHp > 0) applyPlayerDamage(pid, pid, missingHp, static_cast<uint8_t>(CombatReason::Heal));
      }
      if (snapMp > 0) {
        const int32_t missingMp = std::min(st.buffedStats.maxMana, snapMp) - st.buffedStats.currentMana;
        if (missingMp > 0) restorePlayerMana(pid, missingMp);
      }
    }
  });
}

void CombatCoreEngine::enqueueArenaReset(std::vector<uint32_t> playerIds, bool resetCooldowns) {
  if (playerIds.empty()) return;
  enqueueWorldOp([this, ids = std::move(playerIds), resetCooldowns]() { processArenaReset(ids, resetCooldowns); });
}

void CombatCoreEngine::processArenaReset(const std::vector<uint32_t>& playerIds, bool resetCooldowns) {
  const std::unordered_set<uint32_t> set(playerIds.begin(), playerIds.end());
  // DOTs e HOTs nos jogadores (de qualquer fonte) saem já.
  std::vector<SkillBuffSyncPayload> removed;
  {
    std::lock_guard<std::mutex> lock(playerDotsMu_);
    playerDots_.erase(std::remove_if(playerDots_.begin(), playerDots_.end(),
                                     [&](const PlayerDotInstance& d) {
                                       if (set.count(d.targetPlayerId) == 0) return false;
                                       if (d.dotBuffId != 0) {
                                         SkillBuffSyncPayload sync;
                                         sync.action = 1;
                                         sync.targetPlayerId = d.targetPlayerId;
                                         sync.buffId = d.dotBuffId;
                                         sync.skillId = d.skillId;
                                         sync.buffType = static_cast<uint8_t>(d.isHeal ? Combat::BuffType::HOT
                                                                                       : Combat::BuffType::DOT);
                                         removed.push_back(std::move(sync));
                                       }
                                       return true;
                                     }),
                      playerDots_.end());
  }
  for (auto& sync : removed) {
    enrichSkillBuffSyncPayload(sync);
    broadcastSkillBuffSync(sync);
  }
  // Buffs e debuffs: expiram já; tickBuffExpirations apaga do banco e avisa os clientes.
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    for (auto& b : playerBuffs_) {
      if (set.count(b.targetPlayerId) > 0) b.expiresAtMs = 1;
    }
  }
  tickBuffExpirations();

  for (uint32_t pid : playerIds) {
    interruptPlayerCast(pid, SkillCastInterruptReason::Interrupted);
    if (resetCooldowns && skillService_) skillService_->resetAllCooldowns(pid);
    if (resetCooldowns && itemSets_) itemSets_->clearCooldowns(pid);
    int32_t maxHp = 0, maxMp = 0;
    if (stateLoader_) {
      Combat::CharacterState st;
      if (stateLoader_->tryGetCachedState(pid, st) || stateLoader_->loadPlayerState(pid, st)) {
        maxHp = std::max(1, st.buffedStats.maxHealth);
        maxMp = std::max(1, st.buffedStats.maxMana);
      }
    }
    if (maxHp <= 0) continue;
    stateLoader_->patchCachedHealth(pid, maxHp);
    stateLoader_->patchCachedMana(pid, maxMp);
    enqueueDbWrite("UPDATE players SET health = " + std::to_string(maxHp) + ", mana = " + std::to_string(maxMp) +
                   ", is_dead = 0 WHERE id = " + std::to_string(pid));
    if (movementServer_) movementServer_->serverRespawnPlayer(pid, maxHp, maxHp, maxMp, maxMp);
    broadcastCombatControlState(0, pid);
  }
}

void CombatCoreEngine::enqueueArenaSpawnProtection(std::vector<uint32_t> playerIds, uint32_t durationMs) {
  if (playerIds.empty() || durationMs == 0) return;
  enqueueWorldOp([this, ids = std::move(playerIds), durationMs]() {
    const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::system_clock::now().time_since_epoch())
                              .count();
    for (uint32_t pid : ids) {
      if (pid == 0) continue;
      uint64_t buffId = 0;
      {
        std::lock_guard<std::mutex> lock(playerBuffsMu_);
        for (auto& b : playerBuffs_) {
          if (b.targetPlayerId == pid && b.targetStat == kArenaSpawnProtectTag) {
            b.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
            b.durationMs = durationMs;
            buffId = b.buffId;
            break;
          }
        }
        if (buffId == 0) {
          // Só em memória (sem active_buffs): não sobrevive a relog, e a partida não precisa disso.
          PlayerBuffInstance inst;
          inst.targetPlayerId = pid;
          inst.sourcePlayerId = 0;
          inst.skillId = 0;
          inst.buffId = (static_cast<uint64_t>(pid) << 32) |
                        static_cast<uint64_t>(playerBuffIdSeq_.fetch_add(1, std::memory_order_relaxed));
          inst.buffType = static_cast<uint8_t>(Combat::BuffType::BUFF);
          inst.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
          inst.durationMs = durationMs;
          inst.targetStat = kArenaSpawnProtectTag;
          inst.skillName = "Proteção de renascimento";
          inst.effectTypeStr = "INVULNERABLE";
          buffId = inst.buffId;
          playerBuffs_.push_back(std::move(inst));
        }
        arenaSpawnProtected_.insert(pid);
      }
      SkillBuffSyncPayload sync;
      sync.targetPlayerId = pid;
      sync.buffId = buffId;
      sync.skillId = 0;
      sync.buffType = static_cast<uint8_t>(Combat::BuffType::BUFF);
      sync.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
      sync.durationMs = durationMs;
      sync.targetStat = kArenaSpawnProtectTag;
      sync.effectType = "INVULNERABLE";
      sync.skillName = "Proteção de renascimento";
      broadcastPlayerSkillBuffApply(sync);  // também manda o 118 com o bit de invulnerável
    }
  });
}

void CombatCoreEngine::endArenaSpawnProtection(uint32_t playerId) {
  if (playerId == 0) return;
  {
    std::lock_guard<std::mutex> lock(playerBuffsMu_);
    if (arenaSpawnProtected_.erase(playerId) == 0) return;
    for (auto& b : playerBuffs_) {
      if (b.targetPlayerId == playerId && b.targetStat == kArenaSpawnProtectTag) b.expiresAtMs = 1;
    }
  }
  tickBuffExpirations();  // remove, avisa os clientes (SkillBuffSync + 118)
}

void CombatCoreEngine::clearNpcHostileEffects(uint32_t npcInstanceId) {
  if (npcInstanceId == 0) return;
  std::vector<SkillBuffSyncPayload> removed;
  {
    std::lock_guard<std::mutex> lock(npcDotsMu_);
    npcDots_.erase(std::remove_if(npcDots_.begin(), npcDots_.end(),
                                  [&](const NpcDotInstance& i) {
                                    if (i.npcInstanceId != npcInstanceId) return false;
                                    if (i.dotBuffId != 0) {
                                      SkillBuffSyncPayload sync;
                                      sync.action = 1;
                                      sync.targetType = 1;
                                      sync.targetPlayerId = npcInstanceId;
                                      sync.buffId = i.dotBuffId;
                                      sync.skillId = i.skillId;
                                      sync.buffType = static_cast<uint8_t>(
                                          i.tickValue >= 0 ? Combat::BuffType::HOT : Combat::BuffType::DOT);
                                      removed.push_back(std::move(sync));
                                    }
                                    return true;
                                  }),
                   npcDots_.end());
  }
  {
    std::lock_guard<std::mutex> lock(npcBuffsMu_);
    npcBuffs_.erase(std::remove_if(npcBuffs_.begin(), npcBuffs_.end(),
                                   [&](const NpcBuffInstance& b) {
                                     if (b.npcInstanceId != npcInstanceId ||
                                         b.buffType != static_cast<uint8_t>(Combat::BuffType::DEBUFF)) {
                                       return false;
                                     }
                                     SkillBuffSyncPayload sync;
                                     sync.action = 1;
                                     sync.targetType = 1;
                                     sync.targetPlayerId = npcInstanceId;
                                     sync.buffId = b.buffId;
                                     sync.skillId = b.skillId;
                                     sync.buffType = b.buffType;
                                     removed.push_back(std::move(sync));
                                     return true;
                                   }),
                    npcBuffs_.end());
  }
  for (auto& sync : removed) {
    enrichSkillBuffSyncPayload(sync);
    broadcastSkillBuffSync(sync);
  }
  if (!removed.empty()) {
    broadcastCombatControlState(1, npcInstanceId);  // CC removido: NPC volta a agir
    Core::Logger::getInstance().info("[CombatCoreEngine] NPC {}: {} efeito(s) hostil(is) removido(s) no reset",
                                     npcInstanceId, removed.size());
  }
}

void CombatCoreEngine::tickSummonExpirations() {
  const auto now = std::chrono::steady_clock::now();
  std::vector<uint32_t> expired;
  {
    std::lock_guard<std::mutex> lock(summonsMu_);
    activeSummons_.erase(
        std::remove_if(activeSummons_.begin(), activeSummons_.end(),
                       [&](const ActiveSummon& summon) {
                         if (summon.expiresAt <= now) {
                           expired.push_back(summon.instanceId);
                           return true;
                         }
                         return false;
                       }),
        activeSummons_.end());
  }
  for (const uint32_t instanceId : expired) {
    despawnNpcInstance(instanceId, 2);
  }
}

bool CombatCoreEngine::reloadSkills() {
  if (!skillService_) return false;
  const bool ok = skillService_->reloadSkills();
  if (ok) {
    preloadSkillAnimPaths();
    loadBasicAttacks();
    loadPositionBonus();
    loadClassFury();
    loadPoiseTuning();
    Core::Logger::getInstance().info("[CombatCoreEngine] skills recarregadas do DB");
  }
  return ok;
}

bool CombatCoreEngine::spawnNpcInstance(uint32_t npcInstanceId) {
  if (!npcManager_ || npcInstanceId == 0) return false;
  if (!npcManager_->loadInstanceById(npcInstanceId)) {
    if (!npcManager_->findInstance(npcInstanceId)) return false;
  }
  if (const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId)) {
    if (inst->isDead) {
      Core::Logger::getInstance().warn("[CombatCoreEngine] spawn bloqueado: NPC {} está morto (aguardando respawn)",
                                       npcInstanceId);
      return false;
    }
    broadcastNpcSpawnToAll(*inst);
    Core::Logger::getInstance().info("[CombatCoreEngine] hot spawn NPC instance {} broadcast", npcInstanceId);
    return true;
  }
  return false;
}

bool CombatCoreEngine::despawnNpcInstance(uint32_t npcInstanceId, uint8_t reason) {
  if (!npcManager_ || npcInstanceId == 0) return false;
  if (!npcManager_->findInstance(npcInstanceId)) return false;
  broadcastNpcDespawnToAll(npcInstanceId, reason);
  return npcManager_->removeInstance(npcInstanceId);
}

bool CombatCoreEngine::moveNpcInstance(uint32_t npcInstanceId, float x, float y, float z, float yaw) {
  if (!npcManager_ || npcInstanceId == 0) return false;

  if (!npcManager_->findInstance(npcInstanceId)) {
    if (!npcManager_->loadInstanceById(npcInstanceId)) {
      return false;
    }
  }

  if (!npcManager_->setInstanceTransform(npcInstanceId, x, y, z, yaw, true, true)) {
    return false;
  }

  if (const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId)) {
    if (inst->isDead) {
      Core::Logger::getInstance().warn("[CombatCoreEngine] move: NPC {} está morto — posição atualizada, sem broadcast spawn",
                                       npcInstanceId);
      return true;
    }
    broadcastNpcSpawnToAll(*inst);
    Core::Logger::getInstance().info("[CombatCoreEngine] move NPC {} -> ({:.1f},{:.1f},{:.1f}) yaw={:.1f}",
                                     npcInstanceId, x, y, z, yaw);
    return true;
  }
  return false;
}

size_t CombatCoreEngine::reloadMissingInstancesFromDatabase() {
  if (!npcManager_) return 0;
  const size_t before = npcManager_->getAllInstances().size();
  npcManager_->reloadMissingInstancesFromDatabase();
  const auto& all = npcManager_->getAllInstances();
  for (size_t i = before; i < all.size(); ++i) {
    broadcastNpcSpawnToAll(all[i]);
  }
  return all.size() - before;
}

size_t CombatCoreEngine::reloadAllNpcInstancesFromDatabase() {
  if (!npcManager_) return 0;

  std::vector<uint32_t> oldIds;
  oldIds.reserve(npcManager_->getAllInstances().size());
  for (const auto& inst : npcManager_->getAllInstances()) {
    oldIds.push_back(inst.npcInstanceId);
  }
  for (uint32_t id : oldIds) {
    broadcastNpcDespawnToAll(id, 0);
  }

  if (!npcManager_->reloadFromDatabase()) {
    return 0;
  }

  size_t spawned = 0;
  for (const auto& inst : npcManager_->getAllInstances()) {
    if (inst.isDead) continue;
    broadcastNpcSpawnToAll(inst);
    ++spawned;
  }
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] reloadAllNpcInstances: despawned={} spawned_alive={}", oldIds.size(),
      spawned);
  return spawned;
}

void CombatCoreEngine::broadcastNpcSpawnToAll(const NpcRuntimeInstance& inst, bool freshSpawn) {
  if (!movementServer_ || !npcManager_) return;
  NpcSpawnPayload p = npcManager_->toSpawnPayload(inst);
  if (freshSpawn) p.npcRoleFlags |= kNpcRoleFreshSpawn;
  movementServer_->broadcastToLayer(inst.instanceId, encodeNpcSpawnNotify(p));
}

void CombatCoreEngine::broadcastNpcDespawnToAll(uint32_t npcInstanceId, uint8_t reason) {
  if (!movementServer_) return;
  NpcDespawnPayload p;
  p.npcId = npcInstanceId;
  p.reason = reason;
  const uint32_t layer = npcManager_ ? npcManager_->layerOf(npcInstanceId) : 0;
  movementServer_->broadcastToLayer(layer, encodeNpcDespawnNotify(p));
}

// ===================== Instâncias (etapa 4) =====================

void CombatCoreEngine::enqueueSpawnInstanceNpcs(uint32_t instanceTemplateId, uint32_t instanceId, float originX,
                                                float originY, float originZ, float hpMult, float damageMult) {
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.worldOp = [this, instanceTemplateId, instanceId, originX, originY, originZ, hpMult, damageMult]() {
    if (!npcManager_) return;
    const auto ids = npcManager_->spawnInstanceClones(instanceTemplateId, instanceId, originX, originY, originZ,
                                                      hpMult, damageMult);
    for (uint32_t id : ids) {
      if (const NpcRuntimeInstance* inst = npcManager_->findInstance(id)) {
        broadcastNpcSpawnToAll(*inst);
      }
    }
    Core::Logger::getInstance().info("[CombatCoreEngine] instância {} (molde {}): {} NPC(s) clonados",
                                     instanceId, instanceTemplateId, ids.size());
  };
  enqueueJob(std::move(job));
}

void CombatCoreEngine::enqueueRemoveInstanceNpcs(uint32_t instanceId) {
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.worldOp = [this, instanceId]() {
    if (!npcManager_ || !movementServer_) return;
    const auto ids = npcManager_->removeInstanceClones(instanceId);
    for (uint32_t id : ids) {
      NpcDespawnPayload p;
      p.npcId = id;
      p.reason = 0;
      movementServer_->broadcastToLayer(instanceId, encodeNpcDespawnNotify(p));
    }
    Core::Logger::getInstance().info("[CombatCoreEngine] instância {} fechada: {} NPC(s) removidos", instanceId,
                                     ids.size());
  };
  enqueueJob(std::move(job));
}

void CombatCoreEngine::enqueueWorldOp(std::function<void()> op) {
  if (!op) return;
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.worldOp = std::move(op);
  enqueueJob(std::move(job));
}

void CombatCoreEngine::enqueueNpcLayerSwitch(uint32_t playerId, uint32_t oldLayer, uint32_t newLayer) {
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.worldOp = [this, playerId, oldLayer, newLayer]() {
    if (!npcManager_ || !movementServer_ || oldLayer == newLayer) return;
    const uint32_t cid = movementServer_->getClientIdForPlayer(playerId);
    if (cid == 0) return;
    size_t despawned = 0;
    size_t spawned = 0;
    for (const auto& inst : npcManager_->getAllInstances()) {
      if (inst.instanceId == oldLayer) {
        NpcDespawnPayload p;
        p.npcId = inst.npcInstanceId;
        p.reason = 0;
        movementServer_->sendBinaryToClient(cid, encodeNpcDespawnNotify(p));
        ++despawned;
      } else if (inst.instanceId == newLayer && !inst.isDead) {
        movementServer_->sendBinaryToClient(cid, encodeNpcSpawnNotify(npcManager_->toSpawnPayload(inst)));
        ++spawned;
      }
    }
    if (bossController_) bossController_->sendSnapshotToClient(cid, newLayer);  // etapa 5b: chefes em combate
    Core::Logger::getInstance().info("[CombatCoreEngine] player {} camada {}→{}: despawn={} spawn={}", playerId,
                                     oldLayer, newLayer, despawned, spawned);
  };
  enqueueJob(std::move(job));
}

size_t CombatCoreEngine::reloadInstanceMoldes() {
  return npcManager_ ? npcManager_->reloadInstanceMoldes() : 0;
}

size_t CombatCoreEngine::reloadNpcAiProfiles() {
  return npcManager_ ? npcManager_->reloadAiProfiles() : 0;
}

bool CombatCoreEngine::getNpcPortalInfo(uint32_t npcInstanceId, NpcManager::PortalInfo& out) const {
  return npcManager_ && npcManager_->getPortalInfo(npcInstanceId, out);
}

bool CombatCoreEngine::getNpcArenaMasterInfo(uint32_t npcInstanceId, NpcManager::PortalInfo& out) const {
  return npcManager_ && npcManager_->getArenaMasterInfo(npcInstanceId, out);
}

size_t CombatCoreEngine::instanceMoldeNpcCount(uint32_t instanceTemplateId) const {
  return npcManager_ ? npcManager_->moldeNpcCount(instanceTemplateId) : 0;
}

NpcManager::MoldeRoleCounts CombatCoreEngine::instanceMoldeRoleCounts(uint32_t instanceTemplateId) const {
  return npcManager_ ? npcManager_->moldeRoleCounts(instanceTemplateId) : NpcManager::MoldeRoleCounts{};
}

void CombatCoreEngine::handleNpcDamageResult(uint32_t npcInstanceId, int32_t applied, bool npcDied,
                                             uint32_t killerPlayerId) {
  if (applied == 0 && !npcDied) return;
  if (npcDied) {
    if (questProgressService_ && killerPlayerId > 0) {
      const NpcRuntimeInstance* victim = npcManager_->findInstance(npcInstanceId);
      if (victim) {
        questProgressService_->onNpcKilled(killerPlayerId, victim->npcInstanceId, victim->templateId,
                                           victim->zoneId, victim->level);
      }
    }
    if (lootService_ && killerPlayerId > 0) {
      const NpcRuntimeInstance* victim = npcManager_->findInstance(npcInstanceId);
      if (victim) {
        lootService_->onNpcKilled(killerPlayerId, victim->npcInstanceId, victim->templateId,
                                   victim->zoneId, victim->x, victim->y, victim->z);
      }
    }
    // Etapa 5: progresso da dungeon (chefes/inimigos da cópia).
    if (instanceNpcKilledHook_) {
      if (const NpcRuntimeInstance* victim = npcManager_->findInstance(npcInstanceId)) {
        if (victim->instanceId != 0) {
          instanceNpcKilledHook_(victim->instanceId, victim->npcInstanceId, victim->dungeonRole, killerPlayerId);
        }
      }
    }
    // Etapa 5b: chefe morreu → esconde a barra e remove os adds dele.
    if (bossController_) bossController_->onNpcDied(npcInstanceId);
    {
      std::lock_guard<std::mutex> lock(npcBuffsMu_);
      npcBuffs_.erase(std::remove_if(npcBuffs_.begin(), npcBuffs_.end(),
                                      [&](const NpcBuffInstance& i) {
                                        return i.npcInstanceId == npcInstanceId;
                                      }),
                      npcBuffs_.end());
    }

    uint16_t deathMs = 0;
    bool hasDeathAnim = false;
    if (const NpcRuntimeInstance* victim = npcManager_->findInstance(npcInstanceId)) {
      hasDeathAnim = !victim->deathAnimPath.empty();
      deathMs = victim->deathDurationMs;
      if (hasDeathAnim && deathMs == 0) deathMs = 1500;
      if (deathMs > 0 && deathMs < 500) deathMs = 500;
      if (deathMs > 5000) deathMs = 5000;
      broadcastNpcState(npcManager_->toStatePayload(*victim), victim->instanceId);
    }

    if (hasDeathAnim && deathMs > 0) {
      npcManager_->mutateInstance(npcInstanceId, [deathMs](NpcRuntimeInstance& inst) {
        inst.pendingDeathDespawn = true;
        inst.deathDespawnAt =
            std::chrono::steady_clock::now() + std::chrono::milliseconds(deathMs);
        inst.aiState = NpcAiState::Dying;
      });
      return;
    }

    broadcastNpcDespawnToAll(npcInstanceId, 1);
    return;
  }
  // Aggro por dano: hostil passa a perseguir o atacante. E5: o dano entra como ameaça.
  if (killerPlayerId > 0 && npcManager_) {
    npcManager_->setAggroTarget(npcInstanceId, killerPlayerId, static_cast<float>(std::max(0, -applied)));
  }
  if (const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId)) {
    broadcastNpcState(npcManager_->toStatePayload(*inst), inst->instanceId);
  }
  // Etapa 5b: troca de fase do chefe (enfileirada no combat worker).
  if (bossController_ && applied < 0) bossController_->onNpcDamaged(npcInstanceId, killerPlayerId);
}

void CombatCoreEngine::sendNpcSnapshotToClient(uint32_t clientId) {
  if (!movementServer_ || !npcManager_) return;
  size_t sent = 0;
  size_t skippedDead = 0;
  const uint32_t layer = movementServer_->getLayerForClient(clientId);  // etapa 4
  for (const auto& inst : npcManager_->getAllInstances()) {
    if (inst.instanceId != layer) continue;
    if (inst.isDead) {
      ++skippedDead;
      continue;
    }
    movementServer_->sendBinaryToClient(clientId, encodeNpcSpawnNotify(npcManager_->toSpawnPayload(inst)));
    ++sent;
  }
  if (bossController_) bossController_->sendSnapshotToClient(clientId, layer);  // etapa 5b
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] NpcSnapshot client={} sent={} skippedDead={}", clientId, sent,
      skippedDead);
}

void CombatCoreEngine::sendNpcBuffSnapshotForNpc(uint32_t clientId, uint32_t npcInstanceId) {
  if (!movementServer_) return;

  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

  std::vector<NpcBuffInstance> buffsCopy;
  std::vector<NpcDotInstance> dotsCopy;
  {
    std::lock_guard<std::mutex> lock(npcBuffsMu_);
    buffsCopy = npcBuffs_;
  }
  {
    std::lock_guard<std::mutex> lock(npcDotsMu_);
    dotsCopy = npcDots_;
  }

  size_t sentBuffs = 0;
  size_t sentDots = 0;

  for (const auto& inst : buffsCopy) {
    if (npcInstanceId != 0 && inst.npcInstanceId != npcInstanceId) continue;
    if (inst.expiresAtMs > 0 && inst.expiresAtMs <= nowMs) continue;

    SkillBuffSyncPayload sync;
    sync.action = 0;
    sync.targetType = 1;
    sync.targetPlayerId = inst.npcInstanceId;
    sync.buffId = inst.buffId;
    sync.skillId = inst.skillId;
    sync.buffType = inst.buffType;
    sync.stacks = inst.stacks;
    sync.valueFlat = inst.valueFlat;
    sync.valuePercent = inst.valuePercent;
    sync.expiresAtMs = inst.expiresAtMs;
    sync.durationMs = inst.durationMs;
    sync.targetStat = inst.targetStat;
    sync.skillName = inst.skillName;
    sync.iconPath = inst.iconPath;
    sync.effectType = inst.effectTypeStr;
    enrichSkillBuffSyncPayload(sync);
    movementServer_->sendBinaryToClient(clientId, encodeSkillBuffSync(sync));
    ++sentBuffs;
  }

  for (const auto& inst : dotsCopy) {
    if (npcInstanceId != 0 && inst.npcInstanceId != npcInstanceId) continue;
    if (inst.ticksRemaining == 0 || inst.dotBuffId == 0) continue;

    SkillBuffSyncPayload sync;
    sync.action = 0;
    sync.targetType = 1;
    sync.targetPlayerId = inst.npcInstanceId;
    sync.buffId = inst.dotBuffId;
    sync.skillId = inst.skillId;
    sync.buffType = static_cast<uint8_t>(inst.tickValue >= 0 ? Combat::BuffType::HOT
                                                             : Combat::BuffType::DOT);
    sync.stacks = inst.ticksRemaining;
    sync.valueFlat = inst.tickValue >= 0 ? inst.tickValue : -inst.tickValue;
    sync.expiresAtMs = inst.expiresAtMs;
    sync.durationMs = inst.durationMs;
    enrichSkillBuffSyncPayload(sync);
    movementServer_->sendBinaryToClient(clientId, encodeSkillBuffSync(sync));
    ++sentDots;
  }

  Core::Logger::getInstance().info(
      "[CombatCoreEngine] sendNpcBuffSnapshot client={} npc={} buffs={} dots={}", clientId,
      npcInstanceId, sentBuffs, sentDots);
}

void CombatCoreEngine::sendNpcBuffSnapshotToClient(uint32_t clientId) {
  sendNpcBuffSnapshotForNpc(clientId, 0);
}

void CombatCoreEngine::sendPlayerBuffSnapshotToClient(uint32_t clientId) {
  if (!movementServer_ || !db_ || !db_->isConnected()) return;

  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

  const auto onlinePlayers = movementServer_->getPlayerStates();
  if (onlinePlayers.empty()) return;

  std::unordered_set<uint32_t> onlineIds;
  for (const auto& [pid, st] : onlinePlayers) {
    if (pid > 0) onlineIds.insert(pid);
  }

  size_t sentBuffs = 0;
  size_t sentDots = 0;

  for (uint32_t playerId : onlineIds) {
    hydratePlayerEffects(playerId);
    auto buffRows = db_->executePreparedQuery(
        "SELECT buff_id, skill_id, buff_type, current_stacks, value_snapshot, "
        "COALESCE(snapshot_json,''), "
        "GREATEST(0, TIMESTAMPDIFF(MICROSECOND, NOW(3), expires_at) / 1000), is_permanent "
        "FROM active_buffs WHERE target_player_id = ? AND (expires_at > NOW(3) OR is_permanent = 1)",
        {std::to_string(playerId)});

    for (const auto& row : buffRows) {
      if (row.size() < 7) continue;
      try {
        SkillBuffSyncPayload sync;
        sync.action = 0;
        sync.targetType = 0;
        sync.targetPlayerId = playerId;
        sync.buffId = std::stoull(row[0]);
        sync.skillId = static_cast<uint32_t>(std::stoul(row[1]));
        sync.buffType = buffTypeFromDbString(row[2]);
        sync.stacks = static_cast<uint8_t>(std::max(1, std::stoi(row[3])));
        sync.valueFlat = std::stoi(row[4]);
        sync.valuePercent = 0;

        const nlohmann::json snap = nlohmann::json::parse(row[5], nullptr, false);
        if (snap.is_object()) {
          if (snap.contains("value_percent")) {
            sync.valuePercent = static_cast<int16_t>(snap["value_percent"].get<int>());
          }
          if (snap.contains("value_flat") && sync.valueFlat == 0) {
            sync.valueFlat = snap["value_flat"].get<int>();
          }
          if (snap.contains("target_stat") && snap["target_stat"].is_string()) {
            sync.targetStat = snap["target_stat"].get<std::string>();
          }
          if (snap.contains("effect_type") && snap["effect_type"].is_string()) {
            sync.effectType = snap["effect_type"].get<std::string>();
          }
        }

        const int64_t remainingMs = std::stoll(row[6]);
        const bool isPermanent = (row.size() > 7 && row[7] == "1");
        sync.expiresAtMs = isPermanent ? 0 : (nowMs + remainingMs);
        sync.durationMs = isPermanent ? 0
                                      : static_cast<uint32_t>(std::max<int64_t>(0, remainingMs));

        enrichSkillBuffSyncPayload(sync);
        movementServer_->sendBinaryToClient(clientId, encodeSkillBuffSync(sync));
        ++sentBuffs;
      } catch (...) {
        continue;
      }
    }

    auto dotRows = db_->executePreparedQuery(
        "SELECT dot_id, skill_id, dot_type, target_resource, tick_value, tick_interval_ms, ticks_remaining, "
        "GREATEST(0, TIMESTAMPDIFF(MICROSECOND, NOW(3), expires_at) / 1000) "
        "FROM active_dots WHERE target_player_id = ? AND expires_at > NOW(3)",
        {std::to_string(playerId)});

    for (const auto& row : dotRows) {
      if (row.size() < 8) continue;
      try {
        const uint32_t skillId = static_cast<uint32_t>(std::stoul(row[1]));
        const bool isHeal = row[2] == "HEAL";
        const bool restoresMana = row[3] == "mana";
        const int32_t tickValue = std::stoi(row[4]);
        const uint32_t intervalMs = static_cast<uint32_t>(std::stoul(row[5]));
        const uint8_t ticksRemaining = static_cast<uint8_t>(std::stoul(row[6]));
        const int64_t remainingMs = std::stoll(row[7]);

        SkillBuffSyncPayload sync;
        sync.action = 0;
        sync.targetType = 0;
        sync.targetPlayerId = playerId;
        sync.buffId = std::stoull(row[0]);
        sync.skillId = skillId;
        sync.buffType =
            static_cast<uint8_t>(isHeal ? Combat::BuffType::HOT : Combat::BuffType::DOT);
        sync.stacks = ticksRemaining;
        sync.valueFlat = tickValue;
        sync.expiresAtMs = nowMs + remainingMs;
        sync.durationMs = intervalMs * static_cast<uint32_t>(ticksRemaining);
        sync.targetStat = restoresMana ? "mana" : "health";
        sync.effectType = isHeal ? "HOT" : "DOT";

        enrichSkillBuffSyncPayload(sync);
        movementServer_->sendBinaryToClient(clientId, encodeSkillBuffSync(sync));
        ++sentDots;
      } catch (...) {
        continue;
      }
    }
  }

  Core::Logger::getInstance().info(
      "[CombatCoreEngine] sendPlayerBuffSnapshot client={} players={} buffs={} dots={}", clientId,
      onlineIds.size(), sentBuffs, sentDots);
}

void CombatCoreEngine::preloadSkillAnimPaths() {
  if (!db_ || !db_->isConnected()) return;

  auto rows = db_->executePreparedQuery(
      "SELECT skill_id, COALESCE(cast_anim_path,''), COALESCE(vfx_path,''), COALESCE(sfx_path,''), "
      "COALESCE(hit_vfx_path,'') "
      "FROM skills WHERE is_enabled = 1",
      {});
  std::lock_guard<std::mutex> lock(skillAnimCacheMu_);
  size_t n = 0;
  for (const auto& row : rows) {
    if (row.size() < 5) continue;
    try {
      const uint32_t skillId = static_cast<uint32_t>(std::stoul(row[0]));
      skillAnimCache_[skillId] = SkillAnimPaths{row[1], row[2], row[3], row[4]};
      ++n;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[CombatCoreEngine] skill anim paths preloaded: {}", n);
}

void CombatCoreEngine::loadSkillAnimPaths(uint32_t skillId,
                                          std::string& anim, std::string& vfx, std::string& sfx,
                                          std::string& hitVfx) {
  anim.clear();
  vfx.clear();
  sfx.clear();
  hitVfx.clear();

  // Sempre relê o DB: o Manager altera cast_anim_path sem reiniciar a zone.
  if (db_ && db_->isConnected()) {
    auto rows = db_->executePreparedQuery(
        "SELECT COALESCE(cast_anim_path,''), COALESCE(vfx_path,''), COALESCE(sfx_path,''), "
        "COALESCE(hit_vfx_path,'') "
        "FROM skills WHERE skill_id = ? LIMIT 1",
        {std::to_string(skillId)});
    if (!rows.empty() && rows[0].size() >= 3) {
      anim = rows[0][0];
      vfx = rows[0][1];
      sfx = rows[0][2];
      if (rows[0].size() >= 4) hitVfx = rows[0][3];
      std::lock_guard<std::mutex> lock(skillAnimCacheMu_);
      skillAnimCache_[skillId] = SkillAnimPaths{anim, vfx, sfx, hitVfx};
      return;
    }
  }

  std::lock_guard<std::mutex> lock(skillAnimCacheMu_);
  auto it = skillAnimCache_.find(skillId);
  if (it != skillAnimCache_.end()) {
    anim = it->second.anim;
    vfx = it->second.vfx;
    sfx = it->second.sfx;
    hitVfx = it->second.hitVfx;
  }
}

std::string CombatCoreEngine::resolveBasicAttackAnimPath(uint32_t classId,
                                                       const std::string& fallback) {
  if (db_ && db_->isConnected()) {
    auto rows = db_->executePreparedQuery(
        "SELECT COALESCE(cast_anim_path,'') FROM skills "
        "WHERE class_id = ? AND is_basic_attack = 1 AND is_enabled = 1 LIMIT 1",
        {std::to_string(classId)});
    if (!rows.empty() && !rows[0].empty() && !rows[0][0].empty()) {
      return rows[0][0];
    }
  }
  return fallback;
}

bool CombatCoreEngine::loadPlayerClassId(uint32_t playerId, uint32_t& outClassId) {
  outClassId = 0;
  if (!db_ || !db_->isConnected()) return false;
  auto opt = db_->executePreparedScalar("SELECT class_id FROM players WHERE id = ? LIMIT 1",
                                        {std::to_string(playerId)});
  if (!opt || opt->empty()) return false;
  try {
    outClassId = static_cast<uint32_t>(std::stoul(*opt));
    return true;
  } catch (...) {
    return false;
  }
}

uint8_t CombatCoreEngine::loadSkillRank(uint32_t playerId, uint32_t skillId) {
  // Cache-first no hot path: o rank de todas as skills aprendidas é carregado no
  // warm do CharacterState (skillRanks). Assim o worker não faz SELECT por cast.
  if (stateLoader_) {
    Combat::CharacterState st;
    if (stateLoader_->tryGetCachedState(playerId, st)) {
      auto rit = st.skillRanks.find(skillId);
      if (rit != st.skillRanks.end()) {
        return std::max<uint8_t>(1, rit->second);
      }
    }
  }

  const uint64_t key = (static_cast<uint64_t>(playerId) << 32) | skillId;
  const auto now = std::chrono::steady_clock::now();
  {
    std::lock_guard<std::mutex> lock(rankCacheMu_);
    auto it = rankCache_.find(key);
    if (it != rankCache_.end() && now < it->second.expiresAt) {
      return it->second.rank;
    }
  }

  if (!db_ || !db_->isConnected()) return 1;
  auto opt = db_->executePreparedScalar(
      "SELECT current_rank FROM player_skills WHERE player_id = ? AND skill_id = ? LIMIT 1",
      {std::to_string(playerId), std::to_string(skillId)});
  // Rodada 10 (K1): sem linha em player_skills = não aprendida (0). Antes virava rank 1 e qualquer
  // cliente lançava qualquer skill (de outra classe, de NPC ou de chefe).
  uint8_t rank = 0;
  if (opt && !opt->empty()) {
    try {
      rank = static_cast<uint8_t>(std::max(1, std::stoi(*opt)));
    } catch (...) {
      rank = 1;
    }
  }
  {
    // "Não aprendida" com validade curta: quem acabou de aprender pelo PHP não espera 30 s.
    const int ttlMs = rank == 0 ? kRankCacheNegativeTtlMs : kRankCacheTtlMs;
    std::lock_guard<std::mutex> lock(rankCacheMu_);
    rankCache_[key] = CachedRank{rank, now + std::chrono::milliseconds(ttlMs)};
  }
  return rank;
}

void CombatCoreEngine::deductPlayerMana(uint32_t playerId, int32_t cost,
                                        int32_t knownCurrentHealth, int32_t knownCurrentMana) {
  if (!db_ || !db_->isConnected() || cost <= 0) return;
  // Write-behind: persiste a mana em background (valores numéricos, injection-safe).
  enqueueDbWrite("UPDATE players SET mana = GREATEST(0, mana - " + std::to_string(cost) +
                 ") WHERE id = " + std::to_string(playerId));

  int32_t newMana = knownCurrentMana;
  if (knownCurrentMana >= 0) {
    newMana = std::max(0, knownCurrentMana - cost);
    if (stateLoader_) stateLoader_->patchCachedMana(playerId, newMana);
  }

  // Sincroniza a mana no cliente (opcode 87) sem SELECT/reload no caminho quente.
  broadcastPlayerVitals(playerId, knownCurrentHealth, newMana);
}

void CombatCoreEngine::restorePlayerMana(uint32_t playerId, int32_t amount) {
  if (playerId == 0 || amount <= 0 || !stateLoader_) return;
  Combat::CharacterState state;
  if (!stateLoader_->tryGetCachedState(playerId, state) &&
      !stateLoader_->getCachedOrWarm(playerId, state)) {
    return;
  }
  overlayRuntimeBuffs(playerId, state);
  const int32_t newMana =
      std::min(state.buffedStats.maxMana, state.buffedStats.currentMana + amount);
  stateLoader_->patchCachedMana(playerId, newMana);
  enqueueDbWrite("UPDATE players SET mana = " + std::to_string(newMana) +
                 " WHERE id = " + std::to_string(playerId));
  broadcastPlayerVitals(playerId, state.buffedStats.currentHealth, newMana);
}

void CombatCoreEngine::broadcastPlayerVitals(uint32_t playerId, int32_t knownCurrentHealth,
                                             int32_t knownCurrentMana) {
  if (!movementServer_ || playerId == 0) return;

  int32_t curHealth = knownCurrentHealth;
  int32_t curMana = knownCurrentMana;
  int32_t maxHealth = 100;
  int32_t maxMana = 50;
  bool haveMax = false;

  Combat::CharacterState st;
  if (stateLoader_ && stateLoader_->tryGetCachedState(playerId, st)) {
    maxHealth = std::max(1, st.buffedStats.maxHealth);
    maxMana = std::max(1, st.buffedStats.maxMana);
    if (curHealth < 0) curHealth = st.buffedStats.currentHealth;
    if (curMana < 0) curMana = st.buffedStats.currentMana;
    haveMax = true;
  }

  // Fallback DB só se não houver estado em cache / valores conhecidos.
  if ((curHealth < 0 || curMana < 0 || !haveMax) && db_ && db_->isConnected()) {
    const std::string pid = std::to_string(playerId);
    if (curHealth < 0 || curMana < 0) {
      auto healthOpt = db_->executePreparedScalar("SELECT health FROM players WHERE id = ? LIMIT 1", {pid});
      auto manaOpt = db_->executePreparedScalar("SELECT mana FROM players WHERE id = ? LIMIT 1", {pid});
      if (!healthOpt || !manaOpt) return;
      try {
        if (curHealth < 0) curHealth = std::stoi(*healthOpt);
        if (curMana < 0) curMana = std::stoi(*manaOpt);
      } catch (...) {
        return;
      }
    }
    if (!haveMax) {
      if (stateLoader_ && stateLoader_->loadPlayerState(playerId, st)) {
        maxHealth = std::max(1, st.buffedStats.maxHealth);
        maxMana = std::max(1, st.buffedStats.maxMana);
      } else {
        auto maxHOpt = db_->executePreparedScalar(
            "SELECT COALESCE(max_health, 100) FROM players WHERE id = ? LIMIT 1", {pid});
        auto maxMOpt = db_->executePreparedScalar(
            "SELECT COALESCE(max_mana, 50) FROM players WHERE id = ? LIMIT 1", {pid});
        try {
          if (maxHOpt) maxHealth = std::max(1, std::stoi(*maxHOpt));
          if (maxMOpt) maxMana = std::max(1, std::stoi(*maxMOpt));
        } catch (...) {
        }
      }
    }
  }

  if (curHealth < 0 || curMana < 0) return;

  PlayerVitalsPayload vitals;
  vitals.playerId = playerId;
  vitals.currentHealth = std::clamp(curHealth, 0, maxHealth);
  vitals.maxHealth = maxHealth;
  vitals.currentMana = std::clamp(curMana, 0, maxMana);
  vitals.maxMana = maxMana;
  vitals.sourcePlayerId = playerId;
  vitals.reason = static_cast<uint8_t>(CombatReason::Unknown);

  // delta=0 -> handleVitalsBroadcastUnlocked envia apenas o opcode 87 (sem CombatEvent).
  movementServer_->broadcastVitalsAndCombat(playerId, vitals, playerId, /*delta*/ 0,
                                            /*triggerDeath*/ false);
}

void CombatCoreEngine::writeCombatLog(uint32_t sourcePlayerId, uint32_t targetPlayerId,
                                      uint32_t skillId, const char* actionType, int32_t value,
                                      bool isCrit, int32_t overkill) {
  if (!db_ || !db_->isConnected() || targetPlayerId == 0) return;
  // Write-behind: combat_log é puramente histórico; nunca deve bloquear o cast.
  // Allowlist alinhada ao ENUM MySQL (inclui DOUBLE/REACTION). Valor inesperado → DAMAGE.
  static const char* kAllowed[] = {
      "DAMAGE", "HEAL", "BUFF", "DEBUFF", "DEATH", "RESURRECT",
      "MISS", "DODGE", "BLOCK", "CRIT", "DOUBLE", "REACTION"};
  const char* safeType = "DAMAGE";
  bool found = false;
  if (actionType && actionType[0] != '\0') {
    for (const char* allowed : kAllowed) {
      if (std::strcmp(actionType, allowed) == 0) {
        safeType = allowed;
        found = true;
        break;
      }
    }
    if (!found) {
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] writeCombatLog actionType inválido '{}'; gravando DAMAGE",
          actionType);
    }
  }
  enqueueDbWrite(
      std::string("INSERT INTO combat_log (source_player_id, target_player_id, skill_id, "
                  "action_type, value, is_critical, overkill, zone_id) VALUES (") +
      std::to_string(sourcePlayerId) + ", " + std::to_string(targetPlayerId) + ", " +
      std::to_string(skillId) + ", '" + safeType + "', " + std::to_string(value) + ", " +
      (isCrit ? "1" : "0") + ", " + std::to_string(overkill) + ", " + std::to_string(zoneId_) + ")");
}

bool CombatCoreEngine::tryGetPlayerPosition(uint32_t playerId, float& outX, float& outY,
                                            float& outZ) const {
  if (!movementServer_) return false;
  const auto players = movementServer_->getPlayerStates();
  const auto it = players.find(playerId);
  if (it == players.end()) return false;
  outX = it->second.x;
  outY = it->second.y;
  outZ = it->second.z;
  return true;
}

bool CombatCoreEngine::tryGetTargetPosition(uint8_t targetType, uint32_t targetId, float& outX,
                                            float& outY, float& outZ) const {
  if (targetId == 0) return false;
  if (targetType == static_cast<uint8_t>(CombatTargetType::Player)) {
    return tryGetPlayerPosition(targetId, outX, outY, outZ);
  }
  if (targetType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    if (!npcManager_) return false;
    const NpcRuntimeInstance* inst = npcManager_->findInstance(targetId);
    if (!inst || inst->isDead) return false;
    outX = inst->x;
    outY = inst->y;
    outZ = inst->z;
    return true;
  }
  return false;
}

void CombatCoreEngine::disambiguateTargetType(uint32_t sourcePlayerId, uint8_t& targetType,
                                              uint32_t targetId) const {
  if (targetId == 0 || !npcManager_ || !movementServer_) return;
  const bool asPlayer = (targetType == static_cast<uint8_t>(CombatTargetType::Player));
  const bool asNpc = (targetType == static_cast<uint8_t>(CombatTargetType::Npc));
  if (!asPlayer && !asNpc) return;

  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return;

  float px = 0.f, py = 0.f, pz = 0.f;
  const bool havePlayer = tryGetPlayerPosition(targetId, px, py, pz);
  const bool playerConnected = movementServer_->isPlayerConnected(targetId);
  const bool stubOrigin =
      havePlayer && (std::fabs(px) < 1.f && std::fabs(py) < 1.f && std::fabs(pz) < 1.f);
  const bool playerOnlineValid = playerConnected && havePlayer && !stubOrigin;

  const NpcRuntimeInstance* npc = npcManager_->findInstance(targetId);
  const bool aliveNpc = (npc != nullptr && !npc->isDead);
  const float distNpc =
      aliveNpc ? std::sqrt(distanceSquared2D(sx, sy, npc->x, npc->y)) : 1.0e30f;
  const float distPlayer =
      havePlayer ? std::sqrt(distanceSquared2D(sx, sy, px, py)) : 1.0e30f;

  // Defesa: cliente pode mandar Npc por colisão de ID em PvP. Reescreve para Player
  // só quando não há NPC vivo com esse id. Nunca reescreve para o próprio caster:
  // npc_instance_id == player_id do caster fazia skill ENEMY fora do range virar
  // auto-alvo (range 0m passava e o DOT caía em quem lançou).
  if (asNpc && playerOnlineValid) {
    if (!aliveNpc && targetId != sourcePlayerId) {
      Core::Logger::getInstance().info(
          "[CombatCoreEngine] disambiguateTarget id={} Npc->Player "
          "(playerOnline=1 haveNpc={} distP={:.1f} distN={:.1f} "
          "src=({:.0f},{:.0f},{:.0f}) tgt=({:.0f},{:.0f},{:.0f}))",
          targetId, aliveNpc, distPlayer, distNpc, sx, sy, sz, px, py, pz);
      targetType = static_cast<uint8_t>(CombatTargetType::Player);
    }
    return;
  }

  if (!asPlayer || !aliveNpc) return;

  // Player online com pos válida: nunca Player→Npc (IDs colidem com npc_instance).
  if (playerOnlineValid) {
    return;
  }

  // Só reescreve se offline / sem entry / stub (0,0,0) e existe NPC vivo com esse id.
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] disambiguateTarget id={} Player->Npc "
      "(playerOnline={} havePlayer={} stub={} distP={:.1f} distN={:.1f} "
      "src=({:.0f},{:.0f},{:.0f}) tgt=({:.0f},{:.0f},{:.0f}))",
      targetId, playerConnected, havePlayer, stubOrigin, distPlayer, distNpc, sx, sy, sz, px, py,
      pz);
  targetType = static_cast<uint8_t>(CombatTargetType::Npc);
}

bool CombatCoreEngine::validateSkillRange(uint32_t sourcePlayerId, const Combat::SkillData& skill,
                                          const SkillCastPayload& payload,
                                          SkillCastRejectReason* outFailReason) const {
  using TT = Combat::TargetType;

  auto fail = [&](SkillCastRejectReason reason) {
    if (outFailReason) *outFailReason = reason;
    return false;
  };

  // AREA_ALLY é sempre centrada no caster (o efeito ignora o alvo): antes o alvo selecionado
  // (inimigo/NPC longe) era medido contra range_max = 0 e a skill era recusada.
  if (skill.target == TT::SELF || skill.target == TT::PARTY || skill.target == TT::AREA_ALLY) {
    return true;
  }
  // R4: AREA com range_max = 0 é centrada no caster (processSkillCast força o centro).
  if (skill.target == TT::AREA && skill.rangeMax == 0) {
    return true;
  }

  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) {
    Core::Logger::getInstance().warn(
        "[CombatCoreEngine] RANGE: posicao do caster {} desconhecida", sourcePlayerId);
    return fail(SkillCastRejectReason::CannotCast);
  }

  float tx = 0.f, ty = 0.f, tz = 0.f;
  bool haveTargetPos = false;

  if (skill.target == TT::AREA || skill.target == TT::AREA_ALLY) {
    tx = payload.targetX;
    ty = payload.targetY;
    tz = payload.targetZ;
    if (tx != 0.f || ty != 0.f || tz != 0.f) {
      haveTargetPos = true;
    } else if (payload.targetId > 0) {
      haveTargetPos = tryGetTargetPosition(payload.targetType, payload.targetId, tx, ty, tz);
    }
    if (!haveTargetPos) {
      Core::Logger::getInstance().debug("[CombatCoreEngine] RANGE: skill AREA {} sem ponto alvo",
                                       skill.skillId);
      return fail(SkillCastRejectReason::NoTarget);
    }
  } else {
    // Skill ENEMY nunca mira o próprio caster (efeito hostil cairia em quem lançou).
    if (skill.target == TT::ENEMY &&
        payload.targetType == static_cast<uint8_t>(CombatTargetType::Player) &&
        payload.targetId == sourcePlayerId) {
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] RANGE: skill ENEMY {} com alvo no próprio caster {}", skill.skillId,
          sourcePlayerId);
      return fail(SkillCastRejectReason::NoTarget);
    }
    // ENEMY exige alvo mesmo com requires_target = 0 (sem alvo o efeito ia para o caster).
    if (!skill.requiresTarget && payload.targetId == 0 && skill.target != TT::ENEMY) {
      return true;
    }
    if (payload.targetId == 0) {
      Core::Logger::getInstance().debug("[CombatCoreEngine] RANGE: skill {} sem targetId",
                                       skill.skillId);
      return fail(SkillCastRejectReason::NoTarget);
    }
    haveTargetPos = tryGetTargetPosition(payload.targetType, payload.targetId, tx, ty, tz);
    if (!haveTargetPos) {
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] RANGE: alvo type={} id={} posicao desconhecida", payload.targetType,
          payload.targetId);
      return fail(SkillCastRejectReason::NoTarget);
    }
  }

  const bool isNpcTarget =
      (payload.targetType == static_cast<uint8_t>(CombatTargetType::Npc));
  const bool isPlayerTarget =
      (payload.targetType == static_cast<uint8_t>(CombatTargetType::Player));
  // PvP e PvE usam XY (toast/reject já mostravam só XY); 3D só para ponto de área no chão.
  const bool useXy = isNpcTarget || isPlayerTarget;
  float npcMoveSpeed = 200.f;
  if (isNpcTarget && npcManager_) {
    if (const NpcRuntimeInstance* npc = npcManager_->findInstance(payload.targetId)) {
      npcMoveSpeed = npc->moveSpeed;
    }
  }
  // Ponto de área no chão: só a tolerância; player e NPC ganham a margem da cápsula/movimento.
  const float maxR =
      isNpcTarget      ? effectiveMaxRangeVsNpc(static_cast<float>(skill.rangeMax), npcMoveSpeed)
      : isPlayerTarget ? effectiveMaxRangeVsPlayer(static_cast<float>(skill.rangeMax))
                       : effectiveMaxRange(static_cast<float>(skill.rangeMax));
  const float distXy = std::sqrt(distanceSquared2D(sx, sy, tx, ty));
  const float dist3D = std::sqrt(distanceSquared3D(sx, sy, sz, tx, ty, tz));
  const bool inRange =
      useXy ? isInRange2D(sx, sy, tx, ty, maxR) : isInRange3D(sx, sy, sz, tx, ty, tz, maxR);
  if (!inRange) {
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] RANGE_EXCEEDED skill={} player={} targetType={} target={} "
        "src=({:.1f},{:.1f},{:.1f}) tgt=({:.1f},{:.1f},{:.1f}) distXY={:.1f} dist3D={:.1f} "
        "max={:.1f} mode={} distM={:.1f}",
        skill.skillId, sourcePlayerId, static_cast<int>(payload.targetType), payload.targetId, sx,
        sy, sz, tx, ty, tz, distXy, dist3D, maxR, useXy ? "xy" : "3d", distXy / 100.f);
    return fail(SkillCastRejectReason::RangeExceeded);
  }
  return true;
}

void CombatCoreEngine::sendSkillCastRejected(uint32_t playerId, uint32_t skillId,
                                           SkillCastRejectReason reason,
                                           const std::string& message) {
  if (!movementServer_) return;
  SkillCastRejectedPayload payload;
  payload.playerId = playerId;
  payload.skillId = skillId;
  payload.reason = static_cast<uint8_t>(reason);
  payload.message = message.empty() ? defaultRejectMessage(reason) : message;
  movementServer_->sendToPlayer(playerId, encodeSkillCastRejected(payload));
  Core::Logger::getInstance().info("[CombatCoreEngine] SkillCastRejected player={} skill={} reason={}",
                                   playerId, skillId, static_cast<int>(reason));
}

bool CombatCoreEngine::validateBasicAttackRange(uint32_t sourcePlayerId, uint8_t targetType,
                                                uint32_t targetId, uint16_t rangeMax) const {
  if (targetId == 0) return false;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  float tx = 0.f, ty = 0.f, tz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return false;
  if (!tryGetTargetPosition(targetType, targetId, tx, ty, tz)) return false;
  const bool isNpcTarget = (targetType == static_cast<uint8_t>(CombatTargetType::Npc));
  const bool isPlayerTarget = (targetType == static_cast<uint8_t>(CombatTargetType::Player));
  const bool useXy = isNpcTarget || isPlayerTarget;
  float npcMoveSpeed = 200.f;
  if (isNpcTarget && npcManager_) {
    if (const NpcRuntimeInstance* npc = npcManager_->findInstance(targetId)) {
      npcMoveSpeed = npc->moveSpeed;
    }
  }
  const float maxR =
      isNpcTarget      ? effectiveMaxRangeVsNpc(static_cast<float>(rangeMax), npcMoveSpeed)
      : isPlayerTarget ? effectiveMaxRangeVsPlayer(static_cast<float>(rangeMax))
                       : effectiveMaxRange(static_cast<float>(rangeMax));
  const float distXy = std::sqrt(distanceSquared2D(sx, sy, tx, ty));
  const float dist3D = std::sqrt(distanceSquared3D(sx, sy, sz, tx, ty, tz));
  const bool inRange =
      useXy ? isInRange2D(sx, sy, tx, ty, maxR) : isInRange3D(sx, sy, sz, tx, ty, tz, maxR);
  if (!inRange) {
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] RANGE_EXCEEDED basic_attack player={} targetType={} target={} "
        "src=({:.1f},{:.1f},{:.1f}) tgt=({:.1f},{:.1f},{:.1f}) distXY={:.1f} dist3D={:.1f} "
        "max={:.1f} mode={}",
        sourcePlayerId, static_cast<int>(targetType), targetId, sx, sy, sz, tx, ty, tz, distXy,
        dist3D, maxR, useXy ? "xy" : "3d");
    return false;
  }
  return true;
}

bool CombatCoreEngine::buildDefenderState(uint8_t targetType, uint32_t targetId,
                                          Combat::CharacterState& out, bool& outIsPlayer) {
  outIsPlayer = (targetType == static_cast<uint8_t>(CombatTargetType::Player));
  if (outIsPlayer) {
    if (targetId == 0 || !stateLoader_) return false;
    // Cache-only no worker: miss agenda warm assíncrono e aborta este hit (o alvo
    // é aquecido no join, então miss é raro e o próximo cast já acha o cache).
    if (!stateLoader_->getCachedOrWarm(targetId, out)) return false;
    overlayRuntimeBuffs(targetId, out);
    if (out.isInvulnerable || out.isStealthed) return false;
    return true;
  }
  if (!npcManager_) return false;
  const NpcRuntimeInstance* inst = npcManager_->findInstance(targetId);
  if (!inst || inst->isDead) return false;
  if (!inst->isAttackable) {
    Core::Logger::getInstance().warn("[CombatCoreEngine] ataque bloqueado em NPC pacífico id={}", targetId);
    return false;
  }
  out = CharacterStateLoader::makeNpcDefenderState(*inst);
  overlayNpcRuntimeBuffs(targetId, out);
  if (out.isInvulnerable || out.isStealthed) return false;
  return true;
}

void CombatCoreEngine::broadcastMiss(uint8_t targetType, uint32_t targetId, uint32_t sourcePlayerId,
                                     bool triggerDodgeReaction) {
  if (!movementServer_) return;
  // Miss por dodge/accuracy dispara Ripostar; cancelamento por on_attack_received NÃO.
  if (triggerDodgeReaction &&
      targetType == static_cast<uint8_t>(CombatTargetType::Player) && targetId > 0 &&
      reactionEngine_) {
    reactionEngine_->onPlayerDodge(targetId, sourcePlayerId);
  }
  if (targetType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    NpcCombatEventPayload evt;
    evt.npcId = targetId;
    evt.sourcePlayerId = sourcePlayerId;
    evt.delta = 0;
    evt.reason = static_cast<uint8_t>(CombatReason::Miss);
    evt.isCrit = 0;
    broadcastNpcCombatEvent(evt);
  } else if (targetId > 0) {
    CombatEventPayload combat;
    combat.targetId = targetId;
    combat.sourceId = sourcePlayerId;
    combat.delta = 0;
    combat.reason = static_cast<uint8_t>(CombatReason::Miss);
    combat.isCrit = 0;
    movementServer_->broadcastNearPlayer(sourcePlayerId, encodeCombatEventNotify(combat));
  }
}

uint8_t CombatCoreEngine::advanceBasicCombo(uint32_t playerId, size_t comboLen, uint32_t resetMs) {
  if (comboLen <= 1) return 0;
  const int64_t now = Core::steadyNowMs();
  std::lock_guard<std::mutex> lock(basicCdMu_);
  auto [it, fresh] = basicCombo_.try_emplace(playerId);
  BasicComboState& s = it->second;
  // A10 (Martial): parry armou o pulo de combo — este golpe é a última etapa.
  if (const auto sk = comboSkipUntil_.find(playerId); sk != comboSkipUntil_.end()) {
    const bool armed = now < sk->second;
    comboSkipUntil_.erase(sk);
    if (armed) {
      s.step = static_cast<uint8_t>(comboLen - 1);
      s.lastMs = now;
      return s.step;
    }
  }
  if (fresh || now - s.lastMs > static_cast<int64_t>(resetMs)) {
    s.step = 0;
  } else {
    s.step = static_cast<uint8_t>((s.step + 1) % comboLen);
  }
  s.lastMs = now;
  return s.step;
}

void CombatCoreEngine::armComboSkip(uint32_t playerId, int64_t untilMs) {
  if (playerId == 0) return;
  std::lock_guard<std::mutex> lock(basicCdMu_);
  comboSkipUntil_[playerId] = untilMs;
}

bool CombatCoreEngine::checkAndStampBasicCooldown(uint32_t playerId, uint32_t cooldownMs) {
  // Rodada 10 (K2): cooldown 0 no cadastro da classe liberava ataque básico ilimitado (um pacote
  // por frame = dano por frame). Piso de 250 ms.
  constexpr uint32_t kMinBasicAttackIntervalMs = 250;
  cooldownMs = std::max(cooldownMs, kMinBasicAttackIntervalMs);
  const auto now = std::chrono::steady_clock::now();
  std::lock_guard<std::mutex> lock(basicCdMu_);
  auto it = basicAttackReadyAt_.find(playerId);
  if (it != basicAttackReadyAt_.end() && now < it->second) {
    return false;
  }
  basicAttackReadyAt_[playerId] = now + std::chrono::milliseconds(cooldownMs);
  return true;
}

bool CombatCoreEngine::applyPlayerDamage(uint32_t sourcePlayerId, uint32_t targetPlayerId,
                                         int32_t delta, uint8_t reason, bool isCrit, bool isDouble) {
  if (!db_ || !movementServer_ || delta == 0) return false;
  // A7: no chão = dano reduzido; levantando (i-frames) = nada (o ícone de i-frames mostra).
  if (delta < 0 && reason != static_cast<uint8_t>(CombatReason::Heal)) {
    const int32_t adjusted = adjustPoiseIncomingDamage(static_cast<uint8_t>(CombatTargetType::Player), targetPlayerId, -delta);
    if (adjusted <= 0) return false;
    delta = -adjusted;
  }
  thread_local bool resolvingReflect = false;
  if (delta < 0) {
    // Canais (§7): dano recebido (NPC, PvP, DoT) e dado em jogador seguram a troca por 10 s.
    markPlayerInCombat(targetPlayerId);
    if (sourcePlayerId != 0 && sourcePlayerId != targetPlayerId) markPlayerInCombat(sourcePlayerId);
    if (sourcePlayerId != targetPlayerId) gainFuryOnHitTaken(targetPlayerId);  // A10
  }

  const std::string tid = std::to_string(targetPlayerId);

  // Preferir cache (mesmo “stale” pós-TTL): loadPlayerState após TTL faz JOIN pesado no MySQL
  // remoto e congelava o tick (DOT/regen). Fallback a DB só se não houver entrada.
  int32_t curHealth = -1, maxHealth = 100, curMana = -1, maxMana = 50;
  bool haveState = false;
  if (stateLoader_) {
    Combat::CharacterState st;
    if (stateLoader_->tryGetCachedState(targetPlayerId, st) ||
        stateLoader_->loadPlayerState(targetPlayerId, st)) {
      curHealth = st.buffedStats.currentHealth;
      maxHealth = std::max(1, st.buffedStats.maxHealth);
      curMana = st.buffedStats.currentMana;
      maxMana = std::max(1, st.buffedStats.maxMana);
      haveState = true;
    }
  }
  if (!haveState) {
    auto healthOpt = db_->executePreparedScalar("SELECT health FROM players WHERE id = ? LIMIT 1", {tid});
    auto manaOpt = db_->executePreparedScalar("SELECT mana FROM players WHERE id = ? LIMIT 1", {tid});
    if (!healthOpt || !manaOpt) return false;
    try {
      curHealth = std::stoi(*healthOpt);
      curMana = std::stoi(*manaOpt);
    } catch (...) {
      return false;
    }
  }
  if (curHealth < 0 || curMana < 0) return false;

  if (reactionEngine_ && delta < 0 && !inReactionDispatch_) {
    int32_t adjustedDelta = delta;
    reactionEngine_->onAllyDamaged(targetPlayerId, sourcePlayerId, adjustedDelta);
    delta = adjustedDelta;
    reactionEngine_->onPlayerDamaged(targetPlayerId, sourcePlayerId, delta, isCrit);
  }

  // Etapa 6: ninguém morre em duelo. Golpe letal do oponente (golpe, DOT, reflexo) deixa 1 de HP
  // e encerra o duelo depois do broadcast.
  bool duelDefeat = false;
  // Golpe que já estava a caminho quando o duelo acabou (hit pendente, Ripostar, reflexo): descartado.
  if (delta < 0 && duelService_ && sourcePlayerId != targetPlayerId &&
      duelService_->isRecentlyEndedPair(sourcePlayerId, targetPlayerId)) {
    return false;
  }
  if (delta < 0 && duelService_ && sourcePlayerId != targetPlayerId &&
      duelService_->isFightingOpponent(sourcePlayerId, targetPlayerId)) {
    const auto clamp = DuelRules::clampLethal(curHealth, delta);
    delta = clamp.first;
    duelDefeat = clamp.second;
  }

  const int32_t clampedHealth = std::max(0, std::min(maxHealth, curHealth + delta));
  const bool deadAfter = (clampedHealth <= 0);

  // Morte: write-behind COM PRIORIDADE (frente da fila). A fonte de verdade para o
  // respawn é o estado em memória (players_[pid].isDead + memorySaysDead), então não
  // precisamos mais bloquear o combat worker com UPDATE síncrono. O enqueueDbWriteFront
  // garante que o is_dead persista antes do backlog de HP (evita respawn/relog lendo
  // estado defasado, que era o motivo do write síncrono original). HP não-letal segue
  // write-behind normal.
  if (deadAfter) {
    const std::string deathSql =
        "UPDATE players SET health = " + std::to_string(clampedHealth) +
        ", is_dead = 1, last_death_at = CURRENT_TIMESTAMP WHERE id = " + tid;
    enqueueDbWriteFront(deathSql);
  } else {
    enqueueDbWrite("UPDATE players SET health = " + std::to_string(clampedHealth) +
                   ", is_dead = 0 WHERE id = " + tid);
  }

  // Atualiza só o HP no cache (sem invalidate → não força reload de stats no próximo cast).
  if (stateLoader_) stateLoader_->patchCachedHealth(targetPlayerId, clampedHealth);

  PlayerVitalsPayload vitals;
  vitals.playerId = targetPlayerId;
  vitals.currentHealth = clampedHealth;
  vitals.maxHealth = maxHealth;
  vitals.currentMana = curMana;
  vitals.maxMana = maxMana;
  vitals.sourcePlayerId = sourcePlayerId;
  vitals.reason = reason;

  movementServer_->broadcastVitalsAndCombat(targetPlayerId, vitals, sourcePlayerId,
                                            clampedHealth - curHealth, deadAfter, isCrit, isDouble);
  if (duelDefeat) duelService_->onLethalHit(targetPlayerId, sourcePlayerId);
  // Arena (etapa B): dano/cura para K/D/A e a morte para o placar (o serviço ignora quem não está em partida).
  if (arenaService_) {
    const int32_t applied = clampedHealth - curHealth;
    if (applied < 0) arenaService_->onPlayerDamaged(sourcePlayerId, targetPlayerId, -applied);
    if (applied > 0) arenaService_->onPlayerHealed(sourcePlayerId, targetPlayerId, applied);
    if (deadAfter) arenaService_->onPlayerKilled(targetPlayerId, sourcePlayerId);
  }
  // E5: cura efetiva em quem luta com mob de ai_brain vira ameaça para o curador (0,5x, dividida).
  if (npcManager_ && delta > 0 && sourcePlayerId > 0 && clampedHealth > curHealth &&
      reason == static_cast<uint8_t>(CombatReason::Heal)) {
    npcManager_->addHealThreat(sourcePlayerId, targetPlayerId, clampedHealth - curHealth);
  }

  if (delta < 0 && sourcePlayerId > 0 && !resolvingReflect) {
    int32_t reflectPercent = 0;
    {
      std::lock_guard<std::mutex> lock(playerBuffsMu_);
      for (const auto& buff : playerBuffs_) {
        if (buff.targetPlayerId == targetPlayerId && buff.effectTypeStr == "REFLECT") {
          reflectPercent += std::max<int32_t>(0, buff.valuePercent) * std::max<int32_t>(1, buff.stacks);
        }
      }
    }
    const int32_t reflected =
        std::max(0, std::abs(clampedHealth - curHealth) * reflectPercent / 100);
    if (reflected > 0) {
      resolvingReflect = true;
      const ImpactFeelScope noFeel(ImpactFeel{});  // F1: reflexo não herda o tremor do golpe original
      const auto onlinePlayers = movementServer_->getPlayerStates();
      const bool sourceIsOnlinePlayer = onlinePlayers.find(sourcePlayerId) != onlinePlayers.end();
      if (!sourceIsOnlinePlayer && npcManager_ && npcManager_->findInstance(sourcePlayerId)) {
        bool crit = false, died = false;
        const int32_t applied =
            npcManager_->applyDamage(sourcePlayerId, -reflected, crit, &died);
        NpcCombatEventPayload event;
        event.npcId = sourcePlayerId;
        event.sourcePlayerId = targetPlayerId;
        event.delta = applied;
        event.reason = static_cast<uint8_t>(CombatReason::Skill);
        broadcastNpcCombatEvent(event);
        handleNpcDamageResult(sourcePlayerId, applied, died, targetPlayerId);
      } else {
        applyPlayerDamage(targetPlayerId, sourcePlayerId, -reflected,
                          static_cast<uint8_t>(CombatReason::Skill));
      }
      resolvingReflect = false;
    }
  }
  // Conjunto: vida baixa depois do golpe (inclui DOT). Morto ou derrotado em duelo não ativa.
  if (delta < 0 && !deadAfter && !duelDefeat) {
    fireSetProcs(SetTrigger::OnLowHealth, targetPlayerId, 0, 0);
  }
  return true;
}

void CombatCoreEngine::broadcastSkillBuffSync(const SkillBuffSyncPayload& payload) {
  if (!movementServer_) return;
  broadcastCombatControlState(payload.targetType, payload.targetPlayerId);
  if (payload.targetType == 1) {
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] SkillBuffSync npc={} skill={} action={} buff_id={}",
        payload.targetPlayerId, payload.skillId, static_cast<int>(payload.action), payload.buffId);
    if (npcManager_) {
      if (const NpcRuntimeInstance* inst = npcManager_->findInstance(payload.targetPlayerId)) {
        movementServer_->broadcastNearWorldXY(inst->x, inst->y, encodeSkillBuffSync(payload), 8000.f, inst->instanceId);
        return;
      }
    }
    movementServer_->broadcastToAll(encodeSkillBuffSync(payload));
  } else {
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] SkillBuffSync player={} skill={} action={} buff_id={} type={}",
        payload.targetPlayerId, payload.skillId, static_cast<int>(payload.action), payload.buffId,
        static_cast<int>(payload.buffType));
    movementServer_->broadcastNearPlayer(payload.targetPlayerId, encodeSkillBuffSync(payload));
  }
}

void CombatCoreEngine::broadcastCombatControlState(uint8_t targetType, uint32_t targetId) {
  if (!movementServer_ || targetId == 0) return;
  Combat::CharacterState state;
  if (targetType == 1) {
    if (!npcManager_) return;
    const NpcRuntimeInstance* npc = npcManager_->findInstance(targetId);
    if (!npc) return;
    state = CharacterStateLoader::makeNpcDefenderState(*npc);
    state.baseStats.movementSpeed = 100;
    state.buffedStats.movementSpeed = 100;
    overlayNpcRuntimeBuffs(targetId, state);
  } else {
    if (!stateLoader_ || !stateLoader_->tryGetCachedState(targetId, state)) return;
    overlayRuntimeBuffs(targetId, state);
  }
  CombatControlStatePayload payload;
  payload.targetId = targetId;
  payload.targetType = targetType;
  if (state.isStunned) payload.flags |= 1 << 0;
  if (state.isSilenced) payload.flags |= 1 << 1;
  if (state.isRooted) payload.flags |= 1 << 2;
  if (state.isStealthed) payload.flags |= 1 << 3;
  if (state.isInvulnerable) payload.flags |= 1 << 4;
  payload.flags |= poiseCcBits(targetType, targetId);  // A7: bits 5–7 (cambaleio, no chão, i-frames)
  payload.movementSpeedPercent =
      static_cast<uint16_t>(std::clamp(state.buffedStats.movementSpeed, 10, 500));
  if (targetType == 1) {
    if (const NpcRuntimeInstance* npc = npcManager_->findInstance(targetId)) {
      movementServer_->broadcastNearWorldXY(npc->x, npc->y, encodeCombatControlState(payload), 8000.f,
                                            npc->instanceId);
    }
  } else {
    noteSentMoveSpeedPct(targetId, payload.movementSpeedPercent);
    movementServer_->broadcastNearPlayer(targetId, encodeCombatControlState(payload));
  }
}

void CombatCoreEngine::broadcastPlayerSkillBuffApply(SkillBuffSyncPayload& sync) {
  sync.action = 0;
  sync.targetType = 0;
  enrichSkillBuffSyncPayload(sync);
  broadcastSkillBuffSync(sync);
}

void CombatCoreEngine::broadcastSkillBuffSyncPublic(const SkillBuffSyncPayload& payload) {
  broadcastSkillBuffSync(payload);
}

void CombatCoreEngine::enrichSkillBuffSyncPayload(SkillBuffSyncPayload& payload) {
  inferEffectTypeFromTargetStat(payload);
  if (!skillService_ || payload.skillId == 0) return;
  const Combat::SkillData* skill = skillService_->getSkillData(payload.skillId);
  if (!skill) return;
  if (payload.skillName.empty()) payload.skillName = skill->skillName;
  if (payload.iconPath.empty()) payload.iconPath = skill->iconPath;
  if (payload.buffVfxPath.empty()) payload.buffVfxPath = skill->buffVfxPath;
}

bool CombatCoreEngine::skillHasEffectType(const Combat::SkillData& skill,
                                          Combat::EffectType type, uint8_t skillRank) const {
  const auto effects = skill.buildEffectsForRank(skillRank);
  return std::any_of(effects.begin(), effects.end(),
                     [type](const Combat::SkillEffect& e) { return e.effectType == type; });
}

int32_t CombatCoreEngine::computeInstantHealDelta(const Combat::SkillData& skill, uint8_t rank,
                                                  const Combat::CharacterState& sourceState,
                                                  const Combat::CharacterState& healTarget,
                                                  bool haveSource) const {
  int32_t totalHeal = 0;
  bool hasRoutedHeal = false;
  bool hasHealEffect = false;
  for (const auto& eff : skill.effects) {
    if (eff.effectType != Combat::EffectType::HEAL) continue;
    hasHealEffect = true;
    if (eff.targetOverride != 0 || eff.includeCaster != -1) {
      hasRoutedHeal = true;
      continue;
    }
    if (eff.valueFlat > 0) {
      totalHeal += eff.valueFlat;
      continue;
    }
    if (eff.valuePercent > 0) {
      const int32_t maxHp = std::max(1, healTarget.buffedStats.maxHealth);
      totalHeal += std::max(1, maxHp * eff.valuePercent / 100);
    }
  }
  if (totalHeal > 0) return scaleHealAmount(totalHeal, skill, sourceState, haveSource);
  if (hasRoutedHeal || !hasHealEffect) return 0;
  if (!haveSource) {
    return 0;  // sem estado do caster: nao inventar cura via powerCoef/2
  }
  return std::max(1, Combat::CombatCalculator::getInstance().calculateHeal(sourceState, healTarget,
                                                                           skill, rank));
}

void CombatCoreEngine::armReactionSkill(uint32_t sourcePlayerId, const Combat::SkillData& skill) {
  if (!reactionEngine_) return;

  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

  for (const auto& eff : skill.effects) {
    if (!eff.conditions.is_object() || !eff.conditions.contains("trigger")) continue;

    const uint64_t buffId =
        reactionEngine_->armReaction(sourcePlayerId, sourcePlayerId, skill.skillId, skill, eff);
    if (buffId == 0) continue;

    // Não invalidar CharacterState: reaction é in-memory (ReactionEngine).
    // invalidate() forçava JOIN MySQL no próximo cast (~100ms no Proxmox) e gerava hitch/cascata.

    uint32_t durationMs = eff.durationMs > 0 ? eff.durationMs : skill.durationMs;
    if (durationMs == 0) durationMs = 30000;

    SkillBuffSyncPayload sync;
    sync.targetPlayerId = sourcePlayerId;
    sync.buffId = buffId;
    sync.skillId = skill.skillId;
    sync.buffType = static_cast<uint8_t>(Combat::BuffType::AURA);
    sync.stacks = 1;
    sync.valueFlat = eff.valueFlat;
    sync.valuePercent = eff.valuePercent;
    sync.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
    sync.durationMs = durationMs;
    sync.targetStat = eff.targetStat.empty() ? "reaction" : eff.targetStat;
    sync.skillName = skill.skillName;
    sync.iconPath = skill.iconPath;
    broadcastPlayerSkillBuffApply(sync);
  }
}

void CombatCoreEngine::applyReactionBuff(uint32_t targetPlayerId, uint32_t sourcePlayerId,
                                         uint32_t skillId, const Combat::SkillEffect& effect) {
  if (!skillService_) return;
  const Combat::SkillData* skill = skillService_->getSkillData(skillId);
  if (!skill) return;

  const uint8_t buffTypeCode = static_cast<uint8_t>(Combat::BuffType::BUFF);
  const uint64_t buffId =
      applyPlayerBuffInMemory(targetPlayerId, sourcePlayerId, skillId, effect, *skill, buffTypeCode);
  if (buffId == 0) return;

  uint32_t durationMs = effect.durationMs > 0 ? effect.durationMs : 500;
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

  SkillBuffSyncPayload sync;
  sync.targetPlayerId = targetPlayerId;
  sync.buffId = buffId;
  sync.skillId = skillId;
  sync.buffType = buffTypeCode;
  sync.stacks = 1;
  sync.valueFlat = effect.valueFlat;
  sync.valuePercent = effect.valuePercent;
  sync.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
  sync.durationMs = durationMs;
  sync.targetStat = resolveBuffTargetStat(effect);
  sync.effectType = effectTypeToWireName(effect.effectType);
  sync.skillName = skill->skillName;
  sync.iconPath = skill->iconPath;
  broadcastPlayerSkillBuffApply(sync);
}

void CombatCoreEngine::applyReactionCounterDamage(uint32_t ownerPlayerId, uint32_t targetPlayerId,
                                                  uint32_t skillId, const Combat::SkillEffect& effect,
                                                  int32_t fixedDamage) {
  if (targetPlayerId == 0 || ownerPlayerId == targetPlayerId) return;

  int32_t damage = fixedDamage;
  if (damage <= 0) {
    Combat::CharacterState owner;
    if (stateLoader_ && stateLoader_->getCachedOrWarm(ownerPlayerId, owner)) {
      const int32_t base = owner.buffedStats.physicalAttack;
      const int32_t pct = effect.valuePercent > 0 ? effect.valuePercent : 100;
      damage = std::max(1, base * pct / 100);
    } else {
      damage = std::max(1, effect.valueFlat);
    }
  }

  struct ReactionDispatchGuard {
    bool& flag;
    explicit ReactionDispatchGuard(bool& f) : flag(f) { flag = true; }
    ~ReactionDispatchGuard() { flag = false; }
  };
  ReactionDispatchGuard guard(inReactionDispatch_);
  applyPlayerDamage(ownerPlayerId, targetPlayerId, -damage, static_cast<uint8_t>(CombatReason::Skill),
                    false);
  writeCombatLog(ownerPlayerId, targetPlayerId, skillId, "REACTION", damage, false, 0);
}

void CombatCoreEngine::applyDirectPlayerDamage(uint32_t sourcePlayerId, uint32_t targetPlayerId,
                                               int32_t damage, uint8_t reason) {
  if (damage <= 0 || targetPlayerId == 0) return;
  // Interposição / redirect: não reentrar em onAllyDamaged/onPlayerDamaged.
  struct ReactionDispatchGuard {
    bool& flag;
    bool prev;
    explicit ReactionDispatchGuard(bool& f) : flag(f), prev(f) { flag = true; }
    ~ReactionDispatchGuard() { flag = prev; }
  };
  ReactionDispatchGuard guard(inReactionDispatch_);
  applyPlayerDamage(sourcePlayerId, targetPlayerId, -damage, reason, false);
}

void CombatCoreEngine::broadcastSkillCast(const SkillCastBroadcastPayload& payload) {
  if (!movementServer_) return;
  if (payload.sourceType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    if (npcManager_) {
      if (const NpcRuntimeInstance* inst = npcManager_->findInstance(payload.sourcePlayerId)) {
        movementServer_->broadcastNearWorldXY(inst->x, inst->y, encodeSkillCastBroadcast(payload), 8000.f, inst->instanceId);
        return;
      }
    }
    if (payload.targetId > 0) {
      movementServer_->broadcastNearPlayer(payload.targetId, encodeSkillCastBroadcast(payload));
      return;
    }
    movementServer_->broadcastToAll(encodeSkillCastBroadcast(payload));
    return;
  }
  movementServer_->broadcastNearPlayer(payload.sourcePlayerId, encodeSkillCastBroadcast(payload));
  // Etapa D2: o cérebro dos bots vê o telegraph (forma travada) para esquivar.
  std::lock_guard<std::mutex> lock(castObserverMu_);
  if (castObserver_) castObserver_(payload);
}

void CombatCoreEngine::broadcastBasicAttack(const BasicAttackBroadcastPayload& payload) {
  if (!movementServer_) return;
  if (payload.sourceType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    if (npcManager_) {
      if (const NpcRuntimeInstance* inst = npcManager_->findInstance(payload.sourcePlayerId)) {
        movementServer_->broadcastNearWorldXY(inst->x, inst->y, encodeBasicAttackBroadcast(payload), 8000.f, inst->instanceId);
        return;
      }
    }
    if (payload.targetId > 0) {
      movementServer_->broadcastNearPlayer(payload.targetId, encodeBasicAttackBroadcast(payload));
      return;
    }
    movementServer_->broadcastToAll(encodeBasicAttackBroadcast(payload));
    return;
  }
  movementServer_->broadcastNearPlayer(payload.sourcePlayerId, encodeBasicAttackBroadcast(payload));
  // A12: o cérebro dos bots vê o golpe sendo preparado (para erguer a guarda ou aparar).
  std::lock_guard<std::mutex> lock(castObserverMu_);
  if (basicObserver_) basicObserver_(payload);
}

void CombatCoreEngine::broadcastNpcCombatEvent(const NpcCombatEventPayload& payloadIn) {
  if (!movementServer_) return;
  NpcCombatEventPayload payload = payloadIn;
  // F1: sensação do golpe em resolução (ImpactFeelScope); só em dano, nunca em cura/miss.
  const ImpactFeel& feel = currentImpactFeel();
  if (payload.delta < 0 && feel.any() && payload.impactShakeTenths == 0 && payload.hitStopMs == 0) {
    payload.impactShakeTenths = feel.shakeTenths;
    payload.hitStopMs = feel.hitStopMs;
  }
  if (payload.delta < 0 && payload.positionFlag == 0) payload.positionFlag = feel.position;  // A6
  if (payload.sourcePlayerId > 0) {
    movementServer_->broadcastNearPlayer(payload.sourcePlayerId, encodeNpcCombatEvent(payload));
  } else if (npcManager_) {
    if (const NpcRuntimeInstance* inst = npcManager_->findInstance(payload.npcId)) {
      movementServer_->broadcastNearWorldXY(inst->x, inst->y, encodeNpcCombatEvent(payload), 8000.f, inst->instanceId);
    } else {
      movementServer_->broadcastToAll(encodeNpcCombatEvent(payload));
    }
  } else {
    movementServer_->broadcastToAll(encodeNpcCombatEvent(payload));
  }
}

void CombatCoreEngine::broadcastNpcState(const NpcStatePayload& payload, uint32_t layer) {
  if (!movementServer_) return;
  // Sempre a camada inteira: AOI só na pos do NPC deixava "fantasma" no cliente quando o mob
  // voltava ao home (>radius) e o player não recebia mais o opcode 102. Etapa 4: por camada.
  movementServer_->broadcastToLayer(layer, encodeNpcStateUpdate(payload));
}

void CombatCoreEngine::finalizeSkillCastHit(uint32_t sourcePlayerId, const SkillCastPayload& payload) {
  struct HitOnlyGuard {
    HitOnlyGuard() { g_skillCastHitOnly = true; }
    ~HitOnlyGuard() { g_skillCastHitOnly = false; }
  } guard;
  processSkillCast(sourcePlayerId, payload);
}

void CombatCoreEngine::processSkillCast(uint32_t sourcePlayerId, const SkillCastPayload& payloadIn) {
  if (!skillService_ || !movementServer_) return;

  SkillCastPayload payload = payloadIn;
  disambiguateTargetType(sourcePlayerId, payload.targetType, payload.targetId);
  struct CastAimGuard {
    explicit CastAimGuard(const SkillCastPayload& p) {
      g_castHasAimYaw = (p.aimFlags & 0x01) != 0 && std::isfinite(p.aimYawDeg);
      g_castAimYawDeg = p.aimYawDeg;
    }
    ~CastAimGuard() { g_castHasAimYaw = false; }
  } castAimGuard(payload);

  const bool hitOnly = g_skillCastHitOnly;
  // A3: usar skill baixa a guarda erguida (o hit adiado do cast não conta).
  if (!hitOnly) {
    lowerGuardForAction(sourcePlayerId);
    cancelChargeForAction(sourcePlayerId);  // A10
    endChannel(sourcePlayerId, ChannelEndReason::Stopped);  // A10: outra skill corta o feixe
  }

  // Arena, etapa E2: espectador na arquibancada não usa habilidades.
  if (arenaService_ && arenaService_->isSpectator(sourcePlayerId)) {
    if (!hitOnly) {
      sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::CannotCast,
                            "Espectadores não usam habilidades");
    }
    return;
  }


  const Combat::SkillData* skill = skillService_->getSkillData(payload.skillId);
  if (!skill) {
    Core::Logger::getInstance().warn("[CombatCoreEngine] skill {} não encontrada", payload.skillId);
    if (!hitOnly) {
      sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::SkillNotFound);
    }
    return;
  }

  // Skill de aliado sem player como alvo (nada selecionado, NPC ou alvo offline):
  // vira self-cast. Antes o buff caía no NPC inimigo ou era descartado.
  if (skill->target == Combat::TargetType::ALLY &&
      (payload.targetType != static_cast<uint8_t>(CombatTargetType::Player) ||
       payload.targetId == 0 ||
       (payload.targetId != sourcePlayerId && movementServer_ &&
        !movementServer_->isPlayerConnected(payload.targetId)))) {
    payload.targetType = static_cast<uint8_t>(CombatTargetType::Player);
    payload.targetId = sourcePlayerId;
  }

  // Etapa 6 (PvP): cura/buff em quem está duelando com outro vira self-cast;
  // golpe em jogador não hostil (fora de duelo, PvP livre desligado) é recusado.
  if (payload.targetType == static_cast<uint8_t>(CombatTargetType::Player) && payload.targetId != sourcePlayerId &&
      payload.targetId != 0) {
    if (skill->target == Combat::TargetType::ALLY &&
        !canAffectPlayer(sourcePlayerId, payload.targetId, false)) {
      payload.targetId = sourcePlayerId;
    } else if (skill->target == Combat::TargetType::ENEMY &&
               !canAffectPlayer(sourcePlayerId, payload.targetId, true)) {
      if (!hitOnly) {
        sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::NoTarget,
                              "Alvo não hostil");
      }
      return;
    }
  }
  // Canais (§7): skill ofensiva (inimigo ou área) segura a troca por 10 s.
  if (!hitOnly && (skill->target == Combat::TargetType::ENEMY || skill->target == Combat::TargetType::AREA)) {
    markPlayerInCombat(sourcePlayerId);
    endArenaSpawnProtection(sourcePlayerId);  // atacar encerra a proteção do renascimento
  }

  Combat::CharacterState sourceState;
  bool haveSource = stateLoader_ && stateLoader_->getCachedOrWarm(sourcePlayerId, sourceState);
  if (!haveSource) {
    sourceState = Combat::CharacterState{};
    sourceState.playerId = sourcePlayerId;
    sourceState.isAlive = true;
  } else {
    overlayRuntimeBuffs(sourcePlayerId, sourceState);
  }

  const uint8_t learnedRank = loadSkillRank(sourcePlayerId, payload.skillId);
  if (learnedRank == 0 && !hitOnly) {
    Core::Logger::getInstance().warn("[CombatCoreEngine] skill {} recusada: player {} não aprendeu",
                                     payload.skillId, sourcePlayerId);
    sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::SkillNotFound,
                          "Habilidade não aprendida");
    return;
  }
  const uint8_t rank = std::max<uint8_t>(1, learnedRank);

  if (!hitOnly) {
  // Cast em curso: nenhuma outra skill até o hit pendente vencer (antes de cobrar mana/CD).
  if (isPlayerCasting(sourcePlayerId)) {
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] skill {} rejeitada: player {} conjurando", payload.skillId,
        sourcePlayerId);
    sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::CannotCast,
                          "Conjurando outra habilidade");
    return;
  }

  // Skill shot: trava ponto/yaw agora (vale também para o hit adiado) e limita o ponto ao
  // alcance em vez de recusar. A forma vem do banco; o cliente só manda a intenção.
  if (isShapedHostileSkill(*skill) || skill->isLob()) {
    if (!normalizeAimPayload(sourcePlayerId, *skill, payload)) {
      sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::CannotCast);
      return;
    }
  }

  SkillCastRejectReason rangeFail = SkillCastRejectReason::Unknown;
  if (!isShapedHostileSkill(*skill) && !skill->isLob() &&
      !validateSkillRange(sourcePlayerId, *skill, payload, &rangeFail)) {
    std::string rangeMsg;
    if (rangeFail == SkillCastRejectReason::RangeExceeded) {
      float sx = 0.f, sy = 0.f, sz = 0.f, tx = 0.f, ty = 0.f, tz = 0.f;
      if (tryGetPlayerPosition(sourcePlayerId, sx, sy, sz) &&
          tryGetTargetPosition(payload.targetType, payload.targetId, tx, ty, tz)) {
        const float distM = std::sqrt(distanceSquared2D(sx, sy, tx, ty)) / 100.f;
        const float maxM =
            (payload.targetType == static_cast<uint8_t>(CombatTargetType::Npc)
                 ? effectiveMaxRangeVsNpc(static_cast<float>(skill->rangeMax))
                 : effectiveMaxRangeVsPlayer(static_cast<float>(skill->rangeMax))) /
            100.f;
        char buf[96];
        std::snprintf(buf, sizeof(buf), "Alvo muito distante (%.0fm, alcance %.0fm)", distM, maxM);
        rangeMsg = buf;
      }
    }
    sendSkillCastRejected(sourcePlayerId, payload.skillId, rangeFail, rangeMsg);
    return;
  }

  Combat::SkillUseRequest req;
  req.skillId = payload.skillId;
  req.sourcePlayerId = sourcePlayerId;
  req.skillRank = rank;
  if (payload.targetType == static_cast<uint8_t>(CombatTargetType::Player)) {
    req.targetPlayerId = payload.targetId;
  }

  const auto validation = skillService_->validateSkillUse(sourceState, req);
  if (!validation.isValid) {
    // Gameplay (stun/silence/mana/cooldown): o cliente já recebe o 105 — não é anomalia.
    Core::Logger::getInstance().debug("[CombatCoreEngine] skill cast rejeitado: {}", validation.errorCode);
    sendSkillCastRejected(sourcePlayerId, payload.skillId,
                          rejectReasonFromErrorCode(validation.errorCode), validation.errorMessage);
    return;
  }
  }  // !hitOnly

  Combat::SkillData rankedSkill = *skill;
  rankedSkill.effects = skill->buildEffectsForRank(rank);
  rankedSkill.durationMs = skill->getEffectiveDurationMs(rank);
  rankedSkill.powerCoef = skill->getEffectivePowerCoef(rank);
  rankedSkill.resourceCost = skill->getEffectiveResourceCost(rank);
  rankedSkill.cooldownMs = skill->getEffectiveCooldownMs(rank);
  appendLegacyInterruptEffect(rankedSkill);

  if (!hitOnly) {
  const bool isHealPrecheck =
      !skillHasEffectType(*skill, Combat::EffectType::DAMAGE, rank) &&
      ((skill->type == Combat::SkillType::HOT) ||
       skillHasEffectType(*skill, Combat::EffectType::HEAL, rank));
  const bool healOnCasterOnly =
      skill->target == Combat::TargetType::SELF ||
      (skill->target == Combat::TargetType::ALLY && payload.targetId == sourcePlayerId);
  if (isHealPrecheck && rankedSkill.effects.size() == 1 && healOnCasterOnly && haveSource &&
      sourceState.buffedStats.currentHealth >= sourceState.buffedStats.maxHealth) {
    // Possível cache stale pós-equip: recarrega stats e reavalia uma vez.
    if (stateLoader_ && stateLoader_->reloadStatsPreservingVitals(sourcePlayerId) &&
        stateLoader_->tryGetCachedState(sourcePlayerId, sourceState)) {
      haveSource = true;
    }
    if (haveSource &&
        sourceState.buffedStats.currentHealth >= sourceState.buffedStats.maxHealth) {
      Core::Logger::getInstance().info(
          "[CombatCoreEngine] HEAL rejeitado player={} skill={} motivo=HP_cheio", sourcePlayerId,
          payload.skillId);
      sendSkillCastRejected(sourcePlayerId, payload.skillId, SkillCastRejectReason::CannotCast,
                            "HP cheio");
      return;
    }
  }

  skillService_->startCooldown(sourcePlayerId, payload.skillId, skill->getEffectiveCooldownMs(rank));

  const uint16_t effectiveManaCost = skill->getEffectiveResourceCost(rank);
  const int32_t manaCharged =
      skill->resourceType == Combat::ResourceType::MANA ? static_cast<int32_t>(effectiveManaCost) : 0;
  if (skill->resourceType == Combat::ResourceType::MANA && effectiveManaCost > 0) {
    const int32_t cost = static_cast<int32_t>(effectiveManaCost);
    const int32_t knownMana = haveSource ? sourceState.buffedStats.currentMana : -1;
    const int32_t knownHealth = haveSource ? sourceState.buffedStats.currentHealth : -1;
    deductPlayerMana(sourcePlayerId, cost, knownHealth, knownMana);
    if (haveSource) {
      sourceState.buffedStats.currentMana = std::max(0, sourceState.buffedStats.currentMana - cost);
      sourceState.baseStats.currentMana = sourceState.buffedStats.currentMana;
    }
  }

  std::string anim, vfx, sfx, hitVfx;
  loadSkillAnimPaths(payload.skillId, anim, vfx, sfx, hitVfx);

  SkillCastBroadcastPayload castBroadcast;
  castBroadcast.sourcePlayerId = sourcePlayerId;
  castBroadcast.skillId = payload.skillId;
  castBroadcast.targetId = payload.targetId;
  castBroadcast.castTimeMs = skill->castTimeMs;
  castBroadcast.castAnimPath = anim;
  castBroadcast.vfxPath = vfx;
  castBroadcast.sfxPath = sfx;
  castBroadcast.hitVfxPath = hitVfx;
  castBroadcast.skillName = skill->skillName;  // A11a: barra de conjuração dos outros clientes
  castBroadcast.targetType = payload.targetType == 0
                                 ? static_cast<uint8_t>(CombatTargetType::Player)
                                 : payload.targetType;
  // F2 (fases do golpe): contato = cast time (é quando o hit é agendado) ou, na skill instantânea, o
  // "Contato do golpe" do clipe (só visual: o dano já chegou). 0 = marca do clipe / padrão no cliente.
  castBroadcast.hasStrike = true;
  castBroadcast.contactMs = static_cast<uint16_t>(
      std::min<uint32_t>(skill->castTimeMs > 0 ? skill->castTimeMs : skill->hitWindowMs, 5000));
  castBroadcast.linkMs = skill->linkMs;
  castBroadcast.cancelMs = skill->cancelMs;
  castBroadcast.strikeFlags = skill->superArmor ? kStrikeFlagSuperArmor : 0;
  // A7: super armor vale até o contato (+ folga do hit).
  if (skill->superArmor) notePlayerSuperArmor(sourcePlayerId, castBroadcast.contactMs + 300u);
  startSkillDefense(sourcePlayerId, *skill);  // A8: guarda frontal e i-frames da skill
  if (isShapedHostileSkill(*skill) || skill->isLob()) {
    // Trailing do 97: VFX orientado nos outros clientes e telegraph quando há cast time.
    // A10: o arremesso (também a poção de aliado) mostra o círculo no ponto do pouso.
    fillBroadcastAim(castBroadcast, *skill, payload.targetX, payload.targetY, payload.targetZ,
                     payload.aimYawDeg);
    if (!isShapedHostileSkill(*skill)) castBroadcast.telegraphKind = 1;  // poção: círculo de suporte
  } else if (skill->target == Combat::TargetType::AREA_ALLY ||
             (skill->target == Combat::TargetType::PARTY && skill->areaRadius > 0)) {
    // Buff/cura em área: círculo no caster com o raio real (telegraph de suporte, verde no cliente).
    float cx = 0.f, cy = 0.f, cz = 0.f;
    if (tryGetPlayerPosition(sourcePlayerId, cx, cy, cz)) {
      castBroadcast.aimMode = static_cast<uint8_t>(Combat::AimMode::SELF_CIRCLE);
      castBroadcast.aimX = cx;
      castBroadcast.aimY = cy;
      castBroadcast.aimZ = cz;
      // Mesmo fallback do efeito de grupo (500 uu quando area_radius = 0).
      castBroadcast.areaRadius = static_cast<uint16_t>(skill->areaRadius > 0 ? skill->areaRadius : 500);
      castBroadcast.telegraphKind = 1;
    }
  }
  broadcastSkillCast(castBroadcast);

  // Quests v2: cast aceito (mana/CD pagos) conta para use_skill.
  if (questProgressService_) {
    QuestEvent ev;
    ev.kind = QuestObjectiveKind::UseSkill;
    ev.key = payload.skillId;
    questProgressService_->onEvent(sourcePlayerId, ev);
  }

  if (skill->type == Combat::SkillType::REACTION) {
    armReactionSkill(sourcePlayerId, rankedSkill);
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] SkillCast REACTION armada player={} skill={}", sourcePlayerId,
        payload.skillId);
    return;
  }

  // Sem commit-early: cada hit pendente dispara no seu executeAtMs (castTimeMs).
  // Commitar cedo comprimia vários 103 no mesmo instante (rajada/cascata).
  // Fase B: o cast pendente pode ser cancelado por movimento (sem move cast),
  // CC ou INTERRUPT — ver interruptPlayerCast / checkCastMovementCancels.
  if (skill->castTimeMs > 0) {
    // Salto: decola no meio do cast e o dano sai no pouso (antes: batia e só então saltava).
    const uint32_t leapTakeoff =
        skill->aimMode == Combat::AimMode::LEAP ? skill->effectiveLeapTakeoffMs() : 0;
    scheduleSkillHit(sourcePlayerId, payload, skill->castTimeMs, manaCharged,
                     skill->canMoveWhileCasting, leapTakeoff);
    return;
  }
  }  // !hitOnly

  // A10 (aim_mode 8): o arremesso sai agora e a skill só resolve no pouso (landLobProjectile).
  if (skill->isLob() && !g_lobLanded) {
    spawnLobProjectile(sourcePlayerId, payload, *skill, rank);
    return;
  }
  // A10 (aim_mode 9): o feixe começa agora e acerta em ticks (tickChannels) enquanto canaliza.
  if (skill->isBeam()) {
    startChannel(sourcePlayerId, payload, *skill, rank);
    return;
  }

  // R4: AREA com range_max = 0 é centrada no próprio caster (Pisotear, Desafio, Onda do
  // Vazio...), mesmo com um alvo selecionado.
  std::unique_ptr<AreaCenterScope> selfAreaCenter;
  const bool shapedHostile = isShapedHostileSkill(*skill);
  if (!shapedHostile && skill->target == Combat::TargetType::AREA && skill->rangeMax == 0) {
    float cx = 0.f, cy = 0.f, cz = 0.f;
    if (tryGetPlayerPosition(sourcePlayerId, cx, cy, cz)) {
      payload.targetX = cx;
      payload.targetY = cy;
      payload.targetZ = cz;
      payload.targetId = 0;
      selfAreaCenter = std::make_unique<AreaCenterScope>(cx, cy, cz);
    }
  }

  // R4: skill hostil quebra a furtividade do caster; o golpe ainda conta como "saindo dela"
  // (condição crit_if_stealthed).
  const bool casterWasStealthed = haveSource && sourceState.isStealthed;
  if (casterWasStealthed && (skill->target == Combat::TargetType::ENEMY ||
                             skill->target == Combat::TargetType::AREA)) {
    if (breakPlayerStealth(sourcePlayerId)) armAmbush(sourcePlayerId);  // A10: emboscada do Assassin
  }
  CasterStealthScope casterStealthScope(casterWasStealthed);

  // Skill shot (aim_mode 1–7): a forma decide os alvos (PLANO_SKILL_SHOT.md §5).
  if (shapedHostile) {
    if (!haveSource && skillHasDamageEffect(rankedSkill)) {
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] SkillShot ABORTADO: estado do caster indisponível player={} skill={}",
          sourcePlayerId, payload.skillId);
      return;
    }
    resolveShapedSkill(sourcePlayerId, payload, rankedSkill, rank, skill->getRankBonusFactor(rank),
                       sourceState, haveSource);
    return;
  }

  // Skill com DAMAGE nunca vira "cura": HEAL/HOT dela são efeitos roteados (ex.: no caster).
  const bool hasDamageEffect = skillHasEffectType(*skill, Combat::EffectType::DAMAGE, rank);
  const bool isHeal = !hasDamageEffect &&
                      ((skill->type == Combat::SkillType::HOT) ||
                       skillHasEffectType(*skill, Combat::EffectType::HEAL, rank) ||
                       skillHasEffectType(*skill, Combat::EffectType::HOT, rank));
  const bool isBuffOnly = !isHeal && !rankedSkill.effects.empty() && !hasDamageEffect;

  // R1: rankedSkill.effects já vem escalado pelo rank (buildEffectsForRank). Aqui só entra o
  // ajuste fino do power_coef_bonus da tabela skill_rank_scaling (1.0 sem bônus).
  const float rankFactor = skill->getRankBonusFactor(rank);

  int32_t totalDamage = 0;
  bool castCrit = false;

  if (isHeal) {
    using TT = Combat::TargetType;
    const bool effectOnSelf = (skill->target == TT::SELF || skill->target == TT::PARTY);
    // Alvo da cura: player alvo válido; senão o próprio caster (nunca um id de NPC).
    const uint32_t healTargetId =
        (!effectOnSelf && payload.targetType == static_cast<uint8_t>(CombatTargetType::Player) &&
         payload.targetId > 0)
            ? payload.targetId
            : sourcePlayerId;

    std::vector<uint32_t> healTargets;
    if (skill->target == TT::PARTY || skill->target == TT::AREA_ALLY) {
      // Grupo sempre inclui o caster (solo = só ele).
      std::vector<uint32_t> members = resolveFriendlyGroup(sourcePlayerId);
      if (std::find(members.begin(), members.end(), sourcePlayerId) == members.end()) {
        members.push_back(sourcePlayerId);
      }
      float cx = 0.f, cy = 0.f, cz = 0.f;
      bool haveCenter = tryGetPlayerPosition(sourcePlayerId, cx, cy, cz);
      // A10: poção arremessada — o raio conta do pouso, e o próprio caster só cura se estiver nele.
      const bool lobCenter = g_lobLanded && g_hasAreaCenter;
      if (lobCenter) {
        cx = g_areaCenterX;
        cy = g_areaCenterY;
        cz = g_areaCenterZ;
        haveCenter = true;
      }
      const float radius = skill->areaRadius > 0 ? static_cast<float>(skill->areaRadius) : 500.f;
      for (uint32_t memberId : members) {
        // AREA_ALLY sempre mede o raio; PARTY só quando a skill tem area_radius.
        const bool useRadius = skill->target == TT::AREA_ALLY || skill->areaRadius > 0;
        if (useRadius && (memberId != sourcePlayerId || lobCenter) && haveCenter) {
          float px = 0.f, py = 0.f, pz = 0.f;
          if (!tryGetPlayerPosition(memberId, px, py, pz) ||
              distanceSquared3D(cx, cy, cz, px, py, pz) > radius * radius) {
            continue;
          }
        }
        healTargets.push_back(memberId);
      }
    } else {
      healTargets.push_back(healTargetId);
      if (skill->target == TT::ALLY && skill->includeCaster && healTargetId != sourcePlayerId) {
        healTargets.push_back(sourcePlayerId);
      }
    }

    bool anyHealApplied = false;
    for (uint32_t tgtId : healTargets) {
      Combat::CharacterState tgtState;
      if (!stateLoader_ || !stateLoader_->getCachedOrWarm(tgtId, tgtState)) {
        continue;
      }
      if (tgtState.buffedStats.currentHealth >= tgtState.buffedStats.maxHealth) {
        continue;
      }
      const int32_t healDelta =
          computeInstantHealDelta(rankedSkill, rank, sourceState, tgtState, haveSource);
      if (healDelta <= 0) continue;
      if (applyPlayerDamage(sourcePlayerId, tgtId, healDelta, static_cast<uint8_t>(CombatReason::Heal),
                            false)) {
        writeCombatLog(sourcePlayerId, tgtId, payload.skillId, "HEAL", healDelta, false, 0);
        Core::Logger::getInstance().info(
            "[CombatCoreEngine] HEAL player={} delta={} target={} skill={}", sourcePlayerId,
            healDelta, tgtId, payload.skillId);
        anyHealApplied = true;
      }
    }
    if (!anyHealApplied) {
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] HEAL sem efeito player={} skill={} (alvos com HP cheio ou invalidos)",
          sourcePlayerId, payload.skillId);
    }
  } else if (!isBuffOnly) {
    if (!haveSource) {
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] SkillCast ABORTADO: loadPlayerState falhou player={} skill={} "
          "(fallback powerCoef/2 desativado)",
          sourcePlayerId, payload.skillId);
      return;
    }

    if (skill->target == Combat::TargetType::AREA) {
      // Área: dano em todos os inimigos no raio do ponto alvo (máx. kMaxAreaTargets).
      float cx = payload.targetX, cy = payload.targetY, cz = payload.targetZ;
      if (cx == 0.f && cy == 0.f && cz == 0.f) {
        if (payload.targetId == 0 ||
            !tryGetTargetPosition(payload.targetType, payload.targetId, cx, cy, cz)) {
          tryGetPlayerPosition(sourcePlayerId, cx, cy, cz);
        }
      }
      const float radius = skill->areaRadius > 0 ? static_cast<float>(skill->areaRadius) : 300.f;
      const auto areaTargets =
          collectAreaEnemies(sourcePlayerId, cx, cy, cz, radius, kMaxAreaTargets);
      std::pair<uint8_t, uint32_t> firstHit{0, 0};
      bool anyCrit = false;
      for (const auto& [tType, tId] : areaTargets) {
        const SkillDamageOutcome hit = resolveSkillDamageOnTarget(
            sourcePlayerId, tType, tId, rankedSkill, rankFactor, sourceState, true);
        totalDamage += hit.damage;
        if (hit.damage > 0 && firstHit.second == 0) firstHit = {tType, tId};
        anyCrit = anyCrit || hit.crit;
      }
      applyLifesteal(sourcePlayerId, sourceState, totalDamage);
      AreaCenterScope areaCenter(cx, cy, cz);
      applySkillEffects(sourcePlayerId, payload.targetType, payload.targetId, rankedSkill,
                        sourceState, haveSource, totalDamage);
      if (firstHit.second != 0) {
        onSetOwnerDealtHit(sourcePlayerId, firstHit.first, firstHit.second, anyCrit);
      }
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] SkillCast AREA player={} skill={} rank={} alvos={} dano={}",
          sourcePlayerId, payload.skillId, static_cast<int>(rank), areaTargets.size(),
          totalDamage);
      return;
    }

    Combat::CharacterState probe;
    bool probeIsPlayer = false;
    if (!buildDefenderState(payload.targetType, payload.targetId, probe, probeIsPlayer)) {
      Core::Logger::getInstance().warn(
          "[CombatCoreEngine] skill {} sem alvo válido (target={})", payload.skillId, payload.targetId);
      return;
    }
    const SkillDamageOutcome hit = resolveSkillDamageOnTarget(
        sourcePlayerId, payload.targetType, payload.targetId, rankedSkill, rankFactor, sourceState,
        true);
    if (hit.reactionDodge) {
      // Reação do alvo anulou o dano; efeitos seguem (comportamento anterior).
      applySkillEffects(sourcePlayerId, payload.targetType, payload.targetId, rankedSkill,
                        sourceState, haveSource);
      return;
    }
    if (hit.missed) {
      Core::Logger::getInstance().debug("[CombatCoreEngine] SkillCast MISS player={} skill={} target={}",
                                        sourcePlayerId, payload.skillId, payload.targetId);
      return;
    }
    totalDamage = hit.damage;
    castCrit = hit.crit;
    applyLifesteal(sourcePlayerId, sourceState, totalDamage);
  }

  // DOT/HOT e demais efeitos persistentes da skill (effects_json).
  applySkillEffects(sourcePlayerId, payload.targetType, payload.targetId, rankedSkill, sourceState,
                    haveSource, totalDamage);
  if (totalDamage > 0 && payload.targetId != 0) {
    onSetOwnerDealtHit(sourcePlayerId, payload.targetType, payload.targetId, castCrit);
  }

  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] SkillCast player={} skill={} rank={} targetType={} target={} dano={}",
      sourcePlayerId, payload.skillId, static_cast<int>(rank), payload.targetType, payload.targetId,
      totalDamage);
}

CombatCoreEngine::SkillDamageOutcome CombatCoreEngine::resolveSkillDamageOnTarget(
    uint32_t sourcePlayerId, uint8_t targetType, uint32_t targetId, const Combat::SkillData& skill,
    float rankFactor, const Combat::CharacterState& source, bool reportMiss) {
  SkillDamageOutcome out;
  // F1: o 92/103 deste acerto leva o tremor/hit-stop da skill (Manager → Skills).
  const ImpactFeelScope feelScope(impactFeelForSkill(skill, /*npcSource=*/false));
  Combat::CharacterState defender;
  bool defenderIsPlayer = false;
  if (!buildDefenderState(targetType, targetId, defender, defenderIsPlayer)) {
    out.missed = true;
    return out;
  }
  const bool targetIsNpc = (targetType == static_cast<uint8_t>(CombatTargetType::Npc));

  auto& calc = Combat::CombatCalculator::getInstance();
  if (!calc.rollHit(calc.calculateHitChance(source, defender))) {
    if (reportMiss) broadcastMiss(targetType, targetId, sourcePlayerId);
    out.missed = true;
    return out;
  }
  if (defenderIsPlayer && targetId > 0 && reactionEngine_ &&
      reactionEngine_->onPlayerHitReceived(targetId, sourcePlayerId)) {
    broadcastMiss(targetType, targetId, sourcePlayerId, /*triggerDodgeReaction=*/false);
    out.missed = true;
    out.reactionDodge = true;
    return out;
  }

  // A6: costas/flanco do caster em relação ao alvo (posição atual) → dano, crítico e condições.
  PositionBonus::ClassBonus posBonus;
  const PositionBonus::HitPosition hitPos = resolveHitPosition(
      sourcePlayerId, static_cast<uint32_t>(source.classId), targetType, targetId, nullptr, posBonus);
  currentImpactFeel().position = static_cast<uint8_t>(hitPos);
  // A8: crítico do contra-ataque (esquiva perfeita), gasto nesta skill.
  const int16_t counterCrit = consumeCounterCrit(sourcePlayerId);

  // Um hit por efeito DAMAGE (ex.: Ataque Duplo = 2 x 110%). Condição desconhecida = não aplica.
  int hitIndex = 0;
  bool skillGuarded = false;  // A7
  for (const auto& eff : skill.effects) {
    if (eff.effectType != Combat::EffectType::DAMAGE) continue;
    if (!damageEffectConditionsMet(eff, source, defender, hitPos)) {
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] DAMAGE da skill {} ignorado: condição não atendida", skill.skillId);
      continue;
    }
    if (hitIndex > 0) {
      // Vida/escudo atualizados para o próximo hit; alvo morto encerra a sequência.
      if (!buildDefenderState(targetType, targetId, defender, defenderIsPlayer)) break;
    }

    Combat::SkillData hitSkill = skill;
    hitSkill.rankScalings.clear();
    if (eff.valuePercent > 0) {
      hitSkill.powerCoef = static_cast<uint16_t>(std::clamp<long>(
          std::lround(static_cast<double>(eff.valuePercent) * rankFactor), 1L, 65535L));
    }
    hitSkill.forceCrit =
        eff.conditions.is_object() &&
        (eff.conditions.value("guaranteed_crit", false) ||
         // R4: crítico garantido saindo da furtividade (Golpe nas Sombras).
         (g_casterWasStealthed && eff.conditions.value("crit_if_stealthed", false)));
    hitSkill.positionDamagePct = static_cast<int16_t>(PositionBonus::damagePctFor(hitPos, posBonus));
    hitSkill.extraCritPct = static_cast<int16_t>(PositionBonus::critPctFor(hitPos, posBonus) + counterCrit);
    applyAmbushToHit(sourcePlayerId, hitPos == PositionBonus::HitPosition::Back, hitSkill.positionDamagePct,
                     hitSkill.extraCritPct);
    const Combat::DamageBreakdown bd =
        calc.calculateDamageByType(source, defender, hitSkill, 1, defenderIsPlayer);
    const int32_t damage = bd.finalDamage + std::max(0, eff.valueFlat);
    const bool isCrit = (bd.critMultiplier != 100);
    const int32_t doubleBonus =
        hitIndex == 0 ? computeDoubleBonus(source, defender, true, damage) : 0;
    const int32_t total = damage + doubleBonus;
    const bool isDouble = doubleBonus > 0;
    ++hitIndex;

    if (targetIsNpc) {
      if (!npcManager_ || total <= 0) continue;
      bool dummyCrit = false;
      bool npcDied = false;
      const int32_t adjustedTotal =
          adjustPoiseIncomingDamage(static_cast<uint8_t>(CombatTargetType::Npc), targetId, total);  // A7
      if (adjustedTotal <= 0) continue;
      const int32_t applied = npcManager_->applyDamage(targetId, -adjustedTotal, dummyCrit, &npcDied);
      if (applied != 0 || npcDied) {
        NpcCombatEventPayload evt;
        evt.npcId = targetId;
        evt.sourcePlayerId = sourcePlayerId;
        evt.delta = applied;
        evt.reason = static_cast<uint8_t>(CombatReason::Skill);
        evt.isCrit = isCrit ? 1 : 0;
        evt.isDouble = isDouble ? 1 : 0;
        broadcastNpcCombatEvent(evt);
        handleNpcDamageResult(targetId, applied, npcDied, sourcePlayerId);
        out.damage += std::abs(applied);
        out.crit = out.crit || isCrit;
      }
      if (npcDied) break;
    } else {
      if (bd.shieldAbsorbed > 0) consumePlayerShield(targetId, bd.shieldAbsorbed);
      // A3: guarda erguida do alvo (bloqueio/parry/quebra).
      const int32_t taken =
          applyGuardToIncoming(targetId, static_cast<uint8_t>(CombatTargetType::Player), sourcePlayerId, total);
      if (taken < total) skillGuarded = true;  // A7: guarda segurou parte = sem equilíbrio
      if (taken != 0 &&
          applyPlayerDamage(sourcePlayerId, targetId, -taken,
                            static_cast<uint8_t>(CombatReason::Skill), isCrit, isDouble)) {
        writeCombatLog(sourcePlayerId, targetId, skill.skillId, isDouble ? "DOUBLE" : "DAMAGE",
                       taken, isCrit, bd.overkill);
        out.damage += taken;
        out.crit = out.crit || isCrit;
      }
    }
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] SkillCast dmg player={} skill={} hit={} target={} powerCoef={} "
        "dano={} crit={} double={}",
        sourcePlayerId, skill.skillId, hitIndex, targetId, hitSkill.powerCoef, total,
        isCrit ? 1 : 0, isDouble ? 1 : 0);
  }
  if (!targetIsNpc && out.damage > 0) {
    fireSetProcs(SetTrigger::OnHitTaken, targetId, static_cast<uint8_t>(CombatTargetType::Player),
                 sourcePlayerId);
  }
  // A7: equilíbrio uma vez por skill (não por hit), só sem guarda no meio.
  if (out.damage > 0 && !skillGuarded) {
    applyPoiseHit(targetType, targetId, static_cast<uint8_t>(CombatTargetType::Player), sourcePlayerId,
                  skillPoiseDamage(skill));
  }
  return out;
}

void CombatCoreEngine::onSetOwnerDealtHit(uint32_t ownerId, uint8_t targetType, uint32_t targetId,
                                          bool crit) {
  fireSetProcs(SetTrigger::OnHit, ownerId, targetType, targetId);
  if (crit) fireSetProcs(SetTrigger::OnCrit, ownerId, targetType, targetId);
}

void CombatCoreEngine::fireSetProcs(SetTrigger trigger, uint32_t ownerId, uint8_t otherType,
                                    uint32_t otherId) {
  if (g_inSetProc || !itemSets_ || ownerId == 0) return;
  const ItemSetService::ProcList procs = itemSets_->procsOf(ownerId);
  if (!procs) return;
  const bool otherIsNpc = otherType == static_cast<uint8_t>(CombatTargetType::Npc);
  const int64_t nowMs = Core::steadyNowMs();
  for (const auto& bonus : *procs) {
    if (bonus.trigger != trigger) continue;
    if (otherId != 0 && !ItemSetRules::matchesOnlyVs(bonus.onlyVs, otherIsNpc)) continue;
    if (!itemSets_->isReady(ownerId, bonus.bonusId, nowMs)) continue;
    if (trigger == SetTrigger::OnLowHealth) {
      Combat::CharacterState owner;
      if (!stateLoader_ || !stateLoader_->tryGetCachedState(ownerId, owner) ||
          healthPercentOf(owner) >= bonus.healthThresholdPercent) {
        continue;
      }
    }
    if (!ItemSetRules::rollPasses(bonus, rollPercent())) continue;
    itemSets_->startCooldown(ownerId, bonus.bonusId, nowMs, bonus.cooldownMs);
    executeSetProc(bonus, trigger, ownerId, otherType, otherId);
  }
}

void CombatCoreEngine::executeSetProc(const SetBonus& bonus, SetTrigger trigger, uint32_t ownerId,
                                      uint8_t otherType, uint32_t otherId) {
  Combat::CharacterState owner;
  if (!stateLoader_ || !stateLoader_->getCachedOrWarm(ownerId, owner)) return;
  overlayRuntimeBuffs(ownerId, owner);
  if (!owner.isAlive || owner.buffedStats.currentHealth <= 0) return;

  SetProcScope scope;
  const uint8_t playerType = static_cast<uint8_t>(CombatTargetType::Player);
  const uint8_t npcType = static_cast<uint8_t>(CombatTargetType::Npc);
  const bool onEnemy = bonus.target == SetEffectTarget::Target;
  // Alvo direto: precisa existir e ser hostil (duelo, arena, PvP livre ou monstro).
  if (onEnemy && (otherId == 0 ||
                  (otherType == playerType &&
                   (otherId == ownerId || !canAffectPlayer(ownerId, otherId, true))))) {
    return;
  }

  // Centro: no alvo quando o golpe é do dono; no próprio dono nos gatilhos defensivos.
  tryGetPlayerPosition(ownerId, owner.posX, owner.posY, owner.posZ);
  float cx = owner.posX, cy = owner.posY, cz = owner.posZ;
  if (onEnemy || trigger == SetTrigger::OnHit || trigger == SetTrigger::OnCrit) {
    if (otherType == npcType) {
      // findInstance direto: o golpe pode ter matado o monstro e a explosão sai do corpo dele.
      const NpcRuntimeInstance* npc = npcManager_ ? npcManager_->findInstance(otherId) : nullptr;
      if (npc) {
        cx = npc->x;
        cy = npc->y;
        cz = npc->z;
      }
    } else if (otherId != 0) {
      tryGetPlayerPosition(otherId, cx, cy, cz);
    }
  }

  const bool magic = owner.buffedStats.magicAttack > owner.buffedStats.physicalAttack;
  const Combat::SkillData skill = ItemSetRules::buildProcSkill(bonus, magic);
  std::vector<std::pair<uint8_t, uint32_t>> targets;
  if (bonus.target == SetEffectTarget::Area) {
    const float radius = bonus.radius > 0 ? static_cast<float>(bonus.radius) : 300.f;
    targets = collectAreaEnemies(ownerId, cx, cy, cz, radius, kMaxAreaTargets);
    targets.erase(std::remove_if(targets.begin(), targets.end(),
                                 [&](const std::pair<uint8_t, uint32_t>& t) {
                                   return !ItemSetRules::matchesOnlyVs(bonus.onlyVs, t.first == npcType);
                                 }),
                  targets.end());
  } else if (onEnemy) {
    targets.emplace_back(otherType, otherId);
  }

  // O visual sai antes do efeito: o cliente toca junto com o número de dano.
  if (movementServer_) {
    SetEffectTriggeredPayload fx;
    fx.ownerId = ownerId;
    fx.placement = static_cast<uint8_t>(bonus.target == SetEffectTarget::Area ? SetEffectPlacement::Ground
                                        : onEnemy                             ? SetEffectPlacement::Target
                                                                              : SetEffectPlacement::Owner);
    fx.targetType = onEnemy ? otherType : playerType;
    fx.targetId = onEnemy ? otherId : ownerId;
    fx.x = cx;
    fx.y = cy;
    fx.z = cz;
    fx.radius = bonus.target == SetEffectTarget::Area ? bonus.radius : 0;
    fx.durationMs = static_cast<uint16_t>(std::min<uint32_t>(bonus.durationMs, 65535));
    fx.scalePercent = bonus.vfxScalePercent;
    fx.bonusId = bonus.bonusId;
    fx.setName = bonus.setName;
    fx.vfxPath = bonus.vfxPath;
    movementServer_->broadcastNearPlayer(ownerId, encodeSetEffectTriggered(fx));
  }

  if (bonus.effect == SetEffectKind::Damage) {
    Combat::CharacterState attacker = owner;
    attacker.buffedStats.doubleAttackRate = 0;  // o efeito é um golpe só
    for (const auto& [type, id] : targets) {
      resolveSkillDamageOnTarget(ownerId, type, id, skill, 1.f, attacker, true);
    }
  } else if (bonus.target == SetEffectTarget::Area) {
    ShapeTargetsScope shape(&targets);  // lista já filtrada por only_vs
    applySkillEffects(ownerId, otherType, otherId, skill, owner, true, 0);
  } else if (onEnemy) {
    applySkillEffects(ownerId, otherType, otherId, skill, owner, true, 0);
  } else {
    applySkillEffects(ownerId, playerType, ownerId, skill, owner, true, 0);
  }
  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] conjunto '{}' ativou: player={} bonus={} gatilho={} alvos={}", bonus.setName,
      ownerId, bonus.bonusId, static_cast<int>(trigger), targets.size());
}

std::vector<std::pair<uint8_t, uint32_t>> CombatCoreEngine::collectAreaEnemies(
    uint32_t sourcePlayerId, float cx, float cy, float cz, float radius, size_t maxTargets) {
  struct Candidate {
    uint8_t type;
    uint32_t id;
    float distSq;
  };
  std::vector<Candidate> candidates;
  const float radiusSq = radius * radius;
  if (npcManager_) {
    for (const auto& npc : npcManager_->getAllInstances()) {
      if (npc.isDead || !npc.isAttackable) continue;
      const float d = distanceSquared3D(cx, cy, cz, npc.x, npc.y, npc.z);
      if (d <= radiusSq) {
        candidates.push_back({static_cast<uint8_t>(CombatTargetType::Npc), npc.npcInstanceId, d});
      }
    }
  }
  if (movementServer_ && !g_npcSourceEffects) {
    std::unordered_set<uint32_t> party;
    for (uint32_t id : resolveFriendlyGroup(sourcePlayerId)) party.insert(id);
    for (const auto& [playerId, player] : movementServer_->getPlayerStates()) {
      if (playerId == sourcePlayerId || player.isDead || party.count(playerId) > 0) continue;
      if (!canAffectPlayer(sourcePlayerId, playerId, true)) continue;  // etapa 6: só hostis (duelo/PvP)
      const float d = distanceSquared3D(cx, cy, cz, player.x, player.y, player.z);
      if (d <= radiusSq) {
        candidates.push_back({static_cast<uint8_t>(CombatTargetType::Player), playerId, d});
      }
    }
  }
  std::sort(candidates.begin(), candidates.end(),
            [](const Candidate& a, const Candidate& b) { return a.distSq < b.distSq; });
  if (candidates.size() > maxTargets) candidates.resize(maxTargets);
  std::vector<std::pair<uint8_t, uint32_t>> out;
  out.reserve(candidates.size());
  for (const auto& c : candidates) out.emplace_back(c.type, c.id);
  return out;
}

int32_t CombatCoreEngine::scaleHealAmount(int32_t baseAmount, const Combat::SkillData& skill,
                                          const Combat::CharacterState& healer,
                                          bool haveHealer) const {
  int64_t amount = std::max(0, baseAmount);
  if (haveHealer) {
    // power_coef da skill de cura soma MAG_ATK do healer (0 = só a % do HP).
    if (skill.powerCoef > 0) {
      amount += static_cast<int64_t>(std::max(0, healer.buffedStats.magicAttack)) * skill.powerCoef / 100;
    }
    const int32_t bonus = std::clamp(healer.buffedStats.healingBonus, -90, 500);
    amount = amount * (100 + bonus) / 100;
  }
  return static_cast<int32_t>(std::clamp<int64_t>(amount, 0, INT32_MAX));
}

void CombatCoreEngine::applyLifesteal(uint32_t sourcePlayerId, const Combat::CharacterState& source,
                                      int32_t damage) {
  if (g_npcSourceEffects || sourcePlayerId == 0 || damage <= 0) return;
  const int32_t pct = std::clamp(source.buffedStats.lifestealPercent, 0, 100);
  if (pct <= 0) return;
  const int32_t heal = damage * pct / 100;
  if (heal > 0) {
    applyPlayerDamage(sourcePlayerId, sourcePlayerId, heal, static_cast<uint8_t>(CombatReason::Heal));
  }
}

void CombatCoreEngine::processBasicAttack(uint32_t sourcePlayerId, const BasicAttackPayload& payloadIn) {
  if (!movementServer_) return;

  BasicAttackPayload payload = payloadIn;
  // A3: atacar baixa a guarda erguida.
  lowerGuardForAction(sourcePlayerId);
  endChannel(sourcePlayerId, ChannelEndReason::Stopped);  // A10: o básico corta o feixe

  // Arena, etapa E2: espectador não ataca.
  if (arenaService_ && arenaService_->isSpectator(sourcePlayerId)) return;

  // Cast em curso: ataque básico descartado (sem reject, como no range).
  if (isPlayerCasting(sourcePlayerId)) {
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] basic attack descartado: player {} conjurando", sourcePlayerId);
    return;
  }

  // A13 (fim do clássico): todo básico de player é golpe action. Frame sem a flag (cliente antigo ou
  // adulterado) vira golpe por cápsula mirado no alvo; sem alvo válido é descartado. Assim o golpe de
  // alvo travado, que acertava sempre, deixa de existir.
  if ((payload.actionFlags & kBasicAttackFlagAction) == 0) {
    disambiguateTargetType(sourcePlayerId, payload.targetType, payload.targetId);
    float sx = 0.f, sy = 0.f, sz = 0.f, tx = 0.f, ty = 0.f, tz = 0.f;
    if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz) ||
        !tryGetTargetPosition(payload.targetType, payload.targetId, tx, ty, tz)) {
      return;
    }
    payload.actionFlags |= kBasicAttackFlagAction;
    payload.aimYawDeg = SkillShape::yawFromTo(sx, sy, tx, ty, 0.f);
    payload.viewDelayMs = 0;
  }

  // A1 (PLANO_COMBATE_ACTION_UE561): golpe action acerta quem estiver nas cápsulas; o alvo não importa.
  const bool isAction = (payload.actionFlags & kBasicAttackFlagAction) != 0;
  if (isAction) {
    payload.targetType = static_cast<uint8_t>(CombatTargetType::Player);
    payload.targetId = 0;
    endArenaSpawnProtection(sourcePlayerId);  // atacar encerra a proteção do renascimento
  } else {
    disambiguateTargetType(sourcePlayerId, payload.targetType, payload.targetId);
  }

  // Etapa 6 (PvP): ataque básico em jogador só se for hostil (duelo / PvP livre).
  if (!isAction && payload.targetType == static_cast<uint8_t>(CombatTargetType::Player) &&
      !canAffectPlayer(sourcePlayerId, payload.targetId, true)) {
    return;
  }
  if (payload.targetId != 0) {
    markPlayerInCombat(sourcePlayerId);  // canais (§7): atacar também segura a troca
    endArenaSpawnProtection(sourcePlayerId);  // atacar encerra a proteção do renascimento
  }

  Combat::CharacterState attacker;
  const bool haveAttacker = stateLoader_ && stateLoader_->getCachedOrWarm(sourcePlayerId, attacker);
  if (!haveAttacker || attacker.classId == 0) {
    Core::Logger::getInstance().warn("[CombatCoreEngine] class_id não encontrado para player {}", sourcePlayerId);
    return;
  }
  overlayRuntimeBuffs(sourcePlayerId, attacker);
  if (!attacker.isAlive || attacker.isStunned) return;

  const uint32_t classId = static_cast<uint32_t>(attacker.classId);

  auto it = basicAttacksByClass_.find(classId);
  if (it == basicAttacksByClass_.end()) {
    Core::Logger::getInstance().warn("[CombatCoreEngine] basic attack não definido para class {}", classId);
    return;
  }

  const BasicAttackDef& basic = it->second;

  if (!isAction && !validateBasicAttackRange(sourcePlayerId, payload.targetType, payload.targetId,
                                             basic.rangeMax)) {
    // Não reenviar opcode 100 (Destroy no cliente). Só 102 para corrigir XY sem sumir.
    if (payload.targetType == static_cast<uint8_t>(CombatTargetType::Npc) && npcManager_) {
      if (const NpcRuntimeInstance* inst = npcManager_->findInstance(payload.targetId)) {
        if (!inst->isDead) {
          broadcastNpcState(npcManager_->toStatePayload(*inst), inst->instanceId);
        }
      }
    }
    return;
  }

  // A10: soltura do golpe carregado. A carga é medida no relógio da zone (do 164 kind 2 até aqui); o cliente
  // só diz que soltou. Sem carga ativa (cancelada por estamina/CC) vira golpe normal.
  float chargeLvl = 0.f;
  int32_t chargeHeldMs = 0;
  int32_t furyChargeBonus = 0;
  {
    std::vector<uint8_t> chargeMsg;
    bool chargeEnded = false;
    {
      std::lock_guard<std::mutex> lock(actionMu_);
      const auto st = actionStates_.find(sourcePlayerId);
      if (st != actionStates_.end() && st->second.charge.active) {
        const int64_t now = Core::steadyNowMs();
        chargeHeldMs = static_cast<int32_t>(now - st->second.charge.startMs);
        const float lvl = ActionVitals::endCharge(st->second, now);
        if ((payload.actionFlags & kBasicAttackFlagCharged) != 0 && basic.chargeMaxMs > 0) {
          chargeLvl = std::max(lvl, 0.01f);
          if (lvl >= 0.999f) furyChargeBonus = ActionVitals::consumeFuryForCharge(st->second);
        }
        buildActionVitalsUnlocked(st->second, now, /*force=*/true, chargeMsg);
        chargeEnded = true;
      }
    }
    if (chargeEnded) {
      if (movementServer_ && !chargeMsg.empty()) movementServer_->sendToPlayer(sourcePlayerId, chargeMsg);
      broadcastGuardEvent(sourcePlayerId, GuardEventKind::ChargeEnded, 0, 0);
    }
  }
  const bool chargedRelease = chargeLvl > 0.f;
  if (chargedRelease) {
    payload.boostDamageMult = ActionVitals::chargeMult(chargeLvl, basic.chargeDamagePct) *
                              (1.f + static_cast<float>(furyChargeBonus) / 100.f);
    payload.boostPoiseMult = ActionVitals::chargeMult(chargeLvl, basic.chargePoisePct);
  }

  // A10: o golpe carregado não espera o cooldown do básico (o golpe do clique já saiu antes da carga), mas
  // precisa de carga mínima real (250 ms) para não virar atalho de spam.
  const bool cooldownOk = checkAndStampBasicCooldown(sourcePlayerId, basic.cooldownMs);
  if (!cooldownOk && !(chargedRelease && chargeHeldMs >= 250)) {
    Core::Logger::getInstance().debug("[CombatCoreEngine] basic attack em cooldown (player {})", sourcePlayerId);
    return;
  }
  // R4: atacar quebra a furtividade. A10: e arma a emboscada do Assassin.
  if (breakPlayerStealth(sourcePlayerId)) armAmbush(sourcePlayerId);

  BasicAttackBroadcastPayload atkBroadcast;
  atkBroadcast.sourcePlayerId = sourcePlayerId;
  atkBroadcast.classId = classId;
  atkBroadcast.targetId = payload.targetId;
  // F1: momento do contato do clipe (Manager → Skills → Ataque básico → hit_window_ms); 0 = 300.
  atkBroadcast.hitWindowMs = basic.hitWindowMs > 0 ? basic.hitWindowMs : 300;
  atkBroadcast.castAnimPath = resolveBasicAttackAnimPath(classId, basic.castAnimPath);
  // F3: a zone decide a etapa do combo (todos os clientes tocam o mesmo golpe). Cada etapa é um
  // path do cast_anim_path; o 5º golpe é só visual (sem multiplicador de dano).
  const size_t comboLen = countComboPaths(atkBroadcast.castAnimPath);
  if (chargedRelease) {
    // A10: o golpe carregado fica fora do combo (o cliente toca o charge_release da classe).
    atkBroadcast.comboStep = 0;
    atkBroadcast.chargePct = static_cast<uint8_t>(std::clamp(std::lround(chargeLvl * 100.f), 1L, 100L));
    if (chargeLvl * 100.f >= static_cast<float>(basic.chargeSuperArmorPct)) {
      notePlayerSuperArmor(sourcePlayerId, atkBroadcast.hitWindowMs + 300u);
    }
    Core::Logger::getInstance().debug(
        "[CombatCoreEngine] golpe carregado player={} carga={}% ({}ms) dano x{:.2f} equilíbrio x{:.2f} fúria +{}%",
        sourcePlayerId, static_cast<int>(atkBroadcast.chargePct), chargeHeldMs, payload.boostDamageMult,
        payload.boostPoiseMult, furyChargeBonus);
  } else if (comboLen > 1) {
    const uint32_t resetMs = std::max<uint32_t>(currentFeelTuning().sync.comboResetMs, basic.cooldownMs + 200);
    const uint8_t step = advanceBasicCombo(sourcePlayerId, comboLen, resetMs);
    atkBroadcast.comboStep = step;
    if (step < basic.comboHitMs.size() && basic.comboHitMs[step] > 0) {
      atkBroadcast.hitWindowMs = basic.comboHitMs[step];
    }
  }
  atkBroadcast.vfxPath = basic.vfxPath;
  atkBroadcast.sfxPath = basic.sfxPath;
  atkBroadcast.hitVfxPath = basic.hitVfxPath;
  // F2: fases do golpe (0 = automático no cliente: marca do clipe ou contato + padrão).
  atkBroadcast.linkMs = basic.linkMs;
  atkBroadcast.cancelMs = basic.cancelMs;
  if (isAction) {
    atkBroadcast.aimYawDeg = payload.aimYawDeg;
    // A5/A6: alcance e arco das cápsulas (cone no chão + brilho do parry no cliente de quem apanha).
    {
      const StrikeHit::Step caps = basicHitCapsules(classId, atkBroadcast.comboStep, basic.rangeMax);
      atkBroadcast.strikeReach = static_cast<uint16_t>(std::clamp(StrikeHit::maxReach(caps), 0.f, 65535.f));
      atkBroadcast.strikeArcDeg = static_cast<uint16_t>(StrikeHit::approxArcDeg(caps));
    }
    // Depuração (Manager → Fórmulas → Combate action): cápsulas do golpe para o cliente desenhar.
    if (currentFeelTuning().actionDebugShapes) {
      atkBroadcast.hitShapesJson =
          StrikeHit::stepToJson(basicHitCapsules(classId, atkBroadcast.comboStep, basic.rangeMax));
    }
  }
  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] BasicAttack anim class={} path={} vfx={}", classId,
      atkBroadcast.castAnimPath, atkBroadcast.vfxPath);
  broadcastBasicAttack(atkBroadcast);

  // F2: o dano sai no contato do golpe (como as skills com cast time). Assim o dash na antecipação
  // cancela sem dano, e animação, número e tremor usam o mesmo relógio. Nunca depois do próximo golpe.
  if (currentFeelTuning().basicHitAtContact) {
    const uint32_t cap = basic.cooldownMs > 100 ? basic.cooldownMs - 50 : basic.cooldownMs;
    scheduleBasicHit(sourcePlayerId, payload, std::min(atkBroadcast.hitWindowMs, cap), atkBroadcast.comboStep);
    return;
  }
  resolveBasicAttackHit(sourcePlayerId, payload, atkBroadcast.comboStep);
}

void CombatCoreEngine::scheduleBasicHit(uint32_t sourcePlayerId, const BasicAttackPayload& payload,
                                        uint32_t delayMs, uint8_t comboStep) {
  PendingBasicHit hit;
  hit.sourcePlayerId = sourcePlayerId;
  hit.payload = payload;
  hit.comboStep = comboStep;
  hit.executeAtMs = Core::steadyNowMs() + static_cast<int64_t>(delayMs);
  std::lock_guard<std::mutex> lock(pendingBasicHitsMu_);
  // Um golpe por vez: o anterior que ainda não encostou é resolvido junto (não se perde dano).
  for (PendingBasicHit& h : pendingBasicHits_) {
    if (h.sourcePlayerId == sourcePlayerId) {
      h.executeAtMs = std::min(h.executeAtMs, hit.executeAtMs);
    }
  }
  pendingBasicHits_.push_back(hit);
}

bool CombatCoreEngine::cancelPendingBasicHit(uint32_t sourcePlayerId) {
  if (sourcePlayerId == 0) return false;
  std::lock_guard<std::mutex> lock(pendingBasicHitsMu_);
  const auto before = pendingBasicHits_.size();
  pendingBasicHits_.erase(std::remove_if(pendingBasicHits_.begin(), pendingBasicHits_.end(),
                                         [sourcePlayerId](const PendingBasicHit& h) {
                                           return h.sourcePlayerId == sourcePlayerId;
                                         }),
                          pendingBasicHits_.end());
  return pendingBasicHits_.size() != before;
}

void CombatCoreEngine::tickPendingBasicHits(int64_t nowMs) {
  std::vector<PendingBasicHit> due;
  {
    std::lock_guard<std::mutex> lock(pendingBasicHitsMu_);
    if (pendingBasicHits_.empty()) return;
    for (auto it = pendingBasicHits_.begin(); it != pendingBasicHits_.end();) {
      if (it->executeAtMs <= nowMs) {
        due.push_back(*it);
        it = pendingBasicHits_.erase(it);
      } else {
        ++it;
      }
    }
  }
  // Dano no worker (nunca no tick da zone), na ordem em que os golpes venceram.
  for (const PendingBasicHit& hit : due) {
    const uint32_t src = hit.sourcePlayerId;
    const BasicAttackPayload payload = hit.payload;
    const uint8_t step = hit.comboStep;
    enqueueWorldOp([this, src, payload, step]() { resolveBasicAttackHit(src, payload, step); });
  }
}

void CombatCoreEngine::resolveBasicAttackHit(uint32_t sourcePlayerId, const BasicAttackPayload& payload,
                                             uint8_t comboStep) {
  // A1: golpe action resolve pelas cápsulas, não pelo alvo.
  if ((payload.actionFlags & kBasicAttackFlagAction) != 0) {
    resolveActionBasicHit(sourcePlayerId, payload, comboStep);
    return;
  }
  if (!movementServer_ || !stateLoader_) return;
  // Contato: a origem pode ter morrido, tomado CC ou entrado em cast desde o clique.
  Combat::CharacterState attacker;
  if (!stateLoader_->getCachedOrWarm(sourcePlayerId, attacker) || attacker.classId == 0) return;
  overlayRuntimeBuffs(sourcePlayerId, attacker);
  if (!attacker.isAlive || attacker.isStunned) return;
  const uint32_t classId = static_cast<uint32_t>(attacker.classId);
  auto it = basicAttacksByClass_.find(classId);
  if (it == basicAttacksByClass_.end()) return;
  const BasicAttackDef& basic = it->second;
  // Duelo pode ter terminado na antecipação.
  if (payload.targetType == static_cast<uint8_t>(CombatTargetType::Player) &&
      !canAffectPlayer(sourcePlayerId, payload.targetId, true)) {
    return;
  }
  // Alvo saiu do alcance durante o golpe (com folga para o avanço da animação): erra.
  constexpr uint16_t kBasicContactRangeSlack = 150;
  if (!validateBasicAttackRange(sourcePlayerId, payload.targetType, payload.targetId,
                                static_cast<uint16_t>(basic.rangeMax + kBasicContactRangeSlack))) {
    broadcastMiss(payload.targetType, payload.targetId, sourcePlayerId);
    return;
  }

  applyBasicHitToTarget(sourcePlayerId, attacker, basic, payload.targetType, payload.targetId);
}

void CombatCoreEngine::applyBasicHitToTarget(uint32_t sourcePlayerId, Combat::CharacterState& attacker,
                                             const BasicAttackDef& basic, uint8_t targetType,
                                             uint32_t targetId, const float* targetXY) {
  const bool haveAttacker = true;
  const uint32_t classId = static_cast<uint32_t>(attacker.classId);
  // SkillData sintética do basic (power_coef + damage_type da classe).
  Combat::SkillData synthetic;
  if (basic.damageType == 2) {
    synthetic.damageType = Combat::DamageType::TRUE;
    synthetic.element = Combat::Element::PHYSICAL;
    synthetic.scalingStat = Combat::ScalingStat::PHYS_ATK;
  } else if (basic.damageType == 1) {
    synthetic.damageType = Combat::DamageType::MAGIC;
    synthetic.element = Combat::Element::ARCANE;
    synthetic.scalingStat = Combat::ScalingStat::MAG_ATK;
  } else {
    synthetic.damageType = Combat::DamageType::PHYSICAL;
    synthetic.element = Combat::Element::PHYSICAL;
    synthetic.scalingStat = Combat::ScalingStat::PHYS_ATK;
  }
  synthetic.powerCoef = basic.powerCoef;
  synthetic.canCrit = true;
  synthetic.ignoresDefense = false;

  Combat::CharacterState defender;
  bool defenderIsPlayer = false;
  const bool haveDefender =
      buildDefenderState(targetType, targetId, defender, defenderIsPlayer);
  if (!haveDefender) {
    Core::Logger::getInstance().warn(
        "[CombatCoreEngine] basic attack sem alvo válido (target={})", targetId);
    return;
  }

  // Hit/miss para qualquer alvo (player ou NPC). NPC tem dodge=0, entao a
  // frequencia de miss depende da accuracy do atacante.
  if (haveAttacker) {
    const int32_t hitChance =
        Combat::CombatCalculator::getInstance().calculateHitChance(attacker, defender);
    if (!Combat::CombatCalculator::getInstance().rollHit(hitChance)) {
      broadcastMiss(targetType, targetId, sourcePlayerId);
      Core::Logger::getInstance().debug("[CombatCoreEngine] BasicAttack MISS player={} target={}",
                                       sourcePlayerId, targetId);
      return;
    }
    if (defenderIsPlayer && targetId > 0 && reactionEngine_ &&
        reactionEngine_->onPlayerHitReceived(targetId, sourcePlayerId)) {
      broadcastMiss(targetType, targetId, sourcePlayerId,
                    /*triggerDodgeReaction=*/false);
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] BasicAttack REACTION miss player={} target={}", sourcePlayerId,
          targetId);
      return;
    }
  }

  // A6: costas/flanco (posição recuada do alvo no golpe action) → dano e crítico da classe.
  PositionBonus::ClassBonus posBonus;
  const PositionBonus::HitPosition hitPos =
      resolveHitPosition(sourcePlayerId, classId, targetType, targetId, targetXY, posBonus);
  synthetic.positionDamagePct = static_cast<int16_t>(PositionBonus::damagePctFor(hitPos, posBonus));
  // A10: golpe carregado (e fúria consumida) multiplica o dano por cima da posição.
  if (g_basicBoostDamage > 1.001f) {
    synthetic.positionDamagePct = static_cast<int16_t>(std::clamp(
        std::lround(static_cast<float>(synthetic.positionDamagePct) * g_basicBoostDamage), 1L, 30000L));
  }
  // A8: crítico do contra-ataque (esquiva perfeita), gasto neste golpe.
  synthetic.extraCritPct =
      static_cast<int16_t>(PositionBonus::critPctFor(hitPos, posBonus) + consumeCounterCrit(sourcePlayerId));
  applyAmbushToHit(sourcePlayerId, hitPos == PositionBonus::HitPosition::Back, synthetic.positionDamagePct,
                   synthetic.extraCritPct);

  int32_t delta = 0;
  bool isCrit = false;
  int32_t overkill = 0;
  int32_t shieldAbsorbed = 0;
  if (haveAttacker) {
    const Combat::DamageBreakdown bd =
        Combat::CombatCalculator::getInstance().calculateDamageByType(
            attacker, defender, synthetic, /*rank*/ 1, defenderIsPlayer);
    delta = -bd.finalDamage;
    isCrit = (bd.critMultiplier != 100);
    overkill = bd.overkill;
    shieldAbsorbed = bd.shieldAbsorbed;
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] BasicAttack dmg player={} haveAttacker=1 atk={} powerCoef={} "
        "dmgType={} finalDamage={} crit={}",
        sourcePlayerId,
        Combat::isTrueDamage(synthetic.damageType)
            ? std::max(attacker.buffedStats.physicalAttack, attacker.buffedStats.magicAttack)
            : (Combat::damageTypeUsesPhysicalAttack(synthetic.damageType)
                   ? attacker.buffedStats.physicalAttack
                   : attacker.buffedStats.magicAttack),
        basic.powerCoef, static_cast<int>(synthetic.damageType), bd.finalDamage, isCrit ? 1 : 0);
  } else {
    Core::Logger::getInstance().warn(
        "[CombatCoreEngine] BasicAttack ABORTADO: loadPlayerState falhou player={} "
        "(fallback powerCoef/2 desativado)",
        sourcePlayerId);
    return;
  }

  // F1: tremor/hit-stop do básico vão no 92/103 deste golpe (automático 0,4 / 35 ms).
  const ImpactFeelScope feelScope(resolveImpactFeel(basic.impactShake, basic.hitStopMs, 0.4f, 35));
  currentImpactFeel().position = static_cast<uint8_t>(hitPos);  // A6: vai no fim do 92/103
  if (targetType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    int32_t doubleBonus = 0;
    bool isDouble = false;
    if (haveAttacker && haveDefender && delta < 0) {
      doubleBonus = computeDoubleBonus(attacker, defender, true, std::abs(delta));
      isDouble = doubleBonus > 0;
    }
    const int32_t totalDelta = delta - doubleBonus;

    bool dummyCrit = false;
    bool npcDied = false;
    const int32_t poiseAdjusted =
        -adjustPoiseIncomingDamage(static_cast<uint8_t>(CombatTargetType::Npc), targetId, -totalDelta);  // A7
    if (poiseAdjusted == 0) return;
    const int32_t applied = npcManager_->applyDamage(targetId, poiseAdjusted, dummyCrit, &npcDied);
    if (applied != 0 && !npcDied) {
      applyPoiseHit(targetType, targetId, static_cast<uint8_t>(CombatTargetType::Player), sourcePlayerId,
                    static_cast<int32_t>(std::lround(basicPoiseDamageForClass(classId) * g_basicBoostPoise)));
    }
    if (applied != 0 || npcDied) {
      NpcCombatEventPayload evt;
      evt.npcId = targetId;
      evt.sourcePlayerId = sourcePlayerId;
      evt.delta = applied;
      evt.reason = static_cast<uint8_t>(CombatReason::Damage);
      evt.isCrit = isCrit ? 1 : 0;
      evt.isDouble = isDouble ? 1 : 0;
      broadcastNpcCombatEvent(evt);
      handleNpcDamageResult(targetId, applied, npcDied, sourcePlayerId);
      if (haveAttacker) applyLifesteal(sourcePlayerId, attacker, std::abs(applied));
      if (applied != 0) onSetOwnerDealtHit(sourcePlayerId, targetType, targetId, isCrit);
      if (isDouble) {
        Core::Logger::getInstance().debug(
            "[CombatCoreEngine] DOUBLE player={} targetType={} target={} totalDamage={} skill=0",
            sourcePlayerId, targetType, targetId, std::abs(applied));
      }
    }
  } else if (targetType == static_cast<uint8_t>(CombatTargetType::Player) && targetId > 0) {
    int32_t doubleBonus = 0;
    bool isDouble = false;
    if (haveAttacker && haveDefender && delta < 0) {
      doubleBonus = computeDoubleBonus(attacker, defender, haveAttacker, std::abs(delta));
      isDouble = doubleBonus > 0;
    }
    // A3: guarda erguida do alvo (bloqueio/parry/quebra).
    const int32_t rawDelta = delta - doubleBonus;
    const int32_t totalDelta =
        rawDelta < 0 ? -applyGuardToIncoming(targetId, static_cast<uint8_t>(CombatTargetType::Player),
                                             sourcePlayerId, -rawDelta)
                     : rawDelta;

    if (shieldAbsorbed > 0) {
      consumePlayerShield(targetId, shieldAbsorbed);
    }
    if (totalDelta != 0 &&
        applyPlayerDamage(sourcePlayerId, targetId, totalDelta,
                          static_cast<uint8_t>(CombatReason::Damage), isCrit, isDouble)) {
      writeCombatLog(sourcePlayerId, targetId, 0, isDouble ? "DOUBLE" : "DAMAGE",
                     std::abs(totalDelta), isCrit, overkill);
      if (haveAttacker) applyLifesteal(sourcePlayerId, attacker, std::abs(totalDelta));
      onSetOwnerDealtHit(sourcePlayerId, targetType, targetId, isCrit);
      if (totalDelta == rawDelta) {  // A7: sem guarda no meio
        applyPoiseHit(targetType, targetId, static_cast<uint8_t>(CombatTargetType::Player), sourcePlayerId,
                      static_cast<int32_t>(std::lround(basicPoiseDamageForClass(classId) * g_basicBoostPoise)));
      }
      fireSetProcs(SetTrigger::OnHitTaken, targetId, static_cast<uint8_t>(CombatTargetType::Player),
                   sourcePlayerId);
      if (isDouble) {
        Core::Logger::getInstance().debug(
            "[CombatCoreEngine] DOUBLE player={} targetType={} target={} totalDamage={} skill=0",
            sourcePlayerId, targetType, targetId, std::abs(totalDelta));
      }
    }
  }

  Core::Logger::getInstance().info(
      "[CombatCoreEngine] BasicAttack player={} class={} targetType={} target={} delta={} crit={}",
      sourcePlayerId, classId, targetType, targetId, delta, isCrit ? 1 : 0);
}

StrikeHit::Step CombatCoreEngine::basicHitCapsules(uint32_t classId, uint8_t comboStep, float rangeMax) const {
  const auto it = basicHitShapesByClass_.find(classId);
  static const std::vector<StrikeHit::Step> kEmpty;
  const std::vector<StrikeHit::Step>& steps = it == basicHitShapesByClass_.end() ? kEmpty : it->second;
  return StrikeHit::stepCapsules(steps, comboStep == 255 ? 0u : comboStep, rangeMax);
}

void CombatCoreEngine::resolveActionBasicHit(uint32_t sourcePlayerId, const BasicAttackPayload& payload,
                                             uint8_t comboStep) {
  if (!movementServer_ || !stateLoader_) return;
  // Contato: a origem pode ter morrido, tomado CC ou entrado em cast desde o clique.
  Combat::CharacterState attacker;
  if (!stateLoader_->getCachedOrWarm(sourcePlayerId, attacker) || attacker.classId == 0) return;
  overlayRuntimeBuffs(sourcePlayerId, attacker);
  if (!attacker.isAlive || attacker.isStunned) return;
  const uint32_t classId = static_cast<uint32_t>(attacker.classId);
  const auto it = basicAttacksByClass_.find(classId);
  if (it == basicAttacksByClass_.end()) return;
  const BasicAttackDef& basic = it->second;

  float ox = 0.f, oy = 0.f, oz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, ox, oy, oz)) return;

  // A9: básico à distância dispara projétil na direção da mira (o acerto sai no tickProjectiles).
  if (basic.projectile) {
    spawnBasicProjectile(sourcePlayerId, basic, payload.aimYawDeg, payload.boostDamageMult, payload.boostPoiseMult);
    return;
  }

  const FeelTuning feel = currentFeelTuning();
  const StrikeHit::Step caps = basicHitCapsules(classId, comboStep, basic.rangeMax);
  // Pré-filtro barato: alcance das cápsulas + o quanto o alvo pode ter andado no recuo.
  const float reach = StrikeHit::maxReach(caps) + 250.f;
  const float reachSq = reach * reach;
  const uint32_t rewindMs = clampRewindMs(payload.viewDelayMs, feel.actionLagCompMaxMs);
  const int64_t tRef = Core::steadyNowMs() - static_cast<int64_t>(rewindMs);
  const float yaw = payload.aimYawDeg;

  size_t rewound = 0;
  const auto inside = [&](uint8_t type, uint32_t id, float x, float y, float z) {
    if (distanceSquared2D(ox, oy, x, y) > reachSq) return false;
    float hx = x, hy = y, hz = z;
    if (rewindMs > 0 && lagHistory_.sample(PositionHistory::key(type, id), tRef, hx, hy, hz)) ++rewound;
    float bodyRadius = SkillShape::kTargetRadius;
    if (type == static_cast<uint8_t>(CombatTargetType::Npc) && npcManager_) {
      if (const NpcRuntimeInstance* npc = npcManager_->findInstance(id)) {
        const float sc = npc->meshScale > 0.01f ? npc->meshScale : 1.f;
        bodyRadius = std::max(SkillShape::kTargetRadius, (npc->collisionRadius > 1.f ? npc->collisionRadius : 45.f) * sc);
      }
    }
    return StrikeHit::hitsAny(caps, ox, oy, oz, yaw, hx, hy, hz, bodyRadius);
  };
  const auto targets =
      collectShapeEnemiesTyped(sourcePlayerId, inside, ox, oy, oz, std::max<uint32_t>(1, feel.actionMaxTargets));
  if (!targets.empty()) markPlayerInCombat(sourcePlayerId);  // canais (§7): acertar segura a troca
  // A10: golpe carregado/fúria vale para todos os alvos deste golpe.
  struct BoostScope {
    BoostScope(float d, float p) {
      g_basicBoostDamage = d;
      g_basicBoostPoise = p;
    }
    ~BoostScope() {
      g_basicBoostDamage = 1.f;
      g_basicBoostPoise = 1.f;
    }
  } boostScope(payload.boostDamageMult, payload.boostPoiseMult);
  for (const auto& [tType, tId] : targets) {
    // A6: a posição do alvo que o atacante viu (mesmo recuo da cápsula) decide costas/flanco.
    float hx = 0.f, hy = 0.f, hz = 0.f;
    const bool haveRewind =
        rewindMs > 0 && lagHistory_.sample(PositionHistory::key(tType, tId), tRef, hx, hy, hz);
    const float rewoundXY[2] = {hx, hy};
    applyBasicHitToTarget(sourcePlayerId, attacker, basic, tType, tId, haveRewind ? rewoundXY : nullptr);
  }
  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] golpe action player={} etapa={} yaw={:.1f} recuo={}ms (pedido {}ms) cápsulas={} "
      "alvos={} no histórico={}",
      sourcePlayerId, static_cast<int>(comboStep), yaw, rewindMs, payload.viewDelayMs, caps.size(),
      targets.size(), rewound);
}

void CombatCoreEngine::recordLagCompSnapshot() {
  const int64_t now = Core::steadyNowMs();
  if (movementServer_) {
    for (const auto& [playerId, player] : movementServer_->getPlayerStates()) {
      lagHistory_.record(PositionHistory::key(static_cast<uint8_t>(CombatTargetType::Player), playerId), now,
                         player.x, player.y, player.z);
    }
  }
  if (npcManager_) {
    for (const auto& npc : npcManager_->getAllInstances()) {
      if (npc.isDead) continue;
      lagHistory_.record(PositionHistory::key(static_cast<uint8_t>(CombatTargetType::Npc), npc.npcInstanceId), now,
                         npc.x, npc.y, npc.z);
    }
  }
  lagHistory_.pruneStale(now);
}

void CombatCoreEngine::onPlayerJoinedZone(uint32_t playerId) {
  if (playerId == 0) return;
  {
    // Entrada nova: o 118 desta sessão redefine a velocidade (nada da sessão anterior vale).
    std::lock_guard<std::mutex> lock(sentMoveSpeedMu_);
    sentMoveSpeed_.erase(playerId);
  }
  // Aquece o cache de stats/HP/mana na entrada — regen e movimento não batem MySQL no 1º tick.
  if (stateLoader_) {
    Combat::CharacterState st;
    stateLoader_->loadPlayerState(playerId, st);
  }
  syncJoinDeathState(playerId);
  // F1: sensação de combate global (tremor/hit-stop/VFX) para o cliente que entrou.
  if (movementServer_) movementServer_->sendToPlayer(playerId, encodeCombatFeelSync(currentFeelTuning().sync));
  // A2/A3: estamina e guarda cheias na entrada; ajustes do Manager + estado inicial.
  {
    const int64_t now = Core::steadyNowMs();
    std::vector<uint8_t> stateMsg;
    std::vector<uint8_t> configMsg;
    ActionVitals::Tuning t;
    Combat::CharacterState joined;
    const uint32_t joinedClass =
        stateLoader_ && stateLoader_->tryGetCachedState(playerId, joined) ? static_cast<uint32_t>(joined.classId) : 0;
    {
      std::lock_guard<std::mutex> lock(actionMu_);
      t = actionTuning_;
      ActionVitals::State& s = actionStates_[playerId];
      s = ActionVitals::State{};
      ActionVitals::ensureInit(s, t, now);
      // A10: fúria da classe (zera na entrada).
      const auto fury = furyByClass_.find(joinedClass);
      ActionVitals::setFuryTuning(s, fury == furyByClass_.end() ? ActionVitals::FuryTuning{} : fury->second);
      const auto guard = classGuardByClass_.find(joinedClass);
      s.classGuard = guard == classGuardByClass_.end() ? ActionVitals::ClassGuardTuning{} : guard->second;
      buildActionVitalsUnlocked(s, now, /*force=*/true, stateMsg);
      configMsg = actionConfigMsgForPlayerUnlocked(s);
    }
    if (movementServer_) {
      movementServer_->sendToPlayer(playerId, configMsg);
      movementServer_->sendToPlayer(playerId, stateMsg);
    }
  }
  if (!reactionEngine_) return;
  reactionEngine_->reloadArmedForPlayer(playerId);
  Core::Logger::getInstance().info("[CombatCoreEngine] jogador {} entrou na zone — reações recarregadas",
                                   playerId);
}

void CombatCoreEngine::onPlayerEquipmentOrStatsChanged(uint32_t playerId) {
  if (playerId == 0 || !stateLoader_) return;
  if (!stateLoader_->reloadStatsPreservingVitals(playerId)) {
    stateLoader_->invalidate(playerId);
    stateLoader_->requestWarm(playerId);
  }
}

void CombatCoreEngine::enqueueStatsReload(uint32_t playerId) {
  if (playerId == 0) return;
  enqueueWorldOp([this, playerId]() {
    onPlayerEquipmentOrStatsChanged(playerId);
    broadcastPlayerVitals(playerId);
    broadcastCombatControlState(0, playerId);  // trocar equipamento muda o % de velocidade (118)
  });
}

void CombatCoreEngine::enqueueConsumableEffect(const ConsumableEffectJob& effect) {
  if (effect.playerId == 0) return;
  CombatJob job;
  job.kind = CombatJobKind::ConsumableEffect;
  job.sourcePlayerId = effect.playerId;
  job.consumable = effect;
  enqueueJob(std::move(job));
}

void CombatCoreEngine::processConsumableEffect(const ConsumableEffectJob& job) {
  if (!movementServer_ || !stateLoader_ || job.playerId == 0) return;
  const uint32_t pid = job.playerId;

  // Buff de poção: o loader soma player_item_buffs (já gravado pelo ConsumableService) nos stats.
  if (!job.buffKey.empty()) {
    onPlayerEquipmentOrStatsChanged(pid);
  }

  Combat::CharacterState st;
  int32_t hpGain = 0;
  int32_t mpGain = 0;
  if (stateLoader_->getCachedOrWarm(pid, st)) {
    const int32_t curHp = st.buffedStats.currentHealth;
    const int32_t curMp = st.buffedStats.currentMana;
    const int32_t maxHp = std::max(1, st.buffedStats.maxHealth);
    const int32_t maxMp = std::max(1, st.buffedStats.maxMana);
    if (curHp > 0) {
      const int32_t newHp = std::min(maxHp, curHp + std::max(0, job.healthRestore));
      const int32_t newMp = std::min(maxMp, curMp + std::max(0, job.manaRestore));
      hpGain = newHp - curHp;
      mpGain = newMp - curMp;
      if (hpGain != 0 || mpGain != 0) {
        stateLoader_->patchCachedHealth(pid, newHp);
        stateLoader_->patchCachedMana(pid, newMp);
        enqueueDbWrite("UPDATE players SET health = " + std::to_string(newHp) + ", mana = " +
                       std::to_string(newMp) + " WHERE id = " + std::to_string(pid));
      }
      broadcastPlayerVitals(pid, newHp, newMp);
    }
  }

  // Número flutuante para grupo + AOI (o dono mostra pelo 128).
  if (hpGain > 0 || mpGain > 0 || !job.buffKey.empty()) {
    ConsumableEffectPayload fx;
    fx.targetPlayerId = pid;
    fx.sourcePlayerId = pid;
    fx.healthRestore = hpGain;
    fx.manaRestore = mpGain;
    fx.buffKey = job.buffKey;
    fx.buffValue = job.buffValue;
    movementServer_->broadcastToPartyAndNearby(
        pid, encodeConsumableEffectUpdate(MovementMsgType::ConsumableEffectUpdate, fx), false);
  }
  if (!job.buffKey.empty()) {
    RemoteBuffPayload rb;
    rb.playerId = pid;
    rb.action = 0;
    rb.buffKey = job.buffKey;
    rb.bonusValue = job.buffValue;
    rb.expiresAtMs = job.buffExpiresAtMs;
    rb.durationMs = job.buffDurationMs;
    rb.itemTemplateId = job.itemTemplateId;
    rb.itemName = job.itemName;
    rb.iconPath = job.iconPath;
    movementServer_->broadcastToPartyAndNearby(
        pid, encodeRemoteBuffUpdate(MovementMsgType::RemoteBuffUpdate, rb), false);
  }

  ConsumableUseResultPayload res;
  res.status = static_cast<uint8_t>(ConsumableUseStatus::Ok);
  res.source = job.source;
  res.itemTemplateId = job.itemTemplateId;
  res.inventoryId = job.inventoryId;
  res.quantityRemaining = job.quantityRemaining;
  res.cooldownExpiresAtMs = job.cooldownExpiresAtMs;
  res.cooldownTotalMs = job.cooldownTotalMs;
  res.healthRestored = hpGain;
  res.manaRestored = mpGain;
  res.buffValue = job.buffValue;
  res.buffDurationMs = job.buffDurationMs;
  res.buffExpiresAtMs = job.buffExpiresAtMs;
  res.subtype = job.subtype;
  res.buffKey = job.buffKey;
  res.message = job.itemName;
  const uint32_t cid = movementServer_->getClientIdForPlayer(pid);
  if (cid > 0) movementServer_->sendBinaryToClient(cid, encodeConsumableUseResult(res));
}

void CombatCoreEngine::syncJoinDeathState(uint32_t playerId) {
  if (playerId == 0 || !stateLoader_ || !movementServer_) return;
  Combat::CharacterState st;
  if (!stateLoader_->tryGetCachedState(playerId, st) && !stateLoader_->loadPlayerState(playerId, st)) {
    return;
  }
  // 118 na entrada: o cliente aplica desde o 1º passo o % de velocidade do servidor (classe + itens).
  // Antes só chegava com um CC/buff, e a velocidade "pulava" na largada/fim da arena.
  broadcastCombatControlState(0, playerId);
  if (st.isAlive && st.buffedStats.currentHealth > 0) return;


  // Login já morto: auto-respawn (senão fica 0 HP + isDead bloqueando movimento).
  if (movementServer_->autoRespawnOnJoin(playerId)) {
    return;
  }

  movementServer_->forcePlayerDeadState(playerId, st.buffedStats.currentHealth,
                                        std::max(1, st.buffedStats.maxHealth),
                                        st.buffedStats.currentMana,
                                        std::max(1, st.buffedStats.maxMana));
}

void CombatCoreEngine::setResolvePartyMembersCallback(
    std::function<std::vector<uint32_t>(uint32_t playerId)> cb) {
  resolvePartyMembers_ = std::move(cb);
  if (reactionEngine_) {
    reactionEngine_->setResolvePartyMembers(resolvePartyMembers_);
  }
}

float CombatCoreEngine::getPlayerMovementSpeedPercent(uint32_t playerId) {
  if (playerId == 0) return 100.f;
  // Hot path de movimento (~30 frames/s por cliente, na thread do cliente): usar SOMENTE
  // o cache, nunca ir ao MySQL. Evita a tempestade de round-trips ao DB remoto que causava o lag.
  int cachePct = 0;  // 0 = sem cache
  if (stateLoader_) {
    Combat::CharacterState st;
    if (stateLoader_->tryGetCachedState(playerId, st)) {
      overlayRuntimeBuffs(playerId, st);
      cachePct = std::max(10, st.buffedStats.movementSpeed);
    }
  }
  // O que o cliente recebeu no 118 (com a tolerância da queda): é por ele que o cliente anda.
  int sentPct = 0;
  {
    std::lock_guard<std::mutex> lock(sentMoveSpeedMu_);
    auto it = sentMoveSpeed_.find(playerId);
    if (it != sentMoveSpeed_.end()) {
      sentPct = it->second.pct;
      if (it->second.prevPct > sentPct && Core::steadyNowMs() - it->second.changedMs < kMoveSpeedDropGraceMs) {
        sentPct = it->second.prevPct;
      }
    }
  }
  float pct = (cachePct == 0 && sentPct == 0) ? 100.f : static_cast<float>(std::max(cachePct, sentPct));
  // A2: correndo (ou parou há pouco), o teto de distância aceita a velocidade da corrida.
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    const auto it = actionStates_.find(playerId);
    if (it != actionStates_.end() && ActionVitals::sprintSpeedAllowed(it->second, Core::steadyNowMs())) {
      pct = pct * static_cast<float>(actionTuning_.sprintSpeedPct) / 100.f;
    }
  }
  return pct;
}

void CombatCoreEngine::noteSentMoveSpeedPct(uint32_t playerId, int pct) {
  if (playerId == 0) return;
  std::lock_guard<std::mutex> lock(sentMoveSpeedMu_);
  auto [it, inserted] = sentMoveSpeed_.try_emplace(playerId);
  SentMoveSpeed& e = it->second;
  if (inserted) {
    e.pct = pct;
    e.prevPct = pct;
    e.changedMs = Core::steadyNowMs();
    return;
  }
  if (e.pct == pct) return;
  e.prevPct = e.pct;
  e.pct = pct;
  e.changedMs = Core::steadyNowMs();
}

bool CombatCoreEngine::canPlayerMove(uint32_t playerId) {
  if (!stateLoader_ || playerId == 0) return true;
  Combat::CharacterState state;
  if (!stateLoader_->tryGetCachedState(playerId, state)) return true;
  overlayRuntimeBuffs(playerId, state);
  return state.canMove();
}

std::unordered_set<uint32_t> CombatCoreEngine::snapshotStealthedPlayers() {
  std::unordered_set<uint32_t> out;
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  std::lock_guard<std::mutex> lock(playerBuffsMu_);
  for (const PlayerBuffInstance& b : playerBuffs_) {
    if (b.effectTypeStr == "STEALTH" && b.expiresAtMs > nowMs && b.targetPlayerId != 0) {
      out.insert(b.targetPlayerId);
    }
  }
  return out;
}

bool CombatCoreEngine::canNpcMove(uint32_t npcInstanceId) {
  if (!npcManager_) return true;
  const NpcRuntimeInstance* npc = npcManager_->findInstance(npcInstanceId);
  if (!npc) return true;
  return canNpcMove(*npc);
}

bool CombatCoreEngine::canNpcMove(const NpcRuntimeInstance& npc) {
  // Conjurando (fase B): fica parado até o hit ou o interrupt.
  if (isNpcCasting(npc.npcInstanceId)) return false;
  // A5: golpe básico em preparação (parado até o impacto).
  if (npc.strikeLockUntilMs > 0 && Core::steadyNowMs() < npc.strikeLockUntilMs) return false;
  // E6a: investida/salto do próprio mob ainda deslizando no cliente.
  if (std::chrono::steady_clock::now() < npc.displacedUntil) return false;
  // E6b: mecânica de chefe com a flag "chefe para".
  if (std::chrono::steady_clock::now() < npc.bossMechanicUntil) return false;
  return !hasNpcCrowdControl(npc, Combat::EffectType::STUN) &&
         !hasNpcCrowdControl(npc, Combat::EffectType::ROOT);
}

bool CombatCoreEngine::canNpcAct(uint32_t npcInstanceId, bool usesSkill) {
  if (!npcManager_) return true;
  const NpcRuntimeInstance* npc = npcManager_->findInstance(npcInstanceId);
  if (!npc) return true;
  return canNpcAct(*npc, usesSkill);
}

bool CombatCoreEngine::canNpcAct(const NpcRuntimeInstance& npc, bool usesSkill) {
  if (isNpcCasting(npc.npcInstanceId)) return false;
  if (npc.strikeLockUntilMs > 0 && Core::steadyNowMs() < npc.strikeLockUntilMs) return false;
  if (std::chrono::steady_clock::now() < npc.displacedUntil) return false;
  if (std::chrono::steady_clock::now() < npc.bossMechanicUntil) return false;
  if (hasNpcCrowdControl(npc, Combat::EffectType::STUN)) return false;
  return !usesSkill || !hasNpcCrowdControl(npc, Combat::EffectType::SILENCE);
}

float CombatCoreEngine::getNpcMovementSpeedPercent(uint32_t npcInstanceId) {
  if (!npcManager_) return 100.f;
  const NpcRuntimeInstance* npc = npcManager_->findInstance(npcInstanceId);
  if (!npc) return 100.f;
  return getNpcMovementSpeedPercent(*npc);
}

float CombatCoreEngine::getNpcMovementSpeedPercent(const NpcRuntimeInstance& npc) {
  Combat::CharacterState state = CharacterStateLoader::makeNpcDefenderState(npc);
  state.baseStats.movementSpeed = 100;
  state.buffedStats.movementSpeed = 100;
  overlayNpcRuntimeBuffs(npc.npcInstanceId, state);
  return static_cast<float>(std::clamp(state.buffedStats.movementSpeed, 10, 500));
}

int32_t CombatCoreEngine::computeDoubleBonus(const Combat::CharacterState& attacker,
                                             const Combat::CharacterState& defender,
                                             bool haveAttacker, int32_t firstHitAbs) const {
  if (!haveAttacker || firstHitAbs <= 0) return 0;

  const int32_t chance =
      Combat::CombatCalculator::getInstance().calculateDoubleAttackChance(attacker, defender);
  if (!Combat::CombatCalculator::getInstance().rollDoubleAttack(chance)) {
    return 0;
  }

  // combat_formula_settings.double_damage_pct (padrão 80% do golpe).
  const int32_t pct = Combat::CombatFormulas::settings().doubleDamagePct;
  return std::max(1, firstHitAbs * pct / 100);
}

std::string CombatCoreEngine::resolveNpcSkillCastAnimPath(NpcRuntimeInstance& inst,
                                                           const std::string& skillCastAnimOverride) {
  if (!skillCastAnimOverride.empty()) return skillCastAnimOverride;
  if (!inst.castAnimPaths.empty()) {
    const size_t n = inst.castAnimPaths.size();
    const size_t i = static_cast<size_t>(inst.nextCastAnimIndex % n);
    ++inst.nextCastAnimIndex;
    return inst.castAnimPaths[i];
  }
  if (!inst.skillAnimPath.empty()) return inst.skillAnimPath;
  if (!inst.attackAnimPaths.empty()) {
    const size_t n = inst.attackAnimPaths.size();
    const size_t i = static_cast<size_t>(inst.nextAttackAnimIndex % n);
    ++inst.nextAttackAnimIndex;
    return inst.attackAnimPaths[i];
  }
  return {};
}

void CombatCoreEngine::pickNpcBasicAttackAnim(NpcRuntimeInstance& inst, std::string& outPath,
                                               uint8_t& outAnimIndex) {
  outPath.clear();
  outAnimIndex = 0;
  if (inst.attackAnimPaths.empty()) return;
  const size_t n = inst.attackAnimPaths.size();
  const size_t i = static_cast<size_t>(inst.nextAttackAnimIndex % n);
  ++inst.nextAttackAnimIndex;
  outPath = inst.attackAnimPaths[i];
  outAnimIndex = static_cast<uint8_t>(std::min<size_t>(i, 255));
}

void CombatCoreEngine::processNpcBasicAttack(uint32_t npcInstanceId, uint32_t targetPlayerId) {
  if (!movementServer_ || !npcManager_ || npcInstanceId == 0 || targetPlayerId == 0) return;

  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst || inst->isDead || !inst->isHostile) return;
  if (!canNpcAct(npcInstanceId, false)) return;

  float px = 0.f, py = 0.f, pz = 0.f;
  if (!tryGetPlayerPosition(targetPlayerId, px, py, pz)) return;

  // Melee do mob: mesma fórmula de NpcRuntimeInstance::effectiveNpcMeleeReach2D().
  const float attackR = inst->effectiveNpcMeleeReach2D();
  if (!isInRange2D(inst->x, inst->y, px, py, attackR)) {
    return;
  }

  Combat::CharacterState defender;
  if (!stateLoader_ ||
      (!stateLoader_->getCachedOrWarm(targetPlayerId, defender) &&
       !stateLoader_->loadPlayerState(targetPlayerId, defender))) {
    return;
  }
  overlayRuntimeBuffs(targetPlayerId, defender);
  if (!defender.isAlive || defender.isInvulnerable || defender.isStealthed ||
      defender.buffedStats.currentHealth <= 0) {
    return;
  }

  // A5 (golpe legível): anuncia agora (animação + aviso 167) e acerta depois da preparação, se o alvo
  // ainda estiver no alcance e no arco travado. A preparação não passa de 80% do intervalo de ataque.
  const MobBrain::MobAiProfile& prof = inst->aiProfile;
  const uint32_t attackCdMs = static_cast<uint32_t>(
      static_cast<float>(inst->attackCooldownMs) * std::clamp(inst->bossAttackCooldownMult, 0.2f, 5.f));
  const uint32_t windupMs = NpcStrike::effectiveWindupMs(prof.strikeWindupMs, attackCdMs);
  PendingNpcStrike strike;
  strike.npcInstanceId = npcInstanceId;
  strike.targetPlayerId = targetPlayerId;
  strike.lockedYawDeg = SkillShape::yawFromTo(inst->x, inst->y, px, py, inst->yaw);
  strike.flags = NpcStrike::rollUnblockable(prof.unblockablePct, rollPercent()) ? NpcStrike::kUnblockable : 0;
  const int64_t now = Core::steadyNowMs();
  strike.executeAtMs = now + static_cast<int64_t>(windupMs);

  BasicAttackBroadcastPayload atkBroadcast;
  atkBroadcast.sourcePlayerId = npcInstanceId;
  atkBroadcast.classId = 0;
  atkBroadcast.targetId = targetPlayerId;
  atkBroadcast.hitWindowMs = std::max<uint32_t>(windupMs, 1);
  atkBroadcast.sourceType = static_cast<uint8_t>(CombatTargetType::Npc);
  npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& live) {
    pickNpcBasicAttackAnim(live, atkBroadcast.castAnimPath, atkBroadcast.animIndex);
    if (!live.attackVfxPaths.empty()) {
      const size_t n = live.attackVfxPaths.size();
      const size_t i = static_cast<size_t>(atkBroadcast.animIndex) % n;
      atkBroadcast.vfxPath = live.attackVfxPaths[i];
    } else {
      atkBroadcast.vfxPath = live.basicVfxPath;
    }
    atkBroadcast.hitVfxPath = live.basicHitVfxPath;
    // Parado até o impacto (canNpcMove/canNpcAct).
    if (windupMs > 0) live.strikeLockUntilMs = strike.executeAtMs;
  });
  broadcastBasicAttack(atkBroadcast);

  if (windupMs == 0) {
    resolveNpcBasicStrike(strike);
    return;
  }
  {
    const NpcRuntimeInstance* live = npcManager_->findInstance(npcInstanceId);
    const float reach = live ? live->effectiveNpcMeleeReach2D() + live->aiProfile.strikeReachSlack : 0.f;
    const float arc = live ? live->aiProfile.strikeArcDeg : 0.f;
    broadcastNpcStrikeWarning(npcInstanceId, NpcStrike::StrikeKind::Basic, windupMs, strike.flags, reach, arc,
                              strike.lockedYawDeg);
  }
  std::lock_guard<std::mutex> lock(pendingNpcStrikesMu_);
  pendingNpcStrikes_.push_back(strike);
}

void CombatCoreEngine::tickPendingNpcStrikes(int64_t nowMs) {
  std::vector<PendingNpcStrike> due;
  {
    std::lock_guard<std::mutex> lock(pendingNpcStrikesMu_);
    if (pendingNpcStrikes_.empty()) return;
    for (auto it = pendingNpcStrikes_.begin(); it != pendingNpcStrikes_.end();) {
      if (it->executeAtMs <= nowMs) {
        due.push_back(*it);
        it = pendingNpcStrikes_.erase(it);
      } else {
        ++it;
      }
    }
  }
  for (const PendingNpcStrike& s : due) resolveNpcBasicStrike(s);
}

void CombatCoreEngine::broadcastNpcStrikeWarning(uint32_t npcInstanceId, NpcStrike::StrikeKind kind,
                                                 uint32_t impactMs, uint8_t flags, float reach, float arcDeg,
                                                 float yawDeg) {
  if (!movementServer_ || !npcManager_) return;
  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst) return;
  NpcStrikeWarningPayload p;
  p.npcId = npcInstanceId;
  p.kind = static_cast<uint8_t>(kind);
  p.impactMs = static_cast<uint16_t>(std::min<uint32_t>(impactMs, 65535));
  p.flags = flags;
  // Cone no chão: o mesmo teste do impacto (alcance + folga, arco travado no anúncio).
  p.reach = static_cast<uint16_t>(std::clamp(reach, 0.f, 65535.f));
  p.arcDeg = static_cast<uint16_t>(std::clamp(arcDeg, 0.f, 360.f));
  p.yawDeg = yawDeg;
  // Mesmo alcance do 99 do NPC (broadcastBasicAttack).
  movementServer_->broadcastNearWorldXY(inst->x, inst->y, encodeNpcStrikeWarning(p), 8000.f, inst->instanceId);
}

void CombatCoreEngine::broadcastNpcStrikeDodged(uint32_t npcInstanceId, uint32_t targetPlayerId) {
  broadcastEvade(targetPlayerId, npcInstanceId);
}

void CombatCoreEngine::broadcastEvade(uint32_t targetPlayerId, uint32_t sourceId) {
  if (!movementServer_ || targetPlayerId == 0) return;
  {
    const int64_t now = Core::steadyNowMs();
    std::lock_guard<std::mutex> lock(evadeMu_);
    int64_t& last = lastEvadeMs_[targetPlayerId];
    if (now - last < 300) return;
    last = now;
  }
  // A6: desvio de verdade (posição ou i-frames) — o cliente mostra "EVADE!", não o "Errou" dos status.
  CombatEventPayload combat;
  combat.targetId = targetPlayerId;
  combat.sourceId = sourceId;
  combat.delta = 0;
  combat.reason = static_cast<uint8_t>(CombatReason::Evade);
  combat.isCrit = 0;
  movementServer_->broadcastNearPlayer(targetPlayerId, encodeCombatEventNotify(combat));
}

void CombatCoreEngine::resolveNpcBasicStrike(const PendingNpcStrike& strike) {
  if (!movementServer_ || !npcManager_) return;
  const uint32_t npcInstanceId = strike.npcInstanceId;
  const uint32_t targetPlayerId = strike.targetPlayerId;
  npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& live) {
    if (live.strikeLockUntilMs <= strike.executeAtMs) live.strikeLockUntilMs = 0;
  });

  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst || inst->isDead || !inst->isHostile) return;
  // Atordoado, arremessado ou em mecânica de chefe durante a preparação: o golpe não sai.
  if (hasNpcCrowdControl(*inst, Combat::EffectType::STUN) ||
      std::chrono::steady_clock::now() < inst->displacedUntil) {
    Core::Logger::getInstance().debug("[CombatCoreEngine] NpcStrike npc={} cancelado (CC na preparação)",
                                      npcInstanceId);
    return;
  }

  float px = 0.f, py = 0.f, pz = 0.f;
  if (!tryGetPlayerPosition(targetPlayerId, px, py, pz)) return;
  // Sem compensação de latência na defesa: vale a posição do player agora (a folga cobre a rede).
  const MobBrain::MobAiProfile& prof = inst->aiProfile;
  if (!NpcStrike::hitsAtImpact(px, py, pz, inst->x, inst->y, inst->z, strike.lockedYawDeg,
                               inst->effectiveNpcMeleeReach2D(), prof.strikeReachSlack, prof.strikeArcDeg)) {
    Core::Logger::getInstance().debug("[CombatCoreEngine] NpcStrike npc={} -> player={} esquivado (fora do arco)",
                                      npcInstanceId, targetPlayerId);
    broadcastNpcStrikeDodged(npcInstanceId, targetPlayerId);
    return;
  }

  Combat::CharacterState attacker = CharacterStateLoader::makeNpcAttackerState(*inst);
  overlayNpcRuntimeBuffs(npcInstanceId, attacker);
  Combat::CharacterState defender;
  if (!stateLoader_ ||
      (!stateLoader_->getCachedOrWarm(targetPlayerId, defender) &&
       !stateLoader_->loadPlayerState(targetPlayerId, defender))) {
    return;
  }
  overlayRuntimeBuffs(targetPlayerId, defender);
  // I-frames do dash contam no impacto: desvio (A6, "EVADE!"). A8: no começo do dash = esquiva perfeita.
  if (defender.isAlive && isDashDodging(targetPlayerId, Core::steadyNowMs())) {
    broadcastNpcStrikeDodged(npcInstanceId, targetPlayerId);
    notePerfectDodge(targetPlayerId, static_cast<uint8_t>(CombatTargetType::Npc), npcInstanceId);
    return;
  }
  if (!defender.isAlive || defender.isInvulnerable || defender.isStealthed ||
      defender.buffedStats.currentHealth <= 0) {
    return;
  }

  Combat::SkillData synthetic;
  if (inst->damageType == 2) {
    synthetic.damageType = Combat::DamageType::TRUE;
    synthetic.element = Combat::Element::PHYSICAL;
    synthetic.scalingStat = Combat::ScalingStat::PHYS_ATK;
  } else if (inst->damageType == 1) {
    synthetic.damageType = Combat::DamageType::MAGIC;
    synthetic.element = Combat::Element::ARCANE;
    synthetic.scalingStat = Combat::ScalingStat::MAG_ATK;
  } else {
    synthetic.damageType = Combat::DamageType::PHYSICAL;
    synthetic.element = Combat::Element::PHYSICAL;
    synthetic.scalingStat = Combat::ScalingStat::PHYS_ATK;
  }
  synthetic.powerCoef = inst->basicPowerCoef > 0 ? inst->basicPowerCoef : 100;
  synthetic.canCrit = true;
  synthetic.ignoresDefense = false;

  const int32_t hitChance =
      Combat::CombatCalculator::getInstance().calculateHitChance(attacker, defender);
  if (!Combat::CombatCalculator::getInstance().rollHit(hitChance)) {
    CombatEventPayload combat;
    combat.targetId = targetPlayerId;
    combat.sourceId = npcInstanceId;
    combat.delta = 0;
    combat.reason = static_cast<uint8_t>(CombatReason::Miss);
    combat.isCrit = 0;
    movementServer_->broadcastNearPlayer(targetPlayerId, encodeCombatEventNotify(combat));
    return;
  }

  const Combat::DamageBreakdown bd =
      Combat::CombatCalculator::getInstance().calculateDamageByType(
          attacker, defender, synthetic, /*rank*/ 1, false);
  const int32_t delta = -bd.finalDamage;
  const bool isCrit = (bd.critMultiplier != 100);
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] NpcBasicAttack npc={} -> player={} npcAtk={} playerDef={} defReduction={} "
      "dmgType={} powerCoef={} finalDamage={} crit={}",
      npcInstanceId, targetPlayerId,
      Combat::isTrueDamage(synthetic.damageType)
          ? std::max(attacker.buffedStats.physicalAttack, attacker.buffedStats.magicAttack)
          : (Combat::damageTypeUsesPhysicalAttack(synthetic.damageType)
                 ? attacker.buffedStats.physicalAttack
                 : attacker.buffedStats.magicAttack),
      Combat::isTrueDamage(synthetic.damageType)
          ? 0
          : (Combat::damageTypeUsesPhysicalAttack(synthetic.damageType)
                 ? defender.buffedStats.physicalDefense
                 : defender.buffedStats.magicDefense),
      bd.defenseReduction, static_cast<int>(synthetic.damageType), synthetic.powerCoef,
      bd.finalDamage, isCrit ? 1 : 0);

  int32_t doubleBonus = 0;
  bool isDouble = false;
  if (delta < 0) {
    doubleBonus = computeDoubleBonus(attacker, defender, true, std::abs(delta));
    isDouble = doubleBonus > 0;
  }
  // A3: guarda erguida do player (bloqueio/parry/quebra).
  const int32_t rawDelta = delta - doubleBonus;
  const int32_t totalDelta =
      rawDelta < 0 ? -applyGuardToIncoming(targetPlayerId, static_cast<uint8_t>(CombatTargetType::Npc), npcInstanceId,
                                           -rawDelta, strike.flags)
                   : rawDelta;

  if (bd.shieldAbsorbed > 0) {
    consumePlayerShield(targetPlayerId, bd.shieldAbsorbed);
  }
  // Evita ReactionEngine tratar npcId como player source.
  const bool prevReaction = inReactionDispatch_;
  inReactionDispatch_ = true;
  if (totalDelta != 0) {
    // F1: básico de NPC não tem linha de skill; usa Fórmulas de combate → feel_npc_basic_*.
    const FeelTuning feel = currentFeelTuning();
    const ImpactFeelScope feelScope(resolveImpactFeel(feel.npcBasicShake, feel.npcBasicHitStopMs, 0.f, 0,
                                                      kImpactFlagSourceNpc));
    const bool landed = applyPlayerDamage(npcInstanceId, targetPlayerId, totalDelta,
                                          static_cast<uint8_t>(CombatReason::Damage), isCrit, isDouble);
    // A7: equilíbrio do player (golpe sem guarda no meio); o perfil do mob diz quanto tira.
    if (landed && totalDelta == rawDelta) {
      if (const NpcRuntimeInstance* npc = npcManager_->findInstance(npcInstanceId)) {
        applyPoiseHit(static_cast<uint8_t>(CombatTargetType::Player), targetPlayerId,
                      static_cast<uint8_t>(CombatTargetType::Npc), npcInstanceId, npc->aiProfile.basicPoiseDamage);
      }
    }
  }
  inReactionDispatch_ = prevReaction;
  if (totalDelta != 0) {
    fireSetProcs(SetTrigger::OnHitTaken, targetPlayerId, static_cast<uint8_t>(CombatTargetType::Npc),
                 npcInstanceId);
  }

  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] NpcBasicAttack npc={} -> player={} dmg={} crit={}",
      npcInstanceId, targetPlayerId, std::abs(totalDelta), isCrit ? 1 : 0);
}

void CombatCoreEngine::processNpcSkillCast(uint32_t npcInstanceId, uint32_t targetPlayerId,
                                            uint32_t npcSkillId, const float* groundAimXY) {
  if (!movementServer_ || !npcManager_ || !skillService_ || npcInstanceId == 0 ||
      targetPlayerId == 0 || npcSkillId == 0) {
    return;
  }
  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst || inst->isDead || !inst->isHostile) return;
  if (!canNpcAct(npcInstanceId, true)) return;
  const Combat::SkillData* skill = skillService_->getNpcSkillData(npcSkillId);
  if (!skill) return;

  float px = 0.f, py = 0.f, pz = 0.f;
  if (!tryGetPlayerPosition(targetPlayerId, px, py, pz)) return;
  const float dist = std::sqrt((inst->x - px) * (inst->x - px) + (inst->y - py) * (inst->y - py));
  const float rangeMax = std::max(50.f, static_cast<float>(skill->rangeMax));
  if (dist > rangeMax * 1.15f) return;

  Combat::CharacterState attacker = CharacterStateLoader::makeNpcAttackerState(*inst);
  overlayNpcRuntimeBuffs(npcInstanceId, attacker);
  Combat::CharacterState defender;
  if (!stateLoader_ ||
      (!stateLoader_->getCachedOrWarm(targetPlayerId, defender) &&
       !stateLoader_->loadPlayerState(targetPlayerId, defender))) {
    return;
  }
  overlayRuntimeBuffs(targetPlayerId, defender);
  if (!defender.isAlive || defender.isInvulnerable || defender.isStealthed ||
      defender.buffedStats.currentHealth <= 0) {
    return;
  }

  uint8_t rank = 1;
  npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& live) {
    for (auto& b : live.boundSkills) {
      if (b.npcSkillId == npcSkillId) {
        rank = b.rank;
        b.lastUsedAt = std::chrono::steady_clock::now();
        break;
      }
    }
  });
  const uint16_t resourceCost = skill->getEffectiveResourceCost(rank);
  if (skill->resourceType == Combat::ResourceType::MANA) {
    if (inst->currentMana < static_cast<int32_t>(resourceCost)) return;
    npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& live) {
      live.currentMana = std::max(0, live.currentMana - static_cast<int32_t>(resourceCost));
    });
  }

  SkillCastBroadcastPayload castBc;
  castBc.sourcePlayerId = npcInstanceId;
  castBc.skillId = npcSkillId;
  castBc.targetId = targetPlayerId;
  castBc.castTimeMs = skill->castTimeMs;
  castBc.vfxPath = skill->vfxPath;
  castBc.sfxPath = skill->sfxKey;
  castBc.hitVfxPath = skill->hitVfxPath;
  castBc.skillName = skill->skillName;  // A11a: barra de conjuração sobre o mob
  castBc.sourceType = static_cast<uint8_t>(CombatTargetType::Npc);
  castBc.targetType = static_cast<uint8_t>(CombatTargetType::Player);
  npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& live) {
    castBc.castAnimPath = resolveNpcSkillCastAnimPath(live, skill->castAnimPath);
  });

  // Skill shot do NPC: forma travada agora. Com cast time o cliente desenha o telegraph e o
  // player pode sair da área antes do hit.
  NpcAimLock aim;
  {
    using AM = Combat::AimMode;
    const AM mode = skill->aimMode;
    if (mode == AM::GROUND_CIRCLE || mode == AM::SELF_CIRCLE || mode == AM::LINE ||
        mode == AM::CONE || mode == AM::DASH || mode == AM::LEAP || mode == AM::PROJECTILE) {
      aim.mode = static_cast<uint8_t>(mode);
      // E6a: o projétil mira o ponto previsto (onde o alvo vai estar quando ele chegar).
      const float faceX = (mode == AM::PROJECTILE && groundAimXY) ? groundAimXY[0] : px;
      const float faceY = (mode == AM::PROJECTILE && groundAimXY) ? groundAimXY[1] : py;
      const float yawToTarget = SkillShape::yawFromTo(inst->x, inst->y, faceX, faceY, inst->yaw);
      if (mode == AM::GROUND_CIRCLE || mode == AM::LEAP) {
        // E5: o cérebro dos mobs pode mandar o centro previsto (onde o alvo vai estar no fim do cast).
        aim.x = groundAimXY ? groundAimXY[0] : px;
        aim.y = groundAimXY ? groundAimXY[1] : py;
        aim.z = pz;
        // E6a: o pouso do salto fica dentro do alcance da skill (o telegraph mostra o ponto certo).
        if (mode == AM::LEAP) SkillShape::clampPointToRange(inst->x, inst->y, aim.x, aim.y, skill->effectiveAimRange());
      } else {
        aim.x = inst->x;
        aim.y = inst->y;
        aim.z = inst->z;
      }
      aim.yawDeg = yawToTarget;
      fillBroadcastAim(castBc, *skill, aim.x, aim.y, aim.z, aim.yawDeg);
    }
  }
  broadcastSkillCast(castBc);

  // A5 (golpe legível): direção travada agora (skill de alvo corpo a corpo testa o arco no fim) e
  // skill instantânea de alvo hostil ganha a preparação do golpe básico (vira cast curto, interrompível).
  const MobBrain::MobAiProfile& prof = inst->aiProfile;
  const float lockedYaw = SkillShape::yawFromTo(inst->x, inst->y, px, py, inst->yaw);
  uint32_t impactMs = skill->castTimeMs;
  if (impactMs == 0 && aim.mode == 0 && skill->target == Combat::TargetType::ENEMY && prof.instantSkillWindup) {
    const uint32_t attackCdMs = static_cast<uint32_t>(
        static_cast<float>(inst->attackCooldownMs) * std::clamp(inst->bossAttackCooldownMult, 0.2f, 5.f));
    impactMs = NpcStrike::effectiveWindupMs(prof.strikeWindupMs, attackCdMs);
  }
  const bool hostile = aim.mode != 0 || skill->target == Combat::TargetType::ENEMY ||
                       skill->target == Combat::TargetType::AREA;
  if (impactMs > 0 && hostile) {
    // Cone só na skill de alvo corpo a corpo (a de forma já tem o telegraph do 97).
    const bool meleeTarget =
        aim.mode == 0 && NpcStrike::isMeleeTargetSkill(skill->rangeMax, prof.skillMeleeRange);
    broadcastNpcStrikeWarning(npcInstanceId, NpcStrike::StrikeKind::Skill, impactMs, skill->guardFlags,
                              meleeTarget ? NpcStrike::endOfCastRange(skill->rangeMax, prof.skillEndRangePct) : 0.f,
                              meleeTarget ? prof.skillMeleeArcDeg : 0.f, lockedYaw);
  }

  // Fase B: cast com tempo vira cast real (NPC parado, pode ser interrompido).
  if (impactMs > 0) {
    PendingNpcCast pending;
    pending.npcInstanceId = npcInstanceId;
    pending.targetPlayerId = targetPlayerId;
    pending.npcSkillId = npcSkillId;
    pending.rank = rank;
    pending.executeAtMs = Core::steadyNowMs() + static_cast<int64_t>(impactMs);
    pending.aim = aim;
    pending.lockedYawDeg = lockedYaw;
    std::lock_guard<std::mutex> lock(pendingNpcCastsMu_);
    pendingNpcCasts_.push_back(pending);
    return;
  }
  resolveNpcSkillCast(npcInstanceId, targetPlayerId, npcSkillId, rank, /*fromPendingCast=*/false,
                      aim.mode != 0 ? &aim : nullptr, &lockedYaw);
}

void CombatCoreEngine::resolveNpcSkillCast(uint32_t npcInstanceId, uint32_t targetPlayerId,
                                           uint32_t npcSkillId, uint8_t rank,
                                           bool fromPendingCast, const NpcAimLock* aim,
                                           const float* lockedYawDeg) {
  if (!movementServer_ || !npcManager_ || !skillService_) return;
  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst || inst->isDead) return;
  const Combat::SkillData* skill = skillService_->getNpcSkillData(npcSkillId);
  if (!skill) return;

  // Skill shot: acerta quem ainda está dentro da forma travada (sem checar o alvo original).
  if (aim && aim->mode != 0) {
    using AM = Combat::AimMode;
    namespace SS = SkillShape;
    const AM mode = Combat::aimModeFromInt(aim->mode);
    const NpcAimLock lock = *aim;
    const float len = skill->effectiveShapeLength();
    const float width = skill->effectiveShapeWidth();
    const float angle = skill->effectiveConeAngleDeg();
    const float radius = skill->effectiveAreaRadius();
    // E6a: projétil do mob sai agora na direção travada (acerta no tickProjectiles).
    if (mode == AM::PROJECTILE) {
      spawnNpcProjectile(npcInstanceId, npcSkillId, rank, *skill, lock.yawDeg);
      return;
    }
    // LINE/CONE/SELF_CIRCLE/DASH saem do NPC agora (ele fica parado durante o cast).
    float ox = (mode == AM::GROUND_CIRCLE) ? lock.x : inst->x;
    float oy = (mode == AM::GROUND_CIRCLE) ? lock.y : inst->y;
    float oz = (mode == AM::GROUND_CIRCLE) ? lock.z : inst->z;
    const float startX = inst->x, startY = inst->y, startZ = inst->z;
    if (mode == AM::LEAP) {
      // E6a: salta primeiro (o KNOCKBACK do pouso empurra a partir do ponto de chegada); o círculo
      // de dano sai do ponto corrigido pela parede.
      float ex = lock.x, ey = lock.y, ez = startZ;
      displaceNpcSelf(npcInstanceId, ActorDisplaceKind::Leap, ex, ey, ez, lock.yawDeg, skill->effectiveTravelSpeed(),
                      250.f);
      ox = ex;
      oy = ey;
      oz = ez;
    }
    const auto inside = [=](float x, float y, float z) {
      if (!SS::withinHeight(z, oz)) return false;
      switch (mode) {
        case AM::LINE:
        case AM::DASH:
          return SS::inRect(x, y, ox, oy, lock.yawDeg, len, width);
        case AM::CONE:
          return SS::inCone(x, y, ox, oy, lock.yawDeg, len, angle);
        default:
          return SS::inCircle(x, y, ox, oy, radius);
      }
    };
    const auto players = collectShapePlayersForNpc(npcInstanceId, inside, kMaxAreaTargets);
    Core::Logger::getInstance().debug("[CombatCoreEngine] NpcSkillShot npc={} skill={} modo={} alvos={}",
                                      npcInstanceId, npcSkillId, static_cast<int>(aim->mode),
                                      players.size());
    bool first = true;
    for (uint32_t playerId : players) {
      resolveNpcSkillOnPlayer(npcInstanceId, playerId, npcSkillId, rank, first);
      first = false;
    }
    if (mode == AM::DASH) {
      // E6a: hits no início (KNOCKBACK empurra para a frente); depois o mob desliza pelo caminho.
      float fx = 1.f, fy = 0.f;
      SS::yawToDir(lock.yawDeg, fx, fy);
      float ex = startX + fx * len, ey = startY + fy * len, ez = startZ;
      displaceNpcSelf(npcInstanceId, ActorDisplaceKind::Dash, ex, ey, ez, lock.yawDeg, skill->effectiveTravelSpeed(),
                      150.f);
    }
    return;
  }

  float px = 0.f, py = 0.f, pz = 0.f;
  if (!tryGetPlayerPosition(targetPlayerId, px, py, pz)) return;
  if (fromPendingCast) {
    // A5: fim do cast (ou da preparação). O alcance aceito vem do perfil (skill_end_range_pct); skill
    // corpo a corpo também testa o arco travado no início. Sem compensação de latência na defesa.
    const MobBrain::MobAiProfile& prof = inst->aiProfile;
    const float endRange = NpcStrike::endOfCastRange(skill->rangeMax, prof.skillEndRangePct);
    const bool melee = NpcStrike::isMeleeTargetSkill(skill->rangeMax, prof.skillMeleeRange);
    const float yaw = lockedYawDeg ? *lockedYawDeg : inst->yaw;
    const float arc = melee ? prof.skillMeleeArcDeg : 360.f;
    if (!NpcStrike::hitsAtImpact(px, py, pz, inst->x, inst->y, inst->z, yaw, endRange,
                                 melee ? prof.strikeReachSlack : 0.f, arc)) {
      Core::Logger::getInstance().debug(
          "[CombatCoreEngine] NpcSkillCast npc={} skill={} fim do cast: alvo fora do alcance/arco",
          npcInstanceId, npcSkillId);
      if (skill->target == Combat::TargetType::ENEMY) broadcastNpcStrikeDodged(npcInstanceId, targetPlayerId);
      return;
    }
  }
  resolveNpcSkillOnPlayer(npcInstanceId, targetPlayerId, npcSkillId, rank,
                          /*applySelfEffects=*/true);
}

void CombatCoreEngine::resolveNpcSkillOnPlayer(uint32_t npcInstanceId, uint32_t targetPlayerId,
                                               uint32_t npcSkillId, uint8_t rank,
                                               bool applySelfEffects) {
  if (!movementServer_ || !npcManager_ || !skillService_) return;
  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst || inst->isDead) return;
  const Combat::SkillData* skill = skillService_->getNpcSkillData(npcSkillId);
  if (!skill) return;
  Combat::CharacterState attacker = CharacterStateLoader::makeNpcAttackerState(*inst);
  overlayNpcRuntimeBuffs(npcInstanceId, attacker);
  Combat::CharacterState defender;
  if (!stateLoader_ ||
      (!stateLoader_->getCachedOrWarm(targetPlayerId, defender) &&
       !stateLoader_->loadPlayerState(targetPlayerId, defender))) {
    return;
  }
  overlayRuntimeBuffs(targetPlayerId, defender);
  if (!defender.isAlive || defender.isInvulnerable || defender.isStealthed ||
      defender.buffedStats.currentHealth <= 0) {
    return;
  }

  Combat::SkillData synthetic = *skill;
  synthetic.canCrit = skill->canCrit;
  synthetic.ignoresDefense = skill->ignoresDefense;
  // Rank já embutido em powerCoef — calculator com rank=1 (igual player).
  synthetic.powerCoef = skill->getEffectivePowerCoef(rank);
  synthetic.rankScalings.clear();
  synthetic.effects = skill->buildEffectsForRank(rank);
  for (const auto& effect : synthetic.effects) {
    if (effect.effectType == Combat::EffectType::DAMAGE && effect.valuePercent > 0) {
      synthetic.powerCoef = static_cast<uint16_t>(
          std::clamp<int32_t>(effect.valuePercent, 1, UINT16_MAX));
      break;
    }
  }

  const int32_t hitChance =
      Combat::CombatCalculator::getInstance().calculateHitChance(attacker, defender);
  if (!Combat::CombatCalculator::getInstance().rollHit(hitChance)) {
    CombatEventPayload combat;
    combat.targetId = targetPlayerId;
    combat.sourceId = npcInstanceId;
    combat.delta = 0;
    combat.reason = static_cast<uint8_t>(CombatReason::Miss);
    combat.isCrit = 0;
    movementServer_->broadcastNearPlayer(targetPlayerId, encodeCombatEventNotify(combat));
    return;
  }

  const Combat::DamageBreakdown bd =
      Combat::CombatCalculator::getInstance().calculateDamageByType(
          attacker, defender, synthetic, /*rank*/ 1, false);
  int32_t effectFlatDamage = 0;
  for (const auto& effect : synthetic.effects) {
    if (effect.effectType == Combat::EffectType::DAMAGE) {
      effectFlatDamage += std::max(0, effect.valueFlat);
    }
  }
  // A3: guarda erguida do player (bloqueio/parry/quebra).
  const int32_t totalDelta = -applyGuardToIncoming(targetPlayerId, static_cast<uint8_t>(CombatTargetType::Npc),
                                                   npcInstanceId, bd.finalDamage + effectFlatDamage,
                                                   skill->guardFlags);
  const bool isCrit = (bd.critMultiplier != 100);
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] NpcSkillCast npc={} skill={} -> player={} npcAtk={} playerDef={} "
      "dmgType={} powerCoef={} flat={} finalDamage={} crit={}",
      npcInstanceId, npcSkillId, targetPlayerId,
      Combat::isTrueDamage(synthetic.damageType)
          ? std::max(attacker.buffedStats.physicalAttack, attacker.buffedStats.magicAttack)
          : (Combat::damageTypeUsesPhysicalAttack(synthetic.damageType)
                 ? attacker.buffedStats.physicalAttack
                 : attacker.buffedStats.magicAttack),
      Combat::isTrueDamage(synthetic.damageType)
          ? 0
          : (Combat::damageTypeUsesPhysicalAttack(synthetic.damageType)
                 ? defender.buffedStats.physicalDefense
                 : defender.buffedStats.magicDefense),
      static_cast<int>(synthetic.damageType), synthetic.powerCoef, effectFlatDamage,
      bd.finalDamage, isCrit ? 1 : 0);

  if (bd.shieldAbsorbed > 0) {
    consumePlayerShield(targetPlayerId, bd.shieldAbsorbed);
  }
  const bool prevReaction = inReactionDispatch_;
  inReactionDispatch_ = true;
  if (totalDelta != 0) {
    const ImpactFeelScope feelScope(impactFeelForSkill(*skill, /*npcSource=*/true));
    const bool landed = applyPlayerDamage(npcInstanceId, targetPlayerId, totalDelta,
                                          static_cast<uint8_t>(CombatReason::Damage), isCrit, false);
    // A7: equilíbrio (sem guarda no meio): skill de mob com poise_damage próprio.
    if (landed && -totalDelta >= bd.finalDamage + effectFlatDamage) {
      applyPoiseHit(static_cast<uint8_t>(CombatTargetType::Player), targetPlayerId,
                    static_cast<uint8_t>(CombatTargetType::Npc), npcInstanceId, skillPoiseDamage(*skill));
    }
  }
  inReactionDispatch_ = prevReaction;
  if (totalDelta != 0) {
    fireSetProcs(SetTrigger::OnHitTaken, targetPlayerId, static_cast<uint8_t>(CombatTargetType::Npc),
                 npcInstanceId);
  }

  Combat::SkillData rankedSkill = *skill;
  rankedSkill.effects = synthetic.effects;
  rankedSkill.durationMs = skill->getEffectiveDurationMs(rank);
  appendLegacyInterruptEffect(rankedSkill);
  for (const auto& effect : rankedSkill.effects) {
    // Mesma regra dos players: buff/cura sem override numa skill hostil fica no NPC que lançou.
    const Combat::TargetType effectTarget = Combat::resolveEffectTarget(rankedSkill, effect);
    if (effectTarget == Combat::TargetType::SELF) {
      // Skill shot com vários alvos: buff/cura no próprio NPC só uma vez.
      if (!applySelfEffects) continue;
      if (effect.effectType == Combat::EffectType::HEAL) {
        const int32_t heal = effect.valueFlat > 0
                                 ? effect.valueFlat
                                 : std::max(1, attacker.buffedStats.maxHealth *
                                                   effect.valuePercent / 100);
        bool crit = false;
        npcManager_->applyDamage(npcInstanceId, heal, crit);
      } else if (effect.effectType == Combat::EffectType::RESOURCE_RESTORE &&
                 (effect.targetStat == "mana" || effect.targetStat == "max_mana")) {
        npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& live) {
          const int32_t amount =
              effect.valueFlat > 0 ? effect.valueFlat : live.maxMana * effect.valuePercent / 100;
          live.currentMana = std::min(live.maxMana, live.currentMana + std::max(0, amount));
        });
      } else if (effect.effectType == Combat::EffectType::BUFF_STAT ||
                 effect.effectType == Combat::EffectType::SHIELD ||
                 effect.effectType == Combat::EffectType::STEALTH ||
                 effect.effectType == Combat::EffectType::INVULNERABLE ||
                 effect.effectType == Combat::EffectType::REFLECT) {
        const uint8_t buffType =
            effect.effectType == Combat::EffectType::SHIELD
                ? static_cast<uint8_t>(Combat::BuffType::SHIELD)
                : static_cast<uint8_t>(Combat::BuffType::BUFF);
        applyNpcSkillBuff(npcInstanceId, npcInstanceId, npcSkillId, buffType, effect,
                          rankedSkill);
      }
      continue;
    }
    if (effect.effectType == Combat::EffectType::DAMAGE ||
        effect.effectType == Combat::EffectType::HEAL) {
      continue;
    }
    Combat::SkillData single = rankedSkill;
    single.target = Combat::TargetType::ENEMY;
    single.includeCaster = false;
    single.effects = {effect};
    single.effects[0].targetOverride = 0;
    single.effects[0].includeCaster = -1;
    // Fonte é NPC: persistência grava source_player_id = NULL (ver sourcePlayerSql).
    NpcSourceScope npcSource;
    applySkillEffects(npcInstanceId, static_cast<uint8_t>(CombatTargetType::Player),
                      targetPlayerId, single, attacker, true, std::abs(totalDelta));
  }
}

// ============================================================================
// Skill shot (docs_main/PLANO_SKILL_SHOT.md)
// ============================================================================

namespace {

/** Yaw e camada do player (0/0 se offline). */
bool tryGetPlayerYawLayer(MovementServer* ms, uint32_t playerId, float& yaw, uint32_t& layer) {
  if (!ms) return false;
  const auto states = ms->getPlayerStates();
  const auto it = states.find(playerId);
  if (it == states.end()) return false;
  yaw = it->second.yaw;
  layer = it->second.instanceId;
  return true;
}

}  // namespace

bool CombatCoreEngine::normalizeAimPayload(uint32_t sourcePlayerId, const Combat::SkillData& skill,
                                           SkillCastPayload& payload) {
  using AM = Combat::AimMode;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return false;
  float casterYaw = 0.f;
  uint32_t layer = 0;
  tryGetPlayerYawLayer(movementServer_, sourcePlayerId, casterYaw, layer);

  const bool hasYaw = (payload.aimFlags & 0x01) != 0 && std::isfinite(payload.aimYawDeg);
  float px = payload.targetX, py = payload.targetY, pz = payload.targetZ;
  const bool hasPoint = std::isfinite(px) && std::isfinite(py) && std::isfinite(pz) &&
                        (px != 0.f || py != 0.f || pz != 0.f);
  if (!hasPoint) {
    // Cliente antigo (sem mira): usa o alvo selecionado; sem alvo, o próprio caster.
    if (payload.targetId == 0 ||
        !tryGetTargetPosition(payload.targetType, payload.targetId, px, py, pz)) {
      px = sx;
      py = sy;
      pz = sz;
    }
  }
  const float yaw = hasYaw ? payload.aimYawDeg : SkillShape::yawFromTo(sx, sy, px, py, casterYaw);

  switch (skill.aimMode) {
    case AM::GROUND_CIRCLE:
    case AM::LEAP:
    case AM::LOB:
      // Fora do alcance: o ponto vem para a borda (não recusa).
      SkillShape::clampPointToRange(sx, sy, px, py, skill.effectiveAimRange());
      if (!SkillShape::withinHeight(pz, sz)) pz = sz;
      break;
    default:
      // SELF_CIRCLE/LINE/DASH/CONE/PROJECTILE saem do caster.
      px = sx;
      py = sy;
      pz = sz;
      break;
  }
  payload.targetX = px;
  payload.targetY = py;
  payload.targetZ = pz;
  payload.aimYawDeg = yaw;
  payload.aimFlags |= 0x01;
  return true;
}

void CombatCoreEngine::fillBroadcastAim(SkillCastBroadcastPayload& bc, const Combat::SkillData& skill,
                                        float x, float y, float z, float yawDeg) {
  bc.aimMode = static_cast<uint8_t>(skill.aimMode);
  bc.aimX = x;
  bc.aimY = y;
  bc.aimZ = z;
  bc.aimYawDeg = yawDeg;
  bc.shapeLength = static_cast<uint16_t>(skill.effectiveShapeLength());
  bc.shapeWidth = static_cast<uint16_t>(skill.effectiveShapeWidth());
  bc.shapeAngleDeg = static_cast<uint16_t>(skill.effectiveConeAngleDeg());
  bc.areaRadius = static_cast<uint16_t>(skill.effectiveAreaRadius());
}

std::vector<std::pair<uint8_t, uint32_t>> CombatCoreEngine::collectShapeEnemies(
    uint32_t sourcePlayerId, const std::function<bool(float, float, float)>& inside, float ox,
    float oy, float oz, size_t maxTargets) {
  return collectShapeEnemiesTyped(
      sourcePlayerId, [&inside](uint8_t, uint32_t, float x, float y, float z) { return inside(x, y, z); }, ox, oy,
      oz, maxTargets);
}

std::vector<std::pair<uint8_t, uint32_t>> CombatCoreEngine::collectShapeEnemiesTyped(
    uint32_t sourcePlayerId, const std::function<bool(uint8_t, uint32_t, float, float, float)>& inside, float ox,
    float oy, float oz, size_t maxTargets) {
  struct Candidate {
    uint8_t type;
    uint32_t id;
    float distSq;
  };
  std::vector<Candidate> candidates;
  std::vector<uint32_t> evaded;  // A6: players nos i-frames do dash dentro da forma
  float casterYaw = 0.f;
  uint32_t casterLayer = 0;
  tryGetPlayerYawLayer(movementServer_, sourcePlayerId, casterYaw, casterLayer);
  const int64_t nowMs = Core::steadyNowMs();
  if (npcManager_) {
    for (const auto& npc : npcManager_->getAllInstances()) {
      if (npc.isDead || !npc.isAttackable || npc.instanceId != casterLayer) continue;
      if (!inside(static_cast<uint8_t>(CombatTargetType::Npc), npc.npcInstanceId, npc.x, npc.y, npc.z)) continue;
      candidates.push_back({static_cast<uint8_t>(CombatTargetType::Npc), npc.npcInstanceId,
                            distanceSquared3D(ox, oy, oz, npc.x, npc.y, npc.z)});
    }
  }
  if (movementServer_) {
    std::unordered_set<uint32_t> party;
    for (uint32_t id : resolveFriendlyGroup(sourcePlayerId)) party.insert(id);
    for (const auto& [playerId, player] : movementServer_->getPlayerStates()) {
      if (playerId == sourcePlayerId || player.isDead || party.count(playerId) > 0) continue;
      if (player.instanceId != casterLayer) continue;
      if (isDashDodging(playerId, nowMs)) {
        // i-frames do dash (149): dentro da forma = desviou (A6, "EVADE!").
        if (canAffectPlayer(sourcePlayerId, playerId, true) &&
            inside(static_cast<uint8_t>(CombatTargetType::Player), playerId, player.x, player.y, player.z)) {
          evaded.push_back(playerId);
        }
        continue;
      }
      if (!canAffectPlayer(sourcePlayerId, playerId, true)) continue;
      if (!inside(static_cast<uint8_t>(CombatTargetType::Player), playerId, player.x, player.y, player.z)) continue;
      candidates.push_back({static_cast<uint8_t>(CombatTargetType::Player), playerId,
                            distanceSquared3D(ox, oy, oz, player.x, player.y, player.z)});
    }
  }
  for (const uint32_t id : evaded) {
    broadcastEvade(id, sourcePlayerId);
    notePerfectDodge(id, static_cast<uint8_t>(CombatTargetType::Player), sourcePlayerId);  // A8
  }
  std::sort(candidates.begin(), candidates.end(),
            [](const Candidate& a, const Candidate& b) { return a.distSq < b.distSq; });
  if (candidates.size() > maxTargets) candidates.resize(maxTargets);
  std::vector<std::pair<uint8_t, uint32_t>> out;
  out.reserve(candidates.size());
  for (const auto& c : candidates) out.emplace_back(c.type, c.id);
  return out;
}

std::vector<BossMech::MechTarget> CombatCoreEngine::listPlayersNearNpc(uint32_t npcInstanceId, float maxDist) {
  std::vector<BossMech::MechTarget> out;
  if (!movementServer_ || !npcManager_) return out;
  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst) return out;
  const float nx = inst->x, ny = inst->y, nz = inst->z;
  const uint32_t layer = inst->instanceId;
  const float maxSq = maxDist * maxDist;
  for (const auto& [playerId, player] : movementServer_->getPlayerStates()) {
    if (player.isDead || player.instanceId != layer) continue;
    if (!SkillShape::withinHeight(player.z, nz)) continue;
    const float dx = player.x - nx, dy = player.y - ny;
    if (dx * dx + dy * dy > maxSq) continue;
    out.push_back({playerId, player.x, player.y, player.z});
  }
  std::sort(out.begin(), out.end(),
            [](const BossMech::MechTarget& a, const BossMech::MechTarget& b) { return a.id < b.id; });
  return out;
}

bool CombatCoreEngine::leapNpcForMechanic(uint32_t npcInstanceId, uint32_t npcSkillId, float& toX, float& toY,
                                          float& toZ, float yawDeg) {
  float speed = 1600.f;
  if (skillService_) {
    if (const Combat::SkillData* skill = skillService_->getNpcSkillData(npcSkillId)) {
      if (skill->travelSpeed > 0) speed = skill->effectiveTravelSpeed();
    }
  }
  return displaceNpcSelf(npcInstanceId, ActorDisplaceKind::Leap, toX, toY, toZ, yawDeg, speed, 250.f);
}

std::vector<uint32_t> CombatCoreEngine::collectShapePlayersForNpc(
    uint32_t npcInstanceId, const std::function<bool(float, float, float)>& inside,
    size_t maxTargets) {
  std::vector<uint32_t> out;
  if (!movementServer_ || !npcManager_) return out;
  const NpcRuntimeInstance* inst = npcManager_->findInstance(npcInstanceId);
  if (!inst) return out;
  const float nx = inst->x, ny = inst->y, nz = inst->z;
  const uint32_t layer = inst->instanceId;
  std::vector<std::pair<float, uint32_t>> found;
  const int64_t nowMs = Core::steadyNowMs();
  for (const auto& [playerId, player] : movementServer_->getPlayerStates()) {
    if (player.isDead || player.instanceId != layer) continue;
    if (isDashDodging(playerId, nowMs)) {
      // i-frames do dash (149): dentro da forma do mob = desviou (A6, "EVADE!"). A8: esquiva perfeita.
      if (inside(player.x, player.y, player.z)) {
        broadcastEvade(playerId, npcInstanceId);
        notePerfectDodge(playerId, static_cast<uint8_t>(CombatTargetType::Npc), npcInstanceId);
      }
      continue;
    }
    if (!inside(player.x, player.y, player.z)) continue;
    found.emplace_back(distanceSquared3D(nx, ny, nz, player.x, player.y, player.z), playerId);
  }
  std::sort(found.begin(), found.end());
  for (const auto& [d, id] : found) {
    if (out.size() >= maxTargets) break;
    out.push_back(id);
  }
  return out;
}

void CombatCoreEngine::applyShapedHits(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                                       const Combat::SkillData& rankedSkill, float rankFactor,
                                       const Combat::CharacterState& sourceState, bool haveSource,
                                       const std::vector<std::pair<uint8_t, uint32_t>>& targets,
                                       float centerX, float centerY, float centerZ) {
  int32_t totalDamage = 0;
  std::pair<uint8_t, uint32_t> firstHit{0, 0};
  bool anyCrit = false;
  if (haveSource && skillHasDamageEffect(rankedSkill)) {
    for (const auto& [tType, tId] : targets) {
      const SkillDamageOutcome hit = resolveSkillDamageOnTarget(sourcePlayerId, tType, tId, rankedSkill,
                                                                rankFactor, sourceState, true);
      totalDamage += hit.damage;
      if (hit.damage > 0 && firstHit.second == 0) firstHit = {tType, tId};
      anyCrit = anyCrit || hit.crit;
    }
    applyLifesteal(sourcePlayerId, sourceState, totalDamage);
  }
  // Efeitos hostis vão para a mesma lista da forma (skill vira AREA para o despacho).
  Combat::SkillData areaSkill = rankedSkill;
  areaSkill.target = Combat::TargetType::AREA;
  ShapeTargetsScope shapeScope(&targets);
  AreaCenterScope areaCenter(centerX, centerY, centerZ);
  applySkillEffects(sourcePlayerId, payload.targetType, payload.targetId, areaSkill, sourceState,
                    haveSource, totalDamage);
  if (firstHit.second != 0) onSetOwnerDealtHit(sourcePlayerId, firstHit.first, firstHit.second, anyCrit);
}

void CombatCoreEngine::resolveShapedSkill(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                                          const Combat::SkillData& rankedSkill, uint8_t rank,
                                          float rankFactor, const Combat::CharacterState& sourceState,
                                          bool haveSource) {
  using AM = Combat::AimMode;
  namespace SS = SkillShape;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return;
  const float yaw = payload.aimYawDeg;
  float fx = 1.f, fy = 0.f;
  SS::yawToDir(yaw, fx, fy);
  const float len = rankedSkill.effectiveShapeLength();
  const float width = rankedSkill.effectiveShapeWidth();
  const float angle = rankedSkill.effectiveConeAngleDeg();
  const float radius = rankedSkill.effectiveAreaRadius();
  const AM mode = rankedSkill.aimMode;

  std::vector<std::pair<uint8_t, uint32_t>> targets;
  float cx = sx, cy = sy, cz = sz;
  // A9: limite de alvos da skill (0 = 10; 1 = só o mais perto).
  const size_t shapeMaxTargets = rankedSkill.effectiveMaxTargets(kMaxAreaTargets);

  switch (mode) {
    case AM::GROUND_CIRCLE:
    case AM::LOB:  // A10: só chega aqui no pouso (g_lobLanded); o ponto é o do pouso
    case AM::SELF_CIRCLE: {
      if (mode == AM::GROUND_CIRCLE || mode == AM::LOB) {
        cx = payload.targetX;
        cy = payload.targetY;
        cz = payload.targetZ;
      }
      targets = collectShapeEnemies(
          sourcePlayerId,
          [=](float x, float y, float z) {
            return SS::withinHeight(z, cz) && SS::inCircle(x, y, cx, cy, radius);
          },
          cx, cy, cz, shapeMaxTargets);
      break;
    }
    case AM::LINE:
    case AM::DASH:
      targets = collectShapeEnemies(
          sourcePlayerId,
          [=](float x, float y, float z) {
            return SS::withinHeight(z, sz) && SS::inRect(x, y, sx, sy, yaw, len, width);
          },
          sx, sy, sz, shapeMaxTargets);
      break;
    case AM::CONE:
      targets = collectShapeEnemies(
          sourcePlayerId,
          [=](float x, float y, float z) {
            return SS::withinHeight(z, sz) && SS::inCone(x, y, sx, sy, yaw, len, angle);
          },
          sx, sy, sz, shapeMaxTargets);
      break;
    case AM::LEAP: {
      // Move primeiro: o KNOCKBACK do pouso empurra a partir do ponto de chegada.
      float ex = payload.targetX;
      float ey = payload.targetY;
      float ez = sz;
      // Bot: o pouso para antes da parede/pilar (o círculo de dano sai do ponto corrigido).
      clampPlayerDisplacement(sourcePlayerId, sx, sy, sz, ex, ey, ez);
      const float dist = std::sqrt((ex - sx) * (ex - sx) + (ey - sy) * (ey - sy));
      if (dist > 1.f && movementServer_) {
        ActorDisplacedPayload displaced;
        displaced.targetType = static_cast<uint8_t>(CombatTargetType::Player);
        displaced.targetId = sourcePlayerId;
        displaced.kind = static_cast<uint8_t>(ActorDisplaceKind::Leap);
        displaced.fromX = sx;
        displaced.fromY = sy;
        displaced.fromZ = sz;
        displaced.toX = ex;
        displaced.toY = ey;
        displaced.toZ = ez;
        displaced.durationMs = static_cast<uint16_t>(std::clamp(
            dist / rankedSkill.effectiveTravelSpeed() * 1000.f, 250.f, 1500.f));
        broadcastActorDisplaced(displaced, 0);
        movementServer_->teleportPlayer(sourcePlayerId, ex, ey, ez, /*sweepFromCurrent=*/true);
      }
      cx = ex;
      cy = ey;
      cz = ez;
      targets = collectShapeEnemies(
          sourcePlayerId,
          [=](float x, float y, float z) {
            return SS::withinHeight(z, cz) && SS::inCircle(x, y, cx, cy, radius);
          },
          cx, cy, cz, shapeMaxTargets);
      break;
    }
    case AM::PROJECTILE:
      spawnProjectile(sourcePlayerId, payload, rankedSkill, rank);
      return;
    default:
      return;
  }

  applyShapedHits(sourcePlayerId, payload, rankedSkill, rankFactor, sourceState, haveSource, targets,
                  cx, cy, cz);

  if (mode == AM::DASH && movementServer_) {
    // Hits no início (caster ainda na origem: KNOCKBACK empurra para a frente); depois desliza.
    // A parede no caminho é varrida no cliente (opcode 123 mode 1), como no knockback; o bot, no servidor.
    float ex = sx + fx * len;
    float ey = sy + fy * len;
    float ez = sz;
    clampPlayerDisplacement(sourcePlayerId, sx, sy, sz, ex, ey, ez);
    ActorDisplacedPayload displaced;
    displaced.targetType = static_cast<uint8_t>(CombatTargetType::Player);
    displaced.targetId = sourcePlayerId;
    displaced.kind = static_cast<uint8_t>(ActorDisplaceKind::Dash);
    displaced.fromX = sx;
    displaced.fromY = sy;
    displaced.fromZ = sz;
    displaced.toX = ex;
    displaced.toY = ey;
    displaced.toZ = ez;
    displaced.durationMs = static_cast<uint16_t>(
        std::clamp(len / rankedSkill.effectiveTravelSpeed() * 1000.f, 150.f, 1500.f));
    broadcastActorDisplaced(displaced, 0);
    movementServer_->teleportPlayer(sourcePlayerId, ex, ey, ez, /*sweepFromCurrent=*/true);
  }

  Core::Logger::getInstance().debug(
      "[CombatCoreEngine] SkillShot player={} skill={} modo={} yaw={:.1f} alvos={}", sourcePlayerId,
      payload.skillId, static_cast<int>(mode), yaw, targets.size());
}

void CombatCoreEngine::spawnProjectile(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                                       const Combat::SkillData& skill, uint8_t rank) {
  if (!movementServer_) return;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return;
  float yawUnused = 0.f;
  uint32_t layer = 0;
  tryGetPlayerYawLayer(movementServer_, sourcePlayerId, yawUnused, layer);

  ActiveProjectile p;
  p.sourcePlayerId = sourcePlayerId;
  p.payload = payload;
  p.rank = rank;
  p.originX = sx;
  p.originY = sy;
  p.originZ = sz;
  SkillShape::yawToDir(payload.aimYawDeg, p.dirX, p.dirY);
  p.speed = skill.effectiveTravelSpeed();
  p.maxDist = skill.effectiveShapeLength();
  p.radius = std::max(10.f, skill.effectiveShapeWidth() * 0.5f);
  p.pierce = skill.projectilePierces();
  p.layer = layer;
  p.startedAtMs = Core::steadyNowMs();
  {
    std::lock_guard<std::mutex> lock(projectilesMu_);
    p.projectileId = nextProjectileId_++;
    if (nextProjectileId_ == 0) nextProjectileId_ = 1;
  }

  ProjectileSpawnPayload spawn;
  spawn.projectileId = p.projectileId;
  spawn.sourceType = static_cast<uint8_t>(CombatTargetType::Player);
  spawn.sourceId = sourcePlayerId;
  spawn.skillId = payload.skillId;
  spawn.originX = sx;
  spawn.originY = sy;
  spawn.originZ = sz;
  spawn.yawDeg = payload.aimYawDeg;
  spawn.speed = p.speed;
  spawn.maxDist = p.maxDist;
  spawn.radius = p.radius;
  // A9: sem VFX próprio de projétil, usa o rastro da skill (senão o projétil sai invisível).
  spawn.vfxPath = skill.projectileVfxPath.empty() ? skill.vfxPath : skill.projectileVfxPath;
  movementServer_->broadcastNearWorldXY(sx, sy, encodeProjectileSpawn(spawn), 8000.f, layer);

  std::lock_guard<std::mutex> lock(projectilesMu_);
  projectiles_.push_back(std::move(p));
}

void CombatCoreEngine::spawnBasicProjectile(uint32_t sourcePlayerId, const BasicAttackDef& basic, float yawDeg,
                                            float boostDamage, float boostPoise) {
  if (!movementServer_) return;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return;
  float yawUnused = 0.f;
  uint32_t layer = 0;
  tryGetPlayerYawLayer(movementServer_, sourcePlayerId, yawUnused, layer);

  ActiveProjectile p;
  p.sourcePlayerId = sourcePlayerId;
  p.basicAttack = true;
  p.boostDamage = std::max(1.f, boostDamage);
  p.boostPoise = std::max(1.f, boostPoise);
  p.payload.sourcePlayerId = sourcePlayerId;
  p.payload.skillId = basic.skillId;
  p.payload.aimFlags = 0x01;
  p.payload.aimYawDeg = yawDeg;
  p.originX = sx;
  p.originY = sy;
  p.originZ = sz;
  SkillShape::yawToDir(yawDeg, p.dirX, p.dirY);
  p.speed = basic.projectileSpeed;
  p.maxDist = basic.projectileLength;
  p.radius = std::max(10.f, basic.projectileWidth * 0.5f);
  p.pierce = false;
  p.layer = layer;
  p.startedAtMs = Core::steadyNowMs();
  {
    std::lock_guard<std::mutex> lock(projectilesMu_);
    p.projectileId = nextProjectileId_++;
    if (nextProjectileId_ == 0) nextProjectileId_ = 1;
  }

  ProjectileSpawnPayload spawn;
  spawn.projectileId = p.projectileId;
  spawn.sourceType = static_cast<uint8_t>(CombatTargetType::Player);
  spawn.sourceId = sourcePlayerId;
  spawn.skillId = basic.skillId;
  spawn.originX = sx;
  spawn.originY = sy;
  spawn.originZ = sz;
  spawn.yawDeg = yawDeg;
  spawn.speed = p.speed;
  spawn.maxDist = p.maxDist;
  spawn.radius = p.radius;
  spawn.vfxPath = basic.projectileVfxPath;
  movementServer_->broadcastNearWorldXY(sx, sy, encodeProjectileSpawn(spawn), 8000.f, layer);
  markPlayerInCombat(sourcePlayerId);

  std::lock_guard<std::mutex> lock(projectilesMu_);
  projectiles_.push_back(std::move(p));
}

void CombatCoreEngine::spawnLobProjectile(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                                          const Combat::SkillData& skill, uint8_t rank) {
  if (!movementServer_) return;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return;
  float yawUnused = 0.f;
  uint32_t layer = 0;
  tryGetPlayerYawLayer(movementServer_, sourcePlayerId, yawUnused, layer);

  ActiveProjectile p;
  p.sourcePlayerId = sourcePlayerId;
  p.payload = payload;
  p.rank = rank;
  p.lob = true;
  p.originX = sx;
  p.originY = sy;
  p.originZ = sz;
  p.landX = payload.targetX;
  p.landY = payload.targetY;
  p.landZ = std::isfinite(payload.targetZ) && payload.targetZ != 0.f ? payload.targetZ : sz;
  const float dx = p.landX - sx;
  const float dy = p.landY - sy;
  const float dist = std::sqrt(dx * dx + dy * dy);
  if (dist > 1.f) {
    p.dirX = dx / dist;
    p.dirY = dy / dist;
  } else {
    SkillShape::yawToDir(payload.aimYawDeg, p.dirX, p.dirY);
  }
  p.speed = skill.effectiveTravelSpeed();
  // Pé do caster: cai na hora (sem voo de 0 uu).
  p.maxDist = std::max(1.f, dist);
  p.radius = static_cast<float>(skill.effectiveAreaRadius());
  p.layer = layer;
  p.startedAtMs = Core::steadyNowMs();
  {
    std::lock_guard<std::mutex> lock(projectilesMu_);
    p.projectileId = nextProjectileId_++;
    if (nextProjectileId_ == 0) nextProjectileId_ = 1;
  }

  ProjectileSpawnPayload spawn;
  spawn.projectileId = p.projectileId;
  spawn.sourceType = static_cast<uint8_t>(CombatTargetType::Player);
  spawn.sourceId = sourcePlayerId;
  spawn.skillId = payload.skillId;
  spawn.originX = sx;
  spawn.originY = sy;
  spawn.originZ = sz;
  spawn.yawDeg = std::atan2(p.dirY, p.dirX) * 180.f / 3.14159265f;
  spawn.speed = p.speed;
  spawn.maxDist = p.maxDist;
  spawn.radius = p.radius;
  // Trailing do 148: altura do arco e Z do pouso (o cliente desenha a parábola).
  spawn.arcApexUu = static_cast<uint16_t>(std::clamp(dist * 0.35f, 120.f, 600.f));
  spawn.targetZ = p.landZ;
  spawn.vfxPath = skill.projectileVfxPath.empty() ? skill.vfxPath : skill.projectileVfxPath;
  movementServer_->broadcastNearWorldXY(sx, sy, encodeProjectileSpawn(spawn), 8000.f, layer);
  markPlayerInCombat(sourcePlayerId);

  std::lock_guard<std::mutex> lock(projectilesMu_);
  projectiles_.push_back(std::move(p));
}

void CombatCoreEngine::landLobProjectile(const ActiveProjectile& p) {
  SkillCastPayload landed = p.payload;
  landed.targetX = p.landX;
  landed.targetY = p.landY;
  landed.targetZ = p.landZ;
  struct LobLandedGuard {
    LobLandedGuard() { g_lobLanded = true; }
    ~LobLandedGuard() { g_lobLanded = false; }
  } lobGuard;
  AreaCenterScope center(p.landX, p.landY, p.landZ);
  finalizeSkillCastHit(p.sourcePlayerId, landed);
}

void CombatCoreEngine::broadcastProjectileEnd(const ActiveProjectile& p, float x, float y, float z,
                                              ProjectileEndReason reason) {
  if (!movementServer_) return;
  ProjectileEndPayload end;
  end.projectileId = p.projectileId;
  end.x = x;
  end.y = y;
  end.z = z;
  end.reason = static_cast<uint8_t>(reason);
  movementServer_->broadcastNearWorldXY(p.originX, p.originY, encodeProjectileEnd(end), 8000.f,
                                        p.layer);
}

bool CombatCoreEngine::displaceNpcSelf(uint32_t npcInstanceId, ActorDisplaceKind kind, float& toX, float& toY,
                                       float& toZ, float yawDeg, float travelSpeed, float minDurationMs) {
  if (!npcManager_) return false;
  ActorDisplacedPayload displaced;
  uint32_t layer = 0;
  bool found = false;
  npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& npc) {
    if (npc.isDead) return;
    displaced.fromX = npc.x;
    displaced.fromY = npc.y;
    displaced.fromZ = npc.z;
    layer = npc.instanceId;
    found = true;
  });
  if (!found) return false;
  // Para na parede/pilar pela navmesh FORA do lock dos NPCs (o resolver trava as instâncias).
  clampDisplacementToNav(layer, displaced.fromX, displaced.fromY, displaced.fromZ, toX, toY, toZ);
  const float dist = std::sqrt((toX - displaced.fromX) * (toX - displaced.fromX) +
                               (toY - displaced.fromY) * (toY - displaced.fromY));
  if (dist < 1.f) return false;
  displaced.targetType = static_cast<uint8_t>(CombatTargetType::Npc);
  displaced.targetId = npcInstanceId;
  displaced.kind = static_cast<uint8_t>(kind);
  displaced.toX = toX;
  displaced.toY = toY;
  displaced.toZ = toZ;
  displaced.durationMs = static_cast<uint16_t>(
      std::clamp(dist / std::max(200.f, travelSpeed) * 1000.f, std::max(50.f, minDurationMs), 1500.f));
  const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(displaced.durationMs);
  npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& npc) {
    npc.x = toX;
    npc.y = toY;
    npc.z = toZ;
    npc.yaw = yawDeg;
    npc.nav.clear();  // caminho antigo não vale mais
    npc.displacedUntil = until;
    broadcastNpcState(npcManager_->toStatePayload(npc), npc.instanceId);
  });
  broadcastActorDisplaced(displaced, layer);
  return true;
}

void CombatCoreEngine::spawnNpcProjectile(uint32_t npcInstanceId, uint32_t npcSkillId, uint8_t rank,
                                          const Combat::SkillData& skill, float yawDeg) {
  if (!movementServer_ || !npcManager_) return;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  uint32_t layer = 0;
  bool found = false;
  npcManager_->mutateInstance(npcInstanceId, [&](NpcRuntimeInstance& npc) {
    if (npc.isDead) return;
    sx = npc.x;
    sy = npc.y;
    sz = npc.z;
    layer = npc.instanceId;
    found = true;
  });
  if (!found) return;

  ActiveProjectile p;
  p.sourceNpcId = npcInstanceId;
  p.payload.skillId = npcSkillId;
  p.payload.aimYawDeg = yawDeg;
  p.rank = rank;
  p.originX = sx;
  p.originY = sy;
  p.originZ = sz;
  SkillShape::yawToDir(yawDeg, p.dirX, p.dirY);
  p.speed = skill.effectiveTravelSpeed();
  p.maxDist = skill.effectiveShapeLength();
  // Para na parede/pilar: o alcance vai só até onde a navmesh deixa (o mob já atira só com visão).
  float ex = sx + p.dirX * p.maxDist, ey = sy + p.dirY * p.maxDist, ez = sz;
  if (clampDisplacementToNav(layer, sx, sy, sz, ex, ey, ez)) {
    p.maxDist = std::max(50.f, std::sqrt((ex - sx) * (ex - sx) + (ey - sy) * (ey - sy)));
  }
  p.radius = std::max(10.f, skill.effectiveShapeWidth() * 0.5f);
  p.pierce = skill.projectilePierces();
  p.layer = layer;
  p.startedAtMs = Core::steadyNowMs();
  {
    std::lock_guard<std::mutex> lock(projectilesMu_);
    p.projectileId = nextProjectileId_++;
    if (nextProjectileId_ == 0) nextProjectileId_ = 1;
  }

  ProjectileSpawnPayload spawn;
  spawn.projectileId = p.projectileId;
  spawn.sourceType = static_cast<uint8_t>(CombatTargetType::Npc);
  spawn.sourceId = npcInstanceId;
  spawn.skillId = npcSkillId;
  spawn.originX = sx;
  spawn.originY = sy;
  spawn.originZ = sz;
  spawn.yawDeg = yawDeg;
  spawn.speed = p.speed;
  spawn.maxDist = p.maxDist;
  spawn.radius = p.radius;
  // A9: sem VFX próprio de projétil, usa o rastro da skill (senão o projétil sai invisível).
  spawn.vfxPath = skill.projectileVfxPath.empty() ? skill.vfxPath : skill.projectileVfxPath;
  movementServer_->broadcastNearWorldXY(sx, sy, encodeProjectileSpawn(spawn), 8000.f, layer);

  std::lock_guard<std::mutex> lock(projectilesMu_);
  projectiles_.push_back(std::move(p));
}

void CombatCoreEngine::loadDashTuning() {
  // Ordem: banco (Manager → Fórmulas de combate) > server.json combat.dash.* > padrão.
  auto& cfg = Core::ConfigManager::getInstance();
  int distance = cfg.get<int>("combat.dash.distance", 450);
  int durationMs = cfg.get<int>("combat.dash.duration_ms", 200);
  int cooldownMs = cfg.get<int>("combat.dash.cooldown_ms", 5000);
  int dodgeMs = cfg.get<int>("combat.dash.dodge_ms", 200);
  const char* source = "server.json/padrão";
  // Sem cache: o reload_combat_formulas pega as colunas logo depois do SQL, sem reiniciar a zone.
  if (db_ && db_->isConnected() && !db_->executeQuery("SHOW TABLES LIKE 'combat_formula_settings'").empty() &&
      !db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'dash_dodge_ms'").empty()) {
    const auto rows = db_->executeQuery(
        "SELECT dash_distance, dash_duration_ms, dash_cooldown_ms, dash_dodge_ms "
        "FROM combat_formula_settings WHERE id = 1");
    if (!rows.empty() && rows[0].size() >= 4) {
      const auto& r = rows[0];
      auto i = [&r](size_t idx, int def) {
        try {
          return r[idx].empty() ? def : std::stoi(r[idx]);
        } catch (...) {
          return def;
        }
      };
      distance = i(0, distance);
      durationMs = i(1, durationMs);
      cooldownMs = i(2, cooldownMs);
      dodgeMs = i(3, dodgeMs);
      source = "banco";
    }
  }
  DashTuning t;
  t.distance = static_cast<float>(std::clamp(distance, 100, 1500));
  t.durationMs = std::clamp(durationMs, 80, 1000);
  t.cooldownMs = std::clamp(cooldownMs, 500, 120000);
  t.dodgeMs = std::clamp(dodgeMs, 0, 1000);
  {
    std::lock_guard<std::mutex> lock(dashMu_);
    dashTuning_ = t;
  }
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] dash ({}): distância={:.0f} duração={}ms cooldown={}ms i-frames={}ms", source,
      t.distance, t.durationMs, t.cooldownMs, t.dodgeMs);
}

CombatCoreEngine::DashTuning CombatCoreEngine::currentDashTuning() {
  std::lock_guard<std::mutex> lock(dashMu_);
  return dashTuning_;
}

void CombatCoreEngine::loadFeelTuning() {
  // F1 (PLANO_FLUIDEZ_COMBATE_UE561): Manager → Fórmulas de combate > padrão. Escalas globais vão ao
  // cliente pelo 163; o básico de NPC (sem linha de skill) usa feel_npc_basic_* aqui na zone.
  FeelTuning t;
  const char* source = "padrão";
  if (db_ && db_->isConnected() && !db_->executeQuery("SHOW TABLES LIKE 'combat_formula_settings'").empty() &&
      !db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'feel_vfx_intensity_pct'").empty()) {
    // F2: fila de comando e dano do básico no contato (colunas opcionais; ausentes = padrão).
    if (!db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'feel_input_buffer_ms'").empty()) {
      const auto f2 = db_->executeQuery(
          "SELECT feel_input_buffer_ms, feel_basic_hit_at_contact FROM combat_formula_settings WHERE id = 1");
      if (!f2.empty() && f2[0].size() >= 2) {
        try {
          t.sync.inputBufferMs = static_cast<uint16_t>(std::clamp(std::stoi(f2[0][0]), 0, 1500));
          t.basicHitAtContact = std::stoi(f2[0][1]) != 0;
        } catch (...) {
        }
      }
    }
    // F3: tempo sem básico até o combo voltar ao golpe 1 (coluna opcional).
    if (!db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'feel_combo_reset_ms'").empty()) {
      const auto f3 = db_->executeQuery("SELECT feel_combo_reset_ms FROM combat_formula_settings WHERE id = 1");
      if (!f3.empty() && !f3[0].empty()) {
        try {
          t.sync.comboResetMs = static_cast<uint16_t>(std::clamp(std::stoi(f3[0][0]), 300, 10000));
        } catch (...) {
        }
      }
    }
    // A1 (PLANO_COMBATE_ACTION_UE561): compensação de latência e alvos do golpe action (colunas opcionais).
    if (!db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'action_lagcomp_max_ms'").empty()) {
      const auto a1 = db_->executeQuery(
          "SELECT action_lagcomp_max_ms, action_max_targets, action_debug_shapes FROM combat_formula_settings "
          "WHERE id = 1");
      if (!a1.empty() && a1[0].size() >= 3) {
        try {
          t.actionLagCompMaxMs = static_cast<uint32_t>(std::clamp(std::stoi(a1[0][0]), 0, 400));
          t.actionMaxTargets = static_cast<uint32_t>(std::clamp(std::stoi(a1[0][1]), 1, 10));
          t.actionDebugShapes = std::stoi(a1[0][2]) != 0;
        } catch (...) {
        }
      }
    }
    const auto rows = db_->executeQuery(
        "SELECT feel_shake_scale_pct, feel_nearby_radius, feel_nearby_scale_pct, feel_hit_stop_scale_pct, "
        "feel_crit_bonus_pct, feel_vfx_intensity_pct, feel_npc_basic_shake, feel_npc_basic_hit_stop_ms "
        "FROM combat_formula_settings WHERE id = 1");
    if (!rows.empty() && rows[0].size() >= 8) {
      const auto& r = rows[0];
      auto d = [&r](size_t idx, double def) {
        try {
          return r[idx].empty() ? def : std::stod(r[idx]);
        } catch (...) {
          return def;
        }
      };
      t.sync.shakeScalePct = static_cast<uint16_t>(std::clamp(d(0, 100), 0.0, 300.0));
      t.sync.nearbyRadius = static_cast<uint16_t>(std::clamp(d(1, 1500), 0.0, 10000.0));
      t.sync.nearbyScalePct = static_cast<uint16_t>(std::clamp(d(2, 35), 0.0, 200.0));
      t.sync.hitStopScalePct = static_cast<uint16_t>(std::clamp(d(3, 100), 0.0, 300.0));
      t.sync.critBonusPct = static_cast<uint16_t>(std::clamp(d(4, 50), 0.0, 300.0));
      t.sync.vfxIntensityPct = static_cast<uint16_t>(std::clamp(d(5, 100), 0.0, 300.0));
      t.npcBasicShake = static_cast<float>(std::clamp(d(6, 0.3), 0.0, static_cast<double>(kImpactShakeMax)));
      t.npcBasicHitStopMs = static_cast<int>(std::clamp(d(7, 30), 0.0, static_cast<double>(kImpactHitStopMaxMs)));
      source = "banco";
    }
  }
  {
    std::lock_guard<std::mutex> lock(feelMu_);
    feelTuning_ = t;
  }
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] sensação de combate ({}): tremor {}% perto {}uu/{}% hit-stop {}% crítico +{}% VFX {}% "
      "| básico NPC {:.1f}/{}ms | fila {}ms, dano do básico {}, combo volta em {}ms | action: compensação até {}ms, "
      "{} alvos, cápsulas {}",
      source, t.sync.shakeScalePct, t.sync.nearbyRadius, t.sync.nearbyScalePct, t.sync.hitStopScalePct,
      t.sync.critBonusPct, t.sync.vfxIntensityPct, t.npcBasicShake, t.npcBasicHitStopMs, t.sync.inputBufferMs,
      t.basicHitAtContact ? "no contato" : "no clique", t.sync.comboResetMs, t.actionLagCompMaxMs,
      t.actionMaxTargets, t.actionDebugShapes ? "visíveis" : "ocultas");
  // Reload a quente: quem já está na zone recebe os valores novos.
  if (movementServer_) movementServer_->broadcastToAll(encodeCombatFeelSync(t.sync));
}

CombatCoreEngine::FeelTuning CombatCoreEngine::currentFeelTuning() {
  std::lock_guard<std::mutex> lock(feelMu_);
  return feelTuning_;
}

ImpactFeel CombatCoreEngine::impactFeelForSkill(const Combat::SkillData& skill, bool npcSource) const {
  // Automático (coluna vazia): área/forma tremem mais que alvo único; skill sem dano não treme.
  const bool area = skill.target == Combat::TargetType::AREA || skill.areaRadius > 0 || skill.isShapedAim();
  const bool damaging = skillHasDamageEffect(skill) || skill.powerCoef > 0;
  const float autoShake = damaging ? (area ? 1.2f : 0.8f) : 0.f;
  const int autoStop = damaging ? (area ? 60 : 45) : 0;
  return resolveImpactFeel(skill.impactShake, skill.hitStopMs, autoShake, autoStop,
                           npcSource ? kImpactFlagSourceNpc : 0);
}

bool CombatCoreEngine::isDashDodging(uint32_t playerId, int64_t nowMs) {
  std::lock_guard<std::mutex> lock(dashMu_);
  const auto it = dashDodgeUntilMs_.find(playerId);
  if (it != dashDodgeUntilMs_.end() && nowMs < it->second) return true;
  // A8: i-frames da skill (rolamento, salto) contam como os do dash.
  const auto sk = skillIframes_.find(playerId);
  return sk != skillIframes_.end() && nowMs >= sk->second.startMs && nowMs < sk->second.endMs;
}

void CombatCoreEngine::sendPlayerDashResult(uint32_t playerId, PlayerDashStatus status,
                                            uint32_t remainingMs) {
  if (!movementServer_) return;
  PlayerDashResultPayload r;
  r.status = static_cast<uint8_t>(status);
  r.cooldownMs = remainingMs;
  // A2: sem cooldown fixo (o dash gasta estamina); o total é a espera desta resposta.
  r.totalCooldownMs = remainingMs;
  movementServer_->sendToPlayer(playerId, encodePlayerDashResult(r));
}

void CombatCoreEngine::processPlayerDash(uint32_t playerId, float yawDeg) {
  if (!movementServer_) return;
  const int64_t now = Core::steadyNowMs();
  // Cópia: o Manager pode recarregar os valores (reload_combat_formulas) no meio do dash.
  const DashTuning tuning = currentDashTuning();
  // A2: o dash gasta estamina (cargas = estamina ÷ custo); só um intervalo mínimo entre dois dashes.
  const ActionVitals::Tuning vitals = currentActionTuning();
  uint32_t dashWaitMs = 0;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    ActionVitals::State& s = actionStates_[playerId];
    ActionVitals::ensureInit(s, vitals, now);
    ActionVitals::tick(s, vitals, now);
    const bool tooSoon = s.lastDashMs > 0 && now - s.lastDashMs < vitals.dashMinIntervalMs;
    if (tooSoon || s.stamina + 0.001f < vitals.dashCost) {
      dashWaitMs = tooSoon ? static_cast<uint32_t>(vitals.dashMinIntervalMs - (now - s.lastDashMs))
                           : std::max<uint32_t>(1, ActionVitals::msUntilDash(s, vitals, now));
      s.sentFlags = 0xFF;  // força o 165 no próximo tick (o cliente desfaz a previsão)
    }
  }
  if (dashWaitMs > 0) {
    sendPlayerDashResult(playerId, PlayerDashStatus::OnCooldown, dashWaitMs);
    return;
  }
  cancelChargeForAction(playerId);  // A10: o dash solta a carga sem o golpe
  endChannel(playerId, ChannelEndReason::Stopped);  // A10: o dash corta o feixe

  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(playerId, sx, sy, sz) || movementServer_->hasPersonalShopOpen(playerId)) {
    sendPlayerDashResult(playerId, PlayerDashStatus::Unavailable, 0);
    return;
  }
  Combat::CharacterState state;
  if (stateLoader_ && stateLoader_->getCachedOrWarm(playerId, state)) {
    overlayRuntimeBuffs(playerId, state);
    if (!state.isAlive) {
      sendPlayerDashResult(playerId, PlayerDashStatus::Unavailable, 0);
      return;
    }
    if (!state.canMove()) {
      sendPlayerDashResult(playerId, PlayerDashStatus::Blocked, 0);
      return;
    }
  }

  // Dash durante o cast cancela o cast (como andar: devolve mana e CD).
  interruptPlayerCast(playerId, SkillCastInterruptReason::Moved);
  // F2: dash na antecipação do ataque básico cancela o golpe, sem dano (o cooldown já foi gasto).
  if (cancelPendingBasicHit(playerId)) {
    Core::Logger::getInstance().debug("[CombatCoreEngine] dash cancelou o básico pendente (player {})", playerId);
  }

  const float rad = yawDeg * 3.14159265f / 180.f;
  float ex = sx + std::cos(rad) * tuning.distance;
  float ey = sy + std::sin(rad) * tuning.distance;
  float ez = sz;
  clampPlayerDisplacement(playerId, sx, sy, sz, ex, ey, ez);  // bot: para na parede/pilar
  uint32_t nextDashMs = static_cast<uint32_t>(vitals.dashMinIntervalMs);
  bool guardLowered = false;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    ActionVitals::State& s = actionStates_[playerId];
    guardLowered = ActionVitals::lowerGuard(s, now);  // dash baixa a guarda
    ActionVitals::tryDash(s, vitals, now);
    nextDashMs = std::max<uint32_t>(nextDashMs, ActionVitals::msUntilDash(s, vitals, now));
    s.sentFlags = 0xFF;  // 165 no próximo tick
  }
  if (guardLowered) broadcastGuardEvent(playerId, GuardEventKind::Lowered, 0, 0);
  {
    std::lock_guard<std::mutex> lock(dashMu_);
    dashReadyAtMs_[playerId] = now + nextDashMs;  // bots leem isto para decidir o dash
    dashDodgeUntilMs_[playerId] = now + tuning.dodgeMs;
    dashStartMs_[playerId] = now;  // A8: esquiva perfeita conta daqui
  }

  // Mesmo caminho da investida (skill DASH): 147 para todos e 123 varrido para o dono
  // (o cliente para antes de parede).
  ActorDisplacedPayload displaced;
  displaced.targetType = static_cast<uint8_t>(CombatTargetType::Player);
  displaced.targetId = playerId;
  displaced.kind = static_cast<uint8_t>(ActorDisplaceKind::Dodge);
  displaced.fromX = sx;
  displaced.fromY = sy;
  displaced.fromZ = sz;
  displaced.toX = ex;
  displaced.toY = ey;
  displaced.toZ = ez;
  displaced.durationMs = static_cast<uint16_t>(tuning.durationMs);
  broadcastActorDisplaced(displaced, 0);
  movementServer_->teleportPlayer(playerId, ex, ey, ez, /*sweepFromCurrent=*/true);
  sendPlayerDashResult(playerId, PlayerDashStatus::Ok, nextDashMs);

  Core::Logger::getInstance().debug("[CombatCoreEngine] PlayerDash player={} yaw={:.1f} ({:.0f},{:.0f})->({:.0f},{:.0f})",
                                    playerId, yawDeg, sx, sy, ex, ey);
}

// ---------------------------------------------------------------------------
// A2/A3 (PLANO_COMBATE_ACTION_UE561): estamina, corrida e guarda. Opcodes 164 (entrada), 165 (dono), 166 (AOI).
// ---------------------------------------------------------------------------
namespace {
// Faixa dos efeitos de conjunto: buff só em memória (active_buffs.skill_id tem FK para skills).
constexpr uint32_t kGuardBreakStunSkillId = ItemSetRules::kProcSkillIdEnd - 2;
constexpr uint32_t kParryStunSkillId = ItemSetRules::kProcSkillIdEnd - 1;
}  // namespace

void CombatCoreEngine::enqueueActionInput(uint32_t playerId, uint8_t kind, bool active) {
  if (playerId == 0) return;
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.sourcePlayerId = playerId;
  job.worldOp = [this, playerId, kind, active]() { processActionInput(playerId, kind, active); };
  enqueueJob(std::move(job));
}

void CombatCoreEngine::enqueueChannelInput(uint32_t playerId, const ChannelBeamClientPayload& payload) {
  if (playerId == 0) return;
  CombatJob job;
  job.kind = CombatJobKind::WorldOp;
  job.sourcePlayerId = playerId;
  job.worldOp = [this, playerId, payload]() { processChannelInput(playerId, payload); };
  enqueueJob(std::move(job));
}

// ---------------------------------------------------------------------------
// A10 (PLANO_MIGRACAO_ACTION_UE561): feixe canalizado do DarkMage (skills.aim_mode 9, opcode 169).
// O cast paga mana/CD normalmente; no fim do cast o feixe começa e acerta a linha à frente do caster a
// cada channel_tick_ms, com channelTickScale do poder por acerto. O cliente manda a mira (~10 Hz) e a
// zone gira o feixe no máximo channel_turn_dps. Outra skill, básico, dash, guarda, CC ou morte cortam.
// ---------------------------------------------------------------------------
namespace {
float normalizeYawDeg(float yaw) {
  while (yaw > 180.f) yaw -= 360.f;
  while (yaw < -180.f) yaw += 360.f;
  return yaw;
}
}  // namespace

void CombatCoreEngine::startChannel(uint32_t playerId, const SkillCastPayload& payload,
                                    const Combat::SkillData& skill, uint8_t rank) {
  if (!movementServer_) return;
  endChannel(playerId, ChannelEndReason::Stopped);
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(playerId, sx, sy, sz)) return;
  float yawUnused = 0.f;
  uint32_t layer = 0;
  tryGetPlayerYawLayer(movementServer_, playerId, yawUnused, layer);

  float yaw = payload.aimYawDeg;
  if ((payload.aimFlags & 0x01) == 0 || !std::isfinite(yaw)) {
    yaw = std::atan2(payload.targetY - sy, payload.targetX - sx) * 180.f / 3.14159265f;
  }
  yaw = normalizeYawDeg(yaw);
  const int64_t now = Core::steadyNowMs();
  ActiveChannel ch;
  ch.playerId = playerId;
  ch.skillId = skill.skillId;
  ch.rank = rank;
  ch.payload = payload;
  ch.yawDeg = yaw;
  ch.desiredYawDeg = yaw;
  ch.sentYawDeg = yaw;
  ch.lastTurnMs = now;
  ch.lastUpdateSentMs = now;
  ch.tickMs = skill.effectiveChannelTickMs();
  ch.endsAtMs = now + static_cast<int64_t>(skill.effectiveChannelMs());
  ch.nextTickMs = now;  // o primeiro acerto sai já no início
  ch.layer = layer;
  {
    std::lock_guard<std::mutex> lock(channelsMu_);
    channels_[playerId] = ch;
  }

  ChannelBeamStartPayload start;
  start.sourceId = playerId;
  start.skillId = skill.skillId;
  start.yawDeg = yaw;
  start.length = static_cast<uint16_t>(skill.effectiveShapeLength());
  start.width = static_cast<uint16_t>(skill.effectiveShapeWidth());
  start.durationMs = skill.effectiveChannelMs();
  start.tickMs = static_cast<uint16_t>(ch.tickMs);
  start.movePct = static_cast<uint8_t>(skill.effectiveChannelMovePct());
  start.vfxPath = skill.projectileVfxPath;
  start.tipVfxPath = skill.hitVfxPath;
  movementServer_->broadcastNearWorldXY(sx, sy, encodeChannelBeamStart(start), 8000.f, layer);
  markPlayerInCombat(playerId);
  Core::Logger::getInstance().debug("[CombatCoreEngine] feixe: player {} skill {} por {} ms (tick {} ms)", playerId,
                                    skill.skillId, start.durationMs, ch.tickMs);
}

bool CombatCoreEngine::endChannel(uint32_t playerId, ChannelEndReason reason) {
  if (playerId == 0) return false;
  ActiveChannel ch;
  {
    std::lock_guard<std::mutex> lock(channelsMu_);
    const auto it = channels_.find(playerId);
    if (it == channels_.end()) return false;
    ch = it->second;
    channels_.erase(it);
  }
  if (!movementServer_) return true;
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(playerId, sx, sy, sz)) {
    sx = ch.payload.targetX;
    sy = ch.payload.targetY;
  }
  movementServer_->broadcastNearWorldXY(sx, sy, encodeChannelBeamEnd(playerId, reason), 8000.f, ch.layer);
  return true;
}

void CombatCoreEngine::processChannelInput(uint32_t playerId, const ChannelBeamClientPayload& payload) {
  if (payload.kind == static_cast<uint8_t>(ChannelBeamKind::Stop)) {
    bool mine = false;
    {
      std::lock_guard<std::mutex> lock(channelsMu_);
      const auto it = channels_.find(playerId);
      mine = it != channels_.end() && (payload.skillId == 0 || it->second.skillId == payload.skillId);
    }
    if (mine) endChannel(playerId, ChannelEndReason::Stopped);
    return;
  }
  if (payload.kind != static_cast<uint8_t>(ChannelBeamKind::Aim) || !std::isfinite(payload.yawDeg)) return;
  std::lock_guard<std::mutex> lock(channelsMu_);
  const auto it = channels_.find(playerId);
  if (it == channels_.end() || it->second.skillId != payload.skillId) return;
  it->second.desiredYawDeg = normalizeYawDeg(payload.yawDeg);
}

void CombatCoreEngine::tickChannels(int64_t nowMs) {
  std::vector<ActiveChannel> due;
  std::vector<std::pair<uint32_t, ChannelEndReason>> ends;
  std::vector<std::pair<ActiveChannel, float>> updates;
  {
    std::lock_guard<std::mutex> lock(channelsMu_);
    if (channels_.empty()) return;
    for (auto& [playerId, ch] : channels_) {
      const Combat::SkillData* skill = skillService_ ? skillService_->getSkillData(ch.skillId) : nullptr;
      if (!skill) {
        ends.emplace_back(playerId, ChannelEndReason::Interrupted);
        continue;
      }
      // Giro limitado: o feixe persegue a mira, não salta para ela.
      const float dt = static_cast<float>(std::max<int64_t>(0, nowMs - ch.lastTurnMs)) / 1000.f;
      ch.lastTurnMs = nowMs;
      const float delta = normalizeYawDeg(ch.desiredYawDeg - ch.yawDeg);
      const float maxStep = skill->effectiveChannelTurnDps() * dt;
      ch.yawDeg = normalizeYawDeg(ch.yawDeg + std::clamp(delta, -maxStep, maxStep));
      if (std::fabs(normalizeYawDeg(ch.yawDeg - ch.sentYawDeg)) > 1.f && nowMs - ch.lastUpdateSentMs >= 90) {
        ch.sentYawDeg = ch.yawDeg;
        ch.lastUpdateSentMs = nowMs;
        updates.emplace_back(ch, ch.yawDeg);
      }
      if (nowMs >= ch.nextTickMs && nowMs < ch.endsAtMs) {
        ch.nextTickMs += static_cast<int64_t>(ch.tickMs);
        if (ch.nextTickMs < nowMs) ch.nextTickMs = nowMs + static_cast<int64_t>(ch.tickMs);
        due.push_back(ch);
      }
      if (nowMs >= ch.endsAtMs) ends.emplace_back(playerId, ChannelEndReason::Finished);
    }
  }
  if (movementServer_) {
    for (const auto& [ch, yaw] : updates) {
      float sx = 0.f, sy = 0.f, sz = 0.f;
      if (!tryGetPlayerPosition(ch.playerId, sx, sy, sz)) continue;
      movementServer_->broadcastNearWorldXY(sx, sy, encodeChannelBeamUpdate(ch.playerId, yaw), 8000.f, ch.layer);
    }
  }
  for (const auto& ch : due) applyChannelTick(ch, nowMs);
  for (const auto& [playerId, reason] : ends) endChannel(playerId, reason);
}

void CombatCoreEngine::applyChannelTick(const ActiveChannel& ch, int64_t nowMs) {
  (void)nowMs;
  namespace SS = SkillShape;
  const Combat::SkillData* skill = skillService_ ? skillService_->getSkillData(ch.skillId) : nullptr;
  if (!skill) return;
  Combat::CharacterState sourceState;
  const bool haveSource = stateLoader_ && stateLoader_->getCachedOrWarm(ch.playerId, sourceState);
  if (haveSource) overlayRuntimeBuffs(ch.playerId, sourceState);
  // Morto, atordoado ou silenciado: o feixe cai (o CC novo já corta pelo interruptCastOf).
  if (!haveSource || !sourceState.isAlive || sourceState.isStunned || sourceState.isSilenced) {
    endChannel(ch.playerId, ChannelEndReason::Interrupted);
    return;
  }
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(ch.playerId, sx, sy, sz)) {
    endChannel(ch.playerId, ChannelEndReason::Interrupted);
    return;
  }
  float fx = 1.f, fy = 0.f;
  SS::yawToDir(ch.yawDeg, fx, fy);
  const float len = skill->effectiveShapeLength();
  const float bx = sx + fx * len;
  const float by = sy + fy * len;
  const float hitR = skill->effectiveShapeWidth() * 0.5f + SS::kTargetRadius;
  const size_t cap = skill->effectiveMaxTargets(kMaxAreaTargets);
  const auto targets = collectShapeEnemies(
      ch.playerId,
      [=](float x, float y, float z) {
        return SS::withinHeight(z, sz) && SS::distSqPointSegment(x, y, sx, sy, bx, by) <= hitR * hitR;
      },
      sx, sy, sz, cap);
  if (targets.empty()) return;

  Combat::SkillData ranked = *skill;
  ranked.effects = skill->buildEffectsForRank(ch.rank);
  ranked.durationMs = skill->getEffectiveDurationMs(ch.rank);
  ranked.powerCoef = skill->getEffectivePowerCoef(ch.rank);
  ranked.resourceCost = skill->getEffectiveResourceCost(ch.rank);
  ranked.cooldownMs = skill->getEffectiveCooldownMs(ch.rank);
  const float rankFactor = skill->getRankBonusFactor(ch.rank) * skill->channelTickScale();
  SkillCastPayload p = ch.payload;
  p.aimFlags |= 0x01;
  p.aimYawDeg = ch.yawDeg;
  p.targetX = bx;
  p.targetY = by;
  p.targetZ = sz;
  applyShapedHits(ch.playerId, p, ranked, rankFactor, sourceState, haveSource, targets, (sx + bx) * 0.5f,
                  (sy + by) * 0.5f, sz);
  markPlayerInCombat(ch.playerId);
}

void CombatCoreEngine::loadActionVitalsTuning() {
  ActionVitals::Tuning t;
  const char* source = "padrão";
  if (db_ && db_->isConnected() && !db_->executeQuery("SHOW TABLES LIKE 'combat_formula_settings'").empty() &&
      !db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'stamina_max'").empty()) {
    const auto rows = db_->executeQuery(
        "SELECT stamina_max, stamina_regen_per_sec, stamina_regen_delay_ms, stamina_dash_cost, "
        "dash_min_interval_ms, stamina_sprint_per_sec, sprint_min_stamina, sprint_speed_pct, guard_max, "
        "guard_min_to_raise, guard_hold_drain_per_sec, guard_block_reduction_pct, guard_block_angle_deg, "
        "guard_damage_factor_pct, guard_regen_per_sec, guard_regen_delay_ms, guard_break_stun_ms, parry_window_ms, "
        "parry_stun_ms, guard_move_speed_pct FROM combat_formula_settings WHERE id = 1");
    if (!rows.empty() && rows[0].size() >= 20) {
      const auto& r = rows[0];
      auto d = [&r](size_t idx, double def, double lo, double hi) {
        try {
          return std::clamp(r[idx].empty() ? def : std::stod(r[idx]), lo, hi);
        } catch (...) {
          return def;
        }
      };
      t.staminaMax = static_cast<float>(d(0, 100, 1, 1000));
      t.staminaRegenPerSec = static_cast<float>(d(1, 20, 0, 1000));
      t.staminaRegenDelayMs = static_cast<int32_t>(d(2, 800, 0, 10000));
      t.dashCost = static_cast<float>(d(3, 25, 0, 1000));
      t.dashMinIntervalMs = static_cast<int32_t>(d(4, 350, 150, 10000));
      t.sprintCostPerSec = static_cast<float>(d(5, 12, 0, 1000));
      t.sprintMinStamina = static_cast<float>(d(6, 10, 0, 1000));
      t.sprintSpeedPct = static_cast<int32_t>(d(7, 150, 100, 300));
      t.guardMax = static_cast<float>(d(8, 100, 1, 1000));
      t.guardMinToRaise = static_cast<float>(d(9, 20, 0, 1000));
      t.guardHoldDrainPerSec = static_cast<float>(d(10, 5, 0, 1000));
      t.blockReductionPct = static_cast<int32_t>(d(11, 70, 0, 100));
      t.blockAngleDeg = static_cast<int32_t>(d(12, 120, 10, 360));
      t.guardDamageFactorPct = static_cast<int32_t>(d(13, 50, 0, 1000));
      t.guardRegenPerSec = static_cast<float>(d(14, 15, 0, 1000));
      t.guardRegenDelayMs = static_cast<int32_t>(d(15, 1500, 0, 20000));
      t.guardBreakStunMs = static_cast<int32_t>(d(16, 1200, 0, 10000));
      t.parryWindowMs = static_cast<int32_t>(d(17, 150, 0, 1000));
      t.parryStunMs = static_cast<int32_t>(d(18, 800, 0, 10000));
      t.guardMoveSpeedPct = static_cast<int32_t>(d(19, 50, 10, 100));
      source = "banco";
    }
    // A8 (add_action_defense.sql): esquiva perfeita em consulta própria (coluna ausente = padrões).
    if (!db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'perfect_dodge_window_ms'").empty()) {
      const auto pd = db_->executeQuery(
          "SELECT perfect_dodge_window_ms, perfect_dodge_stamina, perfect_dodge_crit_pct, perfect_dodge_bonus_ms "
          "FROM combat_formula_settings WHERE id = 1");
      if (!pd.empty() && pd[0].size() >= 4) {
        const auto& r = pd[0];
        auto d = [&r](size_t idx, double def, double lo, double hi) {
          try {
            return std::clamp(r[idx].empty() ? def : std::stod(r[idx]), lo, hi);
          } catch (...) {
            return def;
          }
        };
        t.perfectDodgeWindowMs = static_cast<int32_t>(d(0, 120, 0, 1000));
        t.perfectDodgeStamina = static_cast<float>(d(1, 25, 0, 1000));
        t.perfectDodgeCritPct = static_cast<int32_t>(d(2, 100, 0, 100));
        t.perfectDodgeBonusMs = static_cast<int32_t>(d(3, 2000, 0, 10000));
      }
    }
  }
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    actionTuning_ = t;
  }
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] estamina/guarda ({}): estamina {:.0f} (+{:.0f}/s após {}ms) dash {:.0f} (mín {}ms) "
      "corrida {:.0f}/s x{}% | guarda {:.0f} (mín {:.0f}, -{:.0f}/s erguida, +{:.0f}/s após {}ms) bloqueio {}% em {}° "
      "gasto {}% | quebra {}ms | parry {}ms/{}ms | andar em guarda {}%",
      source, t.staminaMax, t.staminaRegenPerSec, t.staminaRegenDelayMs, t.dashCost, t.dashMinIntervalMs,
      t.sprintCostPerSec, t.sprintSpeedPct, t.guardMax, t.guardMinToRaise, t.guardHoldDrainPerSec, t.guardRegenPerSec,
      t.guardRegenDelayMs, t.blockReductionPct, t.blockAngleDeg, t.guardDamageFactorPct, t.guardBreakStunMs,
      t.parryWindowMs, t.parryStunMs, t.guardMoveSpeedPct);
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] esquiva perfeita (A8): janela {}ms, +{:.0f} estamina, crítico +{}% por {}ms",
      t.perfectDodgeWindowMs, t.perfectDodgeStamina, t.perfectDodgeCritPct, t.perfectDodgeBonusMs);
  // Reload a quente: quem já está na zone recebe os ajustes novos.
  resendActionConfigToAll();
}

std::vector<uint8_t> CombatCoreEngine::actionConfigMsgForPlayerUnlocked(const ActionVitals::State& s) const {
  return encodeActionVitalsConfig(actionConfigPayload(ActionVitals::withClassGuard(actionTuning_, s.classGuard)));
}

void CombatCoreEngine::resendActionConfigToAll() {
  if (!movementServer_) return;
  std::vector<std::pair<uint32_t, std::vector<uint8_t>>> out;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    out.reserve(actionStates_.size());
    for (const auto& [pid, s] : actionStates_) out.emplace_back(pid, actionConfigMsgForPlayerUnlocked(s));
  }
  for (const auto& [pid, msg] : out) movementServer_->sendToPlayer(pid, msg);
}

// ---------------------------------------------------------------------------
// A6 (PLANO_MIGRACAO_ACTION_UE561): costas e flancos. Ajustes em Manager → Classes e Fórmulas.
// ---------------------------------------------------------------------------
void CombatCoreEngine::loadPositionBonus() {
  std::unordered_map<uint32_t, PositionBonus::ClassBonus> byClass;
  PositionBonus::Arcs arcs;
  const char* source = "padrão";
  if (db_ && db_->isConnected()) {
    // Consultas próprias com detecção de coluna (banco sem add_action_position_bonus.sql = padrões).
    if (!db_->executeQuery("SHOW COLUMNS FROM classes LIKE 'back_damage_pct'").empty()) {
      for (const auto& r : db_->executeQuery(
               "SELECT class_id, back_damage_pct, back_crit_pct, flank_damage_pct, flank_crit_pct FROM classes")) {
        if (r.size() < 5) continue;
        try {
          PositionBonus::ClassBonus b;
          b.backDamagePct = std::stoi(r[1]);
          b.backCritPct = std::stoi(r[2]);
          b.flankDamagePct = std::stoi(r[3]);
          b.flankCritPct = std::stoi(r[4]);
          byClass[static_cast<uint32_t>(std::stoul(r[0]))] = PositionBonus::clampBonus(b);
        } catch (...) {
        }
      }
      source = "banco";
    }
    if (!db_->executeQuery("SHOW TABLES LIKE 'combat_formula_settings'").empty() &&
        !db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'position_back_arc_deg'").empty()) {
      const auto rows = db_->executeQuery(
          "SELECT position_front_arc_deg, position_back_arc_deg FROM combat_formula_settings WHERE id = 1");
      if (!rows.empty() && rows[0].size() >= 2) {
        try {
          arcs.frontArcDeg = std::stoi(rows[0][0]);
          arcs.backArcDeg = std::stoi(rows[0][1]);
        } catch (...) {
        }
      }
    }
  }
  arcs = PositionBonus::clampArcs(arcs);
  const size_t classCount = byClass.size();
  {
    std::lock_guard<std::mutex> lock(positionMu_);
    positionBonusByClass_ = std::move(byClass);
    positionArcs_ = arcs;
  }
  Core::Logger::getInstance().info("[CombatCoreEngine] posição (A6, {}): {} classes, frente {}°, costas {}°", source,
                                   classCount, arcs.frontArcDeg, arcs.backArcDeg);
}

PositionBonus::HitPosition CombatCoreEngine::resolveHitPosition(uint32_t sourcePlayerId, uint32_t classId,
                                                               uint8_t targetType, uint32_t targetId,
                                                               const float* targetXY,
                                                               PositionBonus::ClassBonus& outBonus) const {
  using PositionBonus::HitPosition;
  outBonus = PositionBonus::ClassBonus{};
  // Fonte NPC (efeitos de skill de mob) não tem bônus de posição.
  if (g_npcSourceEffects || sourcePlayerId == 0 || targetId == 0 || !movementServer_) return HitPosition::Front;
  if (targetType == static_cast<uint8_t>(CombatTargetType::Player) && targetId == sourcePlayerId) {
    return HitPosition::Front;
  }
  float sx = 0.f, sy = 0.f, sz = 0.f;
  if (!tryGetPlayerPosition(sourcePlayerId, sx, sy, sz)) return HitPosition::Front;
  float tx = 0.f, ty = 0.f, tz = 0.f, tyaw = 0.f;
  if (targetType == static_cast<uint8_t>(CombatTargetType::Npc)) {
    const NpcRuntimeInstance* npc = npcManager_ ? npcManager_->findInstance(targetId) : nullptr;
    if (!npc || npc->aiProfile.backProtected) return HitPosition::Front;
    tx = npc->x;
    ty = npc->y;
    tyaw = npc->yaw;
  } else if (targetType == static_cast<uint8_t>(CombatTargetType::Player)) {
    if (!movementServer_->tryGetPlayerPose(targetId, tx, ty, tz, tyaw)) return HitPosition::Front;
  } else {
    return HitPosition::Front;
  }
  if (targetXY) {
    tx = targetXY[0];
    ty = targetXY[1];
  }
  PositionBonus::Arcs arcs;
  {
    std::lock_guard<std::mutex> lock(positionMu_);
    arcs = positionArcs_;
    const auto it = positionBonusByClass_.find(classId);
    if (it != positionBonusByClass_.end()) outBonus = it->second;
  }
  return PositionBonus::classify(tyaw, tx, ty, sx, sy, arcs);
}

ActionVitals::Tuning CombatCoreEngine::currentActionTuning() const {
  std::lock_guard<std::mutex> lock(actionMu_);
  return actionTuning_;
}

ActionVitalsConfigPayload CombatCoreEngine::actionConfigPayload(const ActionVitals::Tuning& t) const {
  auto u16 = [](double v) { return static_cast<uint16_t>(std::clamp(std::lround(v), 0L, 65535L)); };
  ActionVitalsConfigPayload p;
  p.staminaMax = u16(t.staminaMax);
  p.staminaRegen10 = u16(t.staminaRegenPerSec * 10.0);
  p.staminaRegenDelayMs = u16(t.staminaRegenDelayMs);
  p.dashCost10 = u16(t.dashCost * 10.0);
  p.dashMinIntervalMs = u16(t.dashMinIntervalMs);
  p.sprintCost10 = u16(t.sprintCostPerSec * 10.0);
  p.sprintMin10 = u16(t.sprintMinStamina * 10.0);
  p.sprintSpeedPct = u16(t.sprintSpeedPct);
  p.guardMax = u16(t.guardMax);
  p.guardMin10 = u16(t.guardMinToRaise * 10.0);
  p.guardDrain10 = u16(t.guardHoldDrainPerSec * 10.0);
  p.guardRegen10 = u16(t.guardRegenPerSec * 10.0);
  p.guardRegenDelayMs = u16(t.guardRegenDelayMs);
  p.guardMoveSpeedPct = u16(t.guardMoveSpeedPct);
  p.parryWindowMs = u16(t.parryWindowMs);
  return p;
}

bool CombatCoreEngine::buildActionVitalsUnlocked(ActionVitals::State& s, int64_t now, bool force,
                                                 std::vector<uint8_t>& out) {
  if (!force && !ActionVitals::shouldSend(s, now)) return false;
  ActionVitals::markSent(s, now);
  ActionVitalsStatePayload p;
  p.stamina10 = s.sentStamina10;
  p.guard10 = s.sentGuard10;
  p.flags = s.sentFlags;
  // A10: fúria no fim do frame só para quem tem o recurso.
  if (s.furyTuning.enabled) {
    p.fury10 = s.sentFury10;
    p.furyMax = static_cast<uint16_t>(std::clamp(std::lround(s.furyTuning.max), 1L, 65535L));
  }
  out = encodeActionVitalsState(p);
  return true;
}

void CombatCoreEngine::broadcastGuardEvent(uint32_t playerId, GuardEventKind event, uint8_t sourceType,
                                           uint32_t sourceId, uint16_t durationMs) {
  if (!movementServer_) return;
  GuardEventPayload p;
  p.playerId = playerId;
  p.event = static_cast<uint8_t>(event);
  p.sourceType = sourceType;
  p.sourceId = sourceId;
  p.durationMs = durationMs;
  movementServer_->broadcastNearPlayer(playerId, encodeGuardEvent(p));
}

void CombatCoreEngine::processActionInput(uint32_t playerId, uint8_t kind, bool active) {
  // A10: golpe carregado tem fluxo próprio.
  if (kind == static_cast<uint8_t>(ActionInputKind::Charge)) {
    processChargeInput(playerId, active);
    return;
  }
  // A10: erguer a guarda cancela a carga.
  if (kind == static_cast<uint8_t>(ActionInputKind::Guard) && active) {
    cancelChargeForAction(playerId);
    endChannel(playerId, ChannelEndReason::Stopped);  // A10: erguer a guarda corta o feixe
  }
  const int64_t now = Core::steadyNowMs();
  bool raised = false, lowered = false;
  bool wasSprinting = false, isSprinting = false;
  std::vector<uint8_t> msg;
  // Guarda: só com o player vivo, sem CC que prenda e sem loja aberta.
  const bool canGuard = !active || kind != static_cast<uint8_t>(ActionInputKind::Guard) ||
                        (canPlayerMove(playerId) && !(movementServer_ && movementServer_->hasPersonalShopOpen(playerId)));
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    const ActionVitals::Tuning& t = actionTuning_;
    ActionVitals::State& s = actionStates_[playerId];
    ActionVitals::ensureInit(s, t, now);
    ActionVitals::tick(s, t, now);
    wasSprinting = s.sprinting;
    if (kind == static_cast<uint8_t>(ActionInputKind::Sprint)) {
      ActionVitals::setSprint(s, t, now, active);
    } else if (active) {
      raised = canGuard && !s.blocking && ActionVitals::raiseGuard(s, t, now);
    } else {
      lowered = ActionVitals::lowerGuard(s, now);
    }
    isSprinting = s.sprinting;
    // Resposta na hora (mesmo recusado): o cliente desfaz a previsão.
    buildActionVitalsUnlocked(s, now, /*force=*/true, msg);
  }
  if (movementServer_ && !msg.empty()) movementServer_->sendToPlayer(playerId, msg);
  if (wasSprinting != isSprinting) {
    broadcastGuardEvent(playerId, isSprinting ? GuardEventKind::SprintStarted : GuardEventKind::SprintStopped, 0, 0);
  }
  if (raised) {
    // Erguer a guarda cancela o cast em curso e o básico na antecipação (como o dash).
    interruptPlayerCast(playerId, SkillCastInterruptReason::Moved);
    cancelPendingBasicHit(playerId);
    broadcastGuardEvent(playerId, GuardEventKind::Raised, 0, 0);
  } else if (lowered) {
    broadcastGuardEvent(playerId, GuardEventKind::Lowered, 0, 0);
  }
}

void CombatCoreEngine::lowerGuardForAction(uint32_t playerId) {
  bool lowered = false;
  std::vector<uint8_t> msg;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    const auto it = actionStates_.find(playerId);
    if (it == actionStates_.end() || !it->second.blocking) return;
    const int64_t now = Core::steadyNowMs();
    lowered = ActionVitals::lowerGuard(it->second, now);
    if (lowered) buildActionVitalsUnlocked(it->second, now, /*force=*/true, msg);
  }
  if (!lowered) return;
  if (movementServer_ && !msg.empty()) movementServer_->sendToPlayer(playerId, msg);
  broadcastGuardEvent(playerId, GuardEventKind::Lowered, 0, 0);
}

// ---------------------------------------------------------------------------
// A10 (PLANO_MIGRACAO_ACTION_UE561): golpe carregado e fúria. 164 kind 2, flag 0x02 no 98, fúria no fim do 165,
// eventos 9/10 no 166. Ajustes em Manager → Skills (básico) e Manager → Classes → Fúria.
// ---------------------------------------------------------------------------
void CombatCoreEngine::processChargeInput(uint32_t playerId, bool active) {
  if (!active) {
    cancelChargeForAction(playerId);
    return;
  }
  const int64_t now = Core::steadyNowMs();
  Combat::CharacterState st;
  const BasicAttackDef* basic = nullptr;
  if (stateLoader_ && stateLoader_->getCachedOrWarm(playerId, st) && st.classId != 0 && st.isAlive) {
    const auto it = basicAttacksByClass_.find(static_cast<uint32_t>(st.classId));
    if (it != basicAttacksByClass_.end() && it->second.chargeMaxMs > 0) basic = &it->second;
  }
  const bool allowed = basic && canPlayerMove(playerId) && !isPlayerCasting(playerId) &&
                       !(movementServer_ && movementServer_->hasPersonalShopOpen(playerId)) &&
                       !(arenaService_ && arenaService_->isSpectator(playerId));
  bool started = false, wasSprinting = false, isSprinting = false;
  std::vector<uint8_t> msg;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    const ActionVitals::Tuning& t = actionTuning_;
    ActionVitals::State& s = actionStates_[playerId];
    ActionVitals::ensureInit(s, t, now);
    ActionVitals::tick(s, t, now);
    wasSprinting = s.sprinting;
    if (allowed && !s.charge.active) {
      started = ActionVitals::startCharge(s, now, static_cast<int32_t>(basic->chargeMaxMs), basic->chargeStaminaPerSec,
                                          basic->chargeSuperArmorPct);
    }
    isSprinting = s.sprinting;
    // Resposta na hora (mesmo recusada): o cliente desfaz a previsão da carga.
    buildActionVitalsUnlocked(s, now, /*force=*/true, msg);
  }
  if (movementServer_ && !msg.empty()) movementServer_->sendToPlayer(playerId, msg);
  if (wasSprinting && !isSprinting) broadcastGuardEvent(playerId, GuardEventKind::SprintStopped, 0, 0);
  if (started) {
    // sourceId (sem origem neste evento) leva o % de velocidade ao andar carregando, para o dono frear.
    broadcastGuardEvent(playerId, GuardEventKind::ChargeStarted, 0, basic->chargeMoveSpeedPct,
                        static_cast<uint16_t>(std::min<uint32_t>(basic->chargeMaxMs, 65535u)));
  }
}

bool CombatCoreEngine::cancelChargeForAction(uint32_t playerId) {
  std::vector<uint8_t> msg;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    const auto it = actionStates_.find(playerId);
    if (it == actionStates_.end() || !it->second.charge.active) return false;
    const int64_t now = Core::steadyNowMs();
    ActionVitals::endCharge(it->second, now);
    buildActionVitalsUnlocked(it->second, now, /*force=*/true, msg);
  }
  if (movementServer_ && !msg.empty()) movementServer_->sendToPlayer(playerId, msg);
  broadcastGuardEvent(playerId, GuardEventKind::ChargeEnded, 0, 0);
  return true;
}

int32_t CombatCoreEngine::furyDamageBonusPct(uint32_t playerId) const {
  std::lock_guard<std::mutex> lock(actionMu_);
  const auto it = actionStates_.find(playerId);
  return it == actionStates_.end() ? 0 : ActionVitals::furyDamagePct(it->second);
}

void CombatCoreEngine::gainFuryOnHitTaken(uint32_t playerId) {
  std::lock_guard<std::mutex> lock(actionMu_);
  const auto it = actionStates_.find(playerId);
  if (it == actionStates_.end()) return;
  ActionVitals::gainFury(it->second, it->second.furyTuning.perHitTaken, Core::steadyNowMs());
}

void CombatCoreEngine::applyFuryTuningForPlayer(uint32_t playerId) {
  Combat::CharacterState st;
  if (!stateLoader_ || !stateLoader_->tryGetCachedState(playerId, st)) return;
  const uint32_t classId = static_cast<uint32_t>(st.classId);
  std::lock_guard<std::mutex> lock(actionMu_);
  const auto it = actionStates_.find(playerId);
  if (it == actionStates_.end()) return;
  const auto f = furyByClass_.find(classId);
  ActionVitals::setFuryTuning(it->second, f == furyByClass_.end() ? ActionVitals::FuryTuning{} : f->second);
  const auto g = classGuardByClass_.find(classId);
  it->second.classGuard = g == classGuardByClass_.end() ? ActionVitals::ClassGuardTuning{} : g->second;
  it->second.sentFlags = 0xFF;  // força o 165 (o cliente liga/desliga a barra de fúria)
}

void CombatCoreEngine::loadClassFury() {
  std::unordered_map<uint32_t, ActionVitals::FuryTuning> byClass;
  if (db_ && db_->isConnected() && !db_->executeQuery("SHOW COLUMNS FROM classes LIKE 'fury_enabled'").empty()) {
    const auto rows = db_->executeQuery(
        "SELECT class_id, fury_enabled, fury_max, fury_per_block, fury_per_parry, fury_per_hit_taken, "
        "fury_decay_per_sec, fury_decay_delay_ms, fury_damage_pct, fury_charge_bonus_pct FROM classes");
    for (const auto& r : rows) {
      if (r.size() < 10) continue;
      try {
        ActionVitals::FuryTuning f;
        f.enabled = std::stoi(r[1]) != 0;
        f.max = std::clamp(std::stof(r[2]), 1.f, 1000.f);
        f.perBlock = std::clamp(std::stof(r[3]), 0.f, 1000.f);
        f.perParry = std::clamp(std::stof(r[4]), 0.f, 1000.f);
        f.perHitTaken = std::clamp(std::stof(r[5]), 0.f, 1000.f);
        f.decayPerSec = std::clamp(std::stof(r[6]), 0.f, 1000.f);
        f.decayDelayMs = std::clamp(std::stoi(r[7]), 0, 60000);
        f.damagePctAtMax = std::clamp(std::stoi(r[8]), 0, 200);
        f.chargeBonusPctAtMax = std::clamp(std::stoi(r[9]), 0, 500);
        if (f.enabled) byClass[static_cast<uint32_t>(std::stoul(r[0]))] = f;
      } catch (...) {
      }
    }
  }
  // A10 (Templar/Martial): guarda e parry por classe (add_action_class_guard.sql).
  std::unordered_map<uint32_t, ActionVitals::ClassGuardTuning> guardByClass;
  if (db_ && db_->isConnected() &&
      !db_->executeQuery("SHOW COLUMNS FROM classes LIKE 'guard_move_speed_pct'").empty()) {
    // A10 (Assassin, add_action_class_ambush.sql): colunas opcionais.
    const bool hasAmbush = !db_->executeQuery("SHOW COLUMNS FROM classes LIKE 'ambush_ms'").empty();
    const auto rows = db_->executeQuery(
        std::string("SELECT class_id, guard_move_speed_pct, block_reduction_bonus_pct, parry_window_bonus_ms, "
                    "parry_counter_ms, parry_counter_crit_pct, parry_combo_skip") +
        (hasAmbush ? ", perfect_dodge_bonus_ms, ambush_ms, ambush_crit_pct, ambush_back_damage_pct" : "") +
        " FROM classes");
    for (const auto& r : rows) {
      if (r.size() < 7) continue;
      try {
        ActionVitals::ClassGuardTuning g;
        g.guardMoveSpeedPct = std::clamp(std::stoi(r[1]), 0, 100);
        g.blockReductionBonusPct = std::clamp(std::stoi(r[2]), 0, 100);
        g.parryWindowBonusMs = std::clamp(std::stoi(r[3]), 0, 1000);
        g.parryCounterMs = std::clamp(std::stoi(r[4]), 0, 10000);
        g.parryCounterCritPct = std::clamp(std::stoi(r[5]), 0, 100);
        g.parryComboSkip = std::stoi(r[6]) != 0;
        if (hasAmbush && r.size() >= 11) {
          g.perfectDodgeBonusMs = std::clamp(std::stoi(r[7]), 0, 1000);
          g.ambushMs = std::clamp(std::stoi(r[8]), 0, 10000);
          g.ambushCritPct = std::clamp(std::stoi(r[9]), 0, 100);
          g.ambushBackDamagePct = std::clamp(std::stoi(r[10]), 0, 500);
        }
        const bool any = g.guardMoveSpeedPct > 0 || g.blockReductionBonusPct > 0 || g.parryWindowBonusMs > 0 ||
                         g.parryCounterMs > 0 || g.perfectDodgeBonusMs > 0 || g.ambushMs > 0;
        if (any) guardByClass[static_cast<uint32_t>(std::stoul(r[0]))] = g;
      } catch (...) {
      }
    }
  }
  std::vector<uint32_t> pids;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    furyByClass_ = byClass;
    classGuardByClass_ = guardByClass;
    pids.reserve(actionStates_.size());
    for (const auto& [pid, s] : actionStates_) pids.push_back(pid);
  }
  for (const uint32_t pid : pids) applyFuryTuningForPlayer(pid);
  resendActionConfigToAll();
  for (const auto& [cid, g] : guardByClass) {
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] guarda da classe (A10) {}: andar {}%, bloqueio +{}%, parry +{}ms, contra-golpe {}ms "
        "crítico +{}%, pulo de combo {}, esquiva perfeita +{}ms, emboscada {}ms crítico +{}% costas +{}%",
        cid, g.guardMoveSpeedPct, g.blockReductionBonusPct, g.parryWindowBonusMs, g.parryCounterMs,
        g.parryCounterCritPct, g.parryComboSkip ? "sim" : "não", g.perfectDodgeBonusMs, g.ambushMs,
        g.ambushCritPct, g.ambushBackDamagePct);
  }
  for (const auto& [cid, f] : byClass) {
    Core::Logger::getInstance().info(
        "[CombatCoreEngine] fúria (A10) classe {}: máx {:.0f}, +{:.1f}/10 de guarda, parry +{:.0f}, golpe recebido "
        "+{:.1f}, cai {:.0f}/s após {}ms, dano +{}% cheia, golpe carregado +{}%",
        cid, f.max, f.perBlock, f.perParry, f.perHitTaken, f.decayPerSec, f.decayDelayMs, f.damagePctAtMax,
        f.chargeBonusPctAtMax);
  }
}

void CombatCoreEngine::tickActionVitals() {
  const int64_t now = Core::steadyNowMs();
  // Nada de MovementServer/estado com actionMu_ travado: coleta, consulta fora, aplica, manda fora.
  std::vector<std::tuple<uint32_t, bool, bool>> ids;  // playerId, guarda erguida, carregando (A10)
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    ids.reserve(actionStates_.size());
    for (const auto& [pid, s] : actionStates_) ids.emplace_back(pid, s.blocking, s.charge.active);
  }
  if (ids.empty()) return;
  std::vector<uint32_t> offline, forcedDown;
  for (const auto& [pid, isBlocking, isCharging] : ids) {
    float px = 0.f, py = 0.f, pz = 0.f;
    if (!tryGetPlayerPosition(pid, px, py, pz)) {
      offline.push_back(pid);
    } else if ((isBlocking || isCharging) && !canPlayerMove(pid)) {
      forcedDown.push_back(pid);  // atordoado/morto com a guarda erguida ou carregando (A10)
    }
  }

  if (!offline.empty()) {
    std::lock_guard<std::mutex> lock(dashMu_);  // A8: estado de dash/i-frames de quem saiu
    for (const uint32_t pid : offline) {
      dashStartMs_.erase(pid);
      perfectDodgeDashMs_.erase(pid);
      skillIframes_.erase(pid);
    }
  }
  std::vector<std::pair<uint32_t, std::vector<uint8_t>>> outbox;
  std::vector<uint32_t> loweredIds, sprintStoppedIds;
  std::vector<uint32_t> chargeEndedIds, superArmorIds;  // A10
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    const ActionVitals::Tuning& t = actionTuning_;
    for (const uint32_t pid : offline) {
      actionStates_.erase(pid);
      skillGuards_.erase(pid);   // A8
      counterCrits_.erase(pid);  // A8
    }
    for (auto& [pid, s] : actionStates_) {
      ActionVitals::ensureInit(s, t, now);
      uint8_t events = ActionVitals::tick(s, t, now);
      bool lowered = (events & ActionVitals::kTickGuardDrained) != 0;
      if (std::find(forcedDown.begin(), forcedDown.end(), pid) != forcedDown.end() &&
          ActionVitals::lowerGuard(s, now)) {
        lowered = true;
      }
      if (lowered) loweredIds.push_back(pid);
      if (events & ActionVitals::kTickSprintStopped) sprintStoppedIds.push_back(pid);
      // A10: CC/morte soltam a carga; sem estamina ela já caiu no tick. Carga alta = super armor contínuo.
      if (s.charge.active && std::find(forcedDown.begin(), forcedDown.end(), pid) != forcedDown.end()) {
        ActionVitals::endCharge(s, now);
        events |= ActionVitals::kTickChargeStopped;
      }
      if (events & ActionVitals::kTickChargeStopped) chargeEndedIds.push_back(pid);
      if (s.charge.active && ActionVitals::chargeLevel(s.charge, now) * 100.f >= static_cast<float>(s.charge.superArmorPct)) {
        superArmorIds.push_back(pid);
      }
      std::vector<uint8_t> msg;
      if (buildActionVitalsUnlocked(s, now, /*force=*/false, msg)) outbox.emplace_back(pid, std::move(msg));
    }
  }
  if (movementServer_) {
    for (const auto& [pid, msg] : outbox) movementServer_->sendToPlayer(pid, msg);
  }
  for (const uint32_t pid : loweredIds) broadcastGuardEvent(pid, GuardEventKind::Lowered, 0, 0);
  for (const uint32_t pid : sprintStoppedIds) broadcastGuardEvent(pid, GuardEventKind::SprintStopped, 0, 0);
  for (const uint32_t pid : chargeEndedIds) broadcastGuardEvent(pid, GuardEventKind::ChargeEnded, 0, 0);
  for (const uint32_t pid : superArmorIds) notePlayerSuperArmor(pid, 300);
}

int32_t CombatCoreEngine::applyGuardToIncoming(uint32_t targetPlayerId, uint8_t sourceType, uint32_t sourceId,
                                               int32_t damage, uint8_t guardFlags) {
  if (damage <= 0 || targetPlayerId == 0) return damage;
  const bool sourceIsNpc = sourceType == static_cast<uint8_t>(CombatTargetType::Npc);
  if (!sourceIsNpc && sourceId == targetPlayerId) return damage;
  ActionVitals::SkillGuard skillGuard;  // A8: guarda frontal da skill (sem RMB)
  bool blocking = false;
  {
    const int64_t nowCheck = Core::steadyNowMs();
    std::lock_guard<std::mutex> lock(actionMu_);
    const auto it = actionStates_.find(targetPlayerId);
    blocking = it != actionStates_.end() && it->second.blocking;
    const auto sg = skillGuards_.find(targetPlayerId);
    if (sg != skillGuards_.end()) {
      if (ActionVitals::skillGuardActive(sg->second, nowCheck)) {
        skillGuard = sg->second;
      } else {
        skillGuards_.erase(sg);
      }
    }
  }
  if (!blocking && skillGuard.pct <= 0) return damage;
  // Frontal: yaw do defensor (movimento) contra a posição de quem bateu.
  float dx = 0.f, dy = 0.f, dz = 0.f, dyaw = 0.f;
  if (!movementServer_ || !movementServer_->tryGetPlayerPose(targetPlayerId, dx, dy, dz, dyaw)) return damage;
  float sx = dx, sy = dy, sz = dz;
  if (sourceIsNpc) {
    const NpcRuntimeInstance* npc = npcManager_ ? npcManager_->findInstance(sourceId) : nullptr;
    if (npc) {
      sx = npc->x;
      sy = npc->y;
    }
  } else if (sourceId != 0) {
    tryGetPlayerPosition(sourceId, sx, sy, sz);
  }

  const int64_t now = Core::steadyNowMs();
  // A8: a guarda da skill reduz primeiro o golpe frontal; a guarda erguida (RMB) ainda pode segurar o resto.
  if (skillGuard.pct > 0) {
    const int32_t angle = currentActionTuning().blockAngleDeg;
    const int32_t reduced = ActionVitals::applySkillGuard(skillGuard, now, damage,
                                                          ActionVitals::isFrontal(dyaw, dx, dy, sx, sy, angle),
                                                          guardFlags);
    if (reduced != damage) {
      Core::Logger::getInstance().debug("[CombatCoreEngine] guarda da skill player={} dano {}->{}",
                                        targetPlayerId, damage, reduced);
      damage = reduced;
      if (!blocking) {
        broadcastGuardEvent(targetPlayerId, GuardEventKind::Blocked, sourceType, sourceId);
        return damage;
      }
    }
    if (!blocking) return damage;
  }
  ActionVitals::BlockOutcome outcome;
  ActionVitals::Tuning t;
  ActionVitals::ClassGuardTuning classGuard;
  std::vector<uint8_t> msg;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    const auto it = actionStates_.find(targetPlayerId);
    if (it == actionStates_.end()) return damage;
    ActionVitals::State& s = it->second;
    // A10: bloqueio/parry da classe (Templar bloqueia mais; janela de parry própria).
    t = ActionVitals::withClassGuard(actionTuning_, s.classGuard);
    classGuard = s.classGuard;
    ActionVitals::tick(s, t, now);
    const bool frontal = ActionVitals::isFrontal(dyaw, dx, dy, sx, sy, t.blockAngleDeg);
    const float guardBefore = s.guard;
    outcome = ActionVitals::resolveIncoming(s, t, now, damage, frontal, guardFlags);
    // A10: fúria ao bloquear (pela guarda gasta) e ao aparar.
    if (outcome.result == ActionVitals::BlockResult::Parried) {
      ActionVitals::gainFury(s, s.furyTuning.perParry, now);
      // A10 (Templar/Martial): parry arma o contra-golpe (crítico no próximo golpe, como a esquiva perfeita).
      if (classGuard.parryCounterMs > 0 && classGuard.parryCounterCritPct > 0) {
        counterCrits_[targetPlayerId] = CounterCrit{now + classGuard.parryCounterMs, classGuard.parryCounterCritPct};
      }
    } else if (outcome.result != ActionVitals::BlockResult::None) {
      ActionVitals::gainFury(s, s.furyTuning.perBlock * std::max(0.f, guardBefore - s.guard) / 10.f, now);
    }
    if (outcome.result != ActionVitals::BlockResult::None) buildActionVitalsUnlocked(s, now, true, msg);
  }
  if (movementServer_ && !msg.empty()) movementServer_->sendToPlayer(targetPlayerId, msg);

  switch (outcome.result) {
    case ActionVitals::BlockResult::None:
      return damage;
    case ActionVitals::BlockResult::Blocked:
      broadcastGuardEvent(targetPlayerId, GuardEventKind::Blocked, sourceType, sourceId);
      break;
    case ActionVitals::BlockResult::Parried:
      broadcastGuardEvent(targetPlayerId, GuardEventKind::Parried, sourceType, sourceId);
      if (classGuard.parryCounterMs > 0 && (classGuard.parryCounterCritPct > 0 || classGuard.parryComboSkip)) {
        if (classGuard.parryComboSkip) armComboSkip(targetPlayerId, now + classGuard.parryCounterMs);
        broadcastGuardEvent(targetPlayerId, GuardEventKind::ParryCounter, sourceType, sourceId,
                            static_cast<uint16_t>(std::clamp(classGuard.parryCounterMs, 0, 65535)));
      }
      if (sourceId != 0 && t.parryStunMs > 0) {
        applyActionStun(sourceIsNpc, sourceId, targetPlayerId, static_cast<uint32_t>(t.parryStunMs),
                        kParryStunSkillId, "Aparado");
      }
      break;
    case ActionVitals::BlockResult::Broken:
      broadcastGuardEvent(targetPlayerId, GuardEventKind::Broken, sourceType, sourceId);
      if (t.guardBreakStunMs > 0) {
        applyActionStun(false, targetPlayerId, sourceIsNpc ? 0 : sourceId, static_cast<uint32_t>(t.guardBreakStunMs),
                        kGuardBreakStunSkillId, "Guarda quebrada");
      }
      break;
  }
  Core::Logger::getInstance().debug("[CombatCoreEngine] guarda player={} origem={}:{} resultado={} dano {}->{}",
                                    targetPlayerId, sourceType, sourceId, static_cast<int>(outcome.result), damage,
                                    outcome.damage);
  return outcome.damage;
}

void CombatCoreEngine::startSkillDefense(uint32_t playerId, const Combat::SkillData& skill) {
  if (playerId == 0) return;
  const int64_t now = Core::steadyNowMs();
  if (skill.frontalGuardMs > 0 && skill.frontalGuardPct > 0) {
    {
      std::lock_guard<std::mutex> lock(actionMu_);
      ActionVitals::SkillGuard& g = skillGuards_[playerId];
      g.untilMs = now + skill.frontalGuardMs;
      g.pct = skill.frontalGuardPct;
    }
    // Ícone do escudo sobre a cabeça pelo tempo da guarda (166 evento 7).
    broadcastGuardEvent(playerId, GuardEventKind::SkillGuard, 0, 0, skill.frontalGuardMs);
  }
  if (skill.iframeEndMs > skill.iframeStartMs) {
    std::lock_guard<std::mutex> lock(dashMu_);
    SkillIframes& f = skillIframes_[playerId];
    f.startMs = now + skill.iframeStartMs;
    f.endMs = now + skill.iframeEndMs;
  }
}

void CombatCoreEngine::notePerfectDodge(uint32_t playerId, uint8_t sourceType, uint32_t sourceId) {
  if (playerId == 0) return;
  const int64_t now = Core::steadyNowMs();
  const ActionVitals::Tuning t = currentActionTuning();
  // A10 (Assassin): janela da esquiva perfeita da classe por cima das Fórmulas.
  const int32_t dodgeWindowMs = std::clamp(t.perfectDodgeWindowMs + classGuardFor(playerId).perfectDodgeBonusMs, 0, 2000);
  {
    // Só o dash (não os i-frames de skill), uma vez por dash, nos primeiros ms.
    std::lock_guard<std::mutex> lock(dashMu_);
    const auto st = dashStartMs_.find(playerId);
    const auto du = dashDodgeUntilMs_.find(playerId);
    if (st == dashStartMs_.end() || du == dashDodgeUntilMs_.end() || now >= du->second) return;
    if (!ActionVitals::isPerfectDodge(st->second, now, dodgeWindowMs)) return;
    int64_t& used = perfectDodgeDashMs_[playerId];
    if (used == st->second) return;
    used = st->second;
  }
  std::vector<uint8_t> msg;
  {
    std::lock_guard<std::mutex> lock(actionMu_);
    auto it = actionStates_.find(playerId);
    if (it != actionStates_.end()) {
      ActionVitals::refundStamina(it->second, actionTuning_, t.perfectDodgeStamina);
      buildActionVitalsUnlocked(it->second, now, true, msg);
    }
    if (t.perfectDodgeCritPct > 0 && t.perfectDodgeBonusMs > 0) {
      counterCrits_[playerId] = CounterCrit{now + t.perfectDodgeBonusMs, t.perfectDodgeCritPct};
    }
  }
  if (movementServer_ && !msg.empty()) movementServer_->sendToPlayer(playerId, msg);
  broadcastGuardEvent(playerId, GuardEventKind::PerfectDodge, sourceType, sourceId,
                      static_cast<uint16_t>(std::clamp(t.perfectDodgeBonusMs, 0, 65535)));
  Core::Logger::getInstance().debug("[CombatCoreEngine] esquiva perfeita player={} origem={}:{} (+{:.0f} estamina)",
                                    playerId, sourceType, sourceId, t.perfectDodgeStamina);
}

ActionVitals::ClassGuardTuning CombatCoreEngine::classGuardFor(uint32_t playerId) const {
  std::lock_guard<std::mutex> lock(actionMu_);
  const auto it = actionStates_.find(playerId);
  return it == actionStates_.end() ? ActionVitals::ClassGuardTuning{} : it->second.classGuard;
}

void CombatCoreEngine::armAmbush(uint32_t playerId) {
  if (playerId == 0) return;
  const int64_t now = Core::steadyNowMs();
  std::lock_guard<std::mutex> lock(actionMu_);
  const auto it = actionStates_.find(playerId);
  if (it == actionStates_.end() || it->second.classGuard.ambushMs <= 0) return;
  ambushUntil_[playerId] = now + it->second.classGuard.ambushMs;
  Core::Logger::getInstance().debug("[CombatCoreEngine] emboscada armada player={} por {}ms", playerId,
                                    it->second.classGuard.ambushMs);
}

void CombatCoreEngine::applyAmbushToHit(uint32_t playerId, bool fromBack, int16_t& positionDamagePct,
                                        int16_t& extraCritPct) {
  if (playerId == 0) return;
  ActionVitals::ClassGuardTuning c;
  {
    const int64_t now = Core::steadyNowMs();
    std::lock_guard<std::mutex> lock(actionMu_);
    const auto a = ambushUntil_.find(playerId);
    if (a == ambushUntil_.end()) return;
    if (now >= a->second) {
      ambushUntil_.erase(a);
      return;
    }
    const auto it = actionStates_.find(playerId);
    if (it == actionStates_.end()) return;
    c = it->second.classGuard;
  }
  int32_t dmg = positionDamagePct;
  int32_t crit = extraCritPct;
  ActionVitals::applyAmbush(c, fromBack, dmg, crit);
  positionDamagePct = static_cast<int16_t>(std::clamp(dmg, 1, 30000));
  extraCritPct = static_cast<int16_t>(std::clamp(crit, 0, 100));
}

int16_t CombatCoreEngine::consumeCounterCrit(uint32_t playerId) {
  if (playerId == 0) return 0;
  const int64_t now = Core::steadyNowMs();
  std::lock_guard<std::mutex> lock(actionMu_);
  const auto it = counterCrits_.find(playerId);
  if (it == counterCrits_.end()) return 0;
  const int32_t pct = now < it->second.untilMs ? it->second.pct : 0;
  counterCrits_.erase(it);
  return static_cast<int16_t>(std::clamp(pct, 0, 100));
}

namespace {
inline uint64_t poiseKey(uint8_t type118, uint32_t id) { return (static_cast<uint64_t>(type118) << 32) | id; }
inline uint8_t toType118(uint8_t combatTargetType) {
  return combatTargetType == static_cast<uint8_t>(CombatTargetType::Npc) ? 1 : 0;
}
}  // namespace

void CombatCoreEngine::loadPoiseTuning() {
  Poise::Config cfg;
  int32_t skillDefault = 20;
  std::unordered_map<uint32_t, PoiseClassDef> byClass;
  if (db_ && db_->isConnected()) {
    // Consultas próprias com detecção de coluna (banco sem add_action_poise.sql = padrões).
    if (!db_->executeQuery("SHOW COLUMNS FROM classes LIKE 'poise_max'").empty()) {
      for (const auto& r : db_->executeQuery("SELECT class_id, poise_max, basic_poise_damage FROM classes")) {
        if (r.size() < 3) continue;
        try {
          PoiseClassDef d;
          d.max = Poise::clampMax(std::stoi(r[1]));
          d.basicDamage = Poise::clampDamage(std::stoi(r[2]));
          byClass[static_cast<uint32_t>(std::stoul(r[0]))] = d;
        } catch (...) {
        }
      }
    }
    if (!db_->executeQuery("SHOW TABLES LIKE 'combat_formula_settings'").empty() &&
        !db_->executeQuery("SHOW COLUMNS FROM combat_formula_settings LIKE 'poise_pvp'").empty()) {
      const auto rows = db_->executeQuery(
          "SELECT poise_regen_per_sec, poise_regen_delay_ms, poise_skill_default, poise_stagger_ms, "
          "poise_knockdown_ms, poise_getup_iframes_ms, poise_downed_damage_pct, poise_break_immunity_ms, poise_pvp "
          "FROM combat_formula_settings WHERE id = 1");
      if (!rows.empty() && rows[0].size() >= 9) {
        try {
          const auto& r = rows[0];
          cfg.regenPerSec = std::stoi(r[0]);
          cfg.regenDelayMs = static_cast<uint32_t>(std::stoul(r[1]));
          skillDefault = Poise::clampDamage(std::stoi(r[2]));
          cfg.staggerMs = static_cast<uint32_t>(std::stoul(r[3]));
          cfg.knockdownMs = static_cast<uint32_t>(std::stoul(r[4]));
          cfg.getupIframesMs = static_cast<uint32_t>(std::stoul(r[5]));
          cfg.downedDamagePct = std::stoi(r[6]);
          cfg.breakImmunityMs = static_cast<uint32_t>(std::stoul(r[7]));
          cfg.pvpEnabled = std::stoi(r[8]) != 0;
        } catch (...) {
        }
      }
    }
  }
  cfg = Poise::clampConfig(cfg);
  const size_t classCount = byClass.size();
  {
    std::lock_guard<std::mutex> lock(poiseMu_);
    poiseConfig_ = cfg;
    poiseSkillDefault_ = skillDefault;
    poiseByClass_ = std::move(byClass);
  }
  Core::Logger::getInstance().info(
      "[CombatCoreEngine] equilíbrio (A7): {} classes, cambaleio {}ms, derrubada {}ms, i-frames {}ms, PvP {}",
      classCount, cfg.staggerMs, cfg.knockdownMs, cfg.getupIframesMs, cfg.pvpEnabled ? "ligado" : "desligado");
}

int32_t CombatCoreEngine::basicPoiseDamageForClass(uint32_t classId) const {
  std::lock_guard<std::mutex> lock(poiseMu_);
  const auto it = poiseByClass_.find(classId);
  return it == poiseByClass_.end() ? PoiseClassDef{}.basicDamage : it->second.basicDamage;
}

int32_t CombatCoreEngine::skillPoiseDamage(const Combat::SkillData& skill) const {
  if (skill.poiseDamage > 0) return skill.poiseDamage;
  std::lock_guard<std::mutex> lock(poiseMu_);
  return poiseSkillDefault_;
}

void CombatCoreEngine::notePlayerSuperArmor(uint32_t playerId, uint32_t durationMs) {
  if (playerId == 0 || durationMs == 0) return;
  std::lock_guard<std::mutex> lock(poiseMu_);
  superArmorUntil_[playerId] = Core::steadyNowMs() + static_cast<int64_t>(durationMs);
}

void CombatCoreEngine::applyPoiseHit(uint8_t targetType, uint32_t targetId, uint8_t sourceType, uint32_t sourceId,
                                     int32_t poiseDamage) {
  if (targetId == 0 || poiseDamage <= 0) return;
  const bool targetIsNpc = targetType == static_cast<uint8_t>(CombatTargetType::Npc);
  const bool sourceIsPlayer = sourceType == static_cast<uint8_t>(CombatTargetType::Player);
  if (!targetIsNpc && sourceIsPlayer && sourceId == targetId) return;
  // Equilíbrio máximo do alvo (chefe imune a CC = não entra).
  int32_t maxPoise = PoiseClassDef{}.max;
  if (targetIsNpc) {
    const NpcRuntimeInstance* npc = npcManager_ ? npcManager_->findInstance(targetId) : nullptr;
    if (!npc || npc->ccImmune) return;
    maxPoise = Poise::clampMax(npc->aiProfile.poiseMax);
  }
  uint32_t classId = 0;
  if (!targetIsNpc) {
    Combat::CharacterState st;
    if (stateLoader_ && stateLoader_->tryGetCachedState(targetId, st)) classId = static_cast<uint32_t>(st.classId);
  }
  const int64_t now = Core::steadyNowMs();
  Poise::Outcome outcome = Poise::Outcome::None;
  Poise::Config cfg;
  PoiseStatePayload poiseMsg;
  bool poiseChanged = false;
  {
    std::lock_guard<std::mutex> lock(poiseMu_);
    cfg = poiseConfig_;
    if (!targetIsNpc && sourceIsPlayer && !cfg.pvpEnabled) return;
    if (!targetIsNpc) {
      const auto sa = superArmorUntil_.find(targetId);
      if (sa != superArmorUntil_.end()) {
        if (now < sa->second) return;  // super armor: não cambaleia
        superArmorUntil_.erase(sa);
      }
      const auto c = poiseByClass_.find(classId);
      maxPoise = c == poiseByClass_.end() ? PoiseClassDef{}.max : c->second.max;
    }
    auto [it, inserted] = poiseStates_.try_emplace(poiseKey(toType118(targetType), targetId));
    Poise::State& s = it->second.state;
    if (inserted) {
      s.current = maxPoise;
      s.lastRegenMs = now;
    }
    s.max = maxPoise;
    outcome = Poise::applyHit(s, now, cfg, poiseDamage);
    if (outcome != Poise::Outcome::None) it->second.sentBits = Poise::ccBits(s, now);
    poiseMsg.targetType = toType118(targetType);
    poiseMsg.targetId = targetId;
    poiseMsg.current = static_cast<uint16_t>(std::clamp(s.current, 0, 65535));
    poiseMsg.max = static_cast<uint16_t>(std::clamp(s.max, 0, 65535));
    poiseMsg.regenPerSec = static_cast<uint16_t>(std::clamp(cfg.regenPerSec, 0, 65535));
    poiseMsg.regenDelayMs = static_cast<uint16_t>(std::min<uint32_t>(cfg.regenDelayMs, 65535));
    poiseChanged = s.lastHitMs == now;
  }
  // 168: barra de equilíbrio no HUD do alvo (player) e sobre a cabeça do alvo para quem bateu.
  if (poiseChanged && movementServer_) {
    const std::vector<uint8_t> frame = encodePoiseState(poiseMsg);
    if (!targetIsNpc) movementServer_->sendToPlayer(targetId, frame);
    if (sourceIsPlayer && sourceId != 0 && (targetIsNpc || sourceId != targetId)) {
      movementServer_->sendToPlayer(sourceId, frame);
    }
  }
  if (outcome == Poise::Outcome::None) return;
  // Equilíbrio quebrado = só cambaleio. O STUN curto já manda o 118 (com o bit 5) e o sync do ícone.
  applyActionStun(targetIsNpc, targetId, sourceId, cfg.staggerMs, 0, "Cambaleio");
  broadcastCombatControlState(toType118(targetType), targetId);
  Core::Logger::getInstance().debug("[CombatCoreEngine] equilíbrio quebrado: {}{} por {}:{} → cambaleio",
                                    targetIsNpc ? "npc " : "player ", targetId, sourceType, sourceId);
}

uint32_t CombatCoreEngine::knockdownDefaultMs() const {
  std::lock_guard<std::mutex> lock(poiseMu_);
  return poiseConfig_.knockdownMs;
}

void CombatCoreEngine::startKnockdownState(bool targetIsNpc, uint32_t targetId, uint32_t durationMs) {
  if (targetId == 0) return;
  // Equilíbrio máximo só para criar a entrada (a derrubada não mexe no medidor).
  int32_t maxPoise = PoiseClassDef{}.max;
  uint32_t classId = 0;
  if (targetIsNpc) {
    const NpcRuntimeInstance* npc = npcManager_ ? npcManager_->findInstance(targetId) : nullptr;
    if (!npc) return;
    maxPoise = Poise::clampMax(npc->aiProfile.poiseMax);
  } else {
    Combat::CharacterState st;
    if (stateLoader_ && stateLoader_->tryGetCachedState(targetId, st)) classId = static_cast<uint32_t>(st.classId);
  }
  const int64_t now = Core::steadyNowMs();
  const uint8_t type118 = targetIsNpc ? 1 : 0;
  uint32_t appliedMs = 0;
  {
    std::lock_guard<std::mutex> lock(poiseMu_);
    if (!targetIsNpc) {
      const auto c = poiseByClass_.find(classId);
      maxPoise = c == poiseByClass_.end() ? PoiseClassDef{}.max : c->second.max;
    }
    auto [it, inserted] = poiseStates_.try_emplace(poiseKey(type118, targetId));
    Poise::State& s = it->second.state;
    if (inserted) {
      s.max = maxPoise;
      s.current = maxPoise;
      s.lastRegenMs = now;
    }
    Poise::startKnockdown(s, now, poiseConfig_, durationMs);
    it->second.sentBits = Poise::ccBits(s, now);
    appliedMs = static_cast<uint32_t>(s.downedUntilMs - now);
  }
  broadcastCombatControlState(type118, targetId);
  Core::Logger::getInstance().debug("[CombatCoreEngine] derrubada (KNOCKDOWN): {}{} no chão por {}ms",
                                    targetIsNpc ? "npc " : "player ", targetId, appliedMs);
}

int32_t CombatCoreEngine::adjustPoiseIncomingDamage(uint8_t targetType, uint32_t targetId, int32_t damage) {
  if (damage <= 0 || targetId == 0) return damage;
  const int64_t now = Core::steadyNowMs();
  std::lock_guard<std::mutex> lock(poiseMu_);
  const auto it = poiseStates_.find(poiseKey(toType118(targetType), targetId));
  if (it == poiseStates_.end()) return damage;
  if (Poise::hasIframes(it->second.state, now)) return 0;  // levantando: invulnerável (ícone, sem texto)
  return Poise::adjustIncomingDamage(it->second.state, now, poiseConfig_, damage);
}

uint8_t CombatCoreEngine::poiseCcBits(uint8_t type118, uint32_t targetId) const {
  std::lock_guard<std::mutex> lock(poiseMu_);
  const auto it = poiseStates_.find(poiseKey(type118, targetId));
  return it == poiseStates_.end() ? 0 : Poise::ccBits(it->second.state, Core::steadyNowMs());
}

void CombatCoreEngine::tickPoise() {
  std::vector<std::pair<uint8_t, uint32_t>> changed;
  const int64_t now = Core::steadyNowMs();
  {
    std::lock_guard<std::mutex> lock(poiseMu_);
    for (auto it = poiseStates_.begin(); it != poiseStates_.end();) {
      PoiseEntry& e = it->second;
      const uint8_t bits = Poise::ccBits(e.state, now);
      if (bits != e.sentBits) {
        e.sentBits = bits;
        changed.emplace_back(static_cast<uint8_t>(it->first >> 32), static_cast<uint32_t>(it->first & 0xFFFFFFFFu));
      }
      // Cheio, sem estado e parado há 60 s: sai do mapa.
      Poise::regen(e.state, now, poiseConfig_);
      if (bits == 0 && e.state.current >= e.state.max && now - e.state.lastHitMs > 60000 &&
          now > e.state.immuneUntilMs) {
        it = poiseStates_.erase(it);
      } else {
        ++it;
      }
    }
    for (auto it = superArmorUntil_.begin(); it != superArmorUntil_.end();) {
      it = now >= it->second ? superArmorUntil_.erase(it) : std::next(it);
    }
  }
  for (const auto& [type118, id] : changed) broadcastCombatControlState(type118, id);
}

void CombatCoreEngine::applyActionStun(bool targetIsNpc, uint32_t targetId, uint32_t sourceId, uint32_t durationMs,
                                       uint32_t skillId, const char* label) {
  if (targetId == 0 || durationMs == 0) return;
  if (targetIsNpc && isNpcCcImmune(targetId)) {
    broadcastCcImmune(true, targetId, sourceId);
    return;
  }
  Combat::SkillData skill;
  skill.skillId = skillId;
  skill.skillName = label;
  skill.durationMs = durationMs;
  skill.target = Combat::TargetType::ENEMY;
  Combat::SkillEffect eff;
  eff.effectOrder = 1;
  eff.effectType = Combat::EffectType::STUN;
  eff.durationMs = durationMs;
  eff.chancePercent = 100;
  eff.conditions = nlohmann::json::object();

  interruptCastOf(targetIsNpc, targetId, SkillCastInterruptReason::CrowdControl);
  const uint8_t buffTypeCode = static_cast<uint8_t>(Combat::BuffType::DEBUFF);
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  SkillBuffSyncPayload sync;
  sync.buffType = buffTypeCode;
  sync.skillId = skill.skillId;
  sync.stacks = 1;
  sync.expiresAtMs = nowMs + static_cast<int64_t>(durationMs);
  sync.durationMs = durationMs;
  sync.targetStat = resolveBuffTargetStat(eff);
  sync.effectType = effectTypeToWireName(eff.effectType);
  sync.skillName = skill.skillName;
  if (targetIsNpc) {
    const uint64_t buffId = applyNpcSkillBuff(targetId, sourceId, skill.skillId, buffTypeCode, eff, skill);
    if (buffId == 0) return;
    sync.action = 0;
    sync.targetType = 1;
    sync.targetPlayerId = targetId;
    sync.buffId = buffId;
    broadcastSkillBuffSync(sync);
  } else {
    const uint64_t buffId = applyPlayerBuffInMemory(targetId, sourceId, skill.skillId, eff, skill, buffTypeCode);
    if (buffId == 0) return;
    sync.targetPlayerId = targetId;
    sync.buffId = buffId;
    broadcastPlayerSkillBuffApply(sync);
  }
  Core::Logger::getInstance().debug("[CombatCoreEngine] atordoamento '{}' em {}{} por {}ms", label,
                                    targetIsNpc ? "npc " : "player ", targetId, durationMs);
}

void CombatCoreEngine::tickProjectiles(int64_t nowMs) {
  namespace SS = SkillShape;
  std::vector<ActiveProjectile> work;
  {
    std::lock_guard<std::mutex> lock(projectilesMu_);
    if (projectiles_.empty()) return;
    work.swap(projectiles_);
  }
  std::vector<ActiveProjectile> keep;
  keep.reserve(work.size());

  for (auto& p : work) {
    const float target =
        std::min(p.maxDist, p.speed * static_cast<float>(nowMs - p.startedAtMs) / 1000.f);
    const float ax = p.originX + p.dirX * p.traveled;
    const float ay = p.originY + p.dirY * p.traveled;
    const float bx = p.originX + p.dirX * target;
    const float by = p.originY + p.dirY * target;
    if (target <= p.traveled) {
      keep.push_back(std::move(p));
      continue;
    }
    // A10 (aim_mode 8): o arremesso não acerta no caminho; explode no ponto quando pousa.
    if (p.lob) {
      p.traveled = target;
      if (p.traveled < p.maxDist - 0.5f) {
        keep.push_back(std::move(p));
        continue;
      }
      broadcastProjectileEnd(p, p.landX, p.landY, p.landZ, ProjectileEndReason::Hit);
      float cx = 0.f, cy = 0.f, cz = 0.f;
      if (tryGetPlayerPosition(p.sourcePlayerId, cx, cy, cz)) landLobProjectile(p);
      continue;
    }
    // E6a: projétil de mob. Some se o mob morreu; acerta só players (na ordem da passagem).
    if (p.sourceNpcId != 0) {
      const NpcRuntimeInstance* npc = npcManager_ ? npcManager_->findInstance(p.sourceNpcId) : nullptr;
      if (!npc || npc->isDead) {
        broadcastProjectileEnd(p, ax, ay, p.originZ, ProjectileEndReason::Removed);
        continue;
      }
      const float hitR = p.radius + SS::kTargetRadius;
      const float oz = p.originZ;
      const auto hits = collectShapePlayersForNpc(
          p.sourceNpcId,
          [=](float x, float y, float z) {
            return SS::withinHeight(z, oz) && SS::distSqPointSegment(x, y, ax, ay, bx, by) <= hitR * hitR;
          },
          kMaxAreaTargets);
      std::vector<std::pair<float, uint32_t>> ordered;
      for (uint32_t playerId : hits) {
        const uint64_t key = (static_cast<uint64_t>(CombatTargetType::Player) << 32) | playerId;
        if (p.alreadyHit.count(key) > 0) continue;
        float tx = 0.f, ty = 0.f, tz = 0.f;
        if (!tryGetPlayerPosition(playerId, tx, ty, tz)) continue;
        ordered.push_back({SS::projectOnSegment(tx, ty, ax, ay, bx, by), playerId});
      }
      std::sort(ordered.begin(), ordered.end());
      bool npcStopped = false;
      for (const auto& [t, playerId] : ordered) {
        if (p.alreadyHit.size() >= kMaxAreaTargets) {
          npcStopped = true;
          break;
        }
        p.alreadyHit.insert((static_cast<uint64_t>(CombatTargetType::Player) << 32) | playerId);
        resolveNpcSkillOnPlayer(p.sourceNpcId, playerId, p.payload.skillId, p.rank,
                                /*applySelfEffects=*/p.alreadyHit.size() == 1);
        if (!p.pierce) {
          broadcastProjectileEnd(p, ax + (bx - ax) * t, ay + (by - ay) * t, oz, ProjectileEndReason::Hit);
          npcStopped = true;
          break;
        }
      }
      if (npcStopped) {
        if (p.pierce) broadcastProjectileEnd(p, bx, by, oz, ProjectileEndReason::Hit);
        continue;
      }
      p.traveled = target;
      if (p.traveled >= p.maxDist - 0.5f) {
        broadcastProjectileEnd(p, bx, by, oz, ProjectileEndReason::MaxRange);
        continue;
      }
      keep.push_back(std::move(p));
      continue;
    }

    float casterX = 0.f, casterY = 0.f, casterZ = 0.f;
    if (!tryGetPlayerPosition(p.sourcePlayerId, casterX, casterY, casterZ)) {
      broadcastProjectileEnd(p, ax, ay, p.originZ, ProjectileEndReason::Removed);
      continue;
    }

    const float hitR = p.radius + SS::kTargetRadius;
    const float oz = p.originZ;
    auto candidates = collectShapeEnemies(
        p.sourcePlayerId,
        [=](float x, float y, float z) {
          return SS::withinHeight(z, oz) && SS::distSqPointSegment(x, y, ax, ay, bx, by) <= hitR * hitR;
        },
        ax, ay, oz, kMaxAreaTargets);
    // Ordem de passagem ao longo do segmento (o mais próximo da origem primeiro).
    std::vector<std::pair<float, std::pair<uint8_t, uint32_t>>> ordered;
    for (const auto& c : candidates) {
      const uint64_t key = (static_cast<uint64_t>(c.first) << 32) | c.second;
      if (p.alreadyHit.count(key) > 0) continue;
      float tx = 0.f, ty = 0.f, tz = 0.f;
      if (!tryGetTargetPosition(c.first, c.second, tx, ty, tz)) continue;
      ordered.push_back({SS::projectOnSegment(tx, ty, ax, ay, bx, by), c});
    }
    std::sort(ordered.begin(), ordered.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    bool stopped = false;
    if (!ordered.empty() && p.basicAttack) {
      // A9: básico à distância — o primeiro alvo no caminho leva o golpe do básico e o projétil para.
      Combat::CharacterState attacker;
      if (stateLoader_ && stateLoader_->getCachedOrWarm(p.sourcePlayerId, attacker) && attacker.classId != 0) {
        overlayRuntimeBuffs(p.sourcePlayerId, attacker);
        const auto bit = basicAttacksByClass_.find(static_cast<uint32_t>(attacker.classId));
        if (bit != basicAttacksByClass_.end() && attacker.isAlive) {
          const auto& [t, first] = ordered.front();
          p.alreadyHit.insert((static_cast<uint64_t>(first.first) << 32) | first.second);
          // A10: o golpe carregado à distância leva o bônus até o acerto (mesmo thread_local do corpo a corpo).
          g_basicBoostDamage = p.boostDamage;
          g_basicBoostPoise = p.boostPoise;
          applyBasicHitToTarget(p.sourcePlayerId, attacker, bit->second, first.first, first.second);
          g_basicBoostDamage = 1.f;
          g_basicBoostPoise = 1.f;
          broadcastProjectileEnd(p, ax + (bx - ax) * t, ay + (by - ay) * t, oz, ProjectileEndReason::Hit);
          stopped = true;
        }
      }
      if (!stopped) {
        broadcastProjectileEnd(p, ax, ay, oz, ProjectileEndReason::Removed);
        continue;
      }
    } else if (!ordered.empty()) {
      const Combat::SkillData* skill = skillService_ ? skillService_->getSkillData(p.payload.skillId)
                                                     : nullptr;
      Combat::CharacterState sourceState;
      const bool haveSource =
          stateLoader_ && stateLoader_->getCachedOrWarm(p.sourcePlayerId, sourceState);
      if (haveSource) overlayRuntimeBuffs(p.sourcePlayerId, sourceState);
      if (skill) {
        Combat::SkillData ranked = *skill;
        ranked.effects = skill->buildEffectsForRank(p.rank);
        ranked.durationMs = skill->getEffectiveDurationMs(p.rank);
        ranked.powerCoef = skill->getEffectivePowerCoef(p.rank);
        ranked.resourceCost = skill->getEffectiveResourceCost(p.rank);
        ranked.cooldownMs = skill->getEffectiveCooldownMs(p.rank);
        appendLegacyInterruptEffect(ranked);
        const float rankFactor = skill->getRankBonusFactor(p.rank);
        for (const auto& [t, target2] : ordered) {
          if (p.alreadyHit.size() >= ranked.effectiveMaxTargets(kMaxAreaTargets)) {
            stopped = true;
            break;
          }
          const uint64_t key = (static_cast<uint64_t>(target2.first) << 32) | target2.second;
          p.alreadyHit.insert(key);
          const float hx = ax + (bx - ax) * t;
          const float hy = ay + (by - ay) * t;
          const std::vector<std::pair<uint8_t, uint32_t>> one{target2};
          applyShapedHits(p.sourcePlayerId, p.payload, ranked, rankFactor, sourceState, haveSource,
                          one, hx, hy, oz);
          if (!p.pierce) {
            broadcastProjectileEnd(p, hx, hy, oz, ProjectileEndReason::Hit);
            stopped = true;
            break;
          }
        }
      }
    }
    if (stopped) {
      if (p.pierce) broadcastProjectileEnd(p, bx, by, oz, ProjectileEndReason::Hit);
      continue;
    }
    p.traveled = target;
    if (p.traveled >= p.maxDist - 0.5f) {
      broadcastProjectileEnd(p, bx, by, oz, ProjectileEndReason::MaxRange);
      continue;
    }
    keep.push_back(std::move(p));
  }

  std::lock_guard<std::mutex> lock(projectilesMu_);
  for (auto& p : keep) projectiles_.push_back(std::move(p));
}

}  // namespace Zone
}  // namespace Umbra
