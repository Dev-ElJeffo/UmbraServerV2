// BotService.cpp — bots da arena (etapa D1). Ver BotService.hpp.
#include "zone/BotService.hpp"

#include <algorithm>
#include <map>
#include <random>

#include "core/Logger.hpp"
#include "database/MySQLConnector.hpp"
#include "zone/BotRules.hpp"
#include "zone/CharacterStateLoader.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "zone/MovementServer.hpp"

namespace Umbra {
namespace Zone {

namespace {

using TxStep = Database::MySQLConnector::TxStep;

int64_t toI64(const std::string& s, int64_t def) {
  try {
    return s.empty() ? def : std::stoll(s);
  } catch (...) {
    return def;
  }
}

uint32_t toU32(const std::string& s, uint32_t def) {
  const int64_t v = toI64(s, def);
  return v < 0 ? def : static_cast<uint32_t>(std::min<int64_t>(v, 0xFFFFFFFFll));
}

/** Distância entre bots lado a lado no ponto de entrada (antes de a arena levá-los ao spawn). */
constexpr float kBotSpacing = 120.f;

}  // namespace

BotService::BotService(std::shared_ptr<Database::MySQLConnector> db, MovementServer* movement,
                       CombatCoreEngine* combat)
    : db_(std::move(db)), movement_(movement), combat_(combat) {}

bool BotService::reload() {
  if (!db_ || !db_->isConnected()) return false;
  const bool ready = !db_->executeQuery("SHOW TABLES LIKE 'arena_bots'").empty() &&
                     !db_->executeQuery("SHOW TABLES LIKE 'arena_bot_profiles'").empty() &&
                     !db_->executeQuery("SHOW COLUMNS FROM players LIKE 'is_bot'").empty();
  if (!ready) {
    std::lock_guard<std::mutex> lock(mu_);
    tablesReady_ = false;
    Core::Logger::getInstance().warn(
        "[Bots] tabelas de bot ausentes: rode www/umbra_api/scripts/create_arena_bots.sql (arena sem bots)");
    return false;
  }

  std::unordered_map<uint32_t, Profile> profiles;
  const auto prow = db_->executeQuery(
      "SELECT profile_id, name, class_id, enabled, level_mode, fixed_level, level_offset, stat_str, stat_dex, "
      "stat_int, stat_vit, stat_luck, reaction_ms, aim_error_deg, aim_error_uu, dodge_chance, skill_usage_rate, "
      "focus_discipline, target_policy, role, preferred_range, heal_ally_below_pct FROM arena_bot_profiles");
  auto toF = [](const std::string& v, float def) {
    try {
      return v.empty() ? def : std::stof(v);
    } catch (...) {
      return def;
    }
  };
  for (const auto& r : prow) {
    if (r.size() < 22) continue;
    Profile p;
    p.profileId = toU32(r[0], 0);
    p.name = r[1];
    p.classId = toU32(r[2], 0);
    p.enabled = toU32(r[3], 1) != 0;
    p.mirrorLevel = r[4] != "fixed";
    p.fixedLevel = static_cast<int32_t>(toI64(r[5], 20));
    p.levelOffset = static_cast<int32_t>(toI64(r[6], 0));
    p.statStr = toU32(r[7], 0);
    p.statDex = toU32(r[8], 0);
    p.statInt = toU32(r[9], 0);
    p.statVit = toU32(r[10], 0);
    p.statLuck = toU32(r[11], 0);
    p.reactionMs = std::clamp<uint32_t>(toU32(r[12], 400), 50, 3000);
    p.aimErrorDeg = std::clamp(toF(r[13], 9.f), 0.f, 45.f);
    p.aimErrorUu = std::clamp(toF(r[14], 60.f), 0.f, 600.f);
    p.dodgeChance = std::clamp(toF(r[15], 0.35f), 0.f, 1.f);
    p.skillUsageRate = std::clamp(toF(r[16], 0.8f), 0.f, 1.f);
    p.focusDiscipline = std::clamp(toF(r[17], 0.6f), 0.f, 1.f);
    p.targetPolicy = r[18] == "lowest_hp" ? 1 : (r[18] == "healer_first" ? 2 : (r[18] == "threat" ? 3 : 0));
    p.role = r[19] == "melee" ? 1 : (r[19] == "ranged" ? 2 : (r[19] == "support" ? 3 : 0));
    p.preferredRange = static_cast<float>(std::min<uint32_t>(toU32(r[20], 0), 5000));
    p.healAllyBelowPct = std::min<uint32_t>(toU32(r[21], 50), 100);
    if (p.profileId != 0) profiles[p.profileId] = p;
  }
  // add_arena_bot_groups.sql: grupo do perfil (normal / elite).
  // Conferido a cada reload (raro): o SQL pode rodar com a zone no ar e valer no próximo reload_arena.
  if (!db_->executeQuery("SHOW COLUMNS FROM arena_bot_profiles LIKE 'pool_tag'").empty()) {
    for (const auto& r : db_->executeQuery("SELECT profile_id, COALESCE(pool_tag, '') FROM arena_bot_profiles")) {
      if (r.size() < 2) continue;
      auto it = profiles.find(toU32(r[0], 0));
      if (it != profiles.end()) it->second.poolTag = r[1];
    }
  }
  // A12 (add_arena_bot_guard.sql): chance de guarda e de parry. Sem a coluna, 0.4 / 0.2.
  if (!db_->executeQuery("SHOW COLUMNS FROM arena_bot_profiles LIKE 'parry_chance'").empty()) {
    for (const auto& r :
         db_->executeQuery("SELECT profile_id, guard_chance, parry_chance FROM arena_bot_profiles")) {
      if (r.size() < 3) continue;
      auto it = profiles.find(toU32(r[0], 0));
      if (it == profiles.end()) continue;
      it->second.guardChance = std::clamp(toF(r[1], 0.4f), 0.f, 1.f);
      it->second.parryChance = std::clamp(toF(r[2], 0.2f), 0.f, 1.f);
    }
  }

  std::vector<PoolBot> pool;
  // hair_color/skin_tone: add_players_hair_color_skin_tone.sql (sem a migration, 0 = padrão do modelo).
  const bool hasColorCols = !db_->executeQuery("SHOW COLUMNS FROM players LIKE 'skin_tone'").empty();
  const auto brow = db_->executeQuery(
      std::string("SELECT ab.bot_player_id, ab.profile_id, p.character_name, p.class_id, COALESCE(p.hair, 0), "
                  "COALESCE(p.head, 0)") +
      (hasColorCols ? ", p.hair_color, p.skin_tone" : ", 0, 0") +
      " FROM arena_bots ab INNER JOIN players p ON p.id = ab.bot_player_id WHERE p.is_bot = 1 "
      "ORDER BY ab.bot_player_id");
  for (const auto& r : brow) {
    if (r.size() < 8) continue;
    PoolBot b;
    b.playerId = toU32(r[0], 0);
    b.profileId = toU32(r[1], 0);
    b.name = r[2];
    b.classId = toU32(r[3], 0);
    b.hair = toU32(r[4], 0);
    b.head = toU32(r[5], 0);
    b.hairColor = toU32(r[6], 0);
    b.skinTone = toU32(r[7], 0);
    if (b.playerId != 0) pool.push_back(std::move(b));
  }

  int32_t maxLevel = 50;
  if (auto v = db_->executeScalar("SELECT MAX(level_number) FROM player_levels")) {
    maxLevel = static_cast<int32_t>(std::clamp<int64_t>(toI64(*v, 50), 1, BotRules::kMaxBotLevel));
  }

  std::lock_guard<std::mutex> lock(mu_);
  // Quem está numa partida continua reservado depois do reload, e o rodízio continua de onde parou.
  // Bot novo: carimbo sorteado, para a primeira partida depois de ligar a zone não ser sempre igual.
  std::mt19937 rng(std::random_device{}());
  std::uniform_int_distribution<uint64_t> stamp(1, kFirstUseStamp - 1);
  for (auto& b : pool) {
    b.lastUsed = stamp(rng);
    for (const auto& old : pool_) {
      if (old.playerId != b.playerId) continue;
      b.inUse = old.inUse;
      b.lastUsed = old.lastUsed;
    }
  }
  profiles_ = std::move(profiles);
  pool_ = std::move(pool);
  maxLevel_ = maxLevel;
  tablesReady_ = true;
  Core::Logger::getInstance().info("[Bots] {} perfil(is) e {} bot(s) no pool (nível máximo {})", profiles_.size(),
                                   pool_.size(), maxLevel_);
  return true;
}

bool BotService::isBot(uint32_t playerId) const {
  std::lock_guard<std::mutex> lock(mu_);
  for (const auto& b : pool_) {
    if (b.playerId == playerId) return true;
  }
  return false;
}

nlohmann::json BotService::statusJson() const {
  std::lock_guard<std::mutex> lock(mu_);
  nlohmann::json j;
  j["tables_ready"] = tablesReady_;
  j["profiles"] = profiles_.size();
  size_t used = 0;
  std::map<uint32_t, std::pair<size_t, size_t>> byClass;  // classe -> (livres, em uso)
  for (const auto& b : pool_) {
    auto& c = byClass[b.classId];
    if (b.inUse) {
      ++used;
      ++c.second;
    } else {
      ++c.first;
    }
  }
  j["total"] = pool_.size();
  j["in_use"] = used;
  j["free"] = pool_.size() - used;
  nlohmann::json classes = nlohmann::json::array();
  for (const auto& [cls, n] : byClass) classes.push_back({{"class_id", cls}, {"free", n.first}, {"in_use", n.second}});
  j["by_class"] = classes;
  return j;
}

BotService::ReserveResult BotService::reserve(const ReserveRequest& req, float x, float y, float z) {
  ReserveResult res;
  if (req.count == 0) {
    res.ok = true;
    return res;
  }
  if (!db_ || !db_->isConnected() || !movement_ || !combat_) {
    res.message = "Servidor sem banco ou sem combate: bots indisponíveis.";
    return res;
  }
  std::lock_guard<std::mutex> serial(reserveMu_);

  // 1) Escolhe e marca os bots (sob mu_).
  std::vector<std::pair<PoolBot, Profile>> picked;
  int32_t maxLevel = 50;
  {
    std::lock_guard<std::mutex> lock(mu_);
    if (!tablesReady_) {
      res.message = "Tabelas de bot ausentes (rode create_arena_bots.sql e reload_arena).";
      return res;
    }
    maxLevel = maxLevel_;
    auto eligible = [&](const PoolBot& b) {
      auto p = profiles_.find(b.profileId);
      if (p == profiles_.end() || !p->second.enabled) return false;
      if (req.profileId != 0) return b.profileId == req.profileId;
      return p->second.poolTag == req.group;
    };
    // Rodízio: alterna classe e conjunto (perfil) e chama quem está parado há mais tempo.
    std::vector<BotRules::RotationCandidate> candidates;
    std::vector<size_t> poolIndex;
    BotRules::RotationHistory history;
    for (size_t i = 0; i < pool_.size(); ++i) {
      const PoolBot& b = pool_[i];
      if (!eligible(b)) continue;
      uint64_t& cls = history.byClass[b.classId];
      uint64_t& prof = history.byProfile[b.profileId];
      cls = std::max(cls, b.lastUsed);
      prof = std::max(prof, b.lastUsed);
      if (b.inUse) continue;
      candidates.push_back({b.playerId, b.classId, b.profileId, b.lastUsed});
      poolIndex.push_back(i);
    }
    std::vector<size_t> chosen;
    for (size_t c : BotRules::pickByRotation(candidates, history, req.count)) chosen.push_back(poolIndex[c]);
    if (chosen.size() < req.count) {
      res.message = std::string(req.group.empty() ? "" : "[grupo " + req.group + "] ") +
                    "Bots livres insuficientes: pedido " + std::to_string(req.count) + ", livres " +
                    std::to_string(chosen.size()) + " (Manager → Arena → Bots → Gerar bots).";
      return res;
    }
    for (size_t idx : chosen) {
      pool_[idx].inUse = true;
      pool_[idx].lastUsed = ++useSeq_;
      picked.emplace_back(pool_[idx], profiles_[pool_[idx].profileId]);
    }
  }

  // 2) Perfil no banco e entrada na zone (fora do mu_: MySQL).
  for (size_t i = 0; i < picked.size(); ++i) {
    const PoolBot& bot = picked[i].first;
    const Profile& profile = picked[i].second;
    const int32_t level = req.forcedLevel > 0
                              ? std::clamp(req.forcedLevel, 1, maxLevel)
                              : BotRules::resolveBotLevel(profile.mirrorLevel, profile.fixedLevel,
                                                          profile.levelOffset, req.humanLevels, maxLevel);
    std::vector<EquippedVisualWireEntry> visual;
    Loadout loadout;
    std::string error;
    if (!applyProfile(bot, profile, level, visual, loadout, error)) {
      res.message = "Bot " + std::to_string(bot.playerId) + ": " + error;
      break;
    }
    if (auto* loader = combat_->getCharacterStateLoader()) loader->invalidate(bot.playerId);
    MovementServer::VirtualPlayerSpec spec;
    spec.playerId = bot.playerId;
    spec.name = bot.name;
    spec.title = req.showTag ? "[BOT]" : "";
    spec.classId = bot.classId;
    spec.hair = bot.hair;
    spec.head = bot.head;
    spec.hairColor = bot.hairColor;
    spec.skinTone = bot.skinTone;
    spec.equippedVisual = std::move(visual);
    spec.x = x + static_cast<float>(i) * kBotSpacing;
    spec.y = y;
    spec.z = z;
    if (!movement_->addVirtualPlayer(spec)) {
      res.message = "Bot " + std::to_string(bot.playerId) + " já está na zone.";
      break;
    }
    combat_->onPlayerJoinedZone(bot.playerId);
    {
      std::lock_guard<std::mutex> lock(mu_);
      loadouts_[bot.playerId] = std::move(loadout);
    }
    res.botIds.push_back(bot.playerId);
    Core::Logger::getInstance().info("[Bots] bot {} ({}, perfil {}) pronto: nível {}, {} peça(s) de visual",
                                     bot.playerId, bot.name, profile.profileId, level, spec.equippedVisual.size());
  }

  if (res.botIds.size() != picked.size()) {
    // Falhou no meio: nada fica reservado.
    std::vector<uint32_t> all;
    for (const auto& p : picked) all.push_back(p.first.playerId);
    release(all);
    res.botIds.clear();
    return res;
  }
  res.ok = true;
  return res;
}

bool BotService::applyProfile(const PoolBot& bot, const Profile& profile, int32_t level,
                              std::vector<EquippedVisualWireEntry>& visualOut, Loadout& loadoutOut,
                              std::string& error) {
  const std::string pid = std::to_string(bot.playerId);
  const std::string lvl = std::to_string(level);

  // Atributos: os pontos que um jogador do mesmo nível teria, pelo peso do perfil.
  uint32_t totalPoints = 0;
  if (auto v = db_->executePreparedScalar(
          "SELECT COALESCE(SUM(stat_points_gained), 0) FROM player_levels WHERE level_number BETWEEN 2 AND ?",
          {lvl})) {
    totalPoints = toU32(*v, 0);
  }
  int64_t experience = 0;
  if (auto v = db_->executePreparedScalar("SELECT exp_required FROM player_levels WHERE level_number = ?", {lvl})) {
    experience = toI64(*v, 0);
  }
  const auto split = BotRules::splitStatPoints(totalPoints, profile.statStr, profile.statDex, profile.statInt,
                                               profile.statVit, profile.statLuck);

  // Kit da faixa de nível: um item por slot (a faixa mais alta vence).
  const auto kitRows = db_->executePreparedQuery(
      "SELECT k.item_template_id, k.refine_level, it.equipment_slot, COALESCE(it.stats_json, ''), "
      "COALESCE(rc.stat_bonus_multiplier, 1) FROM arena_bot_kits k "
      "INNER JOIN item_templates it ON it.item_id = k.item_template_id "
      "LEFT JOIN refinement_config rc ON rc.refinement_level + 1 = k.refine_level "
      "WHERE k.profile_id = ? AND ? BETWEEN k.level_min AND k.level_max "
      "ORDER BY k.level_min DESC, k.kit_id ASC",
      {std::to_string(profile.profileId), lvl});
  struct KitItem {
    std::string itemId;
    std::string refine;
    std::string refineBonus;  // refinement_bonus_stats, como o refino de um jogador grava
  };
  std::vector<KitItem> kit;
  std::vector<std::string> usedSlots;
  for (const auto& r : kitRows) {
    if (r.size() < 5 || r[2].empty() || r[2] == "none") continue;
    if (std::find(usedSlots.begin(), usedSlots.end(), r[2]) != usedSlots.end()) continue;
    usedSlots.push_back(r[2]);
    double mult = 1.0;
    try {
      mult = std::stod(r[4]);
    } catch (...) {
    }
    kit.push_back({r[0], std::to_string(std::clamp<int64_t>(toI64(r[1], 0), 0, 12)),
                   BotRules::refineBonusJson(r[3], mult)});
  }

  // Skills: a lista do perfil; sem lista, todas as da classe com rank automático pelo nível.
  // Colunas 6..11: condições da regra (a lista automática manda zeros).
  auto ruleRows = db_->executePreparedQuery(
      "SELECT r.skill_id, r.skill_rank, r.min_level, s.required_level, s.rank_level_step, s.max_rank, "
      "r.cond_target_hp_below, r.cond_self_hp_below, r.cond_ally_hp_below, r.cond_enemies_in_radius, "
      "r.cond_radius, r.cond_target_casting, COALESCE(s.is_basic_attack, 0) "
      "FROM arena_bot_skill_rules r INNER JOIN skills s ON s.skill_id = r.skill_id "
      "WHERE r.profile_id = ? AND r.enabled = 1 ORDER BY r.priority ASC, r.rule_id ASC",
      {std::to_string(profile.profileId)});
  const bool fromRules = !ruleRows.empty();
  if (!fromRules) {
    ruleRows = db_->executePreparedQuery(
        "SELECT skill_id, 0, 0, required_level, rank_level_step, max_rank, 0, 0, 0, 0, 0, 0, "
        "COALESCE(is_basic_attack, 0) FROM skills WHERE class_id = ? AND is_enabled = 1 "
        "ORDER BY skill_order ASC, skill_id ASC",
        {std::to_string(bot.classId)});
  }
  loadoutOut = Loadout{};
  loadoutOut.profile = profile;
  loadoutOut.classId = bot.classId;
  loadoutOut.level = level;
  loadoutOut.rulesFromProfile = fromRules;
  std::vector<std::pair<std::string, uint8_t>> skills;
  for (const auto& r : ruleRows) {
    if (r.size() < 13) continue;
    const int32_t minLevel = static_cast<int32_t>(toI64(r[2], 0));
    const int32_t required = static_cast<int32_t>(toI64(r[3], 1));
    const int32_t maxRank = static_cast<int32_t>(toI64(r[5], 1));
    if (minLevel > 0 && level < minLevel) continue;
    uint8_t rank = BotRules::autoSkillRank(level, required, static_cast<int32_t>(toI64(r[4], 1)), maxRank);
    const int64_t fixedRank = toI64(r[1], 0);
    if (rank > 0 && fixedRank > 0) rank = static_cast<uint8_t>(std::clamp<int64_t>(fixedRank, 1, maxRank));
    if (rank == 0) continue;
    // A básica vai pelo caminho próprio (enqueueBasicAttack): fica fora da lista do cérebro.
    if (toU32(r[12], 0) == 0) {
      SkillRule rule;
      rule.skillId = toU32(r[0], 0);
      rule.targetHpBelow = toU32(r[6], 0);
      rule.selfHpBelow = toU32(r[7], 0);
      rule.allyHpBelow = toU32(r[8], 0);
      rule.enemiesInRadius = toU32(r[9], 0);
      rule.radius = static_cast<float>(toU32(r[10], 0));
      rule.targetCasting = toU32(r[11], 0) != 0;
      loadoutOut.rules.push_back(rule);
    }
    if (std::any_of(skills.begin(), skills.end(), [&](const auto& s) { return s.first == r[0]; })) continue;
    skills.emplace_back(r[0], rank);
  }

  // Tudo numa transação: o bot nunca fica com meio perfil aplicado.
  std::vector<TxStep> steps;
  // Sem contagem esperada: o MySQL só conta linha ALTERADA, e o bot que já jogou com o mesmo nível
  // volta 0 (a transação inteira desfazia e o 2º treino ficava sem bots). O pool só tem is_bot = 1.
  steps.push_back(TxStep{"UPDATE players SET level = ?, experience = ?, is_dead = 0 WHERE id = ? AND is_bot = 1",
                         {lvl, std::to_string(experience), pid},
                         -1});
  steps.push_back(TxStep{
      "INSERT INTO player_stat_points (player_id, unspent_points, strength_points, dexterity_points, "
      "intelligence_points, vitality_points, luck_points) VALUES (?, 0, ?, ?, ?, ?, ?) "
      "ON DUPLICATE KEY UPDATE unspent_points = 0, strength_points = VALUES(strength_points), "
      "dexterity_points = VALUES(dexterity_points), intelligence_points = VALUES(intelligence_points), "
      "vitality_points = VALUES(vitality_points), luck_points = VALUES(luck_points)",
      {pid, std::to_string(split.str), std::to_string(split.dex), std::to_string(split.intel),
       std::to_string(split.vit), std::to_string(split.luck)},
      -1});
  steps.push_back(TxStep{"DELETE FROM player_inventory WHERE player_id = ?", {pid}, -1});
  for (size_t i = 0; i < kit.size(); ++i) {
    steps.push_back(TxStep{
        "INSERT INTO player_inventory (player_id, item_template_id, quantity, slot_index, is_equipped, "
        "refinement_level, refinement_bonus_stats) VALUES (?, ?, 1, ?, 1, ?, ?)",
        {pid, kit[i].itemId, std::to_string(i), kit[i].refine, kit[i].refineBonus},
        1});
  }
  steps.push_back(TxStep{"DELETE FROM player_skills WHERE player_id = ?", {pid}, -1});
  for (const auto& [skillId, rank] : skills) {
    steps.push_back(TxStep{"INSERT INTO player_skills (player_id, skill_id, current_rank) VALUES (?, ?, ?)",
                           {pid, skillId, std::to_string(rank)},
                           1});
  }
  int failed = -1;
  if (db_->executePreparedTransaction(steps, failed) != Database::MySQLConnector::WriteResult::Ok) {
    error = "falha ao aplicar o perfil no banco (passo " + std::to_string(failed) + ").";
    return false;
  }

  // Visual do 117 a partir do que ficou equipado (mesma regra do PHP).
  static int hasLegacySkm = -1;
  if (hasLegacySkm < 0) {
    hasLegacySkm = db_->executeQuery("SHOW COLUMNS FROM item_templates LIKE 'skeletal_mesh_path'").empty() ? 0 : 1;
  }
  const std::string legacyCol = hasLegacySkm ? "COALESCE(it.skeletal_mesh_path, '')" : "''";
  const auto visRows = db_->executePreparedQuery(
      "SELECT pi.inventory_id, it.equipment_slot, COALESCE(it.visual_meshes_json, ''), " + legacyCol +
          ", COALESCE(pi.refinement_level, 0) FROM player_inventory pi "
          "INNER JOIN item_templates it ON it.item_id = pi.item_template_id "
          "WHERE pi.player_id = ? AND pi.is_equipped = 1",
      {pid});
  std::vector<BotRules::EquippedItemRow> items;
  for (const auto& r : visRows) {
    if (r.size() < 5) continue;
    BotRules::EquippedItemRow row;
    row.inventoryId = toU32(r[0], 0);
    row.itemSlot = r[1];
    row.visualJson = r[2];
    row.legacyPath = r[3];
    row.refine = static_cast<uint8_t>(std::clamp<int64_t>(toI64(r[4], 0), 0, 12));
    items.push_back(std::move(row));
  }
  visualOut = BotRules::buildEquippedVisual(items, bot.classId);
  Core::Logger::getInstance().info(
      "[Bots] perfil {} no bot {}: nível {}, atributos {}/{}/{}/{}/{} ({} pts), {} item(ns), {} skill(s) ({})",
      profile.profileId, bot.playerId, level, split.str, split.dex, split.intel, split.vit, split.luck, totalPoints,
      kit.size(), skills.size(), fromRules ? "lista do perfil" : "automático");
  return true;
}

bool BotService::loadoutOf(uint32_t botId, Loadout& out) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = loadouts_.find(botId);
  if (it == loadouts_.end()) return false;
  out = it->second;
  return true;
}

void BotService::release(const std::vector<uint32_t>& botIds) {
  for (uint32_t id : botIds) {
    if (movement_) movement_->removeVirtualPlayer(id);
    if (combat_) {
      if (auto* loader = combat_->getCharacterStateLoader()) loader->invalidate(id);
    }
  }
  std::lock_guard<std::mutex> lock(mu_);
  for (auto& b : pool_) {
    if (std::find(botIds.begin(), botIds.end(), b.playerId) != botIds.end()) b.inUse = false;
  }
  for (uint32_t id : botIds) loadouts_.erase(id);
}

void BotService::releaseAll() {
  std::vector<uint32_t> ids;
  {
    std::lock_guard<std::mutex> lock(mu_);
    for (const auto& b : pool_) {
      if (b.inUse) ids.push_back(b.playerId);
    }
  }
  if (!ids.empty()) release(ids);
}

}  // namespace Zone
}  // namespace Umbra
