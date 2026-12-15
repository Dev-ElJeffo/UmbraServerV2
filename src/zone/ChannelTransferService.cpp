// ChannelTransferService.cpp — presença e troca de canal (Fase 1, docs_main/PLANO_CANAIS_WORLD.md).

#include "ChannelTransferService.hpp"

#include "core/Logger.hpp"
#include "core/Timer.hpp"
#include "database/MySQLConnector.hpp"
#include "zone/ChannelDirectory.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "zone/DuelService.hpp"

#include <openssl/rand.h>
#include <openssl/sha.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <future>
#include <unordered_set>

namespace Umbra {
namespace Zone {

namespace {

using TxStep = Database::MySQLConnector::TxStep;
using WriteResult = Database::MySQLConnector::WriteResult;

uint32_t toU32(const std::string& s, uint32_t def = 0) {
  try {
    return s.empty() ? def : static_cast<uint32_t>(std::stoul(s));
  } catch (...) {
    return def;
  }
}

int64_t toI64(const std::string& s, int64_t def = 0) {
  try {
    return s.empty() ? def : static_cast<int64_t>(std::stoll(s));
  } catch (...) {
    return def;
  }
}

float toF(const std::string& s) {
  try {
    return s.empty() ? 0.f : std::stof(s);
  } catch (...) {
    return 0.f;
  }
}

std::string fstr(float v) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.2f", static_cast<double>(v));
  return buf;
}

// Servidor "vivo" visto do SQL (alias g = game_servers).
const char* kAliveSql =
    "(g.state IN ('online', 'draining') AND g.last_heartbeat IS NOT NULL "
    "AND g.last_heartbeat > NOW(3) - INTERVAL 15 SECOND)";

}  // namespace

ChannelTransferService::ChannelTransferService(Deps deps) : deps_(std::move(deps)) {
  serverId_ = deps_.directory ? deps_.directory->serverId() : 0;
}

ChannelTransferService::~ChannelTransferService() { stopWorker(); }

// ---------------------------------------------------------------------------
// Ciclo de vida
// ---------------------------------------------------------------------------

void ChannelTransferService::start() {
  auto& log = Core::Logger::getInstance();
  if (!deps_.db || !deps_.movement || serverId_ == 0) {
    log.warn("[ChannelTransfer] sem banco/diretório: canais desligados (zone de canal único)");
    return;
  }
  if (deps_.db->executeQuery("SHOW COLUMNS FROM players LIKE 'presence_epoch'").empty()) {
    log.error("[ChannelTransfer] players.presence_epoch ausente: rode add_players_presence_fields.sql. "
              "Canais desligados.");
    return;
  }

  hasArenaTravel_ = !deps_.db->executeQuery("SHOW TABLES LIKE 'arena_travel'").empty();

  // Crash anterior deste mesmo servidor: ninguém está online aqui agora.
  uint64_t orphans = 0;
  deps_.db->executePreparedUpdate(
      "UPDATE players SET current_server_id = NULL, transfer_state = 'none', transfer_to_server_id = NULL, "
      "transfer_started_at = NULL WHERE current_server_id = ? AND transfer_state <> 'released'",
      {std::to_string(serverId_)}, orphans);
  if (orphans > 0) {
    log.warn("[ChannelTransfer] {} presença(s) órfã(s) do server_id={} liberada(s) (encerramento anterior sem release)",
             orphans, serverId_);
  }

  PresenceHooks hooks;
  hooks.consumeTicket = [this](uint32_t cid, uint32_t accountId, uint32_t sv, const std::string& ticket,
                               const std::string& ip) { return consumeTicket(cid, accountId, sv, ticket, ip); };
  hooks.claim = [this](uint32_t playerId, uint32_t accountId, bool viaTicket) {
    return claim(playerId, accountId, viaTicket);
  };
  hooks.release = [this](uint32_t playerId, const PlayerExitSnapshot& exit) {
    Job job;
    job.kind = JobKind::Release;
    job.playerId = playerId;
    job.exit = exit;
    enqueue(std::move(job));
  };
  hooks.channelList = [this](uint32_t playerId, uint32_t cid) {
    Job job;
    job.kind = JobKind::ChannelList;
    job.playerId = playerId;
    job.cid = cid;
    enqueue(std::move(job));
  };
  hooks.leaveCheck = [this](uint32_t playerId, uint32_t cid, uint8_t phase) {
    Job job;
    job.kind = JobKind::LeaveCheck;
    job.playerId = playerId;
    job.cid = cid;
    job.reason = phase;
    enqueue(std::move(job));
  };
  hooks.channelSwitch = [this](uint32_t playerId, uint32_t cid, uint32_t accountId, uint32_t sv, uint32_t target,
                               uint8_t reason) {
    Job job;
    job.kind = JobKind::Switch;
    job.playerId = playerId;
    job.cid = cid;
    job.accountId = accountId;
    job.sessionVersion = sv;
    job.targetServerId = target;
    job.reason = reason;
    job.ip = deps_.movement->clientAddress(cid);
    enqueue(std::move(job));
  };
  deps_.movement->setPresenceHooks(std::move(hooks));

  running_ = true;
  worker_ = std::thread([this] { workerLoop(); });
  log.info("[ChannelTransfer] ativo (server_id={}, mapa={}, canal={})", serverId_, deps_.directory->mapId(),
           deps_.directory->channelNo());
}

void ChannelTransferService::stopWorker() {
  if (!running_.exchange(false)) return;
  queueCv_.notify_all();
  if (worker_.joinable()) worker_.join();
}

void ChannelTransferService::releaseAllOnShutdown() {
  if (!deps_.db || !deps_.movement || serverId_ == 0) return;
  // Quem ainda aguardava liberação (desconectou em combate etc.).
  std::deque<Job> pending;
  {
    std::lock_guard<std::mutex> lock(queueMu_);
    pending.swap(queue_);
  }
  size_t released = 0;
  for (auto& job : pending) {
    if (job.kind == JobKind::Release && handleRelease(job, true)) ++released;
  }
  // Quem ainda está no mundo.
  for (const auto& [pid, st] : deps_.movement->getPlayerStates()) {
    Job job;
    job.kind = JobKind::Release;
    job.playerId = pid;
    job.exit.x = st.instanceId != 0 ? st.instExitX : st.x;
    job.exit.y = st.instanceId != 0 ? st.instExitY : st.y;
    job.exit.z = st.instanceId != 0 ? st.instExitZ : st.z;
    job.exit.yaw = st.yaw;
    job.exit.valid = (job.exit.x != 0.f || job.exit.y != 0.f || job.exit.z != 0.f);
    if (handleRelease(job, true)) ++released;
  }
  Core::Logger::getInstance().info("[ChannelTransfer] desligamento: {} presença(s) liberada(s)", released);
}

void ChannelTransferService::enqueue(Job job) {
  if (!running_) return;
  {
    std::lock_guard<std::mutex> lock(queueMu_);
    if (queue_.size() >= 4096 && job.kind != JobKind::Release) {
      return;  // flood: a liberação nunca é descartada (segura a presença)
    }
    queue_.push_back(std::move(job));
  }
  queueCv_.notify_one();
}

void ChannelTransferService::workerLoop() {
  while (running_) {
    std::vector<Job> ready;
    {
      std::unique_lock<std::mutex> lock(queueMu_);
      int64_t now = Core::steadyNowMs();
      int64_t nextDue = now + 1000;
      for (const auto& j : queue_) {
        if (j.dueMs > now) nextDue = (std::min)(nextDue, j.dueMs);
      }
      const bool anyReady = std::any_of(queue_.begin(), queue_.end(), [now](const Job& j) { return j.dueMs <= now; });
      if (!anyReady) {
        queueCv_.wait_for(lock, std::chrono::milliseconds((std::max<int64_t>)(1, nextDue - now)));
      }
      now = Core::steadyNowMs();
      for (auto it = queue_.begin(); it != queue_.end();) {
        if (it->dueMs <= now) {
          ready.push_back(std::move(*it));
          it = queue_.erase(it);
        } else {
          ++it;
        }
      }
    }
    for (auto& job : ready) {
      try {
        runJob(job);
      } catch (const std::exception& e) {
        Core::Logger::getInstance().error("[ChannelTransfer] exceção no job {}: {}", static_cast<int>(job.kind),
                                          e.what());
      }
    }
    const int64_t now = Core::steadyNowMs();
    if (now - lastSessionPollMs_ >= kSessionPollSeconds * 1000) {
      lastSessionPollMs_ = now;
      pollSessionVersions();
    }
    if (now - lastCleanupMs_ >= 3600 * 1000) {
      lastCleanupMs_ = now;
      periodicCleanup();
    }
  }
}

void ChannelTransferService::runJob(Job& job) {
  switch (job.kind) {
    case JobKind::ChannelList:
      handleChannelList(job);
      break;
    case JobKind::Switch:
      handleSwitch(job);
      break;
    case JobKind::Release:
      handleRelease(job, false);
      break;
    case JobKind::SecurityEvent:
      writeSecurityEvent(job);
      break;
    case JobKind::CloseClient:
      deps_.movement->closeClient(job.cid);
      break;
    case JobKind::LeaveCheck:
      handleLeaveCheck(job);
      break;
    case JobKind::ArenaTravel:
      handleArenaTravel(job);
      break;
  }
}

bool ChannelTransferService::isArenaHost() const {
  return deps_.directory != nullptr && deps_.directory->isArenaHost();
}

std::string ChannelTransferService::requestArenaTravel(uint32_t playerId, bool toArena) {
  if (!running_) return "troca de canal desligada nesta zone (sem banco ou sem game_servers)";
  if (!deps_.directory || !deps_.directory->hasTravelColumns()) {
    return "game_servers sem as colunas da viagem: rode add_game_servers_arena.sql";
  }
  if (!hasArenaTravel_) return "tabela arena_travel ausente: rode add_game_servers_arena.sql";
  if (deps_.movement->getClientIdForPlayer(playerId) == 0) return "player não está conectado nesta zone";
  if (toArena && isArenaHost()) return "esta zone já é o servidor de arena";
  if (!toArena && !isArenaHost()) return "esta zone não é o servidor de arena";
  Job job;
  job.kind = JobKind::ArenaTravel;
  job.playerId = playerId;
  job.reason = toArena ? 1 : 0;
  enqueue(std::move(job));
  return std::string();
}

// ---------------------------------------------------------------------------
// Presença (síncrono)
// ---------------------------------------------------------------------------

uint32_t ChannelTransferService::epochOf(uint32_t playerId) {
  std::lock_guard<std::mutex> lock(epochMu_);
  auto it = epochByPlayer_.find(playerId);
  return it != epochByPlayer_.end() ? it->second : 0;
}

void ChannelTransferService::setEpoch(uint32_t playerId, uint32_t epoch) {
  std::lock_guard<std::mutex> lock(epochMu_);
  epochByPlayer_[playerId] = epoch;
}

void ChannelTransferService::clearEpoch(uint32_t playerId, uint32_t epoch) {
  std::lock_guard<std::mutex> lock(epochMu_);
  auto it = epochByPlayer_.find(playerId);
  if (it != epochByPlayer_.end() && it->second == epoch) epochByPlayer_.erase(it);
}

PresenceClaim ChannelTransferService::claim(uint32_t playerId, uint32_t accountId, bool viaTicket) {
  PresenceClaim out;
  out.result = PresenceClaim::Result::Error;
  auto& log = Core::Logger::getInstance();
  if (!deps_.db || !deps_.db->isConnected()) return out;
  const std::string sid = std::to_string(serverId_);
  const std::string pid = std::to_string(playerId);

  // Arena (etapa A): no servidor de arena só se entra com ticket de viagem. Login direto (URL
  // copiada, cliente modificado) é recusado; o próximo login normal cai no canal de origem.
  if (!viaTicket && isArenaHost()) {
    log.warn("[ChannelTransfer] player {}: entrada sem ticket recusada no servidor de arena", playerId);
    out.result = PresenceClaim::Result::Busy;
    return out;
  }

  if (!viaTicket) {
    const bool alreadyHere = deps_.movement->getClientIdForPlayer(playerId) != 0;
    if (!alreadyHere && deps_.directory &&
        (deps_.directory->isDraining() || deps_.movement->onlinePlayerCount() >= deps_.directory->hardCap())) {
      out.result = PresenceClaim::Result::Full;
      return out;
    }
    uint64_t affected = 0;
    const std::string sql =
        std::string(
            "UPDATE players p LEFT JOIN game_servers g ON g.server_id = p.current_server_id "
            "SET p.current_server_id = ?, p.presence_epoch = p.presence_epoch + 1, p.transfer_state = 'none', "
            "p.transfer_to_server_id = NULL, p.transfer_started_at = NULL "
            "WHERE p.id = ? AND p.account_id = ? AND ("
            " (p.transfer_state = 'none' AND (p.current_server_id IS NULL OR p.current_server_id = ? "
            "   OR g.server_id IS NULL OR NOT ") +
        kAliveSql +
        "))"
        " OR (p.transfer_state = 'released' AND (p.transfer_started_at IS NULL "
        "   OR p.transfer_started_at < NOW(3) - INTERVAL 35 SECOND))"
        " OR (p.transfer_state = 'saving' AND (p.transfer_started_at IS NULL "
        "   OR p.transfer_started_at < NOW(3) - INTERVAL 60 SECOND OR g.server_id IS NULL OR NOT " +
        kAliveSql + ")))";
    if (!deps_.db->executePreparedUpdate(sql, {sid, pid, std::to_string(accountId), sid}, affected)) {
      return out;  // Error
    }
    if (affected == 0) {
      out.result = PresenceClaim::Result::Busy;
      return out;
    }
  }

  auto rows = deps_.db->executePreparedQuery(
      "SELECT presence_epoch, pos_x, pos_y, pos_z FROM players WHERE id = ? AND current_server_id = ? LIMIT 1",
      {pid, sid});
  if (rows.empty() || rows[0].size() < 4) {
    out.result = PresenceClaim::Result::Busy;  // perdeu a corrida para outro servidor
    return out;
  }
  setEpoch(playerId, toU32(rows[0][0]));
  out.result = PresenceClaim::Result::Ok;
  out.hasAnchor = true;
  out.anchorX = toF(rows[0][1]);
  out.anchorY = toF(rows[0][2]);
  out.anchorZ = toF(rows[0][3]);
  if (viaTicket && isArenaHost()) {
    // A posição do banco é a da origem (outro mapa): aqui vale o ponto de chegada do servidor.
    // Sem ponto cadastrado, o cliente nasce no PlayerStart do level (sem âncora).
    const auto self = deps_.directory->selfInfo();
    const bool hasArrival = self && (self->arrivalX != 0.f || self->arrivalY != 0.f || self->arrivalZ != 0.f);
    out.hasAnchor = hasArrival;
    out.anchorX = hasArrival ? self->arrivalX : 0.f;
    out.anchorY = hasArrival ? self->arrivalY : 0.f;
    out.anchorZ = hasArrival ? self->arrivalZ : 0.f;
  } else if (viaTicket && hasArenaTravel_) {
    // Voltou da arena (ou trocou de canal normal): a viagem acabou.
    uint64_t n = 0;
    deps_.db->executePreparedUpdate("DELETE FROM arena_travel WHERE player_id = ?", {pid}, n);
  }

  // Runtime state (C07): cooldowns e marca de combate continuam valendo aqui.
  auto rt = deps_.db->executePreparedQuery(
      "SELECT COALESCE(cooldowns_json, ''), combat_until_ms FROM player_runtime_state WHERE player_id = ? LIMIT 1",
      {pid});
  if (!rt.empty() && rt[0].size() >= 2 && deps_.combat) {
    deps_.combat->importSkillCooldownsJson(playerId, rt[0][0]);
    deps_.combat->restorePlayerCombatUntilMs(playerId, toI64(rt[0][1]));
  }
  log.info("[ChannelTransfer] presença: player {} entrou no server_id={} (epoch={}, ticket={})", playerId, serverId_,
           rows[0][0], viaTicket);
  return out;
}

uint32_t ChannelTransferService::consumeTicket(uint32_t cid, uint32_t accountId, uint32_t sessionVersion,
                                               const std::string& ticket, const std::string& ip) {
  (void)cid;
  if (!deps_.db || !deps_.db->isConnected() || accountId == 0 || ticket.size() != kTransferTicketHexLen) return 0;
  const std::string hash = sha256Hex(ticket);
  auto rows = deps_.db->executePreparedQuery(
      "SELECT player_id, from_server_id FROM transfer_tickets WHERE ticket_hash = ? AND account_id = ? LIMIT 1",
      {hash, std::to_string(accountId)});
  if (rows.empty() || rows[0].size() < 2) {
    securityEvent(accountId, 0, "ticket_invalid", "ticket inexistente ou de outra conta", ip);
    return 0;
  }
  const uint32_t playerId = toU32(rows[0][0]);
  const std::string fromSid = rows[0][1];
  // C15: o destino confere o limite rígido de novo (a origem viu um CCU de até 5 s atrás).
  if (deps_.directory && deps_.movement->onlinePlayerCount() >= deps_.directory->hardCap()) {
    securityEvent(accountId, playerId, "ticket_full", "destino lotado na chegada", ip);
    return 0;
  }
  const std::string sid = std::to_string(serverId_);
  const std::string pid = std::to_string(playerId);
  std::vector<TxStep> steps;
  steps.push_back(TxStep{"UPDATE transfer_tickets SET consumed_at = NOW(3) WHERE ticket_hash = ? AND account_id = ? "
                         "AND player_id = ? AND session_version = ? AND to_server_id = ? AND consumed_at IS NULL "
                         "AND expires_at > NOW(3)",
                         {hash, std::to_string(accountId), pid, std::to_string(sessionVersion), sid},
                         1});
  // C18: a presença só passa se o ticket veio de quem tinha o personagem (released -> este servidor).
  steps.push_back(TxStep{"UPDATE players SET current_server_id = ?, presence_epoch = presence_epoch + 1, "
                         "transfer_state = 'none', transfer_to_server_id = NULL, transfer_started_at = NULL, "
                         "last_channel_switch_at = NOW(3) WHERE id = ? AND account_id = ? AND transfer_state = 'released' "
                         "AND transfer_to_server_id = ? AND current_server_id = ?",
                         {sid, pid, std::to_string(accountId), sid, fromSid},
                         1});
  int failedStep = -1;
  const WriteResult r = deps_.db->executePreparedTransaction(steps, failedStep);
  if (r != WriteResult::Ok) {
    // Reuso, vencido, session_version velho, destino errado ou estado da troca inválido.
    securityEvent(accountId, playerId, "ticket_rejected",
                  "passo=" + std::to_string(failedStep) + " resultado=" + std::to_string(static_cast<int>(r)), ip);
    return 0;
  }
  Core::Logger::getInstance().info("[ChannelTransfer] ticket consumido: player {} chegou de server_id={}", playerId,
                                   fromSid);
  return playerId;
}

// ---------------------------------------------------------------------------
// Worker: lista, troca, liberação
// ---------------------------------------------------------------------------

void ChannelTransferService::handleChannelList(const Job& job) {
  if (!deps_.directory) return;
  std::unordered_map<uint32_t, uint8_t> flagsByServer;
  const std::string pid = std::to_string(job.playerId);
  auto addFlags = [&](const std::vector<std::vector<std::string>>& rows, uint8_t flag) {
    for (const auto& r : rows) {
      if (!r.empty()) flagsByServer[toU32(r[0])] |= flag;
    }
  };
  addFlags(deps_.db->executePreparedQuery(
               "SELECT DISTINCT p.current_server_id FROM party_members a "
               "JOIN party_members b ON b.party_id = a.party_id JOIN players p ON p.id = b.player_id "
               "WHERE a.player_id = ? AND b.player_id <> ? AND p.current_server_id IS NOT NULL",
               {pid, pid}),
           kChannelFlagParty);
  addFlags(deps_.db->executePreparedQuery(
               "SELECT DISTINCT p.current_server_id FROM guild_members a "
               "JOIN guild_members b ON b.guild_id = a.guild_id JOIN players p ON p.id = b.player_id "
               "WHERE a.player_id = ? AND b.player_id <> ? AND p.current_server_id IS NOT NULL",
               {pid, pid}),
           kChannelFlagGuild);
  // C22: amigo só aparece se não bloqueou o jogador.
  addFlags(deps_.db->executePreparedQuery(
               "SELECT DISTINCT p.current_server_id FROM friends f "
               "JOIN players p ON p.id = (CASE WHEN f.player1_id = ? THEN f.player2_id ELSE f.player1_id END) "
               "WHERE (f.player1_id = ? OR f.player2_id = ?) AND p.current_server_id IS NOT NULL "
               "AND NOT EXISTS (SELECT 1 FROM blocked_players bp WHERE bp.player_id = p.id AND bp.blocked_player_id = ?)",
               {pid, pid, pid, pid}),
           kChannelFlagFriend);

  std::vector<ChannelListEntry> entries;
  for (const auto& c : deps_.directory->channels()) {
    const bool self = c.serverId == serverId_;
    if (!c.enabled || (!self && (!c.alive || c.buildVersion != deps_.directory->buildVersion()))) continue;
    ChannelListEntry e;
    e.serverId = c.serverId;
    e.channelNo = c.channelNo;
    const uint32_t ccu = self ? deps_.movement->onlinePlayerCount() : c.ccu;
    e.load = (c.state == "draining") ? static_cast<uint8_t>(ChannelLoad::Full)
                                     : ChannelDirectory::loadBand(ccu, c.softCap, c.hardCap);
    auto fIt = flagsByServer.find(c.serverId);
    e.flags = fIt != flagsByServer.end() ? fIt->second : 0;
    e.isCurrent = self ? 1 : 0;
    entries.push_back(e);
  }
  deps_.movement->sendBinaryToClient(job.cid, encodeChannelList(entries));
}

bool ChannelTransferService::validateSwitchReason(uint32_t playerId, uint32_t targetServerId, uint8_t reason) {
  const std::string pid = std::to_string(playerId);
  const std::string tid = std::to_string(targetServerId);
  std::vector<std::vector<std::string>> rows;
  switch (static_cast<ChannelSwitchReason>(reason)) {
    case ChannelSwitchReason::Party:
      rows = deps_.db->executePreparedQuery(
          "SELECT 1 FROM party_members a JOIN party_members b ON b.party_id = a.party_id "
          "JOIN players p ON p.id = b.player_id WHERE a.player_id = ? AND b.player_id <> ? "
          "AND p.current_server_id = ? LIMIT 1",
          {pid, pid, tid});
      break;
    case ChannelSwitchReason::Guild:
      rows = deps_.db->executePreparedQuery(
          "SELECT 1 FROM guild_members a JOIN guild_members b ON b.guild_id = a.guild_id "
          "JOIN players p ON p.id = b.player_id WHERE a.player_id = ? AND b.player_id <> ? "
          "AND p.current_server_id = ? LIMIT 1",
          {pid, pid, tid});
      break;
    case ChannelSwitchReason::Friend:
      rows = deps_.db->executePreparedQuery(
          "SELECT 1 FROM friends f "
          "JOIN players p ON p.id = (CASE WHEN f.player1_id = ? THEN f.player2_id ELSE f.player1_id END) "
          "WHERE (f.player1_id = ? OR f.player2_id = ?) AND p.current_server_id = ? "
          "AND NOT EXISTS (SELECT 1 FROM blocked_players bp WHERE bp.player_id = p.id AND bp.blocked_player_id = ?) "
          "LIMIT 1",
          {pid, pid, pid, tid, pid});
      break;
    default:
      return false;
  }
  return !rows.empty();
}

bool ChannelTransferService::isInActiveTrade(uint32_t playerId) {
  const std::string pid = std::to_string(playerId);
  auto rows = deps_.db->executePreparedQuery(
      "SELECT 1 FROM trade_sessions WHERE (player1_id = ? OR player2_id = ?) AND status = 'active' LIMIT 1",
      {pid, pid});
  return !rows.empty();
}

void ChannelTransferService::handleSwitch(const Job& job) {
  const uint32_t playerId = job.playerId;
  auto deny = [&](ChannelSwitchStatus st, uint16_t cooldownS, const std::string& why) {
    sendSwitchResult(job.cid, st, cooldownS);
    securityEvent(job.accountId, playerId, "switch_denied",
                  why + " alvo=" + std::to_string(job.targetServerId), job.ip);
  };

  // Ainda é este client e este personagem?
  if (deps_.movement->getClientIdForPlayer(playerId) != job.cid) return;
  PlayerStateNet st;
  if (!deps_.movement->tryGetPlayerState(playerId, st)) return;
  // Arena: dentro do servidor de arena não há troca de canal (a saída é pela volta da partida).
  if (isArenaHost()) {
    sendSwitchResult(job.cid, ChannelSwitchStatus::Busy, 0);
    return;
  }

  // Destino (C17/C20): só canais do diretório, mesmo mapa, vivos, online e do mesmo build.
  auto target = deps_.directory ? deps_.directory->findChannel(job.targetServerId) : std::nullopt;
  if (!target || target->serverId == serverId_ || !target->enabled || !target->alive || target->state != "online" ||
      target->buildVersion != deps_.directory->buildVersion() || target->publicUrl.empty()) {
    deny(ChannelSwitchStatus::TargetOffline, 0, "destino_invalido");
    return;
  }

  // §7: combate, morte, instância, duelo, CC, conjuração, loja e troca.
  {
    uint16_t waitS = 0;
    const ChannelSwitchStatus leave = checkLeaveConditions(playerId, st, waitS);
    if (leave != ChannelSwitchStatus::Ok) {
      sendSwitchResult(job.cid, leave, waitS);
      return;
    }
  }

  // Frequência (C14): 60 s entre trocas e no máximo 10 por hora (depois, 10 min).
  auto freq = deps_.db->executePreparedQuery(
      "SELECT COALESCE(TIMESTAMPDIFF(SECOND, MAX(created_at), NOW(3)), 999999), COUNT(*) FROM transfer_tickets "
      "WHERE account_id = ? AND created_at > NOW(3) - INTERVAL 1 HOUR AND reason <> 4",  // 4 = viagem da arena
      {std::to_string(job.accountId)});
  if (!freq.empty() && freq[0].size() >= 2) {
    const int64_t since = toI64(freq[0][0], 999999);
    const int64_t count = toI64(freq[0][1]);
    if (count > 0 && since < kSwitchCooldownSeconds) {
      sendSwitchResult(job.cid, ChannelSwitchStatus::Cooldown, static_cast<uint16_t>(kSwitchCooldownSeconds - since));
      return;
    }
    if (count >= kSwitchesPerHour && since < kHourlyPenaltySeconds) {
      deny(ChannelSwitchStatus::Cooldown, static_cast<uint16_t>(kHourlyPenaltySeconds - since), "limite_hora");
      return;
    }
  }

  // Lotação (C15/C16): acima do rígido nunca; entre o suave e o rígido só com motivo conferido.
  if (target->ccu >= target->hardCap) {
    sendSwitchResult(job.cid, ChannelSwitchStatus::Full, 0);
    return;
  }
  uint8_t reason = job.reason;
  if (target->ccu >= target->softCap) {
    if (reason == 0 || !validateSwitchReason(playerId, target->serverId, reason)) {
      sendSwitchResult(job.cid, ChannelSwitchStatus::Full, 0);
      return;
    }
  } else if (reason != 0 && !validateSwitchReason(playerId, target->serverId, reason)) {
    reason = 0;  // motivo falso só é registrado como "lista"
  }

  completeTransfer(job, *target, reason, {}, std::string());
}

void ChannelTransferService::handleArenaTravel(const Job& req) {
  auto& log = Core::Logger::getInstance();
  if (!deps_.directory) return;
  const uint32_t playerId = req.playerId;
  const bool toArena = req.reason == 1;
  const std::string pid = std::to_string(playerId);

  // Conexão e sessão atuais do jogador (o pedido veio do admin, não do cliente).
  Job job = req;
  job.cid = deps_.movement->getClientIdForPlayer(playerId);
  if (job.cid == 0) return;
  for (const auto& s : deps_.movement->getAuthenticatedSessions()) {
    if (s.clientId == job.cid) {
      job.accountId = s.accountId;
      job.sessionVersion = s.sessionVersion;
      break;
    }
  }
  if (job.accountId == 0) {
    log.warn("[ChannelTransfer] viagem da arena: player {} sem sessão autenticada", playerId);
    return;
  }
  job.ip = deps_.movement->clientAddress(job.cid);
  PlayerStateNet st;
  if (!deps_.movement->tryGetPlayerState(playerId, st)) return;

  std::optional<ChannelInfo> target;
  std::vector<TxStep> extra;
  if (toArena) {
    if (isArenaHost()) return;
    uint16_t waitS = 0;
    const ChannelSwitchStatus leave = checkLeaveConditions(playerId, st, waitS);
    if (leave != ChannelSwitchStatus::Ok) {
      sendSwitchResult(job.cid, leave, waitS);
      log.info("[ChannelTransfer] viagem à arena do player {} recusada (status={})", playerId,
               static_cast<int>(leave));
      return;
    }
    target = deps_.directory->pickArenaHost();
    if (target) {
      extra.push_back(TxStep{"INSERT INTO arena_travel (player_id, origin_server_id, origin_map_id, arena_server_id) "
                             "VALUES (?, ?, ?, ?) ON DUPLICATE KEY UPDATE origin_server_id = VALUES(origin_server_id), "
                             "origin_map_id = VALUES(origin_map_id), arena_server_id = VALUES(arena_server_id), "
                             "created_at = NOW(3)",
                             {pid, std::to_string(serverId_), std::to_string(deps_.directory->mapId()),
                              std::to_string(target->serverId)},
                             -1});
    }
  } else {
    if (!isArenaHost()) return;
    // Volta: o canal de onde saiu; se caiu ou lotou, outro canal vivo do mesmo mapa.
    auto rows = deps_.db->executePreparedQuery(
        "SELECT origin_server_id, origin_map_id FROM arena_travel WHERE player_id = ? LIMIT 1", {pid});
    if (!rows.empty() && rows[0].size() >= 2) {
      auto origin = deps_.directory->fetchServer(toU32(rows[0][0]));
      if (origin && origin->alive && origin->state == "online" && origin->enabled && !origin->isArenaHost &&
          origin->buildVersion == deps_.directory->buildVersion() && origin->ccu < origin->hardCap &&
          !origin->publicUrl.empty()) {
        target = origin;
      } else {
        target = deps_.directory->pickChannelOfMap(toU32(rows[0][1]));
      }
    } else {
      log.error("[ChannelTransfer] volta da arena: player {} sem registro em arena_travel", playerId);
    }
  }
  if (!target) {
    sendSwitchResult(job.cid, ChannelSwitchStatus::TargetOffline, 0);
    log.warn("[ChannelTransfer] viagem da arena do player {}: nenhum destino disponível (ida={})", playerId, toArena);
    return;
  }
  // O cliente só troca de level com o level_path cadastrado (Manager → Canais) nos dois mapas.
  const auto self = deps_.directory->selfInfo();
  if (target->levelPath.empty() || !self || self->levelPath.empty()) {
    log.error("[ChannelTransfer] viagem da arena: level_path vazio (origem server_id={} ou destino server_id={}). "
              "Cadastre no Manager → Canais",
              serverId_, target->serverId);
    sendSwitchResult(job.cid, ChannelSwitchStatus::TargetOffline, 0);
    return;
  }
  completeTransfer(job, *target, static_cast<uint8_t>(ChannelSwitchReason::Arena), std::move(extra),
                   target->levelPath);
}

void ChannelTransferService::completeTransfer(const Job& job, const ChannelInfo& targetInfo, uint8_t reason,
                                              std::vector<TxStep> extraSteps, const std::string& levelPath) {
  auto& log = Core::Logger::getInstance();
  const uint32_t playerId = job.playerId;
  const std::string pid = std::to_string(playerId);
  const std::string sid = std::to_string(serverId_);
  const ChannelInfo* target = &targetInfo;

  // 1) Máquina de estados: none -> saving (só quem tem a presença com este epoch).
  const uint32_t epoch = epochOf(playerId);
  uint64_t affected = 0;
  if (epoch == 0 ||
      !deps_.db->executePreparedUpdate(
          "UPDATE players SET transfer_state = 'saving', transfer_to_server_id = ?, transfer_started_at = NOW(3) "
          "WHERE id = ? AND current_server_id = ? AND presence_epoch = ? AND transfer_state = 'none'",
          {std::to_string(target->serverId), pid, sid, std::to_string(epoch)}, affected) ||
      affected != 1) {
    log.warn("[ChannelTransfer] player {}: presença/estado inesperado ao iniciar a troca (epoch={})", playerId, epoch);
    sendSwitchResult(job.cid, ChannelSwitchStatus::Error, 0);
    return;
  }

  // 2) Tira do mundo e congela o client (C06/C09/C11: nada mais é aceito dele aqui).
  PlayerExitSnapshot exit;
  if (!deps_.movement->detachPlayerForTransfer(job.cid, playerId, exit)) {
    Job rel;  // volta para none e libera, sem ticket
    rel.kind = JobKind::Release;
    rel.playerId = playerId;
    enqueue(std::move(rel));
    sendSwitchResult(job.cid, ChannelSwitchStatus::Error, 0);
    return;
  }

  // 3) Barreira (C01): tudo o que o jogador gerou antes já está no banco.
  auto fail = [&](const std::string& why) {
    log.error("[ChannelTransfer] troca do player {} falhou ({}): presença fica em 'saving' até a liberação", playerId,
              why);
    Job rel;
    rel.kind = JobKind::Release;
    rel.playerId = playerId;
    rel.exit = exit;
    enqueue(std::move(rel));
    sendSwitchResult(job.cid, ChannelSwitchStatus::Error, 0);
    Job close;
    close.kind = JobKind::CloseClient;
    close.cid = job.cid;
    close.dueMs = Core::steadyNowMs() + 1000;
    enqueue(std::move(close));
  };
  if (!waitBarrier(kBarrierTimeoutMs)) {
    fail("barreira de gravação não concluiu");
    return;
  }

  // 4) Runtime state + released + ticket numa transação (C07/C19: nunca estado parcial).
  const std::string ticket = randomTicketHex();
  if (ticket.empty()) {
    fail("RAND_bytes falhou");
    return;
  }
  std::vector<TxStep> steps = runtimeStateSteps(playerId, exit);
  for (auto& extra : extraSteps) steps.push_back(std::move(extra));
  steps.push_back(TxStep{"UPDATE players SET transfer_state = 'released', transfer_started_at = NOW(3) "
                         "WHERE id = ? AND current_server_id = ? AND presence_epoch = ? AND transfer_state = 'saving'",
                         {pid, sid, std::to_string(epoch)},
                         1});
  steps.push_back(TxStep{"INSERT INTO transfer_tickets (ticket_hash, account_id, player_id, session_version, "
                         "from_server_id, to_server_id, reason, expires_at, created_ip) "
                         "VALUES (?, ?, ?, ?, ?, ?, ?, NOW(3) + INTERVAL 30 SECOND, ?)",
                         {sha256Hex(ticket), std::to_string(job.accountId), pid, std::to_string(job.sessionVersion),
                          sid, std::to_string(target->serverId), std::to_string(reason), job.ip.substr(0, 45)},
                         1});
  int failedStep = -1;
  if (deps_.db->executePreparedTransaction(steps, failedStep) != WriteResult::Ok) {
    fail("transação do ticket (passo " + std::to_string(failedStep) + ")");
    return;
  }
  clearEpoch(playerId, epoch);

  // 5) Entrega url + ticket (+ level, se for outro mapa) e fecha esta conexão (o cliente reconecta no destino).
  sendSwitchResult(job.cid, ChannelSwitchStatus::Ok, 0, target->publicUrl, ticket, levelPath);
  Job close;
  close.kind = JobKind::CloseClient;
  close.cid = job.cid;
  close.dueMs = Core::steadyNowMs() + 3000;
  enqueue(std::move(close));
  log.info("[ChannelTransfer] player {} liberado para server_id={} (canal {}, motivo={})", playerId,
           target->serverId, target->channelNo, static_cast<int>(reason));
}

ChannelSwitchStatus ChannelTransferService::checkLeaveConditions(uint32_t playerId, const PlayerStateNet& st,
                                                                 uint16_t& seconds) {
  seconds = 0;
  if (deps_.combat) {
    const int64_t until = deps_.combat->getPlayerCombatUntilMs(playerId);
    const int64_t now = Core::epochNowMs();
    if (until > now) {
      seconds = static_cast<uint16_t>((std::min<int64_t>)((until - now + 999) / 1000, 65535));
      return ChannelSwitchStatus::InCombat;
    }
  }
  if (st.isDead || st.instanceId != 0 || (deps_.duel && deps_.duel->isPlayerBusy(playerId)) ||
      deps_.movement->hasPersonalShopOpen(playerId) ||
      (deps_.combat && (deps_.combat->isPlayerCasting(playerId) || !deps_.combat->canPlayerMove(playerId))) ||
      isInActiveTrade(playerId)) {
    return ChannelSwitchStatus::Busy;
  }
  return ChannelSwitchStatus::Ok;
}

ChannelSwitchStatus ChannelTransferService::checkArenaQueueConditions(uint32_t playerId) {
  PlayerStateNet st;
  if (!deps_.movement->tryGetPlayerState(playerId, st)) return ChannelSwitchStatus::Busy;
  uint16_t seconds = 0;
  return checkLeaveConditions(playerId, st, seconds);
}

void ChannelTransferService::handleLeaveCheck(const Job& job) {
  // Voltar à lista de personagens / logout com contagem. A checagem é do servidor (o cliente não sabe
  // a marca de combate). Fechar o jogo no meio continua coberto pelo anti combat-log da liberação.
  if (deps_.movement->getClientIdForPlayer(job.playerId) != job.cid) return;
  PlayerStateNet st;
  if (!deps_.movement->tryGetPlayerState(job.playerId, st)) return;
  uint16_t seconds = 0;
  ChannelSwitchStatus status = checkLeaveConditions(job.playerId, st, seconds);
  if (status == ChannelSwitchStatus::Ok && job.reason == static_cast<uint8_t>(LeaveCheckPhase::Start)) {
    seconds = static_cast<uint16_t>((std::max)(0, (std::min)(deps_.leaveCountdownSec, 60)));
  }
  deps_.movement->sendBinaryToClient(job.cid, encodeLeaveCheckResult(job.reason, status, seconds));
}

std::vector<Database::MySQLConnector::TxStep> ChannelTransferService::runtimeStateSteps(
    uint32_t playerId, const PlayerExitSnapshot& exit) {
  std::vector<TxStep> steps;
  const std::string pid = std::to_string(playerId);
  const std::string cooldowns = deps_.combat ? deps_.combat->exportSkillCooldownsJson(playerId) : "[]";
  const std::string combatUntil =
      std::to_string(deps_.combat ? deps_.combat->getPlayerCombatUntilMs(playerId) : 0);
  // Servidor de arena: a posição e o current_zone do banco continuam os da origem (queda ou crash
  // na arena = próximo login no canal de onde saiu). Só cooldowns e marca de combate são gravados.
  if (exit.valid && !isArenaHost()) {
    steps.push_back(TxStep{"INSERT INTO player_runtime_state (player_id, cooldowns_json, combat_until_ms, pos_x, pos_y, "
                           "pos_z, rot_yaw, saved_at, saved_by_server_id) VALUES (?, ?, ?, ?, ?, ?, ?, NOW(3), ?) "
                           "ON DUPLICATE KEY UPDATE cooldowns_json = VALUES(cooldowns_json), "
                           "combat_until_ms = VALUES(combat_until_ms), pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), "
                           "pos_z = VALUES(pos_z), rot_yaw = VALUES(rot_yaw), saved_at = NOW(3), "
                           "saved_by_server_id = VALUES(saved_by_server_id)",
                           {pid, cooldowns, combatUntil, fstr(exit.x), fstr(exit.y), fstr(exit.z), fstr(exit.yaw),
                            std::to_string(serverId_)},
                           -1});
    steps.push_back(TxStep{"UPDATE players SET pos_x = ?, pos_y = ?, pos_z = ?, current_zone = ? WHERE id = ?",
                           {fstr(exit.x), fstr(exit.y), fstr(exit.z), deps_.zoneName, pid},
                           -1});
  } else {
    steps.push_back(TxStep{"INSERT INTO player_runtime_state (player_id, cooldowns_json, combat_until_ms, saved_at, "
                           "saved_by_server_id) VALUES (?, ?, ?, NOW(3), ?) "
                           "ON DUPLICATE KEY UPDATE cooldowns_json = VALUES(cooldowns_json), "
                           "combat_until_ms = VALUES(combat_until_ms), saved_at = NOW(3), "
                           "saved_by_server_id = VALUES(saved_by_server_id)",
                           {pid, cooldowns, combatUntil, std::to_string(serverId_)},
                           -1});
  }
  return steps;
}

bool ChannelTransferService::handleRelease(Job& job, bool shuttingDown) {
  auto& log = Core::Logger::getInstance();
  const uint32_t playerId = job.playerId;
  // Voltou a este servidor (relog no mesmo canal): o novo vínculo já subiu o epoch.
  if (!shuttingDown && deps_.movement->getClientIdForPlayer(playerId) != 0) return true;

  // Anti combat-log (C06): desconectou em combate, a presença fica aqui até a marca vencer.
  if (!shuttingDown && deps_.combat) {
    const int64_t until = deps_.combat->getPlayerCombatUntilMs(playerId);
    const int64_t now = Core::epochNowMs();
    if (until > now) {
      job.dueMs = Core::steadyNowMs() + (until - now) + 50;
      enqueue(job);
      return false;
    }
  }

  const uint32_t epoch = epochOf(playerId);
  if (epoch == 0) return true;  // presença não é deste servidor (ou já liberada)

  if (!shuttingDown && !waitBarrier(kBarrierTimeoutMs)) {
    ++job.attempts;
    if (job.attempts == 1 || job.attempts % 10 == 0) {
      log.warn("[ChannelTransfer] liberação do player {} aguardando a fila de gravação (tentativa {})", playerId,
               job.attempts);
    }
    job.dueMs = Core::steadyNowMs() + 5000;
    enqueue(job);
    return false;
  }

  std::vector<TxStep> steps = runtimeStateSteps(playerId, job.exit);
  if (isArenaHost() && hasArenaTravel_) {
    // Saiu da arena sem a volta (queda/logout): o próximo login já é na origem.
    steps.push_back(TxStep{"DELETE FROM arena_travel WHERE player_id = ?", {std::to_string(playerId)}, -1});
  }
  steps.push_back(TxStep{"UPDATE players SET current_server_id = NULL, transfer_state = 'none', "
                         "transfer_to_server_id = NULL, transfer_started_at = NULL "
                         "WHERE id = ? AND current_server_id = ? AND presence_epoch = ? "
                         "AND transfer_state IN ('none', 'saving')",
                         {std::to_string(playerId), std::to_string(serverId_), std::to_string(epoch)},
                         -1});
  int failedStep = -1;
  const WriteResult r = deps_.db->executePreparedTransaction(steps, failedStep);
  if (r == WriteResult::Transient && !shuttingDown) {
    job.dueMs = Core::steadyNowMs() + 2000;
    enqueue(job);
    return false;
  }
  if (r != WriteResult::Ok) {
    log.error("[ChannelTransfer] liberação do player {} falhou (passo {}): presença segue presa a este servidor",
              playerId, failedStep);
    return false;
  }
  clearEpoch(playerId, epoch);
  log.info("[ChannelTransfer] presença do player {} liberada (server_id={})", playerId, serverId_);
  return true;
}

bool ChannelTransferService::waitBarrier(int timeoutMs) {
  if (!deps_.combat) return true;
  auto done = std::make_shared<std::promise<void>>();
  auto fut = done->get_future();
  deps_.combat->enqueuePlayerBarrier([done]() { done->set_value(); });
  return fut.wait_for(std::chrono::milliseconds(timeoutMs)) == std::future_status::ready;
}

void ChannelTransferService::sendSwitchResult(uint32_t cid, ChannelSwitchStatus status, uint16_t cooldownSeconds,
                                              const std::string& url, const std::string& ticket,
                                              const std::string& levelPath) {
  deps_.movement->sendBinaryToClient(cid, encodeChannelSwitchResult(status, cooldownSeconds, url, ticket, levelPath));
}

// ---------------------------------------------------------------------------
// session_version em lote, auditoria e limpeza
// ---------------------------------------------------------------------------

void ChannelTransferService::pollSessionVersions() {
  const auto sessions = deps_.movement->getAuthenticatedSessions();
  if (sessions.empty() || !deps_.db || !deps_.db->isConnected()) return;
  std::vector<uint32_t> accounts;
  {
    std::unordered_set<uint32_t> seen;
    for (const auto& s : sessions) {
      if (s.accountId != 0 && seen.insert(s.accountId).second) accounts.push_back(s.accountId);
    }
  }
  std::unordered_map<uint32_t, uint32_t> svByAccount;
  constexpr size_t kChunk = 200;
  for (size_t i = 0; i < accounts.size(); i += kChunk) {
    const size_t end = (std::min)(accounts.size(), i + kChunk);
    std::string sql = "SELECT id, session_version FROM accounts WHERE id IN (";
    std::vector<std::string> params;
    for (size_t k = i; k < end; ++k) {
      sql += (k == i) ? "?" : ",?";
      params.push_back(std::to_string(accounts[k]));
    }
    sql += ")";
    for (const auto& r : deps_.db->executePreparedQuery(sql, params)) {
      if (r.size() >= 2) svByAccount[toU32(r[0])] = toU32(r[1]);
    }
  }
  for (const auto& s : sessions) {
    auto it = svByAccount.find(s.accountId);
    if (it == svByAccount.end() || it->second == s.sessionVersion) continue;
    Core::Logger::getInstance().info("[ChannelTransfer] client {} (account {}): login em outro lugar, sessão revogada",
                                     s.clientId, s.accountId);
    deps_.movement->kickClient(s.clientId, SessionRevokeReason::DuplicateLogin, "Sua conta entrou em outro lugar.");
  }
}

void ChannelTransferService::securityEvent(uint32_t accountId, uint32_t playerId, const std::string& kind,
                                           const std::string& detail, const std::string& ip) {
  {
    std::lock_guard<std::mutex> lock(secMu_);
    const int64_t now = Core::steadyNowMs();
    if (now - secWindowStartMs_ >= 60000) {
      secWindowStartMs_ = now;
      secWindowCount_ = 0;
    }
    if (++secWindowCount_ > 120) return;  // flood: o log da zone ainda registra
  }
  Core::Logger::getInstance().warn("[Security] {} account={} player={} {}", kind, accountId, playerId, detail);
  Job job;
  job.kind = JobKind::SecurityEvent;
  job.accountId = accountId;
  job.playerId = playerId;
  job.text1 = kind.substr(0, 48);
  job.text2 = detail.substr(0, 512);
  job.ip = ip.substr(0, 45);
  enqueue(std::move(job));
}

void ChannelTransferService::writeSecurityEvent(const Job& job) {
  deps_.db->executePreparedInsert(
      "INSERT INTO security_events (account_id, player_id, server_id, kind, detail, ip) VALUES (?, ?, ?, ?, ?, ?)",
      {std::to_string(job.accountId), std::to_string(job.playerId), std::to_string(serverId_), job.text1, job.text2,
       job.ip});
}

void ChannelTransferService::periodicCleanup() {
  if (!deps_.db || !deps_.db->isConnected()) return;
  uint64_t n = 0;
  deps_.db->executePreparedUpdate("DELETE FROM transfer_tickets WHERE created_at < NOW(3) - INTERVAL 2 DAY LIMIT 5000",
                                  {}, n);
  deps_.db->executePreparedUpdate("DELETE FROM security_events WHERE created_at < NOW(3) - INTERVAL 90 DAY LIMIT 5000",
                                  {}, n);
  deps_.db->executePreparedUpdate("DELETE FROM loot_lockouts WHERE updated_at < NOW() - INTERVAL 30 DAY LIMIT 5000", {},
                                  n);
}

// ---------------------------------------------------------------------------
// Ticket
// ---------------------------------------------------------------------------

std::string ChannelTransferService::randomTicketHex() {
  unsigned char buf[32];
  if (RAND_bytes(buf, static_cast<int>(sizeof(buf))) != 1) return std::string();
  static const char* kHex = "0123456789abcdef";
  std::string out;
  out.reserve(64);
  for (unsigned char b : buf) {
    out.push_back(kHex[b >> 4]);
    out.push_back(kHex[b & 0x0F]);
  }
  return out;
}

std::string ChannelTransferService::sha256Hex(const std::string& text) {
  unsigned char digest[SHA256_DIGEST_LENGTH];
  SHA256(reinterpret_cast<const unsigned char*>(text.data()), text.size(), digest);
  static const char* kHex = "0123456789abcdef";
  std::string out;
  out.reserve(SHA256_DIGEST_LENGTH * 2);
  for (unsigned char b : digest) {
    out.push_back(kHex[b >> 4]);
    out.push_back(kHex[b & 0x0F]);
  }
  return out;
}

}  // namespace Zone
}  // namespace Umbra
