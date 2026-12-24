#include "zone/CharacterStateLoader.hpp"
#include "zone/ItemSetService.hpp"
#include "StatKeyMapping.hpp"
#include "core/Logger.hpp"

#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <unordered_map>
#include <vector>

namespace Umbra {
namespace Zone {

namespace {

int64_t toInt(const std::string& s, int64_t fallback = 0) {
  if (s.empty()) return fallback;
  try {
    return std::stoll(s);
  } catch (...) {
    return fallback;
  }
}

int64_t jsonInt(const nlohmann::json& j, const char* key) {
  auto it = j.find(key);
  if (it == j.end() || it->is_null()) return 0;
  try {
    if (it->is_number()) return static_cast<int64_t>(it->get<double>());
    if (it->is_string()) return toInt(it->get<std::string>());
  } catch (...) {
  }
  return 0;
}

// Acumula stats de equipamento (stats_json) e refinamento no mapa de totais, espelhando
// character_info_helper.php. Mapeia critical_resistance/resistance -> "resistance".
void accumulateItemStats(const nlohmann::json& stats, std::unordered_map<std::string, int64_t>& totals) {
  if (!stats.is_object()) return;
  for (auto it = stats.begin(); it != stats.end(); ++it) {
    if (it->is_null()) continue;
    int64_t v = 0;
    try {
      if (it->is_number()) v = static_cast<int64_t>(it->get<double>());
      else if (it->is_string()) v = toInt(it->get<std::string>());
    } catch (...) {
      continue;
    }
    if (v == 0) continue;
    const std::string canon = Combat::StatKeyMapping::mapTargetStatToCanonical(it.key());
    totals[canon] += v;
  }
}

}  // namespace

CharacterStateLoader::CharacterStateLoader(std::shared_ptr<Database::MySQLConnector> db)
    : db_(std::move(db)) {
  warmRunning_ = true;
  warmThread_ = std::thread([this]() { warmLoop(); });
}

CharacterStateLoader::~CharacterStateLoader() {
  warmRunning_ = false;
  warmCv_.notify_all();
  if (warmThread_.joinable()) {
    warmThread_.join();
  }
}

void CharacterStateLoader::requestWarm(uint32_t playerId) {
  if (playerId == 0) return;
  {
    std::lock_guard<std::mutex> lock(warmMu_);
    if (!warmPending_.insert(playerId).second) return;  // já enfileirado
    warmQueue_.push_back(playerId);
  }
  warmCv_.notify_one();
}

void CharacterStateLoader::warmLoop() {
  while (warmRunning_) {
    uint32_t playerId = 0;
    {
      std::unique_lock<std::mutex> lock(warmMu_);
      warmCv_.wait(lock, [this]() { return !warmRunning_ || !warmQueue_.empty(); });
      if (!warmRunning_) break;
      playerId = warmQueue_.front();
      warmQueue_.pop_front();
      warmPending_.erase(playerId);
    }
    // Carrega fora de qualquer lock; loadPlayerState popula o cache se ainda vazio.
    Combat::CharacterState tmp;
    loadPlayerState(playerId, tmp);
  }
}

bool CharacterStateLoader::getCachedOrWarm(uint32_t playerId, Combat::CharacterState& out) {
  if (tryGetCachedState(playerId, out)) return true;
  requestWarm(playerId);
  return false;
}

void CharacterStateLoader::invalidate(uint32_t playerId) {
  std::lock_guard<std::mutex> lock(cacheMu_);
  cache_.erase(playerId);
}

bool CharacterStateLoader::reloadStatsPreservingVitals(uint32_t playerId) {
  if (playerId == 0) return false;

  int32_t preservedHp = -1;
  int32_t preservedMp = -1;
  {
    std::lock_guard<std::mutex> lock(cacheMu_);
    auto it = cache_.find(playerId);
    if (it != cache_.end()) {
      preservedHp = it->second.state.buffedStats.currentHealth;
      preservedMp = it->second.state.buffedStats.currentMana;
      cache_.erase(it);
    }
  }

  Combat::CharacterState fresh;
  if (!loadPlayerStateFromDb(playerId, fresh)) {
    return false;
  }

  const int32_t newMaxHp = std::max(1, fresh.buffedStats.maxHealth);
  const int32_t newMaxMp = std::max(1, fresh.buffedStats.maxMana);
  if (preservedHp >= 0) {
    fresh.buffedStats.currentHealth = std::min(preservedHp, newMaxHp);
    fresh.baseStats.currentHealth = fresh.buffedStats.currentHealth;
  } else {
    fresh.buffedStats.currentHealth = std::min(fresh.buffedStats.currentHealth, newMaxHp);
    fresh.baseStats.currentHealth = fresh.buffedStats.currentHealth;
  }
  if (preservedMp >= 0) {
    fresh.buffedStats.currentMana = std::min(preservedMp, newMaxMp);
    fresh.baseStats.currentMana = fresh.buffedStats.currentMana;
  } else {
    fresh.buffedStats.currentMana = std::min(fresh.buffedStats.currentMana, newMaxMp);
    fresh.baseStats.currentMana = fresh.buffedStats.currentMana;
  }
  fresh.isAlive = fresh.buffedStats.currentHealth > 0;

  {
    std::lock_guard<std::mutex> lock(cacheMu_);
    CachedState entry;
    entry.state = fresh;
    entry.expiresAt = std::chrono::steady_clock::now() + std::chrono::milliseconds(kCacheTtlMs);
    cache_[playerId] = std::move(entry);
  }

  Core::Logger::getInstance().info(
      "[CharacterStateLoader] reloadStatsPreservingVitals player={} HP={}/{} MP={}/{}",
      playerId, fresh.buffedStats.currentHealth, newMaxHp, fresh.buffedStats.currentMana, newMaxMp);
  return true;
}

void CharacterStateLoader::patchCachedMana(uint32_t playerId, int32_t newMana) {
  std::lock_guard<std::mutex> lock(cacheMu_);
  auto it = cache_.find(playerId);
  if (it == cache_.end()) return;
  it->second.state.baseStats.currentMana = newMana;
  it->second.state.buffedStats.currentMana = newMana;
  // Renova TTL: patch de vital prova que o estado em memória ainda é autoritativo.
  it->second.expiresAt = std::chrono::steady_clock::now() + std::chrono::milliseconds(kCacheTtlMs);
}

void CharacterStateLoader::patchCachedHealth(uint32_t playerId, int32_t newHealth) {
  std::lock_guard<std::mutex> lock(cacheMu_);
  auto it = cache_.find(playerId);
  if (it == cache_.end()) return;
  it->second.state.baseStats.currentHealth = newHealth;
  it->second.state.buffedStats.currentHealth = newHealth;
  // Sem isso: morte deixa isAlive=false no load e respawn/patch de HP não reabilitava skills
  // (CANNOT_CAST "Personagem não pode usar skills").
  it->second.state.isAlive = (newHealth > 0);
  it->second.expiresAt = std::chrono::steady_clock::now() + std::chrono::milliseconds(kCacheTtlMs);
}

void CharacterStateLoader::patchCachedMaxVitals(uint32_t playerId, int32_t maxHealth, int32_t maxMana) {
  std::lock_guard<std::mutex> lock(cacheMu_);
  auto it = cache_.find(playerId);
  if (it == cache_.end()) return;
  if (maxHealth > 0) {
    it->second.state.baseStats.maxHealth = maxHealth;
    it->second.state.buffedStats.maxHealth = maxHealth;
    it->second.state.buffedStats.currentHealth =
        std::min(it->second.state.buffedStats.currentHealth, maxHealth);
    it->second.state.baseStats.currentHealth = it->second.state.buffedStats.currentHealth;
  }
  if (maxMana > 0) {
    it->second.state.baseStats.maxMana = maxMana;
    it->second.state.buffedStats.maxMana = maxMana;
    it->second.state.buffedStats.currentMana =
        std::min(it->second.state.buffedStats.currentMana, maxMana);
    it->second.state.baseStats.currentMana = it->second.state.buffedStats.currentMana;
  }
  it->second.expiresAt = std::chrono::steady_clock::now() + std::chrono::milliseconds(kCacheTtlMs);
}

bool CharacterStateLoader::tryGetCachedState(uint32_t playerId, Combat::CharacterState& out) const {
  std::lock_guard<std::mutex> lock(cacheMu_);
  auto it = cache_.find(playerId);
  if (it == cache_.end()) return false;
  out = it->second.state;
  return true;
}

bool CharacterStateLoader::loadPlayerState(uint32_t playerId, Combat::CharacterState& out) {
  // Hot path de combate: se já há entrada em cache, NUNCA ir ao MySQL (mesmo pós-TTL).
  // TTL forçava JOIN remoto a cada 10s e media 4s no Proxmox → fila de skills em cascata.
  // HP/mana são patchados no cache; buffs de skill agora são in-memory no CombatCoreEngine.
  {
    std::lock_guard<std::mutex> lock(cacheMu_);
    auto it = cache_.find(playerId);
    if (it != cache_.end()) {
      out = it->second.state;
      return true;
    }
  }

  Combat::CharacterState state;
  if (!loadPlayerStateFromDb(playerId, state)) {
    return false;
  }

  {
    std::lock_guard<std::mutex> lock(cacheMu_);
    cache_[playerId] = CachedState{state, std::chrono::steady_clock::now() +
                                              std::chrono::milliseconds(kCacheTtlMs)};
  }
  out = std::move(state);
  return true;
}

bool CharacterStateLoader::loadPlayerStateFromDb(uint32_t playerId, Combat::CharacterState& out) {
  if (!db_ || !db_->isConnected()) return false;

  const std::string pid = std::to_string(playerId);

  const char* kPlayerStateSql =
      "SELECT p.level, p.health, p.mana, p.class_id, p.pvp, "
      "COALESCE(c.base_strength,10), COALESCE(c.base_dexterity,10), COALESCE(c.base_intelligence,10), "
      "COALESCE(c.base_vitality,10), COALESCE(c.base_luck,10), "
      "COALESCE(c.base_health, p.max_health), COALESCE(c.base_mana, p.max_mana), "
      "COALESCE(c.base_physical_attack,0), COALESCE(c.base_magic_attack,0), "
      "COALESCE(c.base_physical_defense,0), COALESCE(c.base_magic_defense,0), "
      "COALESCE(c.base_accuracy,0), COALESCE(c.base_dodge,0), COALESCE(c.base_critical,0), "
      "COALESCE(c.base_movement,0), COALESCE(c.base_critical_resistance,0), "
      "COALESCE(c.base_double_attack_rate,0), "
      "COALESCE(sp.strength_points,0), COALESCE(sp.dexterity_points,0), COALESCE(sp.intelligence_points,0), "
      "COALESCE(sp.vitality_points,0), COALESCE(sp.luck_points,0), "
      "COALESCE(p.is_dead,0) "
      "FROM players p "
      "LEFT JOIN classes c ON p.class_id = c.class_id "
      "LEFT JOIN player_stat_points sp ON sp.player_id = p.id "
      "WHERE p.id = ? LIMIT 1";

  auto rows = db_->executePreparedQuery(kPlayerStateSql, {pid});
  // Rede de segurança: se o prepared vier vazio (edge do C API em MySQL 8), cair para
  // texto com pid numérico (injection-safe), espelhando o fallback de active_buffs abaixo.
  if (rows.empty() || rows[0].size() < 28) {
    const std::string textSql =
        "SELECT p.level, p.health, p.mana, p.class_id, p.pvp, "
        "COALESCE(c.base_strength,10), COALESCE(c.base_dexterity,10), COALESCE(c.base_intelligence,10), "
        "COALESCE(c.base_vitality,10), COALESCE(c.base_luck,10), "
        "COALESCE(c.base_health, p.max_health), COALESCE(c.base_mana, p.max_mana), "
        "COALESCE(c.base_physical_attack,0), COALESCE(c.base_magic_attack,0), "
        "COALESCE(c.base_physical_defense,0), COALESCE(c.base_magic_defense,0), "
        "COALESCE(c.base_accuracy,0), COALESCE(c.base_dodge,0), COALESCE(c.base_critical,0), "
        "COALESCE(c.base_movement,0), COALESCE(c.base_critical_resistance,0), "
        "COALESCE(c.base_double_attack_rate,0), "
        "COALESCE(sp.strength_points,0), COALESCE(sp.dexterity_points,0), COALESCE(sp.intelligence_points,0), "
        "COALESCE(sp.vitality_points,0), COALESCE(sp.luck_points,0), "
        "COALESCE(p.is_dead,0) "
        "FROM players p "
        "LEFT JOIN classes c ON p.class_id = c.class_id "
        "LEFT JOIN player_stat_points sp ON sp.player_id = p.id "
        "WHERE p.id = " + pid + " LIMIT 1";
    rows = db_->executeQuery(textSql);
  }

  if (rows.empty() || rows[0].size() < 28) return false;
  const auto& r = rows[0];

  const int64_t level = toInt(r[0], 1);
  const int64_t health = toInt(r[1]);
  const int64_t mana = toInt(r[2]);
  const int64_t classId = toInt(r[3]);
  const int64_t pvpFlag = toInt(r[4]);

  const int64_t baseStrength = toInt(r[5], 10);
  const int64_t baseDexterity = toInt(r[6], 10);
  const int64_t baseIntelligence = toInt(r[7], 10);
  const int64_t baseVitality = toInt(r[8], 10);
  const int64_t baseLuck = toInt(r[9], 10);
  const int64_t baseHealth = toInt(r[10], 100);
  const int64_t baseMana = toInt(r[11], 50);
  const int64_t basePhysAtk = toInt(r[12]);
  const int64_t baseMagAtk = toInt(r[13]);
  const int64_t basePhysDef = toInt(r[14]);
  const int64_t baseMagDef = toInt(r[15]);
  const int64_t baseAccuracy = toInt(r[16]);
  const int64_t baseDodge = toInt(r[17]);
  const int64_t baseCritical = toInt(r[18]);
  const int64_t baseMovement = toInt(r[19]);
  const int64_t baseCritRes = toInt(r[20]);
  const int64_t baseDoubleAtk = toInt(r[21]);

  const int64_t strPoints = toInt(r[22]);
  const int64_t dexPoints = toInt(r[23]);
  const int64_t intPoints = toInt(r[24]);
  const int64_t vitPoints = toInt(r[25]);
  const int64_t lckPoints = toInt(r[26]);
  const int64_t isDeadFlag = toInt(r[27]);

  const int64_t levelHp = level * 20;
  const int64_t levelMp = level * 20;
  const int64_t levelPhysAtk = level * 5;
  const int64_t levelMagAtk = level * 5;
  const int64_t levelPhysDef = level * 3;
  const int64_t levelMagDef = level * 3;

  std::unordered_map<std::string, int64_t> t;
  t["strength"] = baseStrength + strPoints;
  t["dexterity"] = baseDexterity + dexPoints;
  t["intelligence"] = baseIntelligence + intPoints;
  t["vitality"] = baseVitality + vitPoints;
  t["luck"] = baseLuck + lckPoints;
  t["health_bonus"] = 0;
  t["mana_bonus"] = 0;
  t["defense"] = basePhysDef + levelPhysDef;
  t["magic_defense"] = baseMagDef + levelMagDef;
  t["attack"] = basePhysAtk + levelPhysAtk;
  t["magic_attack"] = baseMagAtk + levelMagAtk;
  t["accuracy"] = baseAccuracy;
  t["dodge"] = baseDodge;
  t["critical"] = baseCritical;
  t["movement"] = baseMovement;
  t["resistance"] = baseCritRes;
  t["double_attack_resistance"] = 0;
  t["double_attack_rate"] = baseDoubleAtk;
  t["stun_resist"] = 0;
  t["silence_resist"] = 0;
  t["root_resist"] = 0;
  t["slow_resist"] = 0;
  t["knockdown_resist"] = 0;
  t["knockback_resist"] = 0;
  t["pull_resist"] = 0;
  t["taunt_resist"] = 0;
  t["interrupt_resist"] = 0;
  t["stun_chance"] = 0;
  t["silence_chance"] = 0;
  t["root_chance"] = 0;
  t["slow_chance"] = 0;
  t["knockdown_chance"] = 0;
  t["knockback_chance"] = 0;
  t["pull_chance"] = 0;
  t["taunt_chance"] = 0;
  t["interrupt_chance"] = 0;

  // Equipamento equipado: somar stats_json + refinement_bonus_stats.
  // Texto com pid numérico (injection-safe): prepared com '?' retorna vazio neste ambiente
  // (MySQL remoto), mesmo motivo do fallback de active_buffs. Sem texto, equipamento não soma.
  // Colunas 4 e 5: % de HP/MP do nível de refino (item +9 usa a linha 9 de refinement_config).
  static int hasRefineVitals = -1;
  if (hasRefineVitals < 0) {
    hasRefineVitals =
        db_->executeQuery(
               "SHOW COLUMNS FROM refinement_config WHERE Field IN ('hp_bonus_pct', 'mp_bonus_pct')")
                    .size() == 2
            ? 1
            : 0;
  }
  const std::string refineCols =
      hasRefineVitals == 1 ? "COALESCE(rc.hp_bonus_pct,0), COALESCE(rc.mp_bonus_pct,0) " : "0, 0 ";
  const std::string refineJoin =
      hasRefineVitals == 1 ? "LEFT JOIN refinement_config rc ON rc.refinement_level = pi.refinement_level " : "";
  auto equipRows = db_->executeQuery(
      "SELECT COALESCE(it.stats_json,''), COALESCE(pi.refinement_bonus_stats,''), "
      "COALESCE(pi.enchantments_json,''), pi.item_template_id, " + refineCols +
      "FROM player_inventory pi "
      "INNER JOIN item_templates it ON pi.item_template_id = it.item_id " + refineJoin +
      "WHERE pi.player_id = " + pid + " AND pi.is_equipped = TRUE");

  std::vector<uint32_t> equippedItemIds;
  // Centésimos de % (0,75% = 75): soma exata, igual ao PHP.
  int64_t refineHpPct = 0;
  int64_t refineMpPct = 0;
  auto toHundredths = [](const std::string& v) -> int64_t {
    try {
      return v.empty() ? 0 : std::llround(std::stod(v) * 100.0);
    } catch (...) {
      return 0;
    }
  };
  for (const auto& er : equipRows) {
    if (er.empty()) continue;
    if (er.size() > 5 && toInt(er[3]) > 0) {
      refineHpPct += toHundredths(er[4]);
      refineMpPct += toHundredths(er[5]);
    }
    if (er.size() > 3) equippedItemIds.push_back(static_cast<uint32_t>(toInt(er[3])));
    nlohmann::json stats = nlohmann::json::object();
    if (!er[0].empty() && er[0] != "null") {
      nlohmann::json parsed = nlohmann::json::parse(er[0], nullptr, false);
      if (parsed.is_object()) stats = parsed;
    }
    if (er.size() > 1 && !er[1].empty() && er[1] != "null") {
      nlohmann::json bonus = nlohmann::json::parse(er[1], nullptr, false);
      if (bonus.is_object()) {
        // Sinônimos no mesmo refino (ex.: "attack" e "physical_attack" = 8 cada) contam uma vez,
        // como no character_info_helper.php; antes o ATK do refino entrava em dobro.
        std::unordered_map<std::string, int64_t> canonBonus;
        for (auto it = bonus.begin(); it != bonus.end(); ++it) {
          const std::string key = Combat::StatKeyMapping::mapTargetStatToCanonical(it.key());
          const int64_t v = jsonInt(bonus, it.key().c_str());
          auto found = canonBonus.find(key);
          if (found == canonBonus.end() || std::llabs(v) > std::llabs(found->second)) canonBonus[key] = v;
        }
        for (const auto& [key, v] : canonBonus) {
          if (!stats.contains(key)) stats[key] = 0;
          stats[key] = jsonInt(stats, key.c_str()) + v;
        }
      }
    }
    accumulateItemStats(stats, t);
    if (er.size() > 2 && !er[2].empty() && er[2] != "null") {
      nlohmann::json ench = nlohmann::json::parse(er[2], nullptr, false);
      if (ench.is_array()) {
        for (const auto& row : ench) {
          if (!row.is_object()) continue;
          const std::string key =
              Combat::StatKeyMapping::mapTargetStatToCanonical(row.value("stat_key", std::string{}));
          const int64_t val = jsonInt(row, "value");
          Combat::StatKeyMapping::applyFlatToTotals(key, val, t);
        }
      }
    }
  }

  // Conjuntos: flat entra nos totais; % (setPercentMods) incide no valor final de cada atributo.
  std::vector<std::pair<std::string, int32_t>> setPercentMods;
  if (itemSets_) {
    for (const auto& bonus : itemSets_->resolveForPlayer(playerId, equippedItemIds)) {
      for (const auto& [key, v] : bonus.statsFlat) Combat::StatKeyMapping::applyFlatToTotals(key, v, t);
      setPercentMods.insert(setPercentMods.end(), bonus.statsPercent.begin(), bonus.statsPercent.end());
    }
  }

  // Buffs temporários de poção (player_item_buffs) — somados antes do scaling de atributo.
  const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  auto buffRows = db_->executeQuery(
      "SELECT buff_key, bonus_value FROM player_item_buffs "
      "WHERE player_id = " + pid + " AND expires_at_ms > " + std::to_string(nowMs));
  for (const auto& br : buffRows) {
    if (br.size() < 2) continue;
    const std::string& key = br[0];
    if (key.size() < 6 || key.compare(key.size() - 5, 5, "_buff") != 0) continue;
    const std::string statBase = key.substr(0, key.size() - 5);
    const int64_t bonus = toInt(br[1]);
    if (bonus <= 0) continue;
    auto it = t.find(statBase);
    if (it != t.end()) it->second += bonus;
  }

  // Efeitos de skill ativos pertencem exclusivamente ao CombatCoreEngine.
  // Aqui permanecem apenas passivas aprendidas, base/equipamento e consumíveis.
  bool ccStunned = false;
  bool ccSilenced = false;
  bool ccRooted = false;
  int32_t totalShield = 0;
  struct SkillPercentMod {
    std::string key;
    int32_t percent;
    bool applyToTotals = false;
  };
  std::vector<SkillPercentMod> skillPercentMods;

  auto applyBuffSnapshot = [&](const nlohmann::json& snap, int stacks) {
    if (!snap.is_object()) return;
    if (snap.value("reaction_armed", false)) return;

    const std::string effectType = snap.value("effect_type", std::string{});
    if (effectType == "STUN" || effectType == "KNOCKDOWN") ccStunned = true;
    if (effectType == "SILENCE") ccSilenced = true;
    if (effectType == "ROOT") ccRooted = true;

    const std::string statKey =
        Combat::StatKeyMapping::mapTargetStatToCanonical(snap.value("target_stat", std::string{}));
    const int64_t flat = jsonInt(snap, "value_flat") * stacks;
    const int32_t pct = static_cast<int32_t>(jsonInt(snap, "value_percent")) * stacks;
    if (!statKey.empty() && flat != 0) {
      Combat::StatKeyMapping::applyFlatToTotals(statKey, flat, t);
    }
    if (!statKey.empty() && pct != 0) {
      const bool ccResistStat = (statKey == "stun_resist" || statKey == "silence_resist" ||
                                 statKey == "root_resist" || statKey == "slow_resist" ||
                                 statKey == "knockdown_resist" || statKey == "knockback_resist" ||
                                 statKey == "pull_resist" || statKey == "taunt_resist" ||
                                 statKey == "interrupt_resist" ||
                                 Combat::StatKeyMapping::isPointPercentKey(statKey));
      if (ccResistStat) {
        Combat::StatKeyMapping::applyFlatToTotals(statKey, pct, t);
      } else {
        skillPercentMods.push_back(
            {statKey, pct, Combat::StatKeyMapping::isTotalsPercentKey(statKey)});
      }
    }
  };

  int skillBuffsApplied = 0;

  // Passivas aprendidas (sem linha em active_buffs): sem condição valem sempre;
  // com health_below_percent só abaixo do limiar. LIFESTEAL vira o stat "lifesteal".
  const int64_t healthPct = (health > 0 && baseHealth + levelHp > 0)
                                ? (health * 100 / std::max<int64_t>(1, baseHealth + levelHp))
                                : 100;
  // R1: passivas escalam com o rank (mesma fórmula de SkillData::buildEffectsForRank).
  static const bool hasRankGrowthColumn =
      !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'rank_growth_percent'").empty();
  auto passiveRows = db_->executeQuery(
      std::string("SELECT s.effects_json, COALESCE(ps.current_rank,1), ") +
      (hasRankGrowthColumn ? "COALESCE(s.rank_growth_percent,-1)" : "-1") +
      " FROM player_skills ps "
      "INNER JOIN skills s ON ps.skill_id = s.skill_id "
      "WHERE ps.player_id = " + pid + " AND s.type_id = 2");
  for (const auto& pr : passiveRows) {
    if (pr.empty() || pr[0].empty() || pr[0] == "null") continue;
    nlohmann::json effects = nlohmann::json::parse(pr[0], nullptr, false);
    if (!effects.is_array()) continue;
    uint8_t passiveRank = 1;
    int32_t skillGrowthTenths = -1;
    try {
      if (pr.size() > 1) passiveRank = static_cast<uint8_t>(std::clamp(std::stoi(pr[1]), 1, 20));
      if (pr.size() > 2) {
        const double g = std::stod(pr[2]);
        skillGrowthTenths = g < 0.0 ? -1 : static_cast<int32_t>(std::lround(g * 10.0));
      }
    } catch (...) {
    }
    for (const auto& item : effects) {
      if (!item.is_object()) continue;
      nlohmann::json cond = item.value("conditions_json", nlohmann::json::object());
      if (!cond.is_object()) cond = nlohmann::json::object();
      if (cond.contains("trigger")) continue;  // passiva reativa: ReactionEngine
      const int64_t threshold = jsonInt(cond, "health_below_percent");
      if (threshold > 0 && healthPct >= threshold) continue;

      std::string effectType = item.value("type", item.value("effect_type", std::string{}));
      std::string targetStat = item.value("target_stat", std::string{});
      // Crescimento: efeito (rank_growth) > skill > padrão (LIFESTEAL 12,5%, stat 10%).
      Combat::SkillEffect growthProbe;
      growthProbe.effectType = effectType == "LIFESTEAL" ? Combat::EffectType::LIFESTEAL
                                                         : Combat::EffectType::BUFF_STAT;
      if (item.contains("rank_growth") && item["rank_growth"].is_number()) {
        growthProbe.rankGrowthTenths = static_cast<int16_t>(
            std::clamp(std::lround(item["rank_growth"].get<double>() * 10.0), 0L, 10000L));
      }
      const int32_t growth = Combat::resolveRankGrowthTenths(growthProbe, skillGrowthTenths);
      if (effectType == "LIFESTEAL") {
        effectType = "BUFF_STAT";
        targetStat = "lifesteal";
      }
      if (effectType != "BUFF_STAT" && effectType != "DEBUFF_STAT") continue;

      nlohmann::json virtualSnap;
      virtualSnap["target_stat"] = targetStat;
      virtualSnap["value_flat"] = Combat::scaleByRankTenths(
          static_cast<int32_t>(jsonInt(item, item.contains("value_flat") ? "value_flat" : "value")),
          growth, passiveRank);
      virtualSnap["value_percent"] = Combat::scaleByRankTenths(
          static_cast<int32_t>(jsonInt(item, "value_percent")), growth, passiveRank);
      virtualSnap["effect_type"] = effectType;
      applyBuffSnapshot(virtualSnap, 1);
    }
  }

  // Bônus derivados de atributos (mesma ordem/fórmula do helper PHP).
  const int64_t str = t["strength"];
  const int64_t dex = t["dexterity"];
  const int64_t intel = t["intelligence"];
  const int64_t vit = t["vitality"];

  t["attack"] += (str / 5) * 2 + (dex / 10);
  t["magic_attack"] += (intel / 5) * 2;
  t["accuracy"] += (dex / 5);
  t["dodge"] += (dex / 10);
  t["critical"] += (str / 10) + (intel / 10);
  t["resistance"] += (vit / 5);
  t["double_attack_resistance"] += (vit / 10);
  t["double_attack_rate"] += (str / 10);
  t["health_bonus"] += (vit / 10) * 30;
  t["mana_bonus"] += (intel / 10) * 30;

  for (const auto& pm : skillPercentMods) {
    if (pm.applyToTotals) {
      Combat::StatKeyMapping::applyPercentToTotals(pm.key, pm.percent, t);
    }
  }

  int64_t finalMaxHealth = baseHealth + levelHp + t["health_bonus"];
  int64_t finalMaxMana = baseMana + levelMp + t["mana_bonus"];
  // Refino: % de HP/MP por item equipado, antes do % de conjunto (mesma ordem do PHP).
  finalMaxHealth += finalMaxHealth * refineHpPct / 10000;
  finalMaxMana += finalMaxMana * refineMpPct / 10000;

  Combat::CharacterStats stats;
  stats.strength = static_cast<int32_t>(t["strength"]);
  stats.dexterity = static_cast<int32_t>(t["dexterity"]);
  stats.intelligence = static_cast<int32_t>(t["intelligence"]);
  stats.vitality = static_cast<int32_t>(t["vitality"]);
  stats.luck = static_cast<int32_t>(t["luck"]);
  stats.maxHealth = static_cast<int32_t>(std::max<int64_t>(1, finalMaxHealth));
  stats.currentHealth = static_cast<int32_t>(health);
  stats.maxMana = static_cast<int32_t>(std::max<int64_t>(1, finalMaxMana));
  stats.currentMana = static_cast<int32_t>(mana);
  stats.physicalAttack = static_cast<int32_t>(t["attack"]);
  stats.magicAttack = static_cast<int32_t>(t["magic_attack"]);
  stats.physicalDefense = static_cast<int32_t>(t["defense"]);
  stats.magicDefense = static_cast<int32_t>(t["magic_defense"]);
  stats.accuracy = static_cast<int32_t>(t["accuracy"]);
  stats.dodge = static_cast<int32_t>(t["dodge"]);
  stats.criticalChance = static_cast<int32_t>(t["critical"]);
  stats.criticalResistance = static_cast<int32_t>(t["resistance"]);
  stats.doubleAttackRate = static_cast<int32_t>(t["double_attack_rate"]);
  stats.doubleAttackResistance = static_cast<int32_t>(t["double_attack_resistance"]);
  stats.movementSpeed = static_cast<int32_t>(std::max<int64_t>(50, 100 + t["movement"]));
  stats.stunResist = static_cast<int32_t>(std::clamp<int64_t>(t["stun_resist"], 0, 100));
  stats.silenceResist = static_cast<int32_t>(std::clamp<int64_t>(t["silence_resist"], 0, 100));
  stats.rootResist = static_cast<int32_t>(std::clamp<int64_t>(t["root_resist"], 0, 100));
  stats.slowResist = static_cast<int32_t>(std::clamp<int64_t>(t["slow_resist"], 0, 100));
  stats.knockdownResist = static_cast<int32_t>(std::clamp<int64_t>(t["knockdown_resist"], 0, 100));
  stats.knockbackResist = static_cast<int32_t>(std::clamp<int64_t>(t["knockback_resist"], 0, 100));
  stats.pullResist = static_cast<int32_t>(std::clamp<int64_t>(t["pull_resist"], 0, 100));
  stats.tauntResist = static_cast<int32_t>(std::clamp<int64_t>(t["taunt_resist"], 0, 100));
  stats.interruptResist = static_cast<int32_t>(std::clamp<int64_t>(t["interrupt_resist"], 0, 100));
  stats.stunChance = static_cast<int32_t>(std::clamp<int64_t>(t["stun_chance"], 0, 100));
  stats.silenceChance = static_cast<int32_t>(std::clamp<int64_t>(t["silence_chance"], 0, 100));
  stats.rootChance = static_cast<int32_t>(std::clamp<int64_t>(t["root_chance"], 0, 100));
  stats.slowChance = static_cast<int32_t>(std::clamp<int64_t>(t["slow_chance"], 0, 100));
  stats.knockdownChance = static_cast<int32_t>(std::clamp<int64_t>(t["knockdown_chance"], 0, 100));
  stats.knockbackChance = static_cast<int32_t>(std::clamp<int64_t>(t["knockback_chance"], 0, 100));
  stats.pullChance = static_cast<int32_t>(std::clamp<int64_t>(t["pull_chance"], 0, 100));
  stats.tauntChance = static_cast<int32_t>(std::clamp<int64_t>(t["taunt_chance"], 0, 100));
  stats.interruptChance = static_cast<int32_t>(std::clamp<int64_t>(t["interrupt_chance"], 0, 100));
  stats.damageReduction = static_cast<int32_t>(t["damage_reduction"]);
  stats.ignoreDodge = static_cast<int32_t>(std::clamp<int64_t>(t["ignore_dodge"], 0, 100));
  stats.buffDurationBonus = static_cast<int32_t>(std::clamp<int64_t>(t["buff_duration"], 0, 200));
  stats.lifestealPercent = static_cast<int32_t>(std::clamp<int64_t>(t["lifesteal"], 0, 100));

  stats.damageReductionPercent =
      static_cast<int32_t>(std::clamp<int64_t>(t["damage_reduction_percent"], 0, 90));
  stats.pvpDamagePercent = static_cast<int32_t>(std::clamp<int64_t>(t["pvp_damage"], 0, 200));
  stats.pvpDefensePercent = static_cast<int32_t>(std::clamp<int64_t>(t["pvp_defense"], 0, 60));
  stats.pveDamagePercent = static_cast<int32_t>(std::clamp<int64_t>(t["pve_damage"], 0, 200));
  // Antes não eram lidos: cura e resistências elementais de item/passiva não faziam nada.
  stats.healingBonus = static_cast<int32_t>(std::clamp<int64_t>(t["healing_bonus"], -90, 300));
  const int64_t allRes = t["all_resistance"];
  auto elementRes = [&](const char* key) {
    return static_cast<int32_t>(std::clamp<int64_t>(t[key] + allRes, 0, 100));
  };
  stats.physicalRes = elementRes("physical_resistance");
  stats.shadowRes = elementRes("shadow_resistance");
  stats.fireRes = elementRes("fire_resistance");
  stats.holyRes = elementRes("holy_resistance");
  stats.poisonRes = elementRes("poison_resistance");
  stats.iceRes = elementRes("ice_resistance");
  stats.lightningRes = elementRes("lightning_resistance");
  stats.arcaneRes = elementRes("arcane_resistance");

  for (const auto& [key, pct] : setPercentMods) {
    Combat::StatKeyMapping::applyPercentToCharacterStats(key, pct, stats);
  }

  for (const auto& pm : skillPercentMods) {
    if (pm.key == "damage_reduction") {
      // % DR soma no campo percentual (não multiplica flat 0).
      stats.damageReductionPercent += pm.percent;
      continue;
    }
    if (!pm.applyToTotals) {
      Combat::StatKeyMapping::applyPercentToCharacterStats(pm.key, pm.percent, stats);
    }
  }

  out = Combat::CharacterState{};
  out.playerId = playerId;
  out.classId = static_cast<uint64_t>(classId);
  out.level = static_cast<int32_t>(level);
  out.baseStats = stats;
  out.buffedStats = stats;
  out.isAlive = (health > 0) && (isDeadFlag == 0);
  out.isPvPEnabled = (pvpFlag != 0);
  out.isStunned = ccStunned;
  out.isSilenced = ccSilenced;
  out.isRooted = ccRooted;
  out.currentShield = totalShield;
  out.maxShield = totalShield;

  // Ranks de todas as skills aprendidas: loadSkillRank passa a ler daqui (cache),
  // eliminando o SELECT current_rank por skill no worker de combate.
  auto rankRows = db_->executeQuery(
      "SELECT skill_id, current_rank FROM player_skills WHERE player_id = " + pid);
  for (const auto& rr : rankRows) {
    if (rr.size() < 2) continue;
    const int64_t sid = toInt(rr[0]);
    if (sid <= 0) continue;
    out.skillRanks[static_cast<uint32_t>(sid)] =
        static_cast<uint8_t>(std::max<int64_t>(1, toInt(rr[1], 1)));
  }

  Core::Logger::getInstance().debug(
      "[CharacterStateLoader] loaded player={} lvl={} class={} str={} physAtk={} magAtk={} "
      "equipRows={} skillBuffs={}",
      playerId, level, classId, stats.strength, stats.physicalAttack, stats.magicAttack,
      equipRows.size(), skillBuffsApplied);
  return true;
}

Combat::CharacterState CharacterStateLoader::makeNpcDefenderState(const NpcRuntimeInstance& inst) {
  Combat::CharacterState s;
  s.playerId = inst.npcInstanceId;
  s.level = static_cast<int32_t>(inst.level);
  s.isAlive = !inst.isDead && inst.currentHealth > 0;

  Combat::CharacterStats stats;
  stats.maxHealth = std::max(1, inst.maxHealth);
  stats.currentHealth = inst.currentHealth;
  stats.maxMana = std::max(1, inst.maxMana);
  stats.currentMana = inst.currentMana;
  stats.physicalDefense = inst.physicalDefense;
  stats.magicDefense = (inst.magicDefense > 0) ? inst.magicDefense : inst.physicalDefense;
  stats.criticalResistance = inst.criticalResistance;
  stats.dodge = inst.dodge;
  stats.doubleAttackResistance = inst.doubleAttackResistance;
  stats.stunResist = inst.stunResist;
  stats.silenceResist = inst.silenceResist;
  stats.rootResist = inst.rootResist;
  stats.slowResist = inst.slowResist;
  stats.knockdownResist = inst.knockdownResist;
  stats.knockbackResist = inst.knockbackResist;
  stats.pullResist = inst.pullResist;
  stats.tauntResist = inst.tauntResist;
  stats.interruptResist = inst.interruptResist;
  s.baseStats = stats;
  s.buffedStats = stats;
  return s;
}

Combat::CharacterState CharacterStateLoader::makeNpcAttackerState(const NpcRuntimeInstance& inst) {
  Combat::CharacterState s = makeNpcDefenderState(inst);
  // Etapa 5b: multiplicador da fase do chefe (já inclui o enrage).
  const double mult = inst.bossDamageMult > 0.f ? static_cast<double>(inst.bossDamageMult) : 1.0;
  s.baseStats.physicalAttack = static_cast<int32_t>(std::lround(static_cast<double>(inst.physicalAttack) * mult));
  s.baseStats.magicAttack = static_cast<int32_t>(std::lround(static_cast<double>(inst.magicAttack) * mult));
  s.baseStats.accuracy = inst.accuracy;
  s.baseStats.criticalChance = inst.critical;
  s.baseStats.doubleAttackRate = inst.doubleAttackRate;
  s.buffedStats = s.baseStats;
  return s;
}

}  // namespace Zone
}  // namespace Umbra
