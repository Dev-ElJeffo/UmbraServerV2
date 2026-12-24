#include "zone/NpcManager.hpp"
#include "core/Logger.hpp"
#include "core/Timer.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <initializer_list>
#include <cmath>
#include <ctime>

namespace Umbra {
namespace Zone {

namespace {
constexpr size_t kMinRowFields = 64;

std::chrono::system_clock::time_point respawnTimeFromUnix(uint64_t unixTs) {
  if (unixTs == 0) {
    return std::chrono::system_clock::now();
  }
  return std::chrono::system_clock::from_time_t(static_cast<std::time_t>(unixTs));
}

float parseFloatOr(const std::string& s, float fallback) {
  if (s.empty()) return fallback;
  try {
    return std::stof(s);
  } catch (...) {
    return fallback;
  }
}

bool parseOptionalFloat(const std::string& s, float& out) {
  if (s.empty()) return false;
  try {
    out = std::stof(s);
    return true;
  } catch (...) {
    return false;
  }
}
}  // namespace

namespace {
std::string buildNpcInstanceSelectSql(Database::MySQLConnector& db) {
  static const char* kBase =
      "SELECT ni.npc_instance_id, ni.npc_template_id, ni.zone_id, ni.pos_x, ni.pos_y, ni.pos_z, ni.yaw, "
      "ni.current_health, ni.current_mana, ni.is_dead, "
      "COALESCE(UNIX_TIMESTAMP(ni.respawn_at), 0) AS respawn_at_unix, "
      "nt.npc_name, nt.level, nt.max_health, nt.max_mana, "
      "nt.physical_attack, nt.magic_attack, nt.physical_defense, nt.magic_defense, "
      "nt.accuracy, nt.dodge, nt.critical, nt.critical_resistance, "
      "nt.double_attack_rate, nt.double_attack_resistance, "
      "nt.skeletal_mesh_path, nt.anim_blueprint_path, "
      "COALESCE(nt.mesh_scale, 1.0) AS mesh_scale, "
      "nt.is_attackable, nt.interaction_radius, nt.has_vendor, nt.has_quest_dialog, "
      "COALESCE(nv.vendor_id, 0) AS vendor_id, "
      "COALESCE(nt.respawn_seconds, 30) AS respawn_seconds, "
      "COALESCE(nt.aggro_radius, 0) AS tpl_aggro, "
      "COALESCE(nt.leash_radius, 0) AS tpl_leash, "
      "COALESCE(nt.attack_range, 150) AS tpl_attack_range, "
      "COALESCE(nt.attack_cooldown_ms, 1500) AS tpl_attack_cd, "
      "COALESCE(nt.move_speed, 200) AS tpl_move_speed, "
      "COALESCE(nt.roam_radius, 0) AS tpl_roam, "
      "COALESCE(nt.is_hostile, 1) AS is_hostile, "
      "ni.home_x, ni.home_y, ni.home_z, "
      "ni.roam_radius AS inst_roam, ni.aggro_radius AS inst_aggro, "
      "ni.leash_radius AS inst_leash, ni.move_speed AS inst_move_speed, "
      "nt.right_hand_mesh_path, nt.left_hand_mesh_path, "
      "COALESCE(nt.right_hand_rel_x, 0), COALESCE(nt.right_hand_rel_y, 0), COALESCE(nt.right_hand_rel_z, 0), "
      "COALESCE(nt.right_hand_rel_pitch, 0), COALESCE(nt.right_hand_rel_yaw, 0), COALESCE(nt.right_hand_rel_roll, 0), "
      "COALESCE(nt.right_hand_rel_scale, 1), "
      "COALESCE(nt.left_hand_rel_x, 0), COALESCE(nt.left_hand_rel_y, 0), COALESCE(nt.left_hand_rel_z, 0), "
      "COALESCE(nt.left_hand_rel_pitch, 0), COALESCE(nt.left_hand_rel_yaw, 0), COALESCE(nt.left_hand_rel_roll, 0), "
      "COALESCE(nt.left_hand_rel_scale, 1), "
      "nt.anim_states_json, "
      "COALESCE(nt.collision_radius, 45) AS collision_radius, "
      "COALESCE(nt.nameplate_radius, 2000) AS nameplate_radius "
      "FROM npc_instances ni "
      "JOIN npc_templates nt ON nt.npc_template_id = ni.npc_template_id "
      "LEFT JOIN npc_vendors nv ON nv.npc_template_id = nt.npc_template_id ";

  static int hasStopChase = -1;
  if (hasStopChase < 0) {
    hasStopChase =
        !db.executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'combat_stop_range'").empty() ? 1 : 0;
  }
  static int hasKiteSpeed = -1;
  if (hasKiteSpeed < 0) {
    hasKiteSpeed =
        !db.executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'kite_speed_mult'").empty() ? 1 : 0;
  }
  static int hasBasicVfx = -1;
  if (hasBasicVfx < 0) {
    hasBasicVfx =
        !db.executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'basic_vfx_path'").empty() ? 1 : 0;
  }
  static int hasDamageType = -1;
  if (hasDamageType < 0) {
    hasDamageType =
        !db.executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'damage_type'").empty() ? 1 : 0;
  }
  std::string sql = kBase;
  // Colunas opcionais entram no SELECT (antes do FROM), nunca após o JOIN.
  std::string optionalSelect;
  if (hasStopChase == 1) {
    optionalSelect +=
        ", COALESCE(nt.combat_stop_range, 0) AS tpl_combat_stop, "
        "COALESCE(nt.chase_speed_mult, 1.5) AS tpl_chase_mult, "
        "ni.combat_stop_range AS inst_combat_stop, "
        "ni.chase_speed_mult AS inst_chase_mult ";
  }
  if (hasKiteSpeed == 1) {
    optionalSelect +=
        ", COALESCE(nt.kite_speed_mult, 1.0) AS tpl_kite_mult, "
        "ni.kite_speed_mult AS inst_kite_mult ";
  }
  if (hasDamageType == 1) {
    optionalSelect +=
        ", COALESCE(nt.damage_type, 'PHYSICAL') AS damage_type, "
        "COALESCE(nt.basic_power_coef, 100) AS basic_power_coef ";
  }
  if (hasBasicVfx == 1) {
    optionalSelect +=
        ", COALESCE(nt.basic_vfx_path, '') AS basic_vfx_path, "
        "COALESCE(nt.basic_hit_vfx_path, '') AS basic_hit_vfx_path ";
  }
  if (!optionalSelect.empty()) {
    const std::string marker = "AS nameplate_radius ";
    const auto pos = sql.find(marker);
    if (pos != std::string::npos) {
      sql.insert(pos + marker.size(), optionalSelect);
    }
  }
  return sql;
}
}  // namespace

const char* NpcManager::kInstanceSelectSql =
    "SELECT ni.npc_instance_id FROM npc_instances ni ";  // legado; queries usam buildNpcInstanceSelectSql

bool NpcManager::hasInstanceColumns() const {
  // Etapa 4 (create_instances.sql). Cache estático: aplicar o SQL exige reiniciar a zone.
  static int hasCols = -1;
  if (hasCols < 0) {
    if (!db_ || !db_->isConnected()) return false;
    hasCols = !db_->executeQuery("SHOW COLUMNS FROM npc_instances LIKE 'instance_template_id'").empty() ? 1 : 0;
  }
  return hasCols == 1;
}

std::string NpcManager::zoneWhereClause() const {
  // NPCs de molde de instância (instance_template_id) não sobem no mundo aberto.
  if (hasInstanceColumns()) {
    return "WHERE (ni.zone_id = ? OR ni.zone_id = 0) AND ni.instance_template_id IS NULL ";
  }
  return "WHERE (ni.zone_id = ? OR ni.zone_id = 0) ";
}

void NpcManager::applyInstanceColumnsLocked() {
  // Arena (etapa C): Mestre da Arena (add_npc_arena_master.sql). Query própria: o SELECT posicional não muda.
  if (db_ && db_->isConnected()) {
    for (auto& inst : instances_) inst.isArenaMaster = false;
    if (!db_->executeQuery("SHOW COLUMNS FROM npc_instances LIKE 'is_arena_master'").empty()) {
      auto masters = db_->executePreparedQuery(
          "SELECT npc_instance_id FROM npc_instances WHERE is_arena_master = 1 AND (zone_id = ? OR zone_id = 0)",
          {std::to_string(zoneId_)});
      for (const auto& row : masters) {
        if (row.empty()) continue;
        try {
          auto it = indexById_.find(static_cast<uint32_t>(std::stoul(row[0])));
          if (it != indexById_.end() && instances_[it->second].instanceId == 0) {
            instances_[it->second].isArenaMaster = true;
          }
        } catch (...) {
        }
      }
    }
  }
  // E5: grupo do pack (mundo aberto; os clones de instância trazem o do molde).
  {
    const auto packs = loadPackGroups(false);
    for (auto& inst : instances_) {
      if (inst.instanceId != 0) continue;
      const auto it = packs.find(inst.npcInstanceId);
      inst.packGroup = it != packs.end() ? it->second : std::string();
    }
  }
  if (!hasInstanceColumns()) return;
  for (auto& inst : instances_) {
    if (inst.instanceId == 0) inst.portalInstanceTemplateId = 0;
  }
  auto rows = db_->executePreparedQuery(
      "SELECT npc_instance_id, portal_instance_template_id FROM npc_instances "
      "WHERE portal_instance_template_id IS NOT NULL AND portal_instance_template_id > 0 "
      "AND instance_template_id IS NULL AND (zone_id = ? OR zone_id = 0)",
      {std::to_string(zoneId_)});
  for (const auto& row : rows) {
    if (row.size() < 2) continue;
    try {
      const uint32_t id = static_cast<uint32_t>(std::stoul(row[0]));
      const uint32_t tpl = static_cast<uint32_t>(std::stoul(row[1]));
      auto it = indexById_.find(id);
      if (it != indexById_.end()) instances_[it->second].portalInstanceTemplateId = tpl;
    } catch (...) {
    }
  }
}

size_t NpcManager::reloadInstanceMoldes() {
  if (!db_ || !db_->isConnected() || !hasInstanceColumns()) return 0;
  const std::string zoneStr = std::to_string(zoneId_);
  auto idRows = db_->executePreparedQuery(
      "SELECT npc_instance_id, instance_template_id FROM npc_instances "
      "WHERE instance_template_id IS NOT NULL AND (zone_id = ? OR zone_id = 0)",
      {zoneStr});
  std::unordered_map<uint32_t, uint32_t> templateByNpc;
  for (const auto& row : idRows) {
    if (row.size() < 2) continue;
    try {
      templateByNpc[static_cast<uint32_t>(std::stoul(row[0]))] = static_cast<uint32_t>(std::stoul(row[1]));
    } catch (...) {
    }
  }
  // Etapa 5: papel na dungeon (query própria; coluna opcional).
  std::unordered_map<uint32_t, uint8_t> roleByNpc;
  static int hasRoleCol = -1;
  if (hasRoleCol < 0) {
    hasRoleCol = !db_->executeQuery("SHOW COLUMNS FROM npc_instances LIKE 'dungeon_role'").empty() ? 1 : 0;
  }
  if (hasRoleCol == 1) {
    auto roleRows = db_->executePreparedQuery(
        "SELECT npc_instance_id, COALESCE(dungeon_role, '') FROM npc_instances "
        "WHERE instance_template_id IS NOT NULL AND (zone_id = ? OR zone_id = 0)",
        {zoneStr});
    for (const auto& row : roleRows) {
      if (row.size() < 2) continue;
      try {
        const uint32_t id = static_cast<uint32_t>(std::stoul(row[0]));
        uint8_t role = 0;
        if (row[1] == "trash") role = 1;
        else if (row[1] == "boss") role = 2;
        else if (row[1] == "final_boss") role = 3;
        roleByNpc[id] = role;
      } catch (...) {
      }
    }
  }
  // E5: cérebro por template e grupo do pack (queries próprias; colunas opcionais).
  refreshAiBrainMap();
  const auto packByNpc = loadPackGroups(true);
  auto rows = db_->executePreparedQuery(
      buildNpcInstanceSelectSql(*db_) +
          "WHERE ni.instance_template_id IS NOT NULL AND (ni.zone_id = ? OR ni.zone_id = 0) ",
      {zoneStr});

  // Monta fora de instances_ (a lista viva é lida pelo combat worker sem lock).
  std::unordered_map<uint32_t, std::vector<NpcRuntimeInstance>> loaded;
  size_t total = 0;
  for (const auto& row : rows) {
    NpcRuntimeInstance molde;
    if (!buildInstanceFromRow(row, molde)) continue;
    auto tplIt = templateByNpc.find(molde.npcInstanceId);
    if (tplIt == templateByNpc.end() || tplIt->second == 0) continue;
    molde.isDead = false;
    molde.respawnAt = {};
    molde.currentHealth = molde.maxHealth;
    molde.currentMana = molde.maxMana;
    molde.portalInstanceTemplateId = 0;
    molde.isArenaMaster = false;
    auto roleIt = roleByNpc.find(molde.npcInstanceId);
    molde.dungeonRole = roleIt != roleByNpc.end() ? roleIt->second : 0;
    const auto packIt = packByNpc.find(molde.npcInstanceId);
    molde.packGroup = packIt != packByNpc.end() ? packIt->second : std::string();
    applyAiProfile(molde);  // E5: o padrão do perfil depende do papel (chefe não recua)
    loaded[tplIt->second].push_back(std::move(molde));
    ++total;
  }
  {
    std::lock_guard<std::mutex> lock(mu_);
    moldesByTemplate_ = std::move(loaded);
  }
  Core::Logger::getInstance().info("[NpcManager] moldes de instância: {} NPC(s) em {} molde(s) (zone_id={})",
                                   total, moldesByTemplate_.size(), zoneId_);
  return total;
}

bool NpcManager::loadTemplatePrototypeLocked(uint32_t npcTemplateId, NpcRuntimeInstance& out) {
  auto cached = templatePrototypes_.find(npcTemplateId);
  if (cached != templatePrototypes_.end()) {
    out = cached->second;
    return true;
  }
  if (!db_ || !db_->isConnected()) return false;
  // Mesmo SELECT posicional, mas a partir do template: colunas da instância viram constantes/NULL
  // (LEFT JOIN que nunca casa). Assim o índice de todas as colunas continua igual.
  std::string sql = buildNpcInstanceSelectSql(*db_);
  const std::string instPrefix =
      "SELECT ni.npc_instance_id, ni.npc_template_id, ni.zone_id, ni.pos_x, ni.pos_y, ni.pos_z, ni.yaw, "
      "ni.current_health, ni.current_mana, ni.is_dead, "
      "COALESCE(UNIX_TIMESTAMP(ni.respawn_at), 0) AS respawn_at_unix, ";
  const std::string tplPrefix =
      "SELECT 0, nt.npc_template_id, 0, 0, 0, 0, 0, nt.max_health, nt.max_mana, 0, 0 AS respawn_at_unix, ";
  const std::string instFrom =
      "FROM npc_instances ni JOIN npc_templates nt ON nt.npc_template_id = ni.npc_template_id ";
  const std::string tplFrom = "FROM npc_templates nt LEFT JOIN npc_instances ni ON 1 = 0 ";
  const auto p1 = sql.find(instPrefix);
  const auto p2 = sql.find(instFrom);
  if (p1 != 0 || p2 == std::string::npos) {
    Core::Logger::getInstance().error("[NpcManager] protótipo de template: SELECT base mudou (tpl {})", npcTemplateId);
    return false;
  }
  sql.replace(p2, instFrom.size(), tplFrom);
  sql.replace(0, instPrefix.size(), tplPrefix);
  auto rows = db_->executePreparedQuery(sql + "WHERE nt.npc_template_id = ? LIMIT 1", {std::to_string(npcTemplateId)});
  if (rows.empty()) return false;
  NpcRuntimeInstance proto;
  if (!buildInstanceFromRow(rows[0], proto) || proto.templateId != npcTemplateId || proto.maxHealth <= 0) {
    Core::Logger::getInstance().warn("[NpcManager] protótipo do template {} inválido", npcTemplateId);
    return false;
  }
  templatePrototypes_[npcTemplateId] = proto;
  out = std::move(proto);
  return true;
}

std::vector<uint32_t> NpcManager::spawnTemplateClones(uint32_t npcTemplateId, uint32_t layer, float x, float y,
                                                      float z, uint32_t count, float radius, uint32_t ownerNpcId,
                                                      uint32_t aggroPlayerId) {
  std::vector<uint32_t> ids;
  if (count == 0 || npcTemplateId == 0) return ids;
  std::lock_guard<std::mutex> lock(mu_);
  NpcRuntimeInstance proto;
  if (!loadTemplatePrototypeLocked(npcTemplateId, proto)) return ids;
  radius = std::clamp(radius, 50.f, 3000.f);
  count = std::min<uint32_t>(count, 20);
  for (uint32_t i = 0; i < count; ++i) {
    NpcRuntimeInstance c = proto;
    do {
      c.npcInstanceId = nextCloneId_++;
      if (nextCloneId_ < kCloneIdBase) nextCloneId_ = kCloneIdBase;
    } while (indexById_.count(c.npcInstanceId) > 0);
    const float ang = 6.2831853f * static_cast<float>(i) / static_cast<float>(count);
    c.instanceId = layer;
    c.portalInstanceTemplateId = 0;
    c.isArenaMaster = false;
    c.dungeonRole = 4;  // add: não conta na dungeon
    applyAiProfile(c);   // E5: perfil padrão do add
    c.bossOwnerNpcId = ownerNpcId;
    c.x = c.homeX = x + std::cos(ang) * radius;
    c.y = c.homeY = y + std::sin(ang) * radius;
    c.z = c.homeZ = z;
    c.isDead = false;
    c.respawnAt = {};
    c.currentHealth = c.maxHealth;
    c.currentMana = c.maxMana;
    resetAiState(c);
    if (aggroPlayerId > 0 && c.isHostile) {
      c.targetPlayerId = aggroPlayerId;
      c.aiState = NpcAiState::Chase;  // já chega lutando
    }
    c.lastBroadcastX = c.x;
    c.lastBroadcastY = c.y;
    c.lastBroadcastYaw = c.yaw;
    ids.push_back(c.npcInstanceId);
    indexById_[c.npcInstanceId] = instances_.size();
    instances_.push_back(std::move(c));
  }
  return ids;
}

std::vector<uint32_t> NpcManager::removeBossAdds(uint32_t ownerNpcId) {
  std::vector<uint32_t> removed;
  if (ownerNpcId == 0) return removed;
  std::lock_guard<std::mutex> lock(mu_);
  auto newEnd = std::remove_if(instances_.begin(), instances_.end(), [&](const NpcRuntimeInstance& inst) {
    if (inst.bossOwnerNpcId != ownerNpcId) return false;
    removed.push_back(inst.npcInstanceId);
    return true;
  });
  if (removed.empty()) return removed;
  instances_.erase(newEnd, instances_.end());
  indexById_.clear();
  for (size_t i = 0; i < instances_.size(); ++i) indexById_[instances_[i].npcInstanceId] = i;
  return removed;
}

size_t NpcManager::moldeNpcCount(uint32_t instanceTemplateId) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = moldesByTemplate_.find(instanceTemplateId);
  return it == moldesByTemplate_.end() ? 0 : it->second.size();
}

NpcManager::MoldeRoleCounts NpcManager::moldeRoleCounts(uint32_t instanceTemplateId) const {
  MoldeRoleCounts c;
  std::lock_guard<std::mutex> lock(mu_);
  auto it = moldesByTemplate_.find(instanceTemplateId);
  if (it == moldesByTemplate_.end()) return c;
  for (const auto& m : it->second) {
    if (!m.isAttackable) continue;
    ++c.enemies;
    if (m.dungeonRole >= 2) ++c.bosses;
    if (m.dungeonRole == 3) ++c.finalBosses;
  }
  return c;
}

std::vector<uint32_t> NpcManager::spawnInstanceClones(uint32_t instanceTemplateId, uint32_t instanceId,
                                                      float originX, float originY, float originZ, float hpMult,
                                                      float damageMult) {
  hpMult = std::clamp(hpMult, 0.1f, 100.f);
  damageMult = std::clamp(damageMult, 0.1f, 100.f);
  std::vector<uint32_t> ids;
  if (instanceId == 0) return ids;
  std::lock_guard<std::mutex> lock(mu_);
  auto it = moldesByTemplate_.find(instanceTemplateId);
  if (it == moldesByTemplate_.end()) return ids;
  for (const auto& molde : it->second) {
    NpcRuntimeInstance c = molde;
    do {
      c.npcInstanceId = nextCloneId_++;
      if (nextCloneId_ < kCloneIdBase) nextCloneId_ = kCloneIdBase;  // volta da faixa
    } while (indexById_.count(c.npcInstanceId) > 0);
    c.instanceId = instanceId;
    c.portalInstanceTemplateId = 0;
    c.isArenaMaster = false;
    // Posição do molde é LOCAL do level; a cópia soma a origem dela.
    c.homeX = molde.homeX + originX;
    c.homeY = molde.homeY + originY;
    c.homeZ = molde.homeZ + originZ;
    c.x = c.homeX;
    c.y = c.homeY;
    c.z = c.homeZ;
    c.isDead = false;
    c.respawnAt = {};
    // Dificuldade (etapa 5): vida e ataques da cópia.
    c.maxHealth = std::max<int32_t>(1, static_cast<int32_t>(std::lround(static_cast<double>(c.maxHealth) * hpMult)));
    c.physicalAttack = static_cast<int32_t>(std::lround(static_cast<double>(c.physicalAttack) * damageMult));
    c.magicAttack = static_cast<int32_t>(std::lround(static_cast<double>(c.magicAttack) * damageMult));
    c.currentHealth = c.maxHealth;
    c.currentMana = c.maxMana;
    resetAiState(c);
    c.lastBroadcastX = c.x;
    c.lastBroadcastY = c.y;
    c.lastBroadcastYaw = c.yaw;
    ids.push_back(c.npcInstanceId);
    indexById_[c.npcInstanceId] = instances_.size();
    instances_.push_back(std::move(c));
  }
  return ids;
}

std::vector<uint32_t> NpcManager::removeInstanceClones(uint32_t instanceId) {
  std::vector<uint32_t> removed;
  if (instanceId == 0) return removed;
  std::lock_guard<std::mutex> lock(mu_);
  auto newEnd = std::remove_if(instances_.begin(), instances_.end(), [&](const NpcRuntimeInstance& inst) {
    if (inst.instanceId != instanceId) return false;
    removed.push_back(inst.npcInstanceId);
    return true;
  });
  if (removed.empty()) return removed;
  instances_.erase(newEnd, instances_.end());
  indexById_.clear();
  for (size_t i = 0; i < instances_.size(); ++i) {
    indexById_[instances_[i].npcInstanceId] = i;
  }
  return removed;
}

uint32_t NpcManager::layerOf(uint32_t npcInstanceId) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  return it == indexById_.end() ? 0 : instances_[it->second].instanceId;
}

