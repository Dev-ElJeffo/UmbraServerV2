#include "ServiceAdminRegister.hpp"
#include "auth/AuthServer.hpp"
#include "gateway/GatewayServer.hpp"
#include "zone/ZoneServer.hpp"
#include "zone/MovementServer.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "world/WorldServer.hpp"
#include "world/TimeManager.hpp"
#include "world/EventManager.hpp"
#include "chat/ChatServer.hpp"
#include "chat/ChannelManager.hpp"
#include "network/SocketServer.hpp"
#include "database/MySQLConnector.hpp"
#include <nlohmann/json.hpp>
#include <string>

namespace Umbra {
namespace Admin {

void registerAuthCommands(CommandRegistry& registry, Auth::AuthServer& server) {
  registry.registerCommand("sessions_count", [&server](const nlohmann::json&) {
    nlohmann::json d;
    d["count"] = server.getActiveSessionCount();
    d["stats"] = nlohmann::json::parse(server.getStats());
    return d;
  });
}

void registerGatewayCommands(CommandRegistry& registry, Gateway::GatewayServer& server) {
  registry.registerCommand("clients", [&server](const nlohmann::json&) {
    return nlohmann::json::parse(server.getAdminClientsJson());
  });

  registry.registerCommand("kick_client", [&server](const nlohmann::json& args) {
    const uint32_t clientId = args.value("client_id", 0u);
    nlohmann::json d;
    d["kicked"] = server.kickClient(clientId);
    d["client_id"] = clientId;
    return d;
  });

  registry.registerCommand("auth_pool_status", [&server](const nlohmann::json&) {
    nlohmann::json d;
    d["stats"] = nlohmann::json::parse(server.getAuthStatsJson());
    return d;
  });
}

void registerZoneCommands(CommandRegistry& registry, Zone::ZoneServer& server) {
  registry.registerCommand("zone_info", [&server](const nlohmann::json&) {
    const auto& cfg = server.getConfig();
    nlohmann::json d;
    d["zone_id"] = cfg.zoneId;
    d["zone_name"] = cfg.zoneName;
    d["port"] = cfg.port;
    d["max_players"] = cfg.maxPlayers;
    d["tick_rate"] = cfg.tickRate;
    d["running"] = server.isRunning();
    if (auto* mov = server.getMovementServer()) {
      d["players_online"] = mov->getOnlinePlayerCount();
    }
    return d;
  });

  registry.registerCommand("players", [&server](const nlohmann::json&) {
    nlohmann::json d;
    d["players"] = nlohmann::json::array();
    auto* mov = server.getMovementServer();
    if (!mov) return d;

    const auto states = mov->getPlayerStates();
    for (const auto& [pid, st] : states) {
      nlohmann::json p;
      p["player_id"] = pid;
      p["name"] = st.characterName;
      p["title"] = st.characterTitle;
      p["guild"] = st.guildName;
      p["x"] = st.x;
      p["y"] = st.y;
      p["z"] = st.z;
      p["yaw"] = st.yaw;
      p["speed"] = st.speed;
      p["is_dead"] = st.isDead;
      p["is_in_air"] = st.isInAir;
      p["ts_ms"] = st.tsMs;
      d["players"].push_back(p);
    }
    d["count"] = states.size();
    return d;
  });

  // Rodada 12 (A12): posição ao vivo para a API PHP (vendedor/quest) checar a distância do NPC sem
  // confiar na posição do cliente nem esperar o autosave. found = false se o player não está aqui.
  registry.registerCommand("player_position", [&server](const nlohmann::json& args) {
    const uint32_t playerId = args.value("player_id", 0u);
    nlohmann::json d;
    d["player_id"] = playerId;
    d["found"] = false;
    auto* mov = server.getMovementServer();
    float x = 0.f, y = 0.f, z = 0.f;
    if (mov && playerId > 0 && mov->tryGetPlayerPosition(playerId, x, y, z)) {
      d["found"] = true;
      d["x"] = x;
      d["y"] = y;
      d["z"] = z;
      d["layer"] = mov->getPlayerLayer(playerId);
    }
    return d;
  });

  // Rodada 11 (B1): ban pelo Manager derruba a conta de todas as zones na hora.
  registry.registerCommand("kick_account", [&server](const nlohmann::json& args) {
    const uint32_t accountId = args.value("account_id", 0u);
    const std::string message = args.value("message", std::string("Conta banida."));
    nlohmann::json d;
    auto* mov = server.getMovementServer();
    d["kicked"] = mov ? mov->kickAccount(accountId, message.substr(0, 200)) : false;
    d["account_id"] = accountId;
    return d;
  });

  registry.registerCommand("kick_player", [&server](const nlohmann::json& args) {
    const uint32_t playerId = args.value("player_id", 0u);
    nlohmann::json d;
    auto* mov = server.getMovementServer();
    d["kicked"] = mov ? mov->kickPlayer(playerId) : false;
    d["player_id"] = playerId;
    return d;
  });

  registry.registerCommand("teleport", [&server](const nlohmann::json& args) {
    const uint32_t playerId = args.value("player_id", 0u);
    const float x = args.value("x", 0.0f);
    const float y = args.value("y", 0.0f);
    const float z = args.value("z", 0.0f);
    nlohmann::json d;
    auto* mov = server.getMovementServer();
    d["ok"] = mov ? mov->teleportPlayer(playerId, x, y, z) : false;
    return d;
  });

  registry.registerCommand("broadcast", [&server](const nlohmann::json& args) {
    const std::string msg = args.value("message", "");
    nlohmann::json d;
    if (msg.empty()) {  // sem texto o jogo mostrava só "(broadcast)" / "GM:"
      d["sent"] = false;
      d["error"] = "message vazio";
      return d;
    }
    auto* mov = server.getMovementServer();
    d["sent"] = mov ? mov->broadcastAdminMessage(msg) : false;
    return d;
  });

  registry.registerCommand("notify_mail", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    const uint32_t playerId = args.value("player_id", 0u);
    const uint32_t mailId = args.value("mail_id", 0u);
    const std::string fromName = args.value("from_name", "Sistema");
    const std::string subject = args.value("subject", "");
    auto* mov = server.getMovementServer();
    const bool sent = mov && playerId > 0 && mailId > 0 &&
                      mov->notifyMailToPlayer(playerId, mailId, fromName, subject);
    d["sent"] = sent;
    d["player_id"] = playerId;
    d["mail_id"] = mailId;
    return d;
  });

