#include "zone/ItemSetService.hpp"

#include "StatKeyMapping.hpp"
#include "core/Logger.hpp"

#include <nlohmann/json.hpp>

#include <utility>

namespace Umbra {
namespace Zone {

namespace {

int32_t toInt(const std::string& s, int32_t fallback = 0) {
  if (s.empty()) return fallback;
  try {
    return static_cast<int32_t>(std::stol(s));
  } catch (...) {
    return fallback;
  }
}

std::vector<std::pair<std::string, int32_t>> parseStats(const std::string& raw) {
  std::vector<std::pair<std::string, int32_t>> out;
  if (raw.empty() || raw == "null") return out;
  const nlohmann::json j = nlohmann::json::parse(raw, nullptr, false);
  if (!j.is_object()) return out;
  for (auto it = j.begin(); it != j.end(); ++it) {
    int32_t v = 0;
    if (it->is_number()) v = static_cast<int32_t>(it->get<double>());
    else if (it->is_string()) v = toInt(it->get<std::string>());
    if (v != 0) out.emplace_back(Combat::StatKeyMapping::mapTargetStatToCanonical(it.key()), v);
  }
  return out;
}

}  // namespace

ItemSetService::ItemSetService(std::shared_ptr<Database::MySQLConnector> db)
    : db_(std::move(db)), sets_(std::make_shared<const std::vector<ItemSet>>()) {}

bool ItemSetService::reload() {
  if (!db_ || !db_->isConnected()) return false;
  if (db_->executeQuery("SHOW TABLES LIKE 'item_set_bonuses'").empty()) {
    Core::Logger::getInstance().warn(
        "[ItemSetService] tabelas de conjunto ausentes: rode www/umbra_api/scripts/add_item_sets.sql");
    return false;
  }

  auto sets = std::make_shared<std::vector<ItemSet>>();
  std::unordered_map<uint32_t, size_t> indexById;
  std::unordered_map<uint32_t, std::string> iconById;
  for (const auto& r : db_->executeQuery(
           "SELECT set_id, set_key, set_name, COALESCE(icon_path,'') FROM item_sets WHERE is_active = 1")) {
    if (r.size() < 4) continue;
    ItemSet set;
    set.setId = static_cast<uint32_t>(toInt(r[0]));
    set.key = r[1];
    set.name = r[2];
    iconById[set.setId] = r[3];
    indexById[set.setId] = sets->size();
    sets->push_back(std::move(set));
  }
  for (const auto& r : db_->executeQuery("SELECT set_id, item_template_id FROM item_set_items")) {
    if (r.size() < 2) continue;
    const auto it = indexById.find(static_cast<uint32_t>(toInt(r[0])));
    if (it != indexById.end()) (*sets)[it->second].itemIds.insert(static_cast<uint32_t>(toInt(r[1])));
  }
  size_t bonusCount = 0;
  for (const auto& r : db_->executeQuery(
           "SELECT bonus_id, set_id, pieces_required, COALESCE(stats_json,''), COALESCE(stats_percent_json,''), "
           "trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type, effect_target, "
           "only_vs, COALESCE(effect_stat,''), value_flat, value_percent, radius, duration_ms, tick_interval_ms, "
           "element_id, COALESCE(vfx_path,''), vfx_scale_percent "
           "FROM item_set_bonuses WHERE is_active = 1 ORDER BY set_id, pieces_required, bonus_id")) {
    if (r.size() < 21) continue;
    const auto it = indexById.find(static_cast<uint32_t>(toInt(r[1])));
    if (it == indexById.end()) continue;
    ItemSet& set = (*sets)[it->second];
    SetBonus b;
    b.bonusId = static_cast<uint32_t>(toInt(r[0]));
    b.setId = set.setId;
    b.setName = set.name;
    b.iconPath = iconById[set.setId];
    b.piecesRequired = static_cast<uint8_t>(std::clamp(toInt(r[2], 1), 1, 20));
    b.statsFlat = parseStats(r[3]);
    b.statsPercent = parseStats(r[4]);
    b.trigger = ItemSetRules::parseTrigger(r[5]);
    b.chancePercent = std::clamp(toInt(r[6]), 0, 100);
    b.cooldownMs = static_cast<uint32_t>(std::max(0, toInt(r[7])));
    b.healthThresholdPercent = std::clamp(toInt(r[8], 35), 1, 100);
    b.effect = ItemSetRules::parseEffect(r[9]);
    b.target = ItemSetRules::parseTarget(r[10]);
    b.onlyVs = ItemSetRules::parseOnlyVs(r[11]);
    b.effectStat = r[12];
    b.valueFlat = toInt(r[13]);
    b.valuePercent = toInt(r[14]);
    b.radius = static_cast<uint16_t>(std::clamp(toInt(r[15]), 0, 2000));
    b.durationMs = static_cast<uint32_t>(std::clamp(toInt(r[16]), 0, 600000));
    b.tickIntervalMs = static_cast<uint32_t>(std::clamp(toInt(r[17], 1000), 200, 60000));
    b.element = static_cast<Combat::Element>(std::clamp(toInt(r[18], 1), 1, 8));
    b.vfxPath = r[19];
    b.vfxScalePercent = static_cast<uint16_t>(std::clamp(toInt(r[20], 100), 10, 1000));
    set.bonuses.push_back(std::move(b));
    ++bonusCount;
  }

  const size_t count = sets->size();
  {
    std::lock_guard<std::mutex> lock(mu_);
    sets_ = std::move(sets);
  }
  Core::Logger::getInstance().info("[ItemSetService] conjuntos carregados: {} ({} bônus)", count, bonusCount);
  return true;
}

size_t ItemSetService::setCount() const {
  std::lock_guard<std::mutex> lock(mu_);
  return sets_->size();
}

std::vector<SetBonus> ItemSetService::resolveForPlayer(uint32_t playerId,
                                                       const std::vector<uint32_t>& equippedItemIds) {
  std::shared_ptr<const std::vector<ItemSet>> sets;
  {
    std::lock_guard<std::mutex> lock(mu_);
    sets = sets_;
  }
  std::vector<SetBonus> active = ItemSetRules::activeBonuses(*sets, equippedItemIds);
  auto procs = std::make_shared<std::vector<SetBonus>>();
  for (const auto& b : active) {
    if (b.hasProc()) procs->push_back(b);
  }
  std::lock_guard<std::mutex> lock(mu_);
  if (procs->empty()) playerProcs_.erase(playerId);
  else playerProcs_[playerId] = std::move(procs);
  return active;
}

ItemSetService::ProcList ItemSetService::procsOf(uint32_t playerId) const {
  std::lock_guard<std::mutex> lock(mu_);
  const auto it = playerProcs_.find(playerId);
  return it == playerProcs_.end() ? nullptr : it->second;
}

bool ItemSetService::isReady(uint32_t playerId, uint32_t bonusId, int64_t nowMs) const {
  std::lock_guard<std::mutex> lock(mu_);
  const auto player = cooldowns_.find(playerId);
  if (player == cooldowns_.end()) return true;
  const auto it = player->second.find(bonusId);
  return it == player->second.end() || nowMs >= it->second;
}

void ItemSetService::startCooldown(uint32_t playerId, uint32_t bonusId, int64_t nowMs, uint32_t cooldownMs) {
  std::lock_guard<std::mutex> lock(mu_);
  cooldowns_[playerId][bonusId] = nowMs + static_cast<int64_t>(cooldownMs);
}

void ItemSetService::clearCooldowns(uint32_t playerId) {
  std::lock_guard<std::mutex> lock(mu_);
  cooldowns_.erase(playerId);
}

}  // namespace Zone
}  // namespace Umbra