bool NpcManager::getPortalInfo(uint32_t npcInstanceId, PortalInfo& out) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  if (it == indexById_.end()) return false;
  const NpcRuntimeInstance& inst = instances_[it->second];
  if (inst.portalInstanceTemplateId == 0) return false;
  out.instanceTemplateId = inst.portalInstanceTemplateId;
  out.layer = inst.instanceId;
  out.x = inst.x;
  out.y = inst.y;
  out.z = inst.z;
  out.interactionRadius = inst.interactionRadius;
  return true;
}

bool NpcManager::getArenaMasterInfo(uint32_t npcInstanceId, PortalInfo& out) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  if (it == indexById_.end()) return false;
  const NpcRuntimeInstance& inst = instances_[it->second];
  if (!inst.isArenaMaster || inst.instanceId != 0) return false;
  out.instanceTemplateId = 0;
  out.layer = 0;
  out.x = inst.x;
  out.y = inst.y;
  out.z = inst.z;
  out.interactionRadius = inst.interactionRadius;
  return true;
}

NpcManager::NpcManager(std::shared_ptr<Database::MySQLConnector> db, uint32_t zoneId)
    : db_(std::move(db)), zoneId_(zoneId) {}

void NpcManager::resetAiState(NpcRuntimeInstance& inst) {
  inst.aiState = NpcAiState::Idle;
  inst.targetPlayerId = 0;
  inst.hasWanderDest = false;
  inst.nextWanderAt = {};
  inst.lastAttackAt = {};
  inst.pendingDeathDespawn = false;
  inst.deathDespawnAt = {};
  inst.nav.clear();
  inst.navPivotKnown = false;
  // E5: luta nova começa com a tabela de ameaça vazia e o pack ainda não chamado.
  inst.threat.clear();
  inst.packAlerted = false;
  inst.nextAggroScanAt = {};
  inst.nextTargetEvalAt = {};
  inst.losToTarget = true;
  inst.nextLosCheckAt = {};
  inst.nextSkillAt = {};
  inst.kiteActive = false;
  inst.kiteBurstStartMs = 0;
  inst.kiteCooldownUntilMs = 0;
}

