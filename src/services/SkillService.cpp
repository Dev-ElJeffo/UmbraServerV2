#include "SkillService.hpp"
#include "core/Logger.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <nlohmann/json.hpp>

namespace Umbra {
namespace Combat {

namespace {

/**
 * Skill shot (PLANO_SKILL_SHOT.md): carrega aim_mode e forma por query separada, sem mexer
 * nos índices posicionais do SELECT principal. Colunas ausentes (migration não rodada) = TARGET.
 * npc_skills ganha travel_speed/aim_flags/projectile_vfx_path com add_npc_skills_projectile.sql (E6a).
 */
void loadAimColumns(Database::MySQLConnector& db, const std::string& table, const std::string& idCol,
                    bool fullSet, std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM " + table + " LIKE 'aim_mode'").empty()) return;
  const std::string sql =
      "SELECT " + idCol + ", COALESCE(aim_mode,0), COALESCE(shape_length,0), COALESCE(shape_width,0), "
      "COALESCE(shape_angle_deg,0)" +
      std::string(fullSet ? ", COALESCE(travel_speed,0), COALESCE(aim_flags,0), "
                            "COALESCE(projectile_vfx_path,'')"
                          : "") +
      " FROM " + table + " WHERE is_enabled = 1";
  size_t applied = 0;
  for (const auto& row : db.executePreparedQuery(sql, {})) {
    if (row.size() < 5) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      SkillData& s = it->second;
      s.aimMode = aimModeFromInt(std::stoi(row[1]));
      s.shapeLength = static_cast<uint16_t>(std::clamp(std::stoi(row[2]), 0, 65535));
      s.shapeWidth = static_cast<uint16_t>(std::clamp(std::stoi(row[3]), 0, 65535));
      s.shapeAngleDeg = static_cast<uint16_t>(std::clamp(std::stoi(row[4]), 0, 360));
      if (fullSet && row.size() >= 8) {
        s.travelSpeed = static_cast<uint16_t>(std::clamp(std::stoi(row[5]), 0, 65535));
        s.aimFlags = static_cast<uint8_t>(std::clamp(std::stoi(row[6]), 0, 255));
        s.projectileVfxPath = row[7];
      }
      if (s.isShapedAim()) ++applied;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] {}: {} skill(s) com modo de mira", table, applied);
}

/**
 * Sensação de impacto (F1, PLANO_FLUIDEZ_COMBATE_UE561): impact_shake/hit_stop_ms (+ hit_window_ms
 * em skills) por query separada, como o loadAimColumns. Coluna NULL ou ausente = -1 (automático).
 */
void loadFeelColumns(Database::MySQLConnector& db, const std::string& table, const std::string& idCol,
                     std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM " + table + " LIKE 'impact_shake'").empty()) return;
  const bool hasWindow = !db.executeQuery("SHOW COLUMNS FROM " + table + " LIKE 'hit_window_ms'").empty();
  const std::string sql = "SELECT " + idCol + ", COALESCE(impact_shake,-1), COALESCE(hit_stop_ms,-1)" +
                          std::string(hasWindow ? ", COALESCE(hit_window_ms,0)" : "") + " FROM " + table +
                          " WHERE is_enabled = 1";
  size_t configured = 0;
  for (const auto& row : db.executePreparedQuery(sql, {})) {
    if (row.size() < 3) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      SkillData& s = it->second;
      const double shake = std::stod(row[1]);
      s.impactShake = shake < 0.0 ? -1.f : static_cast<float>(std::min(shake, 5.0));
      const int stop = std::stoi(row[2]);
      s.hitStopMs = static_cast<int16_t>(stop < 0 ? -1 : std::min(stop, 200));
      if (hasWindow && row.size() >= 4) {
        s.hitWindowMs = static_cast<uint16_t>(std::clamp(std::stoi(row[3]), 0, 3000));
      }
      if (s.impactShake >= 0.f || s.hitStopMs >= 0) ++configured;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] {}: {} skill(s) com sensação de impacto própria", table,
                                   configured);
}

/** A5: npc_skills.guard_flags (imbloqueável/inaparável). Coluna ausente = 0 (guarda normal). */
void loadNpcGuardFlags(Database::MySQLConnector& db, std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM npc_skills LIKE 'guard_flags'").empty()) return;
  size_t configured = 0;
  for (const auto& row : db.executePreparedQuery(
           "SELECT npc_skill_id, COALESCE(guard_flags,0) FROM npc_skills WHERE is_enabled = 1", {})) {
    if (row.size() < 2) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      it->second.guardFlags = static_cast<uint8_t>(std::clamp(std::stoi(row[1]), 0, 3));
      if (it->second.guardFlags != 0) ++configured;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] npc_skills: {} skill(s) imbloqueável/inaparável", configured);
}

/** F2: fases do golpe (skills.link_ms / cancel_ms / super_armor). Colunas ausentes = tudo automático. */
void loadStrikeColumns(Database::MySQLConnector& db, std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM skills LIKE 'link_ms'").empty()) return;
  size_t configured = 0;
  const auto rows = db.executePreparedQuery(
      "SELECT skill_id, COALESCE(link_ms,0), COALESCE(cancel_ms,0), COALESCE(super_armor,0) FROM skills "
      "WHERE is_enabled = 1",
      {});
  for (const auto& row : rows) {
    if (row.size() < 4) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      SkillData& s = it->second;
      s.linkMs = static_cast<uint16_t>(std::clamp(std::stoi(row[1]), 0, 5000));
      s.cancelMs = static_cast<uint16_t>(std::clamp(std::stoi(row[2]), 0, 5000));
      s.superArmor = std::stoi(row[3]) != 0;
      if (s.linkMs > 0 || s.cancelMs > 0 || s.superArmor) ++configured;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] skills: {} com fases do golpe próprias", configured);
}

/** A7: equilíbrio (poise_damage) de skills ou npc_skills. Coluna ausente = padrões. A coluna knockdown não é mais lida. */
void loadPoiseColumns(Database::MySQLConnector& db, const char* table, const char* idCol,
                      std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery(std::string("SHOW COLUMNS FROM ") + table + " LIKE 'poise_damage'").empty()) return;
  size_t configured = 0;
  const auto rows = db.executePreparedQuery(std::string("SELECT ") + idCol +
                                                ", COALESCE(poise_damage,0) FROM " + table +
                                                " WHERE is_enabled = 1",
                                            {});
  for (const auto& row : rows) {
    if (row.size() < 2) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      it->second.poiseDamage = static_cast<uint16_t>(std::clamp(std::stoi(row[1]), 0, 10000));
      if (it->second.poiseDamage > 0) ++configured;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] {}: {} skill(s) com equilíbrio próprio", table, configured);
}

/** A8: defesa por skill (guarda frontal e i-frames). Coluna ausente (sem add_action_defense.sql) = nada. */
void loadDefenseColumns(Database::MySQLConnector& db, std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM skills LIKE 'frontal_guard_ms'").empty()) return;
  size_t configured = 0;
  const auto rows = db.executePreparedQuery(
      "SELECT skill_id, COALESCE(frontal_guard_ms,0), COALESCE(frontal_guard_pct,0), COALESCE(iframe_start_ms,0), "
      "COALESCE(iframe_end_ms,0) FROM skills WHERE is_enabled = 1",
      {});
  for (const auto& row : rows) {
    if (row.size() < 5) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      SkillData& s = it->second;
      s.frontalGuardMs = static_cast<uint16_t>(std::clamp(std::stoi(row[1]), 0, 30000));
      s.frontalGuardPct = static_cast<uint8_t>(std::clamp(std::stoi(row[2]), 0, 100));
      s.iframeStartMs = static_cast<uint16_t>(std::clamp(std::stoi(row[3]), 0, 10000));
      s.iframeEndMs = static_cast<uint16_t>(std::clamp(std::stoi(row[4]), 0, 10000));
      if ((s.frontalGuardMs > 0 && s.frontalGuardPct > 0) || s.iframeEndMs > s.iframeStartMs) ++configured;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] skills: {} com guarda frontal ou i-frames (A8)", configured);
}

/** A9: limite de alvos da forma (skills.max_targets). Coluna ausente (sem add_skill_max_targets.sql) = 10. */
void loadTargetCapColumn(Database::MySQLConnector& db, std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM skills LIKE 'max_targets'").empty()) return;
  size_t configured = 0;
  const auto rows = db.executePreparedQuery(
      "SELECT skill_id, COALESCE(max_targets,0) FROM skills WHERE is_enabled = 1", {});
  for (const auto& row : rows) {
    if (row.size() < 2) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      it->second.maxTargets = static_cast<uint8_t>(std::clamp(std::stoi(row[1]), 0, 50));
      if (it->second.maxTargets > 0) ++configured;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] skills: {} com limite de alvos próprio (A9)", configured);
}

/** A10: canalização do feixe (aim_mode 9). Coluna ausente (sem add_skills_channel_beam.sql) = padrões. */
void loadChannelColumns(Database::MySQLConnector& db, std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM skills LIKE 'channel_ms'").empty()) return;
  size_t beams = 0;
  const auto rows = db.executePreparedQuery(
      "SELECT skill_id, COALESCE(channel_ms,0), COALESCE(channel_tick_ms,0), COALESCE(channel_turn_dps,0), "
      "COALESCE(channel_move_pct,0) FROM skills WHERE is_enabled = 1",
      {});
  for (const auto& row : rows) {
    if (row.size() < 5) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      it->second.channelMs = static_cast<uint16_t>(std::clamp(std::stoi(row[1]), 0, 10000));
      it->second.channelTickMs = static_cast<uint16_t>(std::clamp(std::stoi(row[2]), 0, 2000));
      it->second.channelTurnDps = static_cast<uint16_t>(std::clamp(std::stoi(row[3]), 0, 1440));
      it->second.channelMovePct = static_cast<uint8_t>(std::clamp(std::stoi(row[4]), 0, 100));
      if (it->second.isBeam()) ++beams;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] skills: {} feixe(s) canalizado(s) (A10)", beams);
}

/** Salto com cast time: decolagem (skills.leap_takeoff_ms). Coluna ausente = 1/4 do cast. */
void loadLeapColumns(Database::MySQLConnector& db, std::unordered_map<uint32_t, SkillData>& target) {
  if (db.executeQuery("SHOW COLUMNS FROM skills LIKE 'leap_takeoff_ms'").empty()) return;
  size_t configured = 0;
  const auto rows = db.executePreparedQuery(
      "SELECT skill_id, COALESCE(leap_takeoff_ms,0) FROM skills WHERE is_enabled = 1", {});
  for (const auto& row : rows) {
    if (row.size() < 2) continue;
    try {
      auto it = target.find(static_cast<uint32_t>(std::stoul(row[0])));
      if (it == target.end()) continue;
      it->second.leapTakeoffMs = static_cast<uint16_t>(std::clamp(std::stoi(row[1]), 0, 5000));
      if (it->second.leapTakeoffMs > 0) ++configured;
    } catch (...) {
      continue;
    }
  }
  Core::Logger::getInstance().info("[SkillService] skills: {} com decolagem de salto própria", configured);
}

ResourceType parseResourceType(const std::string& value) {
  if (value == "HEALTH") return ResourceType::HEALTH;
  if (value == "STAMINA") return ResourceType::STAMINA;
  if (value == "NONE") return ResourceType::NONE;
  return ResourceType::MANA;
}

DamageType parseDamageType(const std::string& value) {
  return parseDamageTypeString(value);
}

bool tryParseImplementedEffectType(const std::string& value, EffectType& out) {
  std::string upper;
  upper.reserve(value.size());
  for (unsigned char c : value) {
    upper.push_back(static_cast<char>(std::toupper(c)));
  }
  if (upper == "DAMAGE") { out = EffectType::DAMAGE; return true; }
  if (upper == "HEAL") { out = EffectType::HEAL; return true; }
  if (upper == "SHIELD") { out = EffectType::SHIELD; return true; }
  if (upper == "BUFF_STAT") { out = EffectType::BUFF_STAT; return true; }
  if (upper == "DEBUFF_STAT") { out = EffectType::DEBUFF_STAT; return true; }
  if (upper == "DOT") { out = EffectType::DOT; return true; }
  if (upper == "HOT") { out = EffectType::HOT; return true; }
  if (upper == "CLEANSE") { out = EffectType::CLEANSE; return true; }
  if (upper == "DISPEL") { out = EffectType::DISPEL; return true; }
  if (upper == "STUN") { out = EffectType::STUN; return true; }
  if (upper == "SILENCE") { out = EffectType::SILENCE; return true; }
  if (upper == "SLOW") { out = EffectType::SLOW; return true; }
  if (upper == "ROOT") { out = EffectType::ROOT; return true; }
  if (upper == "KNOCKBACK") { out = EffectType::KNOCKBACK; return true; }
  if (upper == "TAUNT") { out = EffectType::TAUNT; return true; }
  if (upper == "STEALTH") { out = EffectType::STEALTH; return true; }
  if (upper == "INVULNERABLE") { out = EffectType::INVULNERABLE; return true; }
  if (upper == "LIFESTEAL") { out = EffectType::LIFESTEAL; return true; }
  if (upper == "MANASTEAL") { out = EffectType::MANASTEAL; return true; }
  if (upper == "SUMMON") { out = EffectType::SUMMON; return true; }
  if (upper == "TELEPORT") { out = EffectType::TELEPORT; return true; }
  if (upper == "EXECUTE") { out = EffectType::EXECUTE; return true; }
  if (upper == "REFLECT") { out = EffectType::REFLECT; return true; }
  if (upper == "COOLDOWN_RESET") { out = EffectType::COOLDOWN_RESET; return true; }
  if (upper == "RESOURCE_RESTORE") { out = EffectType::RESOURCE_RESTORE; return true; }
  if (upper == "INTERRUPT") { out = EffectType::INTERRUPT; return true; }
  if (upper == "KNOCKDOWN") { out = EffectType::KNOCKDOWN; return true; }
  return false;
}

int32_t jsonIntField(const nlohmann::json& j, const char* key, int32_t fallback = 0) {
  auto it = j.find(key);
  if (it == j.end() || it->is_null()) return fallback;
  try {
    if (it->is_number()) return static_cast<int32_t>(it->get<double>());
    if (it->is_string()) return std::stoi(it->get<std::string>());
  } catch (...) {
  }
  return fallback;
}

std::string buffTypeToDbString(BuffType type) {
  switch (type) {
    case BuffType::DEBUFF: return "DEBUFF";
    case BuffType::AURA: return "AURA";
    case BuffType::DOT: return "DOT";
    case BuffType::HOT: return "HOT";
    case BuffType::SHIELD: return "SHIELD";
    default: return "BUFF";
  }
}

BuffType parseBuffTypeFromDb(const std::string& value) {
  if (value == "DEBUFF") return BuffType::DEBUFF;
  if (value == "AURA") return BuffType::AURA;
  if (value == "DOT") return BuffType::DOT;
  if (value == "HOT") return BuffType::HOT;
  if (value == "SHIELD") return BuffType::SHIELD;
  return BuffType::BUFF;
}

BuffType effectToBuffType(EffectType effectType) {
  switch (effectType) {
    case EffectType::DEBUFF_STAT:
    case EffectType::STUN:
    case EffectType::SILENCE:
    case EffectType::ROOT:
    case EffectType::SLOW:
    case EffectType::TAUNT:
    case EffectType::KNOCKDOWN:
      return BuffType::DEBUFF;
    case EffectType::SHIELD:
      return BuffType::SHIELD;
    default:
      return BuffType::BUFF;
  }
}

std::string effectTypeToString(EffectType t) {
  switch (t) {
    case EffectType::DAMAGE: return "DAMAGE";
    case EffectType::DOT: return "DOT";
    case EffectType::HOT: return "HOT";
    case EffectType::HEAL: return "HEAL";
    case EffectType::SHIELD: return "SHIELD";
    case EffectType::BUFF_STAT: return "BUFF_STAT";
    case EffectType::DEBUFF_STAT: return "DEBUFF_STAT";
    case EffectType::STUN: return "STUN";
    case EffectType::SILENCE: return "SILENCE";
    case EffectType::SLOW: return "SLOW";
    case EffectType::ROOT: return "ROOT";
    case EffectType::CLEANSE: return "CLEANSE";
    case EffectType::DISPEL: return "DISPEL";
    case EffectType::KNOCKBACK: return "KNOCKBACK";
    case EffectType::TAUNT: return "TAUNT";
    case EffectType::STEALTH: return "STEALTH";
    case EffectType::INVULNERABLE: return "INVULNERABLE";
    case EffectType::LIFESTEAL: return "LIFESTEAL";
    case EffectType::MANASTEAL: return "MANASTEAL";
    case EffectType::SUMMON: return "SUMMON";
    case EffectType::TELEPORT: return "TELEPORT";
    case EffectType::EXECUTE: return "EXECUTE";
    case EffectType::REFLECT: return "REFLECT";
    case EffectType::COOLDOWN_RESET: return "COOLDOWN_RESET";
    case EffectType::RESOURCE_RESTORE: return "RESOURCE_RESTORE";
    case EffectType::INTERRUPT: return "INTERRUPT";
    case EffectType::KNOCKDOWN: return "KNOCKDOWN";
    default: return "UNKNOWN";
  }
}

}  // namespace