  registry.registerCommand("flush_mail_notify_queue", [&server](const nlohmann::json& args) {
    (void)args;
    nlohmann::json d;
    d["notified"] = 0;
    d["consumed"] = 0;
    auto* mov = server.getMovementServer();
    auto db = server.getConfig().dbConnector;
    if (!mov || !db) {
      d["ok"] = false;
      d["message"] = "MovementServer ou MySQL indisponível";
      return d;
    }
    db->execute(
        "CREATE TABLE IF NOT EXISTS mail_notify_queue ("
        "id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,"
        "recipient_player_id BIGINT UNSIGNED NOT NULL,"
        "mail_id BIGINT UNSIGNED NOT NULL,"
        "from_name VARCHAR(64) NOT NULL DEFAULT '',"
        "subject VARCHAR(128) NOT NULL DEFAULT '',"
        "created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,"
        "consumed TINYINT(1) NOT NULL DEFAULT 0,"
        "PRIMARY KEY (id),"
        "INDEX idx_mail_notify_pending (consumed, recipient_player_id)"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");
    auto rows = db->executeQuery(
        "SELECT id, recipient_player_id, mail_id, from_name, subject "
        "FROM mail_notify_queue WHERE consumed = 0 ORDER BY id ASC LIMIT 200");
    int notified = 0;
    int consumed = 0;
    for (const auto& row : rows) {
      if (row.size() < 5) continue;
      const uint64_t qid = std::stoull(row[0]);
      const uint32_t playerId = static_cast<uint32_t>(std::stoul(row[1]));
      const uint32_t mailId = static_cast<uint32_t>(std::stoul(row[2]));
      const std::string fromName = row[3];
      const std::string subject = row[4];
      if (mov->notifyMailToPlayer(playerId, mailId, fromName, subject)) {
        ++notified;
      }
      db->execute("UPDATE mail_notify_queue SET consumed = 1 WHERE id = " + std::to_string(qid));
      ++consumed;
    }
    d["ok"] = true;
    d["notified"] = notified;
    d["consumed"] = consumed;
    return d;
  });

  registry.registerCommand("force_save_positions", [&server](const nlohmann::json&) {
    server.forceSavePositions();
    nlohmann::json d;
    d["saved"] = true;
    return d;
  });

  registry.registerCommand("spawn_npc_instance", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    const uint32_t instanceId = args.value("npc_instance_id", 0u);
    d["npc_instance_id"] = instanceId;
    auto* engine = server.getCombatCoreEngine();
    if (!engine) {
      d["spawned"] = false;
      d["message"] = "CombatCoreEngine não inicializado (MySQL?)";
      return d;
    }
    const bool ok = engine->spawnNpcInstance(instanceId);
    d["spawned"] = ok;
    d["clients_notified"] = ok;
    d["server_zone_id"] = server.getConfig().zoneId;
    if (!ok) {
      d["message"] = "Instância não encontrada nesta zone (is_dead=1, zone_id diferente, ou MySQL sem linha). "
                     "server_zone_id=" + std::to_string(server.getConfig().zoneId);
    }
    return d;
  });