namespace {
void appendAnimPathList(std::vector<std::string>& out, const nlohmann::json& node) {
  auto pushOne = [&out](std::string s) {
    // Aceita "pathA;pathB" gravado como string única (legado / typo no Manager).
    size_t start = 0;
    while (start < s.size()) {
      const size_t sep = s.find(';', start);
      const size_t end = (sep == std::string::npos) ? s.size() : sep;
      std::string part = s.substr(start, end - start);
      // trim
      while (!part.empty() && (part.front() == ' ' || part.front() == '\t')) part.erase(part.begin());
      while (!part.empty() && (part.back() == ' ' || part.back() == '\t')) part.pop_back();
      if (!part.empty()) out.push_back(std::move(part));
      if (sep == std::string::npos) break;
      start = sep + 1;
    }
  };
  if (node.is_array()) {
    for (const auto& el : node) {
      if (!el.is_string()) continue;
      pushOne(el.get<std::string>());
    }
  } else if (node.is_string()) {
    pushOne(node.get<std::string>());
  }
}
std::string jsonDirString(const nlohmann::json& dir, std::initializer_list<const char*> keys) {
  for (const char* key : keys) {
    if (dir.contains(key) && dir[key].is_string()) {
      std::string s = dir[key].get<std::string>();
      if (!s.empty()) return s;
    }
  }
  return {};
}

void parseDirGroup(const nlohmann::json& root, const char* key, std::string& fwd, std::string& bwd,
                    std::string& left, std::string& right, std::string& legacy) {
  if (!root.contains(key)) return;
  const auto& node = root[key];
  if (node.is_string()) {
    legacy = node.get<std::string>();
    if (fwd.empty()) fwd = legacy;
    return;
  }
  if (!node.is_object()) return;
  fwd = jsonDirString(node, {"fwd", "f", "forward"});
  bwd = jsonDirString(node, {"bwd", "b", "back", "backward"});
  left = jsonDirString(node, {"left", "l"});
  right = jsonDirString(node, {"right", "r"});
  if (legacy.empty()) legacy = fwd;
}
}  // namespace