bool SkillService::loadSkillsFromDatabase() {
  if (!db_ || !db_->isConnected()) return false;

  std::unique_lock<std::shared_mutex> lock(skillDataMutex_);
  skillDataById_.clear();
  skillIdByKey_.clear();
  skillIdsByClass_.clear();

  const bool hasIncludeCaster =
      !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'include_caster'").empty();
  const bool hasDamageType =
      !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'damage_type'").empty();
  const bool hasBuffVfxPath =
      !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'buff_vfx_path'").empty();
  const bool hasVfxPath =
      !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'vfx_path'").empty();
  const bool hasHitVfxPath =
      !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'hit_vfx_path'").empty();
  const bool hasRankGrowth =
      !db_->executeQuery("SHOW COLUMNS FROM skills LIKE 'rank_growth_percent'").empty();
  const std::string skillSelect =
      "SELECT skill_id, skill_key, skill_name, class_id, skill_order, required_level, skill_cost, max_rank, "
      "type_id, target_id, element_id, scaling_stat_id, "
      "COALESCE(str_scaling,0), COALESCE(dex_scaling,0), COALESCE(vit_scaling,0), "
      "COALESCE(int_scaling,0), COALESCE(lck_scaling,0), "
      "power_coef, COALESCE(secondary_coef,0), resource_type, resource_cost, "
      "COALESCE(resource_cost_percent,0), cooldown_ms, cast_time_ms, COALESCE(duration_ms,0), "
      "COALESCE(range_min,0), range_max, COALESCE(area_radius,0), "
      "COALESCE(is_stackable,0), COALESCE(max_stacks,1), can_crit, COALESCE(ignores_defense,0), "
      "COALESCE(is_interrupt,0), COALESCE(requires_target,1), COALESCE(can_move_while_casting,0), "
      "COALESCE(threat_modifier,100), COALESCE(pvp_modifier,100), " +
      std::string(hasIncludeCaster ? "COALESCE(include_caster,0)" : "0") + ", "
      "COALESCE(effects_json,''), COALESCE(icon_path,''), COALESCE(vfx_key,''), COALESCE(sfx_key,''), "
      "COALESCE(description,''), COALESCE(tooltip_template,''), COALESCE(server_tags,''), " +
      std::string(hasDamageType ? "COALESCE(damage_type,'PHYSICAL')" : "'PHYSICAL'") + ", " +
      std::string(hasVfxPath ? "COALESCE(vfx_path,'')" : "''") + ", " +
      std::string(hasHitVfxPath ? "COALESCE(hit_vfx_path,'')" : "''") + ", " +
      std::string(hasBuffVfxPath ? "COALESCE(buff_vfx_path,'')" : "''") + ", " +
      // [49] R1: NULL = crescimento padrão por tipo de efeito (-1 aqui).
      std::string(hasRankGrowth ? "COALESCE(rank_growth_percent,-1)" : "-1") +
      " FROM skills WHERE is_enabled = 1";
  auto rows = db_->executePreparedQuery(skillSelect, {});

  for (const auto& row : rows) {
    if (row.size() < 49) continue;
    SkillData skill;
    try {
      skill.skillId = static_cast<uint32_t>(std::stoul(row[0]));
      skill.skillKey = row[1];
      skill.skillName = row[2];
      skill.classId = std::stoull(row[3]);
      skill.skillOrder = static_cast<uint8_t>(std::stoul(row[4]));
      skill.requiredLevel = static_cast<uint8_t>(std::stoul(row[5]));
      skill.skillCost = static_cast<uint8_t>(std::stoul(row[6]));
      skill.maxRank = static_cast<uint8_t>(std::stoul(row[7]));
      skill.type = static_cast<SkillType>(std::stoul(row[8]));
      skill.target = static_cast<TargetType>(std::stoul(row[9]));
      skill.element = static_cast<Element>(std::stoul(row[10]));
      skill.scalingStat = static_cast<ScalingStat>(std::stoul(row[11]));
      skill.strScaling = static_cast<uint8_t>(std::stoul(row[12]));
      skill.dexScaling = static_cast<uint8_t>(std::stoul(row[13]));
      skill.vitScaling = static_cast<uint8_t>(std::stoul(row[14]));
      skill.intScaling = static_cast<uint8_t>(std::stoul(row[15]));
      skill.lckScaling = static_cast<uint8_t>(std::stoul(row[16]));
      skill.powerCoef = static_cast<uint16_t>(std::stoul(row[17]));
      skill.secondaryCoef = static_cast<uint16_t>(std::stoul(row[18]));
      skill.resourceType = parseResourceType(row[19]);
      skill.resourceCost = static_cast<uint16_t>(std::stoul(row[20]));
      skill.resourceCostPercent = static_cast<uint8_t>(std::stoul(row[21]));
      skill.cooldownMs = static_cast<uint32_t>(std::stoul(row[22]));
      skill.castTimeMs = static_cast<uint32_t>(std::stoul(row[23]));
      skill.durationMs = static_cast<uint32_t>(std::stoul(row[24]));
      skill.rangeMin = static_cast<uint16_t>(std::stoul(row[25]));
      skill.rangeMax = static_cast<uint16_t>(std::stoul(row[26]));
      skill.areaRadius = static_cast<uint16_t>(std::stoul(row[27]));
      skill.isStackable = (std::stoi(row[28]) != 0);
      skill.maxStacks = static_cast<uint8_t>(std::stoul(row[29]));
      skill.canCrit = (std::stoi(row[30]) != 0);
      skill.ignoresDefense = (std::stoi(row[31]) != 0);
      skill.isInterrupt = (std::stoi(row[32]) != 0);
      skill.requiresTarget = (std::stoi(row[33]) != 0);
      skill.canMoveWhileCasting = (std::stoi(row[34]) != 0);
      skill.threatModifier = static_cast<int16_t>(std::stoi(row[35]));
      skill.pvpModifier = static_cast<uint8_t>(std::stoul(row[36]));
      skill.includeCaster = (std::stoi(row[37]) != 0);
      skill.effects = parseEffectsFromJson(row[38]);
      skill.iconPath = row[39];
      skill.vfxKey = row[40];
      skill.sfxKey = row[41];
      skill.description = row[42];
      skill.tooltipTemplate = row[43];
      if (!row[44].empty() && row[44] != "null") {
        nlohmann::json tags = nlohmann::json::parse(row[44], nullptr, false);
        if (tags.is_array()) {
          for (const auto& t : tags) {
            if (t.is_string()) skill.serverTags.push_back(t.get<std::string>());
          }
        }
      }
      skill.damageType = parseDamageType(row[45]);
      if (skill.damageType == DamageType::PHYSICAL &&
          skill.scalingStat == ScalingStat::MAG_ATK) {
        // Compat: scaling mágico sem damage_type MAGIC no seed antigo.
        skill.damageType = DamageType::MAGIC;
      }
      skill.vfxPath = row[46];
      skill.hitVfxPath = row[47];
      skill.buffVfxPath = row[48];
      if (row.size() > 49 && !row[49].empty()) {
        const double growth = std::stod(row[49]);
        skill.rankGrowthTenths = growth < 0.0
                                     ? static_cast<int16_t>(-1)
                                     : static_cast<int16_t>(std::clamp(
                                           std::lround(growth * 10.0), 0L, 10000L));
      }
    } catch (...) {
      continue;
    }

    skillDataById_[skill.skillId] = skill;
    if (!skill.skillKey.empty()) {
      skillIdByKey_[skill.skillKey] = skill.skillId;
    }
    skillIdsByClass_[skill.classId].push_back(skill.skillId);
  }
  loadAimColumns(*db_, "skills", "skill_id", true, skillDataById_);
  loadFeelColumns(*db_, "skills", "skill_id", skillDataById_);
  loadStrikeColumns(*db_, skillDataById_);
  loadLeapColumns(*db_, skillDataById_);
  loadPoiseColumns(*db_, "skills", "skill_id", skillDataById_);
  loadDefenseColumns(*db_, skillDataById_);
  loadTargetCapColumn(*db_, skillDataById_);
  loadChannelColumns(*db_, skillDataById_);

  auto scalingRows = db_->executePreparedQuery(
      "SELECT skill_id, `rank`, power_coef_bonus, resource_cost_bonus, cooldown_reduction_ms, "
      "duration_bonus_ms, COALESCE(extra_effects_json,'') "
      "FROM skill_rank_scaling ORDER BY skill_id, `rank`",
      {});
  size_t scalingAttached = 0;
  for (const auto& row : scalingRows) {
    if (row.size() < 7) continue;
    try {
      const uint32_t skillId = static_cast<uint32_t>(std::stoul(row[0]));
      auto it = skillDataById_.find(skillId);
      if (it == skillDataById_.end()) continue;
      SkillRankScaling scaling;
      scaling.rank = static_cast<uint8_t>(std::stoul(row[1]));
      scaling.powerCoefBonus = static_cast<int16_t>(std::stoi(row[2]));
      scaling.resourceCostBonus = static_cast<int16_t>(std::stoi(row[3]));
      scaling.cooldownReductionMs = std::stoi(row[4]);
      scaling.durationBonusMs = std::stoi(row[5]);
      scaling.extraEffects = parseEffectsFromJson(row[6]);
      it->second.rankScalings.push_back(std::move(scaling));
      ++scalingAttached;
    } catch (...) {
      continue;
    }
  }

  Core::Logger::getInstance().info(
      "[SkillService] {} skills carregadas do DB ({} rank scalings)", skillDataById_.size(),
      scalingAttached);
  return true;
}