  registry.registerCommand("reload_npc_instances", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    auto* engine = server.getCombatCoreEngine();
    if (!engine) {
      d["loaded"] = 0;
      d["message"] = "CombatCoreEngine não inicializado";
      return d;
    }
    // default: full reload (pos/home/roam). args.reload_missing_only=true → comportamento antigo.
    const bool missingOnly = args.value("reload_missing_only", false);
    if (missingOnly) {
      const size_t loaded = engine->reloadMissingInstancesFromDatabase();
      d["loaded"] = loaded;
      d["mode"] = "missing_only";
      d["clients_notified"] = loaded > 0;
      return d;
    }
    const size_t spawned = engine->reloadAllNpcInstancesFromDatabase();
    d["loaded"] = spawned;
    d["mode"] = "full_reload";
    d["clients_notified"] = spawned > 0;
    return d;
  });

  // E5: cérebro e perfis de IA dos mobs (Manager -> NPCs -> Perfis de IA / template). Vale na hora, sem respawn.
  registry.registerCommand("reload_npc_ai", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* engine = server.getCombatCoreEngine();
    if (!engine) {
      d["ok"] = false;
      d["message"] = "CombatCoreEngine não inicializado";
      return d;
    }
    d["profiles"] = engine->reloadNpcAiProfiles();
    d["ok"] = true;
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  registry.registerCommand("despawn_npc_instance", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    const uint32_t instanceId = args.value("npc_instance_id", 0u);
    d["npc_instance_id"] = instanceId;
    auto* engine = server.getCombatCoreEngine();
    if (!engine) {
      d["despawned"] = false;
      d["message"] = "CombatCoreEngine não inicializado";
      return d;
    }
    const bool ok = engine->despawnNpcInstance(instanceId, 2);
    d["despawned"] = ok;
    d["server_zone_id"] = server.getConfig().zoneId;
    if (!ok) {
      d["message"] = "Instância não encontrada em memória nesta zone.";
    }
    return d;
  });