void NpcManager::parseAnimStatesJson(NpcRuntimeInstance& inst, const std::string& jsonStr) {
  inst.attackAnimPaths.clear();
  inst.attackVfxPaths.clear();
  inst.hitAnimPaths.clear();
  inst.deathAnimPath.clear();
  inst.skillAnimPath.clear();
  inst.idleAnimPath.clear();
  inst.walkAnimPath.clear();
  inst.walkFwdPath.clear();
  inst.walkBwdPath.clear();
  inst.walkLeftPath.clear();
  inst.walkRightPath.clear();
  inst.runFwdPath.clear();
  inst.runBwdPath.clear();
  inst.runLeftPath.clear();
  inst.runRightPath.clear();
  inst.castAnimPaths.clear();
  inst.buffAnimPaths.clear();
  inst.deathDurationMs = 0;
  inst.walkRefSpeed = 0.f;
  inst.runRefSpeed = 0.f;
  inst.spawnAnimPath.clear();
  inst.reactionAnimsJson.clear();
  if (jsonStr.empty()) return;

  nlohmann::json root = nlohmann::json::parse(jsonStr, nullptr, false);
  if (root.is_discarded() || !root.is_object()) return;

  if (root.contains("attacks")) {
    appendAnimPathList(inst.attackAnimPaths, root["attacks"]);
  } else if (root.contains("attack")) {
    appendAnimPathList(inst.attackAnimPaths, root["attack"]);
  }
  if (root.contains("attack_vfx")) {
    appendAnimPathList(inst.attackVfxPaths, root["attack_vfx"]);
  } else if (root.contains("attackVfx")) {
    appendAnimPathList(inst.attackVfxPaths, root["attackVfx"]);
  }
  if (root.contains("hits")) {
    appendAnimPathList(inst.hitAnimPaths, root["hits"]);
  } else if (root.contains("hit")) {
    appendAnimPathList(inst.hitAnimPaths, root["hit"]);
  }
  if (root.contains("death") && root["death"].is_string()) {
    inst.deathAnimPath = root["death"].get<std::string>();
  }
  if (root.contains("skill") && root["skill"].is_string()) {
    inst.skillAnimPath = root["skill"].get<std::string>();
  }
  if (root.contains("idle") && root["idle"].is_string()) {
    inst.idleAnimPath = root["idle"].get<std::string>();
  }
  parseDirGroup(root, "walk", inst.walkFwdPath, inst.walkBwdPath, inst.walkLeftPath, inst.walkRightPath,
                 inst.walkAnimPath);
  std::string runLegacy;
  parseDirGroup(root, "run", inst.runFwdPath, inst.runBwdPath, inst.runLeftPath, inst.runRightPath, runLegacy);
  if (inst.runFwdPath.empty()) inst.runFwdPath = runLegacy;
  if (root.contains("casts")) {
    appendAnimPathList(inst.castAnimPaths, root["casts"]);
  }
  if (root.contains("buffs")) {
    appendAnimPathList(inst.buffAnimPaths, root["buffs"]);
  }
  // Kit quadrúpede: ritmo do clipe pela velocidade (o cliente usa play rate = velocidade / referência).
  auto readRefSpeed = [&root](const char* key) -> float {
    if (!root.contains(key) || !root[key].is_number()) return 0.f;
    return std::clamp(root[key].get<float>(), 0.f, 5000.f);
  };
  inst.walkRefSpeed = readRefSpeed("walk_speed");
  inst.runRefSpeed = readRefSpeed("run_speed");
  if (root.contains("spawn") && root["spawn"].is_string()) {
    inst.spawnAnimPath = root["spawn"].get<std::string>();
  }
  // Clipes de reação (CC, derrubada, guarda): o cliente aplica no UmbraNpcAnimInstance do mob.
  {
    static const char* kReactionKeys[] = {"stun", "rooted", "knockback", "pulled", "interrupted",
                                          "hit_heavy", "stagger", "knockdown", "getup", "parried",
                                          "parry", "guard_idle", "guard_walk", "guard_block",
                                          "guard_break"};
    nlohmann::json reactions = nlohmann::json::object();
    for (const char* key : kReactionKeys) {
      auto it = root.find(key);
      if (it != root.end() && (it->is_string() || it->is_object())) reactions[key] = *it;
    }
    if (!reactions.empty()) {
      std::string dumped = reactions.dump();
      if (dumped.size() <= kNpcReactionAnimsJsonMax) {
        inst.reactionAnimsJson = std::move(dumped);
      } else {
        Core::Logger::getInstance().warn(
            "[NpcManager] template {}: clipes de reação passam de {} bytes; não enviados",
            inst.templateId, kNpcReactionAnimsJsonMax);
      }
    }
  }
  if (inst.castAnimPaths.empty() && !inst.skillAnimPath.empty()) {
    inst.castAnimPaths.push_back(inst.skillAnimPath);
  }
  if (root.contains("death_ms")) {
    try {
      if (root["death_ms"].is_number_integer()) {
        inst.deathDurationMs = static_cast<uint16_t>(
            std::clamp(root["death_ms"].get<int>(), 0, 5000));
      } else if (root["death_ms"].is_string()) {
        inst.deathDurationMs = static_cast<uint16_t>(
            std::clamp(std::stoi(root["death_ms"].get<std::string>()), 0, 5000));
      }
    } catch (...) {
      inst.deathDurationMs = 0;
    }
  }
  if (!inst.deathAnimPath.empty() && inst.deathDurationMs == 0) {
    inst.deathDurationMs = 1500;
  }
  if (inst.deathDurationMs > 0 && inst.deathDurationMs < 500) {
    inst.deathDurationMs = 500;
  }
}

bool NpcManager::reloadFromDatabase() {
  if (!db_ || !db_->isConnected()) return false;

  std::lock_guard<std::mutex> lock(mu_);
  // Clones de instância (etapa 4) vivem só em memória: sobrevivem ao reload do mundo aberto.
  std::vector<NpcRuntimeInstance> clones;
  for (auto& inst : instances_) {
    if (inst.instanceId != 0) clones.push_back(std::move(inst));
  }
  instances_.clear();
  indexById_.clear();
  templatePrototypes_.clear();  // etapa 5b: protótipos dos adds relidos sob demanda
  refreshAiBrainMap();          // E5: antes de montar as linhas

  const std::string zoneStr = std::to_string(zoneId_);
  auto rows = db_->executePreparedQuery(buildNpcInstanceSelectSql(*db_) + zoneWhereClause(), {zoneStr});

  for (const auto& row : rows) {
    loadInstanceFromRow(row);
  }
  for (auto& c : clones) {
    if (indexById_.count(c.npcInstanceId) > 0) continue;
    indexById_[c.npcInstanceId] = instances_.size();
    instances_.push_back(std::move(c));
  }
  applyInstanceColumnsLocked();

  Core::Logger::getInstance().info("[NpcManager] carregadas {} instancias de NPC para zone_id={}",
                                   instances_.size(), zoneId_);
  for (const auto& inst : instances_) {
    Core::Logger::getInstance().info(
        "[NpcManager] NPC id={} tpl={} name='{}' home=({:.1f},{:.1f},{:.1f}) roam={:.0f}",
        inst.npcInstanceId, inst.templateId, inst.npcName, inst.homeX, inst.homeY, inst.homeZ,
        inst.roamRadius);
  }
  return true;
}

bool NpcManager::loadInstanceById(uint32_t npcInstanceId) {
  if (npcInstanceId == 0 || !db_ || !db_->isConnected()) return false;

  {
    std::lock_guard<std::mutex> lock(mu_);
    if (indexById_.find(npcInstanceId) != indexById_.end()) return true;
  }

  const std::string idStr = std::to_string(npcInstanceId);
  const std::string zoneStr = std::to_string(zoneId_);
  auto rows = db_->executePreparedQuery(
      buildNpcInstanceSelectSql(*db_) + zoneWhereClause() + "AND ni.npc_instance_id = ? LIMIT 1",
      {zoneStr, idStr});

  if (rows.empty()) return false;

  std::lock_guard<std::mutex> lock(mu_);
  if (indexById_.find(npcInstanceId) != indexById_.end()) return true;
  loadInstanceFromRow(rows[0]);
  applyInstanceColumnsLocked();
  return indexById_.find(npcInstanceId) != indexById_.end();
}

size_t NpcManager::reloadMissingInstancesFromDatabase() {
  if (!db_ || !db_->isConnected()) return 0;

  const std::string zoneStr = std::to_string(zoneId_);
  auto rows = db_->executePreparedQuery(buildNpcInstanceSelectSql(*db_) + zoneWhereClause(), {zoneStr});

  size_t loaded = 0;
  std::lock_guard<std::mutex> lock(mu_);
  for (const auto& row : rows) {
    if (row.empty()) continue;
    try {
      const uint32_t id = static_cast<uint32_t>(std::stoul(row[0]));
      if (indexById_.find(id) != indexById_.end()) continue;
      const size_t before = instances_.size();
      loadInstanceFromRow(row);
      if (instances_.size() > before) ++loaded;
    } catch (...) {
    }
  }
  if (loaded > 0) applyInstanceColumnsLocked();

  if (loaded > 0) {
    Core::Logger::getInstance().info("[NpcManager] {} instancia(s) NPC adicionada(s) em runtime zone_id={}",
                                     loaded, zoneId_);
  }
  return loaded;
}

void NpcManager::loadInstanceFromRow(const std::vector<std::string>& row) {
  NpcRuntimeInstance inst;
  if (!buildInstanceFromRow(row, inst)) return;
  indexById_[inst.npcInstanceId] = instances_.size();
  instances_.push_back(std::move(inst));
}

