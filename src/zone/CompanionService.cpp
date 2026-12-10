#include "zone/CompanionService.hpp"
#include "zone/MovementServer.hpp"
#include "core/Logger.hpp"
#include "core/Timer.hpp"
#include <algorithm>
#include <chrono>

namespace Umbra {
namespace Zone {

namespace {

float parseFloatOr(const std::string& s, float def) {
  try {
    return s.empty() ? def : std::stof(s);
  } catch (...) {
    return def;
  }
}

long long parseIntOr(const std::string& s, long long def) {
  try {
    return s.empty() ? def : std::stoll(s);
  } catch (...) {
    return def;
  }
}

}  // namespace

CompanionService::CompanionService(std::shared_ptr<Database::MySQLConnector> db,
                                   MovementServer* movementServer)
    : db_(std::move(db)), movementServer_(movementServer) {
  worker_ = std::thread([this] { workerLoop(); });
}

CompanionService::~CompanionService() {
  stop();
}

void CompanionService::stop() {
  {
    std::lock_guard<std::mutex> lock(queueMu_);
    stop_ = true;
  }
  queueCv_.notify_all();
  if (worker_.joinable()) worker_.join();
}

void CompanionService::workerLoop() {
  constexpr int64_t kExpireScanMs = 5000;
  int64_t nextScan = Core::steadyNowMs() + kExpireScanMs;
  while (true) {
    std::deque<RequestJob> jobs;
    {
      std::unique_lock<std::mutex> lock(queueMu_);
      queueCv_.wait_for(lock, std::chrono::milliseconds(1000), [this] { return stop_ || !queue_.empty(); });
      if (stop_) break;
      jobs.swap(queue_);
    }
    for (const RequestJob& job : jobs) {
      try {
        processRequest(job.playerId, job.payload);
      } catch (const std::exception& e) {
        Core::Logger::getInstance().error("[CompanionService] pedido do player {} falhou: {}", job.playerId, e.what());
      }
    }
    const int64_t now = Core::steadyNowMs();
    if (now >= nextScan) {
      nextScan = now + kExpireScanMs;
      try {
        expireActive(now);
      } catch (const std::exception& e) {
        Core::Logger::getInstance().error("[CompanionService] varredura de validade falhou: {}", e.what());
      }
    }
  }
}

void CompanionService::expireActive(int64_t now) {
  std::vector<std::pair<uint32_t, CompanionTemplateDef>> expired;
  {
    std::lock_guard<std::mutex> lock(mu_);
    for (const auto& [key, entry] : active_) {
      if (entry.expiresAtMs <= 0 || now < entry.expiresAtMs) continue;
      auto tit = templates_.find(entry.companionId);
      if (tit == templates_.end()) continue;
      expired.emplace_back(static_cast<uint32_t>(key >> 8), tit->second);
    }
  }
  for (const auto& [playerId, tpl] : expired) {
    Core::Logger::getInstance().info("[CompanionService] companheiro {} do player {} venceu: recolhido",
                                     tpl.companionId, playerId);
    dismiss(playerId, tpl);
  }
}

void CompanionService::loadTemplates() {
  if (!db_ || !db_->isConnected()) return;
  std::unordered_map<uint32_t, CompanionTemplateDef> next;
  try {
    // Colunas do elemental (add_companion_elemental_rules.sql): sem elas, usa os padrões.
    const auto hasElemental = db_->executePreparedScalar(
        "SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE() "
        "AND TABLE_NAME = 'companion_templates' AND COLUMN_NAME = 'max_rules'",
        {});
    const bool elementalCols = hasElemental && parseIntOr(*hasElemental, 0) > 0;
    // Ordem posicional: conferir os índices abaixo ao mudar o SELECT (15 = max_rules, 16 = auto_check_ms).
    auto rows = db_->executePreparedQuery(
        std::string("SELECT companion_id, companion_key, name, companion_type, mesh_path, idle_anim_path, "
                    "move_anim_path, pickup_vfx_path, scale, follow_distance, hover_height, loot_radius_uu, "
                    "loot_delay_ms, required_level, is_active, ") +
            (elementalCols ? "max_rules, auto_check_ms" : "2, 500") + " FROM companion_templates",
        {});
    for (const auto& r : rows) {
      if (r.size() < 17) continue;
      CompanionTemplateDef t;
      t.companionId = static_cast<uint32_t>(parseIntOr(r[0], 0));
      if (t.companionId == 0) continue;
      t.companionKey = r[1];
      t.name = r[2];
      t.slot = (r[3] == "elemental") ? CompanionSlot::Elemental : CompanionSlot::Pet;
      t.meshPath = r[4];
      t.idleAnimPath = r[5];
      t.moveAnimPath = r[6];
      t.pickupVfxPath = r[7];
      t.scale = std::clamp(parseFloatOr(r[8], 1.f), 0.1f, 5.f);
      t.followDistance = std::clamp(parseFloatOr(r[9], 150.f), 50.f, 1000.f);
      t.hoverHeight = std::clamp(parseFloatOr(r[10], 0.f), 0.f, 500.f);
      t.lootRadiusUu = std::clamp(parseFloatOr(r[11], 1500.f), 0.f, 5000.f);
      t.lootDelayMs = static_cast<uint32_t>(std::clamp<long long>(parseIntOr(r[12], 800), 0, 5000));
      t.requiredLevel = static_cast<int>(std::max<long long>(1, parseIntOr(r[13], 1)));
      t.enabled = parseIntOr(r[14], 1) != 0;
      t.maxRules = static_cast<uint8_t>(std::clamp<long long>(parseIntOr(r[15], 2), 1, kElementalMaxRulesCap));
      t.autoCheckMs = static_cast<uint32_t>(std::clamp<long long>(parseIntOr(r[16], 500), 250, 5000));
      next[t.companionId] = std::move(t);
    }
  } catch (const std::exception& e) {
    Core::Logger::getInstance().warn("[CompanionService] load falhou (rodar create_companion_system.sql?): {}",
                                     e.what());
    return;
  }
  size_t n = 0;
  {
    std::lock_guard<std::mutex> lock(mu_);
    templates_ = std::move(next);
    n = templates_.size();
  }
  Core::Logger::getInstance().info("[CompanionService] {} modelos de companheiro carregados", n);
}

size_t CompanionService::templateCount() const {
  std::lock_guard<std::mutex> lock(mu_);
  return templates_.size();
}

bool CompanionService::findTemplate(uint32_t companionId, CompanionTemplateDef& out) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = templates_.find(companionId);
  if (it == templates_.end()) return false;
  out = it->second;
  return true;
}

bool CompanionService::getTemplate(uint32_t companionId, CompanionTemplateDef& out) const {
  return findTemplate(companionId, out);
}

CompanionStatePayload CompanionService::buildState(uint32_t ownerId, const CompanionTemplateDef& tpl,
                                                   bool active) const {
  CompanionStatePayload s;
  s.ownerId = ownerId;
  s.slot = static_cast<uint8_t>(tpl.slot);
  s.companionId = tpl.companionId;
  s.active = active ? 1 : 0;
  if (active) {
    s.scale = tpl.scale;
    s.followDistance = tpl.followDistance;
    s.hoverHeight = tpl.hoverHeight;
    s.name = tpl.name;
    s.meshPath = tpl.meshPath;
    s.idleAnimPath = tpl.idleAnimPath;
    s.moveAnimPath = tpl.moveAnimPath;
    s.pickupVfxPath = tpl.pickupVfxPath;
  }
  return s;
}

void CompanionService::handleRequest(uint32_t playerId, const CompanionRequestPayload& payload) {
  if (playerId == 0 || payload.companionId == 0) return;
  {
    std::lock_guard<std::mutex> lock(queueMu_);
    if (stop_ || queue_.size() >= 1024) return;
    queue_.push_back(RequestJob{playerId, payload});
  }
  queueCv_.notify_one();
}

void CompanionService::processRequest(uint32_t playerId, const CompanionRequestPayload& payload) {
  if (playerId == 0 || payload.companionId == 0) return;
  CompanionTemplateDef tpl;
  if (!findTemplate(payload.companionId, tpl)) {
    Core::Logger::getInstance().warn("[CompanionService] player {} pediu companheiro {} inexistente",
                                     playerId, payload.companionId);
    return;
  }
  switch (static_cast<CompanionAction>(payload.action)) {
    case CompanionAction::Summon:
      summon(playerId, tpl);
      break;
    case CompanionAction::Dismiss:
      dismiss(playerId, tpl);
      break;
    case CompanionAction::Settings:
      updateSettings(playerId, tpl, std::min(payload.minRarity, kCompanionMaxRarity),
                     (payload.flags & kCompanionFlagLootGold) != 0);
      break;
  }
}

void CompanionService::summon(uint32_t playerId, const CompanionTemplateDef& tpl) {
  if (!db_ || !movementServer_) return;
  // Rodada 29 (C1): o pedido fica na fila do worker; se o dono saiu antes, o onPlayerGone já
  // rodou e ativar agora deixava o companheiro preso e um registro fantasma em (0,0,0) no mundo.
  if (!movementServer_->isPlayerConnected(playerId)) return;
  if (!tpl.enabled) {
    Core::Logger::getInstance().warn("[CompanionService] companheiro {} desativado (player {})",
                                     tpl.companionId, playerId);
    return;
  }
  // Posse + validade + nível (o filtro vem do DB; o cliente só muda via action Settings).
  auto rows = db_->executePreparedQuery(
      "SELECT p.level, pc.loot_min_rarity, pc.loot_gold, "
      "COALESCE(TIMESTAMPDIFF(SECOND, NOW(), pc.expires_at), -1) FROM player_companions pc "
      "JOIN players p ON p.id = pc.player_id "
      "WHERE pc.player_id = ? AND pc.companion_id = ? "
      "AND (pc.expires_at IS NULL OR pc.expires_at > NOW()) LIMIT 1",
      {std::to_string(playerId), std::to_string(tpl.companionId)});
  if (rows.empty() || rows[0].size() < 3) {
    Core::Logger::getInstance().warn("[CompanionService] player {} não possui o companheiro {}",
                                     playerId, tpl.companionId);
    return;
  }
  const long long level = parseIntOr(rows[0][0], 1);
  if (level < tpl.requiredLevel) {
    Core::Logger::getInstance().warn("[CompanionService] player {} nível {} < {} para o companheiro {}",
                                     playerId, level, tpl.requiredLevel, tpl.companionId);
    return;
  }

  ActiveEntry entry;
  entry.companionId = tpl.companionId;
  entry.minRarity = static_cast<uint8_t>(std::clamp<long long>(parseIntOr(rows[0][1], 0), 0, kCompanionMaxRarity));
  entry.lootGold = parseIntOr(rows[0][2], 1) != 0;
  // Validade em segundos restantes (relógio do MySQL), convertida para o relógio da zone.
  const long long remainingSec = rows[0].size() >= 4 ? parseIntOr(rows[0][3], -1) : -1;
  if (remainingSec >= 0) {
    entry.expiresAtMs = Core::steadyNowMs() + static_cast<int64_t>(remainingSec) * 1000;
  }

  // Um ativo por tipo: ativa este e desativa os outros do mesmo tipo.
  db_->executePreparedInsert(
      "UPDATE player_companions pc JOIN companion_templates ct ON ct.companion_id = pc.companion_id "
      "SET pc.is_active = IF(pc.companion_id = ?, 1, 0) "
      "WHERE pc.player_id = ? AND ct.companion_type = ?",
      {std::to_string(tpl.companionId), std::to_string(playerId),
       tpl.slot == CompanionSlot::Elemental ? "elemental" : "pet"});

  {
    std::lock_guard<std::mutex> lock(mu_);
    active_[activeKey(playerId, tpl.slot)] = entry;
  }
  movementServer_->setPlayerCompanionState(buildState(playerId, tpl, true));

  // Elemental: regras gravadas vão para o ConsumableService (que também manda o 130 ao dono).
  if (tpl.slot == CompanionSlot::Elemental && onElementalActivated_) {
    auto rulesRow = db_->executePreparedQuery(
        "SELECT COALESCE(auto_rules_json,'') FROM player_companions WHERE player_id = ? AND companion_id = ? LIMIT 1",
        {std::to_string(playerId), std::to_string(tpl.companionId)});
    const std::string rulesJson = (!rulesRow.empty() && !rulesRow[0].empty()) ? rulesRow[0][0] : std::string();
    onElementalActivated_(playerId, tpl, rulesJson);
  }
  Core::Logger::getInstance().info("[CompanionService] player {} invocou {} ({}) filtro={} ouro={}",
                                   playerId, tpl.companionId, tpl.companionKey, entry.minRarity,
                                   entry.lootGold);
}

void CompanionService::dismiss(uint32_t playerId, const CompanionTemplateDef& tpl) {
  if (!db_ || !movementServer_) return;
  bool wasActive = false;
  {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = active_.find(activeKey(playerId, tpl.slot));
    if (it != active_.end() && it->second.companionId == tpl.companionId) {
      active_.erase(it);
      wasActive = true;
    }
  }
  db_->executePreparedInsert(
      "UPDATE player_companions SET is_active = 0 WHERE player_id = ? AND companion_id = ?",
      {std::to_string(playerId), std::to_string(tpl.companionId)});
  if (wasActive) {
    movementServer_->setPlayerCompanionState(buildState(playerId, tpl, false));
  }
  if (tpl.slot == CompanionSlot::Elemental && onElementalDeactivated_) {
    onElementalDeactivated_(playerId, tpl.companionId);
  }
  Core::Logger::getInstance().info("[CompanionService] player {} recolheu {}", playerId, tpl.companionId);
}

void CompanionService::updateSettings(uint32_t playerId, const CompanionTemplateDef& tpl, uint8_t minRarity,
                                      bool lootGold) {
  if (!db_) return;
  db_->executePreparedInsert(
      "UPDATE player_companions SET loot_min_rarity = ?, loot_gold = ? WHERE player_id = ? AND companion_id = ?",
      {std::to_string(minRarity), lootGold ? "1" : "0", std::to_string(playerId),
       std::to_string(tpl.companionId)});
  std::lock_guard<std::mutex> lock(mu_);
  auto it = active_.find(activeKey(playerId, tpl.slot));
  if (it != active_.end() && it->second.companionId == tpl.companionId) {
    it->second.minRarity = minRarity;
    it->second.lootGold = lootGold;
  }
}

void CompanionService::onPlayerGone(uint32_t playerId) {
  std::lock_guard<std::mutex> lock(mu_);
  active_.erase(activeKey(playerId, CompanionSlot::Pet));
  active_.erase(activeKey(playerId, CompanionSlot::Elemental));
}

bool CompanionService::getActivePetRule(uint32_t playerId, PetLootRule& out) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = active_.find(activeKey(playerId, CompanionSlot::Pet));
  if (it == active_.end()) return false;
  if (it->second.expiresAtMs > 0 && Core::steadyNowMs() >= it->second.expiresAtMs) return false;
  auto tit = templates_.find(it->second.companionId);
  if (tit == templates_.end() || !tit->second.enabled) return false;
  out.companionId = it->second.companionId;
  out.lootRadiusUu = tit->second.lootRadiusUu;
  out.lootDelayMs = tit->second.lootDelayMs;
  out.minRarity = it->second.minRarity;
  out.lootGold = it->second.lootGold;
  return true;
}

}  // namespace Zone
}  // namespace Umbra