  registry.registerCommand("move_npc_instance", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    const uint32_t instanceId = args.value("npc_instance_id", 0u);
    const float x = args.value("x", args.value("pos_x", 0.0f));
    const float y = args.value("y", args.value("pos_y", 0.0f));
    const float z = args.value("z", args.value("pos_z", 0.0f));
    const float yaw = args.value("yaw", 0.0f);
    d["npc_instance_id"] = instanceId;
    d["x"] = x;
    d["y"] = y;
    d["z"] = z;
    d["yaw"] = yaw;
    auto* engine = server.getCombatCoreEngine();
    if (!engine) {
      d["moved"] = false;
      d["message"] = "CombatCoreEngine não inicializado";
      return d;
    }
    const bool ok = engine->moveNpcInstance(instanceId, x, y, z, yaw);
    d["moved"] = ok;
    d["clients_notified"] = ok;
    d["server_zone_id"] = server.getConfig().zoneId;
    if (!ok) {
      d["message"] = "Instância não encontrada nesta zone (zone_id diferente ou MySQL sem linha).";
    }
    return d;
  });

  registry.registerCommand("list_npcs", [&server](const nlohmann::json&) {
    nlohmann::json d;
    d["npcs"] = nlohmann::json::array();
    auto* engine = server.getCombatCoreEngine();
    if (!engine || !engine->getNpcManager()) {
      d["count"] = 0;
      return d;
    }
    for (const auto& inst : engine->getNpcManager()->getAllInstances()) {
      if (inst.isDead) continue;
      nlohmann::json n;
      n["npc_instance_id"] = inst.npcInstanceId;
      n["npc_template_id"] = inst.templateId;
      n["npc_name"] = inst.npcName;
      n["zone_id"] = inst.zoneId;
      n["x"] = inst.x;
      n["y"] = inst.y;
      n["z"] = inst.z;
      n["yaw"] = inst.yaw;
      n["current_health"] = inst.currentHealth;
      n["max_health"] = inst.maxHealth;
      d["npcs"].push_back(n);
    }
    d["count"] = d["npcs"].size();
    return d;
  });

  registry.registerCommand("reload_game_rates", [&server](const nlohmann::json&) {
    server.reloadGameRates();
    nlohmann::json d;
    d["reloaded"] = true;
    double expM = 1.0;
    double dropM = 1.0;
    if (auto* exp = server.getExperienceService()) expM = exp->getExpMultiplier();
    if (auto* loot = server.getLootService()) dropM = loot->getDropMultiplier();
    d["exp_multiplier"] = expM;
    d["drop_multiplier"] = dropM;
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  registry.registerCommand("reload_skills", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* combat = server.getCombatCoreEngine();
    const bool ok = combat && combat->reloadSkills();
    d["ok"] = ok;
    d["reloaded"] = ok;
    d["zone_id"] = server.getConfig().zoneId;
    if (!ok) d["message"] = "CombatCoreEngine/SkillService indisponível";
    return d;
  });

  registry.registerCommand("reload_loot", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* loot = server.getLootService();
    if (loot) {
      loot->loadFromDatabase();
      d["ok"] = true;
      d["reloaded"] = true;
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "LootService indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // EXP zones (exp_zones): a recarga roda no próximo tick da zone (até ~1 s), na thread do tick.
  registry.registerCommand("reload_exp_zones", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* expZones = server.getExpZoneManager();
    if (expZones) {
      expZones->requestReload();
      d["ok"] = true;
      d["reloaded"] = true;
      d["scheduled"] = true;
      d["loaded_before"] = expZones->loadedCount();
      d["message"] = "recarga agendada para o próximo tick";
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "ExpZoneManager indisponível (zone sem MySQL?)";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Arena, etapa A (viagem entre mapas). Teste antes da fila: o GM leva o player ao servidor de
  // arena e o traz de volta. Só agenda (worker da troca); o resultado chega ao cliente no 144.
  auto arenaTravel = [&server](const nlohmann::json& args, bool toArena) {
    const uint32_t playerId = args.value("player_id", 0u);
    nlohmann::json d;
    d["player_id"] = playerId;
    d["zone_id"] = server.getConfig().zoneId;
    auto* transfer = server.getChannelTransfer();
    std::string why;
    if (playerId == 0) {
      why = "informe player_id";
    } else if (!transfer) {
      why = "troca de canal desligada nesta zone";
    } else {
      why = transfer->requestArenaTravel(playerId, toArena);
    }
    d["ok"] = why.empty();
    d["scheduled"] = why.empty();
    d["message"] = why.empty() ? (toArena ? "viagem à arena agendada" : "volta da arena agendada") : why;
    return d;
  };
  registry.registerCommand("arena_travel_test", [arenaTravel](const nlohmann::json& args) {
    return arenaTravel(args, true);
  });
  registry.registerCommand("arena_travel_return", [arenaTravel](const nlohmann::json& args) {
    return arenaTravel(args, false);
  });

  // Arena, etapa B (partidas). Só o servidor de arena aceita; os jogadores precisam estar nele
  // (arena_travel_test antes). team_a/team_b: array de ids ou "12,34".
  auto readIds = [](const nlohmann::json& v) {
    std::vector<uint32_t> out;
    auto push = [&out](uint64_t id) {
      if (id > 0 && id <= 0xFFFFFFFFull && out.size() < 5) out.push_back(static_cast<uint32_t>(id));
    };
    if (v.is_array()) {
      for (const auto& e : v) {
        if (e.is_number_unsigned() || e.is_number_integer()) push(e.get<uint64_t>());
        else if (e.is_string()) push(std::strtoull(e.get<std::string>().c_str(), nullptr, 10));
      }
    } else if (v.is_string()) {
      const std::string s = v.get<std::string>();
      size_t start = 0;
      while (start <= s.size()) {
        const size_t comma = s.find(',', start);
        const std::string part = s.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        push(std::strtoull(part.c_str(), nullptr, 10));
        if (comma == std::string::npos) break;
        start = comma + 1;
      }
    }
    return out;
  };
  registry.registerCommand("arena_test_match", [&server, readIds](const nlohmann::json& args) {
    nlohmann::json d;
    d["zone_id"] = server.getConfig().zoneId;
    auto* arena = server.getArenaService();
    if (!arena) {
      d["ok"] = false;
      d["message"] = "ArenaService indisponível (zone sem MySQL?)";
      return d;
    }
    const auto mode = static_cast<uint8_t>(std::min<uint32_t>(args.value("mode", 1u), 255u));
    auto teamA = readIds(args.contains("team_a") ? args["team_a"] : nlohmann::json());
    auto teamB = readIds(args.contains("team_b") ? args["team_b"] : nlohmann::json());
    // Etapa D: bots_a/bots_b completam os times (bot_profile_id 0 = alterna classes; bot_level 0 = perfil).
    const uint32_t botsA = std::min<uint32_t>(args.value("bots_a", 0u), 5u);
    const uint32_t botsB = std::min<uint32_t>(args.value("bots_b", 0u), 5u);
    std::vector<uint32_t> bots;
    auto* botSvc = server.getBotService();
    if (botsA + botsB > 0) {
      if (!botSvc) {
        d["ok"] = false;
        d["message"] = "BotService indisponível (zone sem MySQL?)";
        return d;
      }
      if (teamA.size() + botsA > mode || teamB.size() + botsB > mode) {
        d["ok"] = false;
        d["message"] = "Jogadores + bots passam de " + std::to_string(mode) + " por time.";
        return d;
      }
      Umbra::Zone::BotService::ReserveRequest req;
      req.count = botsA + botsB;
      req.profileId = args.value("bot_profile_id", 0u);
      // Grupo de bots ("" normais, "elite"); bot_profile_id dado tem prioridade.
      req.group = args.value("bot_group", std::string());
      if (req.group != "elite") req.group.clear();
      req.forcedLevel = static_cast<int32_t>(std::min<uint32_t>(args.value("bot_level", 0u), 1000u));
      req.showTag = arena->settingsFor(mode).showBotTag;
      if (auto db = server.getConfig().dbConnector) {
        for (const auto* team : {&teamA, &teamB}) {
          for (uint32_t pid : *team) {
            if (auto lvl = db->executePreparedScalar("SELECT level FROM players WHERE id = ?", {std::to_string(pid)})) {
              req.humanLevels.push_back(static_cast<int32_t>(std::strtol(lvl->c_str(), nullptr, 10)));
            }
          }
        }
      }
      // Fora do mundo de quem está no servidor de arena: a arena leva o bot ao spawn no próximo tick.
      const auto reserved = botSvc->reserve(req, -50000.f, -50000.f, 0.f);
      if (!reserved.ok) {
        d["ok"] = false;
        d["message"] = reserved.message;
        return d;
      }
      bots = reserved.botIds;
      for (size_t i = 0; i < bots.size(); ++i) (i < botsA ? teamA : teamB).push_back(bots[i]);
    }
    const auto res = arena->createMatch(mode, args.value("template_id", 0u), teamA, teamB, true);
    if (!res.ok && botSvc && !bots.empty()) botSvc->release(bots);
    d["ok"] = res.ok;
    d["match_id"] = res.matchId;
    d["message"] = res.message;
    d["bots"] = bots;
    return d;
  });
  registry.registerCommand("arena_bots_status", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* bots = server.getBotService();
    d["ok"] = bots != nullptr;
    d["bots"] = bots ? bots->statusJson() : nlohmann::json::object();
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });
  registry.registerCommand("list_arena_matches", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* arena = server.getArenaService();
    d["ok"] = arena != nullptr;
    d["matches"] = arena ? arena->listJson() : nlohmann::json::array();
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });
  registry.registerCommand("end_arena_match", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    auto* arena = server.getArenaService();
    const uint32_t matchId = args.value("match_id", 0u);
    d["ok"] = arena && matchId > 0 && arena->endMatch(matchId, args.value("reason", std::string()));
    d["match_id"] = matchId;
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });
  registry.registerCommand("reload_arena", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* arena = server.getArenaService();
    if (arena) {
      d["ok"] = arena->reload();
      d["reloaded"] = true;
      if (auto* queue = server.getArenaQueueService()) queue->recheckTables();
      if (auto* bots = server.getBotService()) d["bots_reloaded"] = bots->reload();
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "ArenaService indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Movimentação (docs_main/GUIA_MOVIMENTACAO_REDE_UE561.md): contadores de moves, recusas por
  // motivo e correções 123. Args opcionais: {"player_id":N} e {"reset":true}.
  registry.registerCommand("move_stats", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    auto* mov = server.getMovementServer();
    d["ok"] = mov != nullptr;
    if (mov) {
      uint32_t onlyPlayer = 0;
      if (args.contains("player_id") && args["player_id"].is_number_integer()) {
        const int64_t v = args["player_id"].get<int64_t>();
        if (v > 0 && v <= 0xFFFFFFFFLL) onlyPlayer = static_cast<uint32_t>(v);
      }
      const bool reset = args.value("reset", false);
      d["stats"] = mov->moveStatsJson(onlyPlayer, reset);
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Navmesh (docs_main/GUIA_NAVMESH_UE561.md §6): reler a pasta depois de exportar do editor.
  registry.registerCommand("reload_navmesh", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* nav = server.getNavMeshService();
    d["ok"] = nav != nullptr;
    if (nav) {
      nav->requestReload();
      d["message"] = "recarga agendada (veja nav_status em alguns segundos)";
    } else {
      d["message"] = "navmesh desligada (navmesh.enabled = false)";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });
  registry.registerCommand("nav_status", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* nav = server.getNavMeshService();
    d["ok"] = nav != nullptr;
    if (nav) d["navmesh"] = nav->statusJson();
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });
  // Teste: {"level":"Lvl_Arena_Ring01","from":[x,y,z],"to":[x,y,z],"offset":[x,y,z]} (offset opcional).
  registry.registerCommand("nav_query", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    auto* nav = server.getNavMeshService();
    const std::string level = args.value("level", std::string());
    auto vec = [&args](const char* key, Zone::Nav::NavVec3& out) {
      if (!args.contains(key) || !args[key].is_array() || args[key].size() != 3) return false;
      for (const auto& v : args[key]) {
        if (!v.is_number()) return false;
      }
      out = Zone::Nav::NavVec3{args[key][0].get<float>(), args[key][1].get<float>(), args[key][2].get<float>()};
      return true;
    };
    Zone::Nav::NavVec3 from;
    Zone::Nav::NavVec3 to;
    Zone::Nav::NavVec3 offset;
    if (!nav || level.empty() || !vec("from", from) || !vec("to", to)) {
      d["ok"] = false;
      d["message"] = "use level, from [x,y,z] e to [x,y,z] (offset opcional); navmesh precisa estar ligada";
      return d;
    }
    vec("offset", offset);
    d["ok"] = true;
    d["loaded"] = nav->has(level);
    const auto path = nav->findPath(level, from, to, offset);
    d["path_ok"] = path.ok;
    d["path_partial"] = path.partial;
    nlohmann::json pts = nlohmann::json::array();
    for (const auto& p : path.points) pts.push_back({p.x, p.y, p.z});
    d["path"] = std::move(pts);
    float z = 0.f;
    d["ground_z_from"] = nav->groundZ(level, from.x, from.y, from.z, z, offset) ? nlohmann::json(z) : nlohmann::json();
    d["line_of_sight"] = nav->hasLineOfSight(level, from, to, offset);
    return d;
  });

  // Missões de guilda: Manager editou modelos → a zone relê missões/membros no próximo evento.
  registry.registerCommand("reload_guild_missions", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* missions = server.getGuildMissionService();
    if (missions) {
      missions->invalidate();
      d["ok"] = true;
      d["reloaded"] = true;
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "GuildMissionService indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Instâncias (etapa 4): moldes + NPCs dos moldes. Cópias abertas mantêm os NPCs já clonados.
  registry.registerCommand("reload_instances", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* instances = server.getInstanceManager();
    if (instances) {
      d["templates"] = instances->reload();
      d["ok"] = true;
      d["reloaded"] = true;
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "InstanceManager indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Chefes com fases (etapa 5b): configs, fases, skills e adds. Chefes já em combate seguem a config nova
  // na próxima troca de fase.
  // Fórmulas de combate (crítico, duplo, acerto, defesa, atributo, variação): combat_formula_settings.
  registry.registerCommand("reload_combat_formulas", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* engine = server.getCombatCoreEngine();
    if (engine) {
      d["ok"] = engine->reloadCombatFormulas();
      d["reloaded"] = true;
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "CombatCoreEngine indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Conjuntos de equipamento: item_sets/item_set_items/item_set_bonuses. Recalcula quem está online.
  registry.registerCommand("reload_item_sets", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* engine = server.getCombatCoreEngine();
    if (engine) {
      d["ok"] = engine->reloadItemSets();
      d["reloaded"] = d["ok"];
      if (!d["ok"].get<bool>()) d["message"] = "Tabelas de conjunto ausentes (add_item_sets.sql)";
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "CombatCoreEngine indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // PvP e duelo (etapa 6): pvp_settings. Duelos em andamento seguem com o raio/tempo antigos.
  registry.registerCommand("reload_pvp_settings", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* duel = server.getDuelService();
    if (duel) {
      d["ok"] = duel->reload();
      d["reloaded"] = true;
      d["open_world_pvp"] = duel->openWorldPvp();
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "DuelService indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  registry.registerCommand("reload_boss_configs", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* boss = server.getBossController();
    if (boss) {
      d["bosses"] = boss->reload();
      d["ok"] = true;
      d["reloaded"] = true;
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "BossController indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  registry.registerCommand("list_instances", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* instances = server.getInstanceManager();
    d["ok"] = instances != nullptr;
    d["instances"] = instances ? instances->listJson() : nlohmann::json::array();
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  registry.registerCommand("close_instance", [&server](const nlohmann::json& args) {
    nlohmann::json d;
    auto* instances = server.getInstanceManager();
    const uint32_t instanceId = args.value("instance_id", 0u);
    d["ok"] = instances && instanceId > 0 && instances->closeInstance(instanceId, args.value("reason", std::string()));
    d["instance_id"] = instanceId;
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Itens consumíveis (stats_json/cooldown) usados pela zone no opcode 127 e pelo elemental.
  registry.registerCommand("reload_consumables", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* consumables = server.getConsumableService();
    if (consumables) {
      consumables->loadTemplates();
      d["ok"] = true;
      d["reloaded"] = true;
      d["templates"] = consumables->templateCount();
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "ConsumableService indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });

  // Manager > Companheiros > Recarregar no Zone. Quem já invocou mantém o visual até reinvocar;
  // a regra de coleta (raio/delay) passa a valer na hora.
  registry.registerCommand("reload_companions", [&server](const nlohmann::json&) {
    nlohmann::json d;
    auto* companions = server.getCompanionService();
    if (companions) {
      companions->loadTemplates();
      d["ok"] = true;
      d["reloaded"] = true;
      d["templates"] = companions->templateCount();
    } else {
      d["ok"] = false;
      d["reloaded"] = false;
      d["message"] = "CompanionService indisponível";
    }
    d["zone_id"] = server.getConfig().zoneId;
    return d;
  });
}

void registerWorldCommands(CommandRegistry& registry, World::WorldServer& server) {
  registry.registerCommand("time_info", [&server](const nlohmann::json&) {
    nlohmann::json d;
    d["game_time"] = server.getTimeManager().getGameTime();
    d["delta_time"] = server.getTimeManager().getDeltaTime();
    return d;
  });

  registry.registerCommand("events", [&server](const nlohmann::json&) {
    nlohmann::json d;
    d["running"] = server.isRunning();
    d["tick_rate"] = server.getConfig().tickRate;
    return d;
  });
}

void registerChatCommands(CommandRegistry& registry, Chat::ChatServer& server) {
  registry.registerCommand("channels", [&server](const nlohmann::json&) {
    nlohmann::json d;
    d["channel_count"] = server.getChannelManager().getChannelCount();
    d["port"] = server.getConfig().port;
    return d;
  });

  registry.registerCommand("recent_messages", [&server](const nlohmann::json& args) {
    (void)args;
    (void)server;
    nlohmann::json d;
    d["messages"] = nlohmann::json::array();
    d["note"] = "message history not persisted yet";
    return d;
  });
}

}  // namespace Admin
}  // namespace Umbra