bool NpcManager::buildInstanceFromRow(const std::vector<std::string>& row, NpcRuntimeInstance& inst) {
  if (row.size() < kMinRowFields) return false;

  try {
    inst.npcInstanceId = static_cast<uint32_t>(std::stoul(row[0]));
    inst.templateId = static_cast<uint32_t>(std::stoul(row[1]));
    inst.zoneId = static_cast<uint32_t>(std::stoul(row[2]));
    inst.x = std::stof(row[3]);
    inst.y = std::stof(row[4]);
    inst.z = std::stof(row[5]);
    inst.yaw = std::stof(row[6]);
    inst.currentHealth = std::stoi(row[7]);
    inst.currentMana = std::stoi(row[8]);
    inst.isDead = (std::stoi(row[9]) != 0);
    const uint64_t respawnUnix = std::stoull(row[10]);
    inst.npcName = row[11];
    inst.level = static_cast<uint32_t>(std::stoul(row[12]));
    inst.maxHealth = std::stoi(row[13]);
    inst.maxMana = std::stoi(row[14]);
    inst.physicalAttack = std::stoi(row[15]);
    inst.magicAttack = std::stoi(row[16]);
    inst.physicalDefense = std::stoi(row[17]);
    inst.magicDefense = std::stoi(row[18]);
    inst.accuracy = std::stoi(row[19]);
    inst.dodge = std::stoi(row[20]);
    inst.critical = std::stoi(row[21]);
    inst.criticalResistance = std::stoi(row[22]);
    inst.doubleAttackRate = std::stoi(row[23]);
    inst.doubleAttackResistance = std::stoi(row[24]);
    inst.skeletalMeshPath = row[25];
    inst.animBlueprintPath = row[26];
    inst.meshScale = parseFloatOr(row[27], 1.f);
    if (inst.meshScale <= 0.01f) inst.meshScale = 1.f;
    inst.isAttackable = (std::stoi(row[28]) != 0);
    inst.interactionRadius = parseFloatOr(row[29], 300.f);
    inst.hasVendor = (std::stoi(row[30]) != 0);
    inst.hasQuestDialog = (std::stoi(row[31]) != 0);
    inst.vendorId = static_cast<uint32_t>(std::stoul(row[32]));
    inst.respawnSeconds = static_cast<uint32_t>(std::stoul(row[33]));
    if (inst.respawnSeconds == 0) inst.respawnSeconds = kDefaultRespawnSeconds;

    const float tplAggro = parseFloatOr(row[34], 0.f);
    const float tplLeash = parseFloatOr(row[35], 0.f);
    inst.attackRange = parseFloatOr(row[36], 150.f);
    inst.attackCooldownMs = static_cast<uint32_t>(std::max(1, std::stoi(row[37])));
    const float tplMove = parseFloatOr(row[38], 200.f);
    const float tplRoam = parseFloatOr(row[39], 0.f);
    inst.isHostile = (std::stoi(row[40]) != 0);

    // pos_* é a fonte da verdade do admin (MySQL / Manager).
    // Antes: spawn só em home_* → editar pos_* “não mudava nada”.
    const float posX = inst.x;
    const float posY = inst.y;
    const float posZ = inst.z;
    float oldHomeX = posX, oldHomeY = posY, oldHomeZ = posZ;
    const bool hadHome = parseOptionalFloat(row[41], oldHomeX) && parseOptionalFloat(row[42], oldHomeY) &&
                         parseOptionalFloat(row[43], oldHomeZ);
    const float homePosDistSq =
        (oldHomeX - posX) * (oldHomeX - posX) + (oldHomeY - posY) * (oldHomeY - posY) +
        (oldHomeZ - posZ) * (oldHomeZ - posZ);
    inst.homeX = posX;
    inst.homeY = posY;
    inst.homeZ = posZ;
    inst.x = posX;
    inst.y = posY;
    inst.z = posZ;
    if (hadHome && homePosDistSq > 1.f) {
      Core::Logger::getInstance().warn(
          "[NpcManager] NPC id={} pos!=home — usando pos=({:.1f},{:.1f},{:.1f}) e sync home (home antigo={:.1f},{:.1f},{:.1f})",
          inst.npcInstanceId, posX, posY, posZ, oldHomeX, oldHomeY, oldHomeZ);
      persistNpcSql(
          "UPDATE npc_instances SET home_x = " + std::to_string(posX) + ", home_y = " + std::to_string(posY) +
          ", home_z = " + std::to_string(posZ) + " WHERE npc_instance_id = " +
          std::to_string(inst.npcInstanceId));
    }

    float ov = 0.f;
    inst.roamRadius = parseOptionalFloat(row[44], ov) ? ov : tplRoam;
    inst.aggroRadius = parseOptionalFloat(row[45], ov) ? ov : tplAggro;
    inst.leashRadius = parseOptionalFloat(row[46], ov) ? ov : tplLeash;
    inst.moveSpeed = parseOptionalFloat(row[47], ov) ? ov : tplMove;
    if (inst.moveSpeed <= 0.f) inst.moveSpeed = 200.f;
    if (inst.attackRange <= 0.f) inst.attackRange = 150.f;
    static int hasCrowdControlColumns = -1;
    if (hasCrowdControlColumns < 0) {
      hasCrowdControlColumns =
          db_ && !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'stun_resist'").empty()
              ? 1
              : 0;
    }
    if (hasCrowdControlColumns == 1 && db_) {
      auto resistanceRows = db_->executeQuery(
          "SELECT COALESCE(stun_resist,0), COALESCE(silence_resist,0), "
          "COALESCE(root_resist,0), COALESCE(slow_resist,0) FROM npc_templates "
          "WHERE npc_template_id = " + std::to_string(inst.templateId) + " LIMIT 1");
      if (!resistanceRows.empty() && resistanceRows[0].size() >= 4) {
        inst.stunResist = std::clamp(std::stoi(resistanceRows[0][0]), 0, 100);
        inst.silenceResist = std::clamp(std::stoi(resistanceRows[0][1]), 0, 100);
        inst.rootResist = std::clamp(std::stoi(resistanceRows[0][2]), 0, 100);
        inst.slowResist = std::clamp(std::stoi(resistanceRows[0][3]), 0, 100);
      }
    }
    // Derrubada (KNOCKDOWN): consulta separada, coluna opcional (add_knockdown_cc.sql).
    static int hasKnockdownResistColumn = -1;
    if (hasKnockdownResistColumn < 0) {
      hasKnockdownResistColumn =
          db_ && !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'knockdown_resist'").empty() ? 1 : 0;
    }
    if (hasKnockdownResistColumn == 1 && db_) {
      auto kdRows = db_->executeQuery("SELECT COALESCE(knockdown_resist,0) FROM npc_templates WHERE npc_template_id = " +
                                      std::to_string(inst.templateId) + " LIMIT 1");
      if (!kdRows.empty() && !kdRows[0].empty()) {
        try {
          inst.knockdownResist = std::clamp(std::stoi(kdRows[0][0]), 0, 100);
        } catch (...) {
        }
      }
    }
    // Resistências próprias de knockback, puxão, provocar e interromper (add_cc_resist_all.sql).
    static int hasCcResistAllColumns = -1;
    if (hasCcResistAllColumns < 0) {
      hasCcResistAllColumns =
          db_ && !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'interrupt_resist'").empty() ? 1 : 0;
    }
    if (hasCcResistAllColumns == 1 && db_) {
      auto ccRows = db_->executeQuery(
          "SELECT COALESCE(knockback_resist,0), COALESCE(pull_resist,0), COALESCE(taunt_resist,0), "
          "COALESCE(interrupt_resist,0) FROM npc_templates WHERE npc_template_id = " +
          std::to_string(inst.templateId) + " LIMIT 1");
      if (!ccRows.empty() && ccRows[0].size() >= 4) {
        try {
          inst.knockbackResist = std::clamp(std::stoi(ccRows[0][0]), 0, 100);
          inst.pullResist = std::clamp(std::stoi(ccRows[0][1]), 0, 100);
          inst.tauntResist = std::clamp(std::stoi(ccRows[0][2]), 0, 100);
          inst.interruptResist = std::clamp(std::stoi(ccRows[0][3]), 0, 100);
        } catch (...) {
        }
      }
    }
    // R3: imunidade a CC (consulta separada: não mexe no SELECT posicional acima).
    static int hasCcImmuneColumn = -1;
    if (hasCcImmuneColumn < 0) {
      hasCcImmuneColumn =
          db_ && !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'cc_immune'").empty()
              ? 1
              : 0;
    }
    if (hasCcImmuneColumn == 1 && db_) {
      auto immuneRows = db_->executeQuery(
          "SELECT COALESCE(cc_immune,0) FROM npc_templates WHERE npc_template_id = " +
          std::to_string(inst.templateId) + " LIMIT 1");
      if (!immuneRows.empty() && !immuneRows[0].empty()) {
        inst.ccImmune = immuneRows[0][0] != "0" && !immuneRows[0][0].empty();
      }
    }

    inst.rightHandMeshPath = row.size() > 48 ? row[48] : "";
    inst.leftHandMeshPath = row.size() > 49 ? row[49] : "";
    if (row.size() > 56) {
      inst.rightHandOffset.x = parseFloatOr(row[50], 0.f);
      inst.rightHandOffset.y = parseFloatOr(row[51], 0.f);
      inst.rightHandOffset.z = parseFloatOr(row[52], 0.f);
      inst.rightHandOffset.pitch = parseFloatOr(row[53], 0.f);
      inst.rightHandOffset.yaw = parseFloatOr(row[54], 0.f);
      inst.rightHandOffset.roll = parseFloatOr(row[55], 0.f);
      inst.rightHandOffset.scale = parseFloatOr(row[56], 1.f);
      if (inst.rightHandOffset.scale <= 0.01f) inst.rightHandOffset.scale = 1.f;
    }
    if (row.size() > 63) {
      inst.leftHandOffset.x = parseFloatOr(row[57], 0.f);
      inst.leftHandOffset.y = parseFloatOr(row[58], 0.f);
      inst.leftHandOffset.z = parseFloatOr(row[59], 0.f);
      inst.leftHandOffset.pitch = parseFloatOr(row[60], 0.f);
      inst.leftHandOffset.yaw = parseFloatOr(row[61], 0.f);
      inst.leftHandOffset.roll = parseFloatOr(row[62], 0.f);
      inst.leftHandOffset.scale = parseFloatOr(row[63], 1.f);
      if (inst.leftHandOffset.scale <= 0.01f) inst.leftHandOffset.scale = 1.f;
    }
    if (row.size() > 64) {
      parseAnimStatesJson(inst, row[64]);
    }
    inst.collisionRadius = 45.f;
    if (row.size() > 65) {
      inst.collisionRadius = parseFloatOr(row[65], 45.f);
      if (inst.collisionRadius < 1.f) inst.collisionRadius = 45.f;
    }
    inst.nameplateRadius = 2000.f;
    if (row.size() > 66) {
      inst.nameplateRadius = parseFloatOr(row[66], 2000.f);
      if (inst.nameplateRadius < 1.f) inst.nameplateRadius = 2000.f;
    }

    static int sHasStopChaseCols = -1;
    if (sHasStopChaseCols < 0 && db_) {
      sHasStopChaseCols =
          !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'combat_stop_range'").empty() ? 1
                                                                                               : 0;
    }
    static int sHasKiteSpeedCols = -1;
    if (sHasKiteSpeedCols < 0 && db_) {
      sHasKiteSpeedCols =
          !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'kite_speed_mult'").empty() ? 1 : 0;
    }

    size_t col = 67;
    inst.combatStopRange = 0.f;
    inst.chaseSpeedMult = 1.5f;
    inst.kiteSpeedMult = 1.f;
    if (sHasStopChaseCols == 1 && row.size() > col + 3) {
      const float tplCombatStop = parseFloatOr(row[col], 0.f);
      const float tplChaseMult = parseFloatOr(row[col + 1], 1.5f);
      float ovStop = 0.f;
      float ovChase = 0.f;
      inst.combatStopRange =
          parseOptionalFloat(row[col + 2], ovStop) ? ovStop : tplCombatStop;
      inst.chaseSpeedMult =
          parseOptionalFloat(row[col + 3], ovChase) ? ovChase : tplChaseMult;
      col += 4;
    }
    if (sHasKiteSpeedCols == 1 && row.size() > col + 1) {
      const float tplKiteMult = parseFloatOr(row[col], 1.f);
      float ovKite = 0.f;
      inst.kiteSpeedMult =
          parseOptionalFloat(row[col + 1], ovKite) ? ovKite : tplKiteMult;
      col += 2;
    }
    if (inst.combatStopRange < 0.f) inst.combatStopRange = 0.f;
    if (inst.chaseSpeedMult <= 0.f) inst.chaseSpeedMult = 1.5f;
    if (inst.kiteSpeedMult <= 0.f) inst.kiteSpeedMult = 1.f;

    // Colunas opcionais no fim do SELECT: [damage_type, basic_power_coef?][basic_vfx, basic_hit_vfx?]
    static int sHasBasicVfxCols = -1;
    if (sHasBasicVfxCols < 0 && db_) {
      sHasBasicVfxCols =
          !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'basic_vfx_path'").empty() ? 1 : 0;
    }
    static int sHasDamageTypeCols = -1;
    if (sHasDamageTypeCols < 0 && db_) {
      sHasDamageTypeCols =
          !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'damage_type'").empty() ? 1 : 0;
    }
    size_t tail = row.size();
    if (sHasBasicVfxCols == 1 && tail >= 2) {
      inst.basicHitVfxPath = row[tail - 1];
      inst.basicVfxPath = row[tail - 2];
      tail -= 2;
    }
    if (sHasDamageTypeCols == 1 && tail >= 2) {
      const std::string& dt = row[tail - 2];
      const std::string& coef = row[tail - 1];
      inst.damageType = (dt == "TRUE" || dt == "true")
                            ? 2u
                            : ((dt == "MAGIC" || dt == "magic") ? 1u : 0u);
      try {
        inst.basicPowerCoef = static_cast<uint16_t>(std::stoul(coef));
      } catch (...) {
        inst.basicPowerCoef = 100;
      }
      if (inst.basicPowerCoef == 0) inst.basicPowerCoef = 100;
    }

    inst.lastBroadcastX = inst.x;
    inst.lastBroadcastY = inst.y;
    inst.lastBroadcastYaw = inst.yaw;

    if (inst.isDead) {
      inst.respawnAt = respawnTimeFromUnix(respawnUnix);
    }
    loadBoundSkills(inst);
    applyAiProfile(inst);  // E5: cérebro e perfil do template
    resetAiState(inst);
  } catch (...) {
    return false;
  }
  return true;
}