bool SkillService::reloadSkills() {
  const bool playerOk = loadSkillsFromDatabase();
  const bool npcOk = loadNpcSkillsFromDatabase();
  return playerOk && npcOk;
}

bool SkillService::loadNpcSkillsFromDatabase() {
  if (!db_ || !db_->isConnected()) return false;
  std::unique_lock<std::shared_mutex> lock(skillDataMutex_);
  npcSkillById_.clear();

  static int hasCastAnimCol = -1;
  if (hasCastAnimCol < 0) {
    hasCastAnimCol =
        !db_->executeQuery("SHOW COLUMNS FROM npc_skills LIKE 'cast_anim_path'").empty() ? 1 : 0;
  }
  static int hasDamageTypeCol = -1;
  if (hasDamageTypeCol < 0) {
    hasDamageTypeCol =
        !db_->executeQuery("SHOW COLUMNS FROM npc_skills LIKE 'damage_type'").empty() ? 1 : 0;
  }

  std::string sql =
      hasCastAnimCol == 1
          ? "SELECT npc_skill_id, skill_key, skill_name, type_id, target_id, element_id, scaling_stat_id, "
            "COALESCE(str_scaling,0), COALESCE(dex_scaling,0), COALESCE(vit_scaling,0), "
            "COALESCE(int_scaling,0), COALESCE(lck_scaling,0), "
            "power_coef, COALESCE(secondary_coef,0), resource_type, COALESCE(resource_cost,0), "
            "COALESCE(resource_cost_percent,0), cooldown_ms, cast_time_ms, COALESCE(duration_ms,0), "
            "COALESCE(range_min,0), range_max, COALESCE(area_radius,0), "
            "can_crit, COALESCE(ignores_defense,0), COALESCE(requires_target,1), "
            "COALESCE(effects_json,''), COALESCE(icon_path,''), COALESCE(cast_anim_path,''), "
            "COALESCE(vfx_key,''), COALESCE(sfx_key,''), COALESCE(vfx_path,''), COALESCE(hit_vfx_path,'') "
            "FROM npc_skills WHERE is_enabled = 1"
          : "SELECT npc_skill_id, skill_key, skill_name, type_id, target_id, element_id, scaling_stat_id, "
            "COALESCE(str_scaling,0), COALESCE(dex_scaling,0), COALESCE(vit_scaling,0), "
            "COALESCE(int_scaling,0), COALESCE(lck_scaling,0), "
            "power_coef, COALESCE(secondary_coef,0), resource_type, COALESCE(resource_cost,0), "
            "COALESCE(resource_cost_percent,0), cooldown_ms, cast_time_ms, COALESCE(duration_ms,0), "
            "COALESCE(range_min,0), range_max, COALESCE(area_radius,0), "
            "can_crit, COALESCE(ignores_defense,0), COALESCE(requires_target,1), "
            "COALESCE(effects_json,''), COALESCE(icon_path,''), COALESCE(vfx_key,''), COALESCE(sfx_key,''), "
            "COALESCE(vfx_path,''), COALESCE(hit_vfx_path,'') "
            "FROM npc_skills WHERE is_enabled = 1";
  if (hasDamageTypeCol == 1) {
    sql += " ";  // noop marker; append column before FROM
    const std::string fromMark = " FROM npc_skills ";
    const auto pos = sql.find(fromMark);
    if (pos != std::string::npos) {
      sql.insert(pos, ", COALESCE(damage_type,'PHYSICAL')");
    }
  }

  auto rows = db_->executePreparedQuery(sql, {});
  for (const auto& row : rows) {
    const size_t minCols = (hasCastAnimCol == 1 ? 33u : 32u) + (hasDamageTypeCol == 1 ? 1u : 0u);
    if (row.size() < minCols) continue;
    SkillData skill;
    try {
      skill.skillId = static_cast<uint32_t>(std::stoul(row[0]));
      skill.skillKey = row[1];
      skill.skillName = row[2];
      skill.type = static_cast<SkillType>(std::stoul(row[3]));
      skill.target = static_cast<TargetType>(std::stoul(row[4]));
      skill.element = static_cast<Element>(std::stoul(row[5]));
      skill.scalingStat = static_cast<ScalingStat>(std::stoul(row[6]));
      skill.strScaling = static_cast<uint8_t>(std::stoul(row[7]));
      skill.dexScaling = static_cast<uint8_t>(std::stoul(row[8]));
      skill.vitScaling = static_cast<uint8_t>(std::stoul(row[9]));
      skill.intScaling = static_cast<uint8_t>(std::stoul(row[10]));
      skill.lckScaling = static_cast<uint8_t>(std::stoul(row[11]));
      skill.powerCoef = static_cast<uint16_t>(std::stoul(row[12]));
      skill.secondaryCoef = static_cast<uint16_t>(std::stoul(row[13]));
      skill.resourceType = parseResourceType(row[14]);
      skill.resourceCost = static_cast<uint16_t>(std::stoul(row[15]));
      skill.resourceCostPercent = static_cast<uint8_t>(std::stoul(row[16]));
      skill.cooldownMs = static_cast<uint32_t>(std::stoul(row[17]));
      skill.castTimeMs = static_cast<uint32_t>(std::stoul(row[18]));
      skill.durationMs = static_cast<uint32_t>(std::stoul(row[19]));
      skill.rangeMin = static_cast<uint16_t>(std::stoul(row[20]));
      skill.rangeMax = static_cast<uint16_t>(std::stoul(row[21]));
      skill.areaRadius = static_cast<uint16_t>(std::stoul(row[22]));
      skill.canCrit = (std::stoi(row[23]) != 0);
      skill.ignoresDefense = (std::stoi(row[24]) != 0);
      skill.requiresTarget = (std::stoi(row[25]) != 0);
      skill.effects = parseEffectsFromJson(row[26]);
      skill.iconPath = row[27];
      if (hasCastAnimCol == 1) {
        skill.castAnimPath = row[28];
        skill.vfxKey = row[29];
        skill.sfxKey = row[30];
        skill.vfxPath = row[31];
        skill.hitVfxPath = row[32];
      } else {
        skill.castAnimPath.clear();
        skill.vfxKey = row[28];
        skill.sfxKey = row[29];
        skill.vfxPath = row[30];
        skill.hitVfxPath = row[31];
      }
      if (hasDamageTypeCol == 1 && !row.empty()) {
        skill.damageType = parseDamageType(row.back());
      } else if (skill.element != Element::PHYSICAL || skill.scalingStat == ScalingStat::MAG_ATK) {
        skill.damageType = DamageType::MAGIC;
      } else {
        skill.damageType = DamageType::PHYSICAL;
      }
    } catch (...) {
      continue;
    }
    npcSkillById_[skill.skillId] = std::move(skill);
  }
  // E6a: com add_npc_skills_projectile.sql, as skills de mob também têm velocidade, atravessa e VFX do projétil.
  const bool npcTravel = !db_->executeQuery("SHOW COLUMNS FROM npc_skills LIKE 'travel_speed'").empty();
  loadAimColumns(*db_, "npc_skills", "npc_skill_id", npcTravel, npcSkillById_);
  loadFeelColumns(*db_, "npc_skills", "npc_skill_id", npcSkillById_);
  loadNpcGuardFlags(*db_, npcSkillById_);
  loadPoiseColumns(*db_, "npc_skills", "npc_skill_id", npcSkillById_);
  Core::Logger::getInstance().info("[SkillService] {} npc_skills carregadas", npcSkillById_.size());
  return true;
}