void NpcManager::refreshAiBrainMap() {
  // E5 (add_npc_templates_ai_brain.sql, create_npc_ai_profiles.sql). Queries próprias: o SELECT posicional não muda.
  std::unordered_map<uint32_t, uint8_t> brains;
  std::unordered_map<uint32_t, uint32_t> profileByTpl;
  std::unordered_map<uint32_t, MobBrain::MobAiProfile> profiles;
  static int hasBrainCol = -1;
  static int hasProfileCol = -1;
  if (db_ && db_->isConnected()) {
    if (hasBrainCol < 0) {
      hasBrainCol = !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'ai_brain'").empty() ? 1 : 0;
    }
    // A tabela de perfis e a coluna do template vêm no mesmo script: sem cache, para o reload_npc_ai achar
    // a migration aplicada com a zone de pé.
    if (hasProfileCol != 1) {
      hasProfileCol = !db_->executeQuery("SHOW COLUMNS FROM npc_templates LIKE 'ai_profile_id'").empty() &&
                              !db_->executeQuery("SHOW TABLES LIKE 'npc_ai_profiles'").empty()
                          ? 1
                          : 0;
    }
    if (hasBrainCol == 1) {
      const auto rows = db_->executeQuery(
          "SELECT npc_template_id, COALESCE(ai_brain, 0) FROM npc_templates WHERE COALESCE(ai_brain, 0) <> 0");
      for (const auto& row : rows) {
        if (row.size() < 2) continue;
        try {
          const int v = std::stoi(row[1]);
          brains[static_cast<uint32_t>(std::stoul(row[0]))] = static_cast<uint8_t>(std::clamp(v, 0, 1));
        } catch (...) {
        }
      }
    }
    if (hasProfileCol == 1) {
      for (const auto& row : db_->executeQuery(
               "SELECT npc_template_id, ai_profile_id FROM npc_templates WHERE COALESCE(ai_profile_id, 0) <> 0")) {
        if (row.size() < 2) continue;
        try {
          profileByTpl[static_cast<uint32_t>(std::stoul(row[0]))] = static_cast<uint32_t>(std::stoul(row[1]));
        } catch (...) {
        }
      }
      for (const auto& r : db_->executeQuery(
               "SELECT profile_id, skill_gcd_ms, threat_melee_pct, threat_ranged_pct, heal_threat_pct, aggro_los, "
               "aggro_max_dz, pack_link_radius, kite_mode, kite_burst_ms, kite_cooldown_ms, kite_max_leash_pct, "
               "area_mult_1, area_mult_2, area_mult_3, lead_ground_aim, lead_cap_pct FROM npc_ai_profiles")) {
        if (r.size() < 17) continue;
        try {
          MobBrain::MobAiProfile p;
          p.profileId = static_cast<uint32_t>(std::stoul(r[0]));
          p.skillGcdMs = static_cast<uint32_t>(std::stoul(r[1]));
          p.threatMeleePct = std::stof(r[2]);
          p.threatRangedPct = std::stof(r[3]);
          p.healThreatPct = std::stof(r[4]);
          p.aggroLos = std::stoi(r[5]) != 0;
          p.aggroMaxDz = std::stof(r[6]);
          p.packLinkRadius = std::stof(r[7]);
          p.kiteMode = static_cast<uint8_t>(std::clamp(std::stoi(r[8]), 0, 1));
          p.kiteBurstMs = static_cast<uint32_t>(std::stoul(r[9]));
          p.kiteCooldownMs = static_cast<uint32_t>(std::stoul(r[10]));
          p.kiteMaxLeashPct = std::stof(r[11]);
          p.areaMult1 = std::stof(r[12]);
          p.areaMult2 = std::stof(r[13]);
          p.areaMult3 = std::stof(r[14]);
          p.leadGroundAim = std::stoi(r[15]) != 0;
          p.leadCapPct = std::stof(r[16]);
          profiles[p.profileId] = MobBrain::clampProfile(p);
        } catch (...) {
        }
      }
      // A5 (add_npc_strike_readability.sql): query própria, sem cache (o reload_npc_ai acha a migration nova).
      if (!db_->executeQuery("SHOW COLUMNS FROM npc_ai_profiles LIKE 'instant_skill_windup'").empty()) {
        for (const auto& r : db_->executeQuery(
                 "SELECT profile_id, strike_windup_ms, strike_arc_deg, strike_reach_slack, unblockable_pct, "
                 "skill_end_range_pct, skill_melee_range, skill_melee_arc_deg, instant_skill_windup "
                 "FROM npc_ai_profiles")) {
          if (r.size() < 9) continue;
          try {
            const auto it = profiles.find(static_cast<uint32_t>(std::stoul(r[0])));
            if (it == profiles.end()) continue;
            MobBrain::MobAiProfile& p = it->second;
            p.strikeWindupMs = static_cast<uint32_t>(std::stoul(r[1]));
            p.strikeArcDeg = std::stof(r[2]);
            p.strikeReachSlack = std::stof(r[3]);
            p.unblockablePct = std::stoi(r[4]);
            p.skillEndRangePct = std::stoi(r[5]);
            p.skillMeleeRange = std::stoi(r[6]);
            p.skillMeleeArcDeg = std::stof(r[7]);
            p.instantSkillWindup = std::stoi(r[8]) != 0;
            p = MobBrain::clampProfile(p);
          } catch (...) {
          }
        }
      }
      // A6 (add_action_position_bonus.sql): costas protegidas, em query própria.
      if (!db_->executeQuery("SHOW COLUMNS FROM npc_ai_profiles LIKE 'back_protected'").empty()) {
        for (const auto& r : db_->executeQuery("SELECT profile_id, back_protected FROM npc_ai_profiles")) {
          if (r.size() < 2) continue;
          try {
            const auto it = profiles.find(static_cast<uint32_t>(std::stoul(r[0])));
            if (it != profiles.end()) it->second.backProtected = std::stoi(r[1]) != 0;
          } catch (...) {
          }
        }
      }
      // A7 (add_action_poise.sql): equilíbrio, em query própria.
      if (!db_->executeQuery("SHOW COLUMNS FROM npc_ai_profiles LIKE 'poise_max'").empty()) {
        for (const auto& r :
             db_->executeQuery("SELECT profile_id, poise_max, basic_poise_damage FROM npc_ai_profiles")) {
          if (r.size() < 3) continue;
          try {
            const auto it = profiles.find(static_cast<uint32_t>(std::stoul(r[0])));
            if (it == profiles.end()) continue;
            it->second.poiseMax = std::clamp(std::stoi(r[1]), 0, 10000);
            it->second.basicPoiseDamage = std::clamp(std::stoi(r[2]), 0, 10000);
          } catch (...) {
          }
        }
      }
    }
  }
  std::lock_guard<std::mutex> lock(aiBrainMu_);
  aiBrainByTemplate_ = std::move(brains);
  aiProfileByTemplate_ = std::move(profileByTpl);
  aiProfiles_ = std::move(profiles);
}

uint8_t NpcManager::aiBrainForTemplate(uint32_t npcTemplateId) const {
  std::lock_guard<std::mutex> lock(aiBrainMu_);
  const auto it = aiBrainByTemplate_.find(npcTemplateId);
  return it != aiBrainByTemplate_.end() ? it->second : 0;
}

void NpcManager::applyAiProfile(NpcRuntimeInstance& inst) const {
  std::lock_guard<std::mutex> lock(aiBrainMu_);
  const auto b = aiBrainByTemplate_.find(inst.templateId);
  inst.aiBrain = b != aiBrainByTemplate_.end() ? b->second : 0;
  const auto t = aiProfileByTemplate_.find(inst.templateId);
  inst.aiProfileId = t != aiProfileByTemplate_.end() ? t->second : 0;
  const auto p = inst.aiProfileId != 0 ? aiProfiles_.find(inst.aiProfileId) : aiProfiles_.end();
  inst.aiProfile = p != aiProfiles_.end() ? p->second : MobBrain::defaultProfileForRole(inst.dungeonRole);
}

size_t NpcManager::reloadAiProfiles() {
  refreshAiBrainMap();  // DB fora do mu_
  std::lock_guard<std::mutex> lock(mu_);
  for (auto& inst : instances_) applyAiProfile(inst);
  for (auto& kv : moldesByTemplate_) {
    for (auto& m : kv.second) applyAiProfile(m);
  }
  templatePrototypes_.clear();  // adds relidos com o perfil novo
  std::lock_guard<std::mutex> pl(aiBrainMu_);
  return aiProfiles_.size();
}

std::unordered_map<uint32_t, std::string> NpcManager::loadPackGroups(bool moldes) {
  // E5 (add_npc_instances_pack_group.sql). Query própria; coluna opcional.
  std::unordered_map<uint32_t, std::string> out;
  static int hasCol = -1;
  if (!db_ || !db_->isConnected()) return out;
  if (hasCol < 0) {
    hasCol = !db_->executeQuery("SHOW COLUMNS FROM npc_instances LIKE 'pack_group'").empty() ? 1 : 0;
  }
  if (hasCol != 1) return out;
  std::string sql =
      "SELECT npc_instance_id, pack_group FROM npc_instances "
      "WHERE pack_group IS NOT NULL AND pack_group <> '' AND (zone_id = ? OR zone_id = 0)";
  if (hasInstanceColumns()) {
    sql += moldes ? " AND instance_template_id IS NOT NULL" : " AND instance_template_id IS NULL";
  } else if (moldes) {
    return out;
  }
  const auto rows = db_->executePreparedQuery(sql, {std::to_string(zoneId_)});
  for (const auto& row : rows) {
    if (row.size() < 2) continue;
    try {
      out[static_cast<uint32_t>(std::stoul(row[0]))] = row[1].substr(0, 32);
    } catch (...) {
    }
  }
  return out;
}

void NpcManager::loadBoundSkills(NpcRuntimeInstance& inst) {
  inst.boundSkills.clear();
  if (!db_ || !db_->isConnected() || inst.templateId == 0) return;
  auto rows = db_->executePreparedQuery(
      "SELECT nts.npc_skill_id, nts.skill_rank, nts.weight, nts.cooldown_override_ms, "
      "ns.cooldown_ms, ns.range_max "
      "FROM npc_template_skills nts "
      "JOIN npc_skills ns ON ns.npc_skill_id = nts.npc_skill_id "
      "WHERE nts.npc_template_id = ? AND ns.is_enabled = 1",
      {std::to_string(inst.templateId)});
  for (const auto& row : rows) {
    if (row.size() < 6) continue;
    NpcRuntimeInstance::NpcBoundSkill b;
    try {
      b.npcSkillId = static_cast<uint32_t>(std::stoul(row[0]));
      b.rank = static_cast<uint8_t>(std::max(1, std::stoi(row[1])));
      b.weight = std::stoi(row[2]);
      const uint32_t ov = static_cast<uint32_t>(std::max(0, std::stoi(row[3])));
      const uint32_t cd = static_cast<uint32_t>(std::max(0, std::stoi(row[4])));
      b.cooldownMs = ov > 0 ? ov : cd;
      b.rangeMax = static_cast<uint16_t>(std::max(0, std::stoi(row[5])));
    } catch (...) {
      continue;
    }
    inst.boundSkills.push_back(b);
  }
}

const NpcRuntimeInstance* NpcManager::findInstance(uint32_t npcInstanceId) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  if (it == indexById_.end()) return nullptr;
  return &instances_[it->second];
}

void NpcManager::forEachAlive(const std::function<void(NpcRuntimeInstance&)>& fn,
                              int64_t* lockWaitMs) {
  const int64_t w0 = lockWaitMs ? Core::steadyNowMs() : 0;
  std::lock_guard<std::mutex> lock(mu_);
  if (lockWaitMs) *lockWaitMs = Core::steadyNowMs() - w0;
  for (auto& inst : instances_) {
    if (inst.isDead) continue;
    fn(inst);
  }
}

bool NpcManager::mutateInstance(uint32_t npcInstanceId, const std::function<void(NpcRuntimeInstance&)>& fn) {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  if (it == indexById_.end()) return false;
  fn(instances_[it->second]);
  return true;
}

void NpcManager::persistNpcSql(const std::string& sql) {
  if (sql.empty()) return;
  if (asyncDbWrite_) {
    asyncDbWrite_(sql);
    return;
  }
  if (db_ && db_->isConnected()) {
    db_->executeQuery(sql);
  }
}

bool NpcManager::respawnInstance(NpcRuntimeInstance& inst) {
  inst.isDead = false;
  inst.currentHealth = inst.maxHealth;
  inst.currentMana = inst.maxMana;
  inst.respawnAt = {};
  // Volta ao home (não à última posição de chase).
  inst.x = inst.homeX;
  inst.y = inst.homeY;
  inst.z = inst.homeZ;
  resetAiState(inst);
  // Etapa 5b: chefe renasce na fase 1.
  inst.bossPhase = 0;
  inst.bossInCombat = false;
  inst.bossEnraged = false;
  inst.bossCombatStartedAt = {};
  inst.invulnerableUntil = {};
  inst.bossDamageMult = 1.f;
  inst.bossSpeedMult = 1.f;
  inst.bossAttackCooldownMult = 1.f;
  if (inst.bossInitialized) inst.boundSkills = inst.baseBoundSkills;
  inst.lastBroadcastX = inst.x;
  inst.lastBroadcastY = inst.y;
  inst.lastBroadcastYaw = inst.yaw;

  persistNpcSql(
      "UPDATE npc_instances SET current_health = " + std::to_string(inst.currentHealth) +
      ", current_mana = " + std::to_string(inst.currentMana) +
      ", is_dead = 0, respawn_at = NULL" +
      ", pos_x = " + std::to_string(inst.x) +
      ", pos_y = " + std::to_string(inst.y) +
      ", pos_z = " + std::to_string(inst.z) +
      " WHERE npc_instance_id = " + std::to_string(inst.npcInstanceId));
  return true;
}

int32_t NpcManager::applyDamage(uint32_t npcInstanceId, int32_t delta, bool& outIsCrit, bool* outNpcDied) {
  outIsCrit = false;
  if (outNpcDied) *outNpcDied = false;
  if (delta == 0) return 0;

  if (!findInstance(npcInstanceId)) {
    loadInstanceById(npcInstanceId);
  }

  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  if (it == indexById_.end()) return 0;

  NpcRuntimeInstance& inst = instances_[it->second];
  if (inst.isDead) return 0;
  if (!inst.isAttackable && delta < 0) return 0;
  // Etapa 5b: imunidade da transição de fase do chefe.
  if (delta < 0 && std::chrono::steady_clock::now() < inst.invulnerableUntil) return 0;

  const int32_t before = inst.currentHealth;
  inst.currentHealth = std::max(0, std::min(inst.maxHealth, inst.currentHealth + delta));
  const int32_t applied = inst.currentHealth - before;
  if (applied < 0) {
    inst.lastDamagedAt = std::chrono::steady_clock::now();
  }

  if (inst.currentHealth <= 0) {
    inst.isDead = true;
    resetAiState(inst);
    inst.aiState = NpcAiState::Dying;
    const uint32_t respawnSec = std::max(1u, inst.respawnSeconds);
    inst.respawnAt = std::chrono::system_clock::now() + std::chrono::seconds(respawnSec);
    if (outNpcDied) *outNpcDied = true;

    if (inst.instanceId != 0) return applied;  // clone de instância: só memória
    persistNpcSql(
        "UPDATE npc_instances SET current_health = 0, is_dead = 1, respawn_at = DATE_ADD(NOW(), "
        "INTERVAL " +
        std::to_string(respawnSec) +
        " SECOND), last_combat_at = CURRENT_TIMESTAMP WHERE npc_instance_id = " +
        std::to_string(npcInstanceId));
    return applied;
  }

  if (inst.instanceId != 0) return applied;  // clone de instância: só memória
  persistNpcSql(
      "UPDATE npc_instances SET current_health = " + std::to_string(inst.currentHealth) +
      ", is_dead = 0, last_combat_at = CURRENT_TIMESTAMP WHERE npc_instance_id = " +
      std::to_string(npcInstanceId));

  return applied;
}