SkillEffect SkillService::parseEffectFromJson(const nlohmann::json& json) {
  SkillEffect effect;
  if (!json.is_object()) return effect;

  std::string typeStr;
  if (json.contains("type") && json["type"].is_string()) {
    typeStr = json["type"].get<std::string>();
  } else if (json.contains("effect_type") && json["effect_type"].is_string()) {
    typeStr = json["effect_type"].get<std::string>();
  }
  if (!tryParseImplementedEffectType(typeStr, effect.effectType)) {
    // Tipos desconhecidos nunca viram DAMAGE. parseEffectsFromJson ignora o efeito.
    effect.effectType = EffectType::DAMAGE;
    effect.chancePercent = 0;
  }

  if (json.contains("target_stat") && json["target_stat"].is_string()) {
    effect.targetStat = json["target_stat"].get<std::string>();
  }
  effect.valueFlat = jsonIntField(json, "value_flat", jsonIntField(json, "value", 0));
  effect.valuePercent = static_cast<int16_t>(jsonIntField(json, "value_percent", 0));
  effect.durationMs = static_cast<uint32_t>(std::max(0, jsonIntField(json, "duration_ms", 0)));
  effect.tickIntervalMs = static_cast<uint32_t>(std::max(0, jsonIntField(json, "tick_interval_ms", 1000)));
  effect.chancePercent = static_cast<uint8_t>(std::clamp(jsonIntField(json, "chance_percent", 100), 0, 100));
  effect.resistPenetration =
      static_cast<uint8_t>(std::clamp(jsonIntField(json, "resist_penetration", 0), 0, 100));
  if (json.contains("target_override")) {
    if (json["target_override"].is_number_integer()) {
      effect.targetOverride =
          static_cast<uint8_t>(std::clamp(json["target_override"].get<int>(), 0, 6));
    } else if (json["target_override"].is_string()) {
      std::string target = json["target_override"].get<std::string>();
      std::transform(target.begin(), target.end(), target.begin(),
                     [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
      if (target == "SELF") effect.targetOverride = static_cast<uint8_t>(TargetType::SELF);
      else if (target == "ENEMY") effect.targetOverride = static_cast<uint8_t>(TargetType::ENEMY);
      else if (target == "ALLY") effect.targetOverride = static_cast<uint8_t>(TargetType::ALLY);
      else if (target == "AREA") effect.targetOverride = static_cast<uint8_t>(TargetType::AREA);
      else if (target == "PARTY") effect.targetOverride = static_cast<uint8_t>(TargetType::PARTY);
      else if (target == "AREA_ALLY") {
        effect.targetOverride = static_cast<uint8_t>(TargetType::AREA_ALLY);
      }
    }
  }
  if (json.contains("include_caster") && json["include_caster"].is_boolean()) {
    effect.includeCaster = json["include_caster"].get<bool>() ? 1 : 0;
  }
  // R1: crescimento por rank do efeito (% por rank, aceita decimal; ausente = herda).
  if (json.contains("rank_growth") && json["rank_growth"].is_number()) {
    effect.rankGrowthTenths = static_cast<int16_t>(
        std::clamp(std::lround(json["rank_growth"].get<double>() * 10.0), 0L, 10000L));
  }
  if (json.contains("conditions_json") && json["conditions_json"].is_object()) {
    effect.conditions = json["conditions_json"];
  }
  return effect;
}

std::vector<SkillEffect> SkillService::parseEffectsFromJson(const std::string& jsonStr) {
  std::vector<SkillEffect> effects;
  if (jsonStr.empty() || jsonStr == "null") return effects;

  nlohmann::json parsed = nlohmann::json::parse(jsonStr, nullptr, false);
  if (parsed.is_discarded()) return effects;
  if (parsed.is_object()) {
    nlohmann::json arr = nlohmann::json::array();
    arr.push_back(parsed);
    parsed = std::move(arr);
  }
  if (!parsed.is_array()) return effects;

  uint8_t order = 1;
  for (const auto& item : parsed) {
    std::string typeStr;
    if (item.is_object()) {
      if (item.contains("type") && item["type"].is_string()) {
        typeStr = item["type"].get<std::string>();
      } else if (item.contains("effect_type") && item["effect_type"].is_string()) {
        typeStr = item["effect_type"].get<std::string>();
      }
    }
    EffectType parsedType = EffectType::DAMAGE;
    if (!tryParseImplementedEffectType(typeStr, parsedType)) {
      Core::Logger::getInstance().warn(
          "[SkillService] efeito ignorado (tipo não implementado): '{}'", typeStr);
      continue;
    }
    SkillEffect effect = parseEffectFromJson(item);
    effect.effectType = parsedType;
    effect.effectOrder = order++;
    effects.push_back(std::move(effect));
  }
  return effects;
}

SkillService::ValidationResult SkillService::validateSkillUse(
    const CharacterState& source, const SkillUseRequest& request) {
  ValidationResult result;
  const SkillData* skill = getSkillData(request.skillId);
  if (!skill) {
    result.errorCode = "SKILL_NOT_FOUND";
    result.errorMessage = "Skill não encontrada";
    return result;
  }

  if (!source.canUseSkill()) {
    result.errorCode = "CANNOT_CAST";
    result.errorMessage = "Personagem não pode usar skills";
    return result;
  }

  if (isSkillOnCooldown(source.playerId, request.skillId)) {
    result.errorCode = "ON_COOLDOWN";
    result.errorMessage = "Skill em cooldown";
    return result;
  }

  const uint8_t rank = request.skillRank < 1 ? 1 : request.skillRank;
  const uint16_t effectiveCost = skill->getEffectiveResourceCost(rank);
  if (skill->resourceType == ResourceType::MANA &&
      source.baseStats.currentMana < static_cast<int32_t>(effectiveCost)) {
    result.errorCode = "NO_MANA";
    result.errorMessage = "Mana insuficiente";
    return result;
  }

  result.isValid = true;
  return result;
}

uint64_t SkillService::applyBuff(uint64_t targetPlayerId, uint64_t sourcePlayerId, uint32_t skillId,
                                 const SkillEffect& effect, const CharacterState& /*sourceState*/) {
  if (!db_ || !db_->isConnected() || targetPlayerId == 0) return 0;

  const SkillData* skill = getSkillData(skillId);
  if (!skill) return 0;

  const BuffType buffType = effectToBuffType(effect.effectType);
  // Sem rank no applyBuff legado: usa duration base da skill (cast path usa helpers efetivos).
  uint32_t durationMs = effect.durationMs > 0 ? effect.durationMs : skill->durationMs;
  if (durationMs == 0) durationMs = 5000;

  nlohmann::json snapshot;
  snapshot["target_stat"] = effect.targetStat;
  snapshot["value_flat"] = effect.valueFlat;
  snapshot["value_percent"] = effect.valuePercent;
  snapshot["effect_type"] = effectTypeToString(effect.effectType);
  const std::string snapshotStr = snapshot.dump();

  const int32_t valueSnapshot = effect.valueFlat != 0 ? effect.valueFlat : effect.valuePercent;
  const std::string buffTypeStr = buffTypeToDbString(buffType);
  const std::string tid = std::to_string(targetPlayerId);
  const std::string sid = std::to_string(sourcePlayerId);
  const std::string skillIdStr = std::to_string(skillId);
  const std::string durUsStr = std::to_string(static_cast<uint64_t>(durationMs) * 1000ULL);
  const std::string targetStatKey = effect.targetStat.empty() ? std::string("_default") : effect.targetStat;

  auto existing = db_->executePreparedQuery(
      "SELECT buff_id, current_stacks FROM active_buffs "
      "WHERE target_player_id = ? AND skill_id = ? AND buff_type = ? AND expires_at > NOW(3) "
      "AND COALESCE(JSON_UNQUOTE(JSON_EXTRACT(snapshot_json, '$.target_stat')), '_default') = ? "
      "ORDER BY buff_id DESC LIMIT 1",
      {tid, skillIdStr, buffTypeStr, targetStatKey});

  if (!existing.empty() && existing[0].size() >= 2) {
    const uint64_t existingId = std::stoull(existing[0][0]);
    uint8_t stacks = static_cast<uint8_t>(std::stoul(existing[0][1]));
    if (skill->isStackable && stacks < skill->maxStacks) {
      stacks = static_cast<uint8_t>(std::min<int>(stacks + 1, skill->maxStacks));
    }
    db_->executePreparedInsert(
        "UPDATE active_buffs SET current_stacks = ?, value_snapshot = ?, snapshot_json = ?, "
        "expires_at = DATE_ADD(NOW(3), INTERVAL ? MICROSECOND), started_at = NOW(3) "
        "WHERE buff_id = ?",
        {std::to_string(stacks), std::to_string(valueSnapshot), snapshotStr, durUsStr,
         std::to_string(existingId)});
    Core::Logger::getInstance().info(
        "[SkillService] buff refresh skill={} target={} stat={} buff_id={} stacks={}", skillId,
        targetPlayerId, effect.targetStat, existingId, static_cast<int>(stacks));
    return existingId;
  }

  // Rodada 28 (L2): id do PRÓPRIO insert (o global podia ser de outra thread; removeBuff
  // apagaria o buff errado).
  uint64_t newId = 0;
  if (!db_->executePreparedInsert(
          "INSERT INTO active_buffs (target_player_id, source_player_id, skill_id, buff_type, "
          "current_stacks, value_snapshot, expires_at, snapshot_json) VALUES "
          "(?, ?, ?, ?, 1, ?, DATE_ADD(NOW(3), INTERVAL ? MICROSECOND), ?)",
          {tid, sid, skillIdStr, buffTypeStr, std::to_string(valueSnapshot), durUsStr,
           snapshotStr},
          newId)) {
    return 0;
  }
  Core::Logger::getInstance().info(
      "[SkillService] buff apply skill={} target={} stat={} buff_id={} type={} dur={}ms", skillId,
      targetPlayerId, effect.targetStat, newId, buffTypeStr, durationMs);
  return newId;
}

void SkillService::removeBuff(uint64_t playerId, uint64_t buffId) {
  if (!db_ || !db_->isConnected() || buffId == 0) return;
  db_->executePreparedInsert("DELETE FROM active_buffs WHERE buff_id = ? AND target_player_id = ?",
                             {std::to_string(buffId), std::to_string(playerId)});
}

void SkillService::removeBuffsBySkill(uint64_t playerId, uint32_t skillId) {
  if (!db_ || !db_->isConnected()) return;
  db_->executePreparedInsert("DELETE FROM active_buffs WHERE target_player_id = ? AND skill_id = ?",
                             {std::to_string(playerId), std::to_string(skillId)});
}

std::vector<SkillService::BuffExpirationEntry> SkillService::processBuffExpirations() {
  std::vector<BuffExpirationEntry> expired;
  if (!db_ || !db_->isConnected()) return expired;

  auto rows = db_->executePreparedQuery(
      "SELECT buff_id, target_player_id, skill_id, buff_type FROM active_buffs "
      "WHERE expires_at <= NOW(3) AND is_permanent = 0",
      {});

  for (const auto& row : rows) {
    if (row.size() < 4) continue;
    BuffExpirationEntry entry;
    try {
      entry.buffId = std::stoull(row[0]);
      entry.targetPlayerId = std::stoull(row[1]);
      entry.skillId = static_cast<uint32_t>(std::stoul(row[2]));
      entry.buffType = static_cast<uint8_t>(parseBuffTypeFromDb(row[3]));
    } catch (...) {
      continue;
    }
    expired.push_back(entry);
  }

  if (!expired.empty()) {
    db_->executePreparedInsert(
        "DELETE FROM active_buffs WHERE expires_at <= NOW(3) AND is_permanent = 0", {});
    Core::Logger::getInstance().info("[SkillService] {} buff(s) expirados removidos",
                                     expired.size());
  }
  return expired;
}

}  // namespace Combat
}  // namespace Umbra