std::vector<uint32_t> NpcManager::tickRespawns(float deltaSeconds) {
  (void)deltaSeconds;
  std::vector<uint32_t> respawned;
  const auto now = std::chrono::system_clock::now();

  std::lock_guard<std::mutex> lock(mu_);
  for (auto& inst : instances_) {
    if (!inst.isDead) continue;
    if (inst.instanceId != 0) continue;  // clone de instância não respawna (etapa 5 decide chefes)
    if (inst.pendingDeathDespawn) continue;  // ainda mostrando death no cliente
    if (inst.respawnAt.time_since_epoch().count() == 0) continue;
    if (now < inst.respawnAt) continue;

    const uint32_t id = inst.npcInstanceId;
    if (respawnInstance(inst)) {
      respawned.push_back(id);
    }
  }

  if (!respawned.empty()) {
    Core::Logger::getInstance().info("[NpcManager] {} NPC(s) respawned", respawned.size());
  }
  return respawned;
}

std::vector<uint32_t> NpcManager::tickPendingDeathDespawns() {
  std::vector<uint32_t> ready;
  const auto now = std::chrono::steady_clock::now();
  std::lock_guard<std::mutex> lock(mu_);
  for (auto& inst : instances_) {
    if (!inst.pendingDeathDespawn) continue;
    if (now < inst.deathDespawnAt) continue;
    inst.pendingDeathDespawn = false;
    inst.deathDespawnAt = {};
    ready.push_back(inst.npcInstanceId);
  }
  return ready;
}

bool NpcManager::removeInstance(uint32_t npcInstanceId) {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  if (it == indexById_.end()) {
    return false;
  }

  const size_t idx = it->second;
  instances_.erase(instances_.begin() + static_cast<long long>(idx));
  indexById_.erase(it);
  for (size_t i = idx; i < instances_.size(); ++i) {
    indexById_[instances_[i].npcInstanceId] = i;
  }
  return true;
}

bool NpcManager::setInstanceTransform(uint32_t npcInstanceId, float x, float y, float z, float yaw,
                                      bool persistToDb, bool updateHome) {
  {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = indexById_.find(npcInstanceId);
    if (it == indexById_.end()) {
      return false;
    }
    NpcRuntimeInstance& inst = instances_[it->second];
    if (inst.instanceId != 0) persistToDb = false;  // clone de instância: só memória
    inst.x = x;
    inst.y = y;
    inst.z = z;
    inst.yaw = yaw;
    inst.nav.clear();  // N2: o caminho antigo partia da posição anterior
    if (updateHome) {
      inst.homeX = x;
      inst.homeY = y;
      inst.homeZ = z;
      resetAiState(inst);
    }
    inst.lastBroadcastX = x;
    inst.lastBroadcastY = y;
    inst.lastBroadcastYaw = yaw;
  }

  if (persistToDb) {
    std::string sql =
        "UPDATE npc_instances SET pos_x = " + std::to_string(x) + ", pos_y = " + std::to_string(y) +
        ", pos_z = " + std::to_string(z) + ", yaw = " + std::to_string(yaw);
    if (updateHome) {
      sql += ", home_x = " + std::to_string(x) + ", home_y = " + std::to_string(y) +
             ", home_z = " + std::to_string(z);
    }
    sql += " WHERE npc_instance_id = " + std::to_string(npcInstanceId);
    persistNpcSql(sql);
  }
  return true;
}

bool NpcManager::setAggroTarget(uint32_t npcInstanceId, uint32_t playerId, float threat, bool taunt) {
  if (npcInstanceId == 0 || playerId == 0) return false;
  std::lock_guard<std::mutex> lock(mu_);
  auto it = indexById_.find(npcInstanceId);
  if (it == indexById_.end()) return false;
  NpcRuntimeInstance& inst = instances_[it->second];
  if (inst.isDead || !inst.isHostile) return false;
  // Dummy/estátua: sem roam e sem aggro → nunca entra em chase por dano.
  if (inst.aggroRadius <= 0.f && inst.roamRadius <= 0.f) return false;
  if (inst.aiState == NpcAiState::Return) {
    // Voltando ao spawn: tomar dano puxa o aggro de novo, mas só dentro de 90% do leash. Além disso o
    // mob não se deixa arrastar (o leash do tick o mandaria de volta na hora); a folga evita vai-e-volta.
    const float dx = inst.x - inst.homeX;
    const float dy = inst.y - inst.homeY;
    const float leash = inst.effectiveLeashRadius() * 0.9f;
    if (dx * dx + dy * dy > leash * leash) return false;
  }
  const bool fighting = inst.aiState == NpcAiState::Chase || inst.aiState == NpcAiState::Combat;
  if (inst.aiBrain != 0) {
    // E5: dano vira ameaça; quem decide a troca de alvo é o tick (regra dos 110%/130%).
    if (taunt) {
      MobBrain::applyTaunt(inst.threat, playerId);
    } else {
      MobBrain::addThreat(inst.threat, playerId, threat);
    }
    if (fighting && !taunt && inst.targetPlayerId != 0) return true;
  }
  inst.targetPlayerId = playerId;
  if (fighting && inst.aiBrain != 0) return true;  // E5: provocado no meio da luta, só troca o alvo
  inst.aiState = NpcAiState::Chase;  // força perseguir (não fica em Wander)
  inst.hasWanderDest = false;
  inst.nextWanderAt = {};
  inst.nav.clear();  // N2: o caminho de volta não serve para perseguir
  return true;
}

size_t NpcManager::addHealThreat(uint32_t healerId, uint32_t healedPlayerId, int32_t healed) {
  if (healerId == 0 || healedPlayerId == 0 || healed <= 0) return 0;
  std::lock_guard<std::mutex> lock(mu_);
  std::vector<NpcRuntimeInstance*> engaged;
  for (auto& inst : instances_) {
    if (inst.aiBrain == 0 || inst.isDead || !inst.isHostile) continue;
    if (inst.aiState != NpcAiState::Chase && inst.aiState != NpcAiState::Combat) continue;
    if (!MobBrain::hasEntry(inst.threat, healedPlayerId)) continue;
    engaged.push_back(&inst);
  }
  for (NpcRuntimeInstance* inst : engaged) {
    MobBrain::addThreat(inst->threat, healerId,
                        MobBrain::healThreatShare(healed, engaged.size(), inst->aiProfile.healThreatPct));
  }
  return engaged.size();
}

NpcSpawnPayload NpcManager::toSpawnPayload(const NpcRuntimeInstance& inst) const {
  NpcSpawnPayload p;
  p.npcId = inst.npcInstanceId;
  p.templateId = inst.templateId;
  p.x = inst.x;
  p.y = inst.y;
  p.z = inst.z;
  p.yaw = inst.yaw;
  p.currentHealth = inst.currentHealth;
  p.maxHealth = inst.maxHealth;
  p.level = inst.level;
  p.npcName = inst.npcName;
  p.skeletalMeshPath = inst.skeletalMeshPath;
  p.animBlueprintPath = inst.animBlueprintPath;
  p.rightHandMeshPath = inst.rightHandMeshPath;
  p.leftHandMeshPath = inst.leftHandMeshPath;
  p.rightHandOffset = inst.rightHandOffset;
  p.leftHandOffset = inst.leftHandOffset;
  p.flags = 0;
  if (inst.isAttackable) p.flags |= 0x01;
  if (inst.hasVendor) p.flags |= 0x02;
  if (inst.hasQuestDialog) p.flags |= 0x04;
  if (inst.portalInstanceTemplateId > 0) {
    p.flags |= 0x08;  // etapa 4: NPC portal (campo trailing com o molde)
    p.portalInstanceTemplateId = inst.portalInstanceTemplateId;
  }
  if (inst.isArenaMaster) p.npcRoleFlags |= kNpcRoleArenaMaster;  // arena, etapa C (trailing)
  p.interactionRadius = inst.interactionRadius;
  p.collisionRadius = inst.collisionRadius;
  p.nameplateRadius = inst.nameplateRadius;
  p.vendorId = inst.vendorId;
  p.meshScale = inst.meshScale;
  p.attackAnimPaths = inst.attackAnimPaths;
  p.hitAnimPaths = inst.hitAnimPaths;
  p.deathAnimPath = inst.deathAnimPath;
  p.skillAnimPath = inst.skillAnimPath;
  p.idleAnimPath = inst.idleAnimPath;
  p.walkAnimPath = inst.walkAnimPath;
  p.walkFwdPath = inst.walkFwdPath;
  p.walkBwdPath = inst.walkBwdPath;
  p.walkLeftPath = inst.walkLeftPath;
  p.walkRightPath = inst.walkRightPath;
  p.runFwdPath = inst.runFwdPath;
  p.runBwdPath = inst.runBwdPath;
  p.runLeftPath = inst.runLeftPath;
  p.runRightPath = inst.runRightPath;
  p.castAnimPaths = inst.castAnimPaths;
  p.buffAnimPaths = inst.buffAnimPaths;
  p.deathDurationMs = inst.deathDurationMs;
  p.walkRefSpeed = inst.walkRefSpeed;
  p.runRefSpeed = inst.runRefSpeed;
  p.spawnAnimPath = inst.spawnAnimPath;
  p.reactionAnimsJson = inst.reactionAnimsJson;
  return p;
}

NpcStatePayload NpcManager::toStatePayload(const NpcRuntimeInstance& inst) const {
  NpcStatePayload p;
  p.npcId = inst.npcInstanceId;
  p.currentHealth = inst.currentHealth;
  p.maxHealth = inst.maxHealth;
  p.x = inst.x;
  p.y = inst.y;
  p.z = inst.z;
  p.yaw = inst.yaw;
  p.aiState = static_cast<uint8_t>(inst.aiState);
  // M5: hora da pose no relógio do 160 (o cliente põe o NPC no buffer de interpolação por ela).
  p.serverMs = static_cast<uint32_t>(Core::steadyNowMs());
  p.hasServerMs = true;
  p.flags = inst.wasMovingLastTick ? kNpcStateFlagMoving : 0;
  p.hasFlags = true;
  return p;
}

}  // namespace Zone
}  // namespace Umbra
