// ArenaQueueService.cpp — fila global da arena (etapa C, opcodes 151/152). Ver ArenaQueueService.hpp.
#include "zone/ArenaQueueService.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <map>
#include <unordered_set>

#include "core/Logger.hpp"
#include "database/MySQLConnector.hpp"
#include "zone/ArenaRules.hpp"
#include "zone/ArenaService.hpp"
#include "zone/BotService.hpp"
#include "zone/ChannelDirectory.hpp"
#include "zone/ChannelTransferService.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "zone/MovementServer.hpp"

namespace Umbra {
namespace Zone {

namespace {

constexpr int64_t kLoopWaitMs = 250;
constexpr int64_t kOriginPollMs = 1000;
constexpr int64_t kMatchmakeMs = 2000;
constexpr int64_t kResolveMs = 1000;
constexpr int64_t kCleanupMs = 10000;
constexpr int64_t kSeasonCacheMs = 30000;
/** 152 de manutenção (relógio da fila no cliente) mesmo sem mudança. */
constexpr int64_t kResendMs = 10000;
/** Folga da distância ao Mestre da Arena (igual à do portal). */
constexpr float kMasterRangeSlack = 400.f;
constexpr uint8_t kModes[] = {1, 3, 5};
/** Bots esperam o ready check fora do mundo de quem está no servidor de arena (igual ao arena_test_match). */
constexpr float kBotParkX = -50000.f;
constexpr float kBotParkY = -50000.f;

uint32_t toU32(const std::string& s, uint32_t def = 0) {
  try {
    return s.empty() ? def : static_cast<uint32_t>(std::stoul(s));
  } catch (...) {
    return def;
  }
}

int64_t toI64(const std::string& s, int64_t def = 0) {
  try {
    return s.empty() ? def : std::stoll(s);
  } catch (...) {
    return def;
  }
}

std::string placeholders(size_t n) {
  std::string out;
  for (size_t i = 0; i < n; ++i) out += i == 0 ? "?" : ", ?";
  return out;
}

std::vector<std::string> idParams(const std::vector<uint32_t>& ids) {
  std::vector<std::string> out;
  out.reserve(ids.size());
  for (uint32_t id : ids) out.push_back(std::to_string(id));
  return out;
}

std::string leaveStatusText(ChannelSwitchStatus st) {
  switch (st) {
    case ChannelSwitchStatus::InCombat:
      return "Saia do combate para entrar na fila.";
    case ChannelSwitchStatus::Busy:
      return "Agora não: saia da instância, do duelo, da loja ou da troca (e não esteja morto).";
    default:
      return "Não é possível entrar na fila agora.";
  }
}

}  // namespace

ArenaQueueService::ArenaQueueService(Deps deps) : deps_(std::move(deps)) {}

ArenaQueueService::~ArenaQueueService() { stop(); }

int64_t ArenaQueueService::nowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

void ArenaQueueService::recheckTables() {
  bool ok = deps_.db && deps_.db->isConnected();
  if (ok) {
    ok = !deps_.db->executeQuery("SHOW TABLES LIKE 'arena_queue_players'").empty() &&
         !deps_.db->executeQuery("SHOW COLUMNS FROM arena_match_players LIKE 'origin_server_id'").empty();
  }
  tablesOk_ = ok;
  hasTrainingColumn_ =
      ok && !deps_.db->executeQuery("SHOW COLUMNS FROM arena_queue LIKE 'is_training'").empty();
  hasBotGroupColumn_ =
      ok && !deps_.db->executeQuery("SHOW COLUMNS FROM arena_queue LIKE 'bot_group'").empty();
  hasRoomTables_ = ok && !deps_.db->executeQuery("SHOW TABLES LIKE 'arena_room_players'").empty();
  hasWagerTables_ = ok && !deps_.db->executeQuery("SHOW TABLES LIKE 'arena_wagers'").empty() &&
                    !deps_.db->executeQuery("SHOW COLUMNS FROM arena_matches LIKE 'cancel_reason'").empty();
  hasSpectatorTables_ = hasWagerTables_ && !deps_.db->executeQuery("SHOW TABLES LIKE 'arena_tickets'").empty() &&
                        !deps_.db->executeQuery("SHOW COLUMNS FROM instance_templates LIKE 'spectator_spawns_json'")
                             .empty();
  if (ok && !hasWagerTables_) {
    Core::Logger::getInstance().warn(
        "[ArenaQueue] aposta e desafio desligados: rode www/umbra_api/scripts/add_arena_wagers.sql");
  }
  hasMapColumns_ = hasSpectatorTables_ && hasRoomTables_ &&
                   !deps_.db->executeQuery("SHOW COLUMNS FROM arena_matches LIKE 'custom_time'").empty() &&
                   !deps_.db->executeQuery("SHOW COLUMNS FROM arena_rooms LIKE 'spectate_open'").empty() &&
                   !deps_.db->executeQuery("SHOW COLUMNS FROM arena_room_players LIKE 'client_ip'").empty() &&
                   !deps_.db->executeQuery("SHOW COLUMNS FROM arena_queue LIKE 'map_id'").empty() &&
                   !deps_.db->executeQuery("SHOW COLUMNS FROM arena_challenges LIKE 'map_id'").empty() &&
                   !deps_.db->executeQuery("SHOW COLUMNS FROM instance_templates LIKE 'arena_in_rotation'").empty();
  if (ok && hasWagerTables_ && !hasSpectatorTables_) {
    Core::Logger::getInstance().warn(
        "[ArenaQueue] bilheteria desligada: rode www/umbra_api/scripts/add_arena_spectators.sql");
  }
  if (ok && hasSpectatorTables_ && !hasMapColumns_) {
    Core::Logger::getInstance().warn(
        "[ArenaQueue] mapas, espectador em partida normal e aposta na sala desligados: rode "
        "www/umbra_api/scripts/add_arena_spectate_maps.sql");
  }
  if (ok && !hasRoomTables_) {
    Core::Logger::getInstance().warn(
        "[ArenaQueue] salas da arena desligadas: rode www/umbra_api/scripts/create_arena_rooms.sql");
  }
  if (ok && !hasTrainingColumn_) {
    Core::Logger::getInstance().warn(
        "[ArenaQueue] arena_queue.is_training ausente: rode www/umbra_api/scripts/add_arena_queue_is_training.sql "
        "(treino contra bots desligado)");
  }
  if (!ok) {
    Core::Logger::getInstance().warn(
        "[ArenaQueue] tabelas da fila ausentes: rode www/umbra_api/scripts/create_arena_queue.sql (fila desligada)");
  }
}

void ArenaQueueService::start() {
  if (running_) return;
  recheckTables();
  running_ = true;
  worker_ = std::thread([this]() { loop(); });
  Core::Logger::getInstance().info("[ArenaQueue] worker iniciado (servidor de arena: {})", isHost() ? "sim" : "não");
}

void ArenaQueueService::stop() {
  if (!running_.exchange(false)) return;
  cv_.notify_all();
  if (worker_.joinable()) worker_.join();
}

void ArenaQueueService::onRequest(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  if (!running_ || playerId == 0) return;
  {
    std::lock_guard<std::mutex> lock(mu_);
    if (jobs_.size() >= 2048) return;  // fila do worker cheia: descarta (o cliente pode repetir)
    Job job;
    job.playerId = playerId;
    job.req = req;
    jobs_.push_back(std::move(job));
  }
  cv_.notify_one();
}

void ArenaQueueService::onPlayerGone(uint32_t playerId) {
  if (!running_ || playerId == 0) return;
  {
    std::lock_guard<std::mutex> lock(mu_);
    Job job;
    job.playerId = playerId;
    job.gone = true;
    jobs_.push_back(std::move(job));
  }
  cv_.notify_one();
}

bool ArenaQueueService::isHost() const { return deps_.directory && deps_.directory->isArenaHost(); }

uint32_t ArenaQueueService::serverId() const { return deps_.directory ? deps_.directory->serverId() : 0; }

void ArenaQueueService::loop() {
  while (running_) {
    std::deque<Job> batch;
    {
      std::unique_lock<std::mutex> lock(mu_);
      cv_.wait_for(lock, std::chrono::milliseconds(kLoopWaitMs), [this]() { return !jobs_.empty() || !running_; });
      batch.swap(jobs_);
    }
    if (!running_) break;
    if (!deps_.db || !deps_.db->isConnected()) continue;
    try {
      for (const Job& job : batch) runJob(job);
      if (!tablesOk_) continue;
      const int64_t now = nowMs();
      if (now - lastOriginPollMs_ >= kOriginPollMs) {
        lastOriginPollMs_ = now;
        pollOrigin();
        if (hasRoomTables_) pollRooms();
        if (hasWagerTables_) pollChallenges();
      }
      if (isHost()) {
        if (now - lastResolveMs_ >= kResolveMs) {
          lastResolveMs_ = now;
          if (hasRoomTables_) {
            hostStartRooms();
            hostReopenRooms();
          }
          hostResolveReadyChecks();
          // Etapa E: acerto da aposta/bilheteria e espectadores.
          if (hasWagerTables_) {
            hostSettle();
            if (hasSpectatorTables_) hostPollSpectators();
          }
        }
        if (now - lastMatchmakeMs_ >= kMatchmakeMs) {
          lastMatchmakeMs_ = now;
          hostMatchmake();
          if (hasWagerTables_) hostMatchChallenges();
        }
        if (now - lastCleanupMs_ >= kCleanupMs) {
          lastCleanupMs_ = now;
          hostCleanup();
        }

      }
    } catch (const std::exception& e) {
      Core::Logger::getInstance().error("[ArenaQueue] erro no worker: {}", e.what());
    }
  }
}

// ---------------- Pedidos do cliente ----------------

void ArenaQueueService::runJob(const Job& job) {
  if (job.gone) {
    sent_.erase(job.playerId);
    roomSent_.erase(job.playerId);
    if (tablesOk_) handleLeave(job.playerId, true);
    if (tablesOk_ && hasRoomTables_) handleRoomLeave(job.playerId, true);
    if (tablesOk_ && hasWagerTables_) {
      // Desafio pendente de quem caiu (dos dois lados) é cancelado.
      uint64_t affected = 0;
      deps_.db->executePreparedUpdate(
          "UPDATE arena_challenges SET state = 'cancelled', message = 'O desafio foi cancelado (desconectou).' "
          "WHERE state = 'pending' AND (challenger_id = ? OR target_id = ?)",
          {std::to_string(job.playerId), std::to_string(job.playerId)}, affected);
    }
    return;
  }
  if (!tablesOk_) {
    sendState(job.playerId, ArenaQueueStateKind::Notice, job.req.mode, "Fila da arena indisponível no momento.");
    return;
  }
  switch (static_cast<ArenaQueueAction>(job.req.action)) {
    case ArenaQueueAction::Join:
      handleJoin(job.playerId, job.req, false);
      break;
    case ArenaQueueAction::Training:
      handleJoin(job.playerId, job.req, true);
      break;
    case ArenaQueueAction::Leave:
      handleLeave(job.playerId, false);
      break;
    case ArenaQueueAction::Accept:
      handleReady(job.playerId, true);
      break;
    case ArenaQueueAction::Decline:
      handleReady(job.playerId, false);
      break;
    case ArenaQueueAction::RoomCreate:
    case ArenaQueueAction::RoomJoin:
    case ArenaQueueAction::RoomLeave:
    case ArenaQueueAction::RoomStart:
    case ArenaQueueAction::RoomList:
    case ArenaQueueAction::RoomTeam:
    case ArenaQueueAction::RoomKick:
    case ArenaQueueAction::RoomEdit:
      if (!hasRoomTables_) {
        sendState(job.playerId, ArenaQueueStateKind::Notice, job.req.mode, "Salas da arena indisponíveis no momento.");
        break;
      }
      switch (static_cast<ArenaQueueAction>(job.req.action)) {
        case ArenaQueueAction::RoomCreate:
          handleRoomCreate(job.playerId, job.req);
          break;
        case ArenaQueueAction::RoomJoin:
          handleRoomJoin(job.playerId, job.req);
          break;
        case ArenaQueueAction::RoomLeave:
          handleRoomLeave(job.playerId, false);
          break;
        case ArenaQueueAction::RoomStart:
          handleRoomStart(job.playerId);
          break;
        case ArenaQueueAction::RoomList:
          handleRoomList(job.playerId);
          break;
        case ArenaQueueAction::RoomTeam:
          handleRoomTeam(job.playerId, job.req.value);
          break;
        case ArenaQueueAction::RoomEdit:
          handleRoomEdit(job.playerId, job.req);
          break;
        default:
          handleRoomKick(job.playerId, job.req.targetPlayerId);
          break;
      }
      break;
    case ArenaQueueAction::Challenge:
    case ArenaQueueAction::ChallengeReply:
      if (!hasWagerTables_) {
        sendState(job.playerId, ArenaQueueStateKind::Notice, job.req.mode, "Desafio indisponível no momento.");
        break;
      }
      if (static_cast<ArenaQueueAction>(job.req.action) == ArenaQueueAction::Challenge) {
        handleChallenge(job.playerId, job.req);
      } else {
        handleChallengeReply(job.playerId, job.req);
      }
      break;
    case ArenaQueueAction::LiveList:
    case ArenaQueueAction::Spectate:
    case ArenaQueueAction::SpectateLeave:
      if (!hasSpectatorTables_) {
        sendState(job.playerId, ArenaQueueStateKind::Notice, job.req.mode, "Bilheteria indisponível no momento.");
        break;
      }
      if (static_cast<ArenaQueueAction>(job.req.action) == ArenaQueueAction::LiveList) {
        handleLiveList(job.playerId, job.req);
      } else if (static_cast<ArenaQueueAction>(job.req.action) == ArenaQueueAction::Spectate) {
        handleSpectate(job.playerId, job.req);
      } else {
        handleSpectateLeave(job.playerId);
      }
      break;
    case ArenaQueueAction::MapList:
      handleMapList(job.playerId);
      break;
    default:
      sendState(job.playerId, ArenaQueueStateKind::Notice, job.req.mode, "Opção ainda não disponível.");
      break;
  }
}

void ArenaQueueService::handleJoin(uint32_t playerId, const ArenaQueueRequestPayload& req, bool training) {
  const uint8_t mode = req.mode;
  // Recusa = só aviso (Notice): quem já está na fila continua na fila no cliente.
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, mode, why); };
  if (!ArenaRules::isValidMode(mode) || !deps_.arena) return refuse("Modo inválido.");
  const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
  if (!rules.enabled) return refuse("Este modo está fechado no momento.");
  if (training) {
    if (!rules.botsEnabled || !rules.trainingEnabled) return refuse("Treino contra bots fechado neste modo.");
    if (!hasTrainingColumn_) return refuse("Treino indisponível no momento.");
  } else if (!rules.queueEnabled) {
    return refuse("Este modo está fechado no momento.");
  }
  // Etapa E1: fila com aposta (valor exato por jogador; treino nunca aposta).
  const uint64_t wager = training ? 0 : req.wager;
  if (wager > 0) {
    if (!hasWagerTables_) return refuse("Aposta indisponível no momento.");
    const std::string why = ArenaRules::wagerRefusal(wager, rules);
    if (!why.empty()) return refuse(why);
  }

  const std::string where = checkAtArenaMaster(playerId, req.npcInstanceId);
  if (!where.empty()) {
    if (where == "Posição indisponível.") return;
    return refuse(where == "Fale com o Mestre da Arena." ? "Fale com o Mestre da Arena para entrar na fila." : where);
  }

  // Grupo: só o líder entra, com o grupo inteiro (membros podem estar em outros canais: a fila é global).
  std::vector<uint32_t> members;
  const std::string groupWhy = groupOf(playerId, mode, members);
  if (!groupWhy.empty()) return refuse(groupWhy == "Só o líder do grupo pode isso." ? "Só o líder do grupo pode entrar na fila." : groupWhy);

  std::unordered_map<uint32_t, uint32_t> originOf;
  std::unordered_map<uint32_t, int32_t> ratingOf;
  int32_t avg = 0;
  const std::string why = checkMembers(members, mode, rules, wager, originOf, ratingOf, avg);
  if (!why.empty()) return refuse(why);

  // Valor alto: o cliente confirma antes (reenvia com value = 1).
  if (ArenaRules::isHighWager(wager, rules) && req.value != 1) {
    return sendConfirmWager(playerId, req,
                            "Apostar " + ArenaRules::formatGoldShort(wager) + " de ouro por jogador na fila " +
                                std::to_string(mode) + "x" + std::to_string(mode) + "?");
  }

  // Fase F2/F3: treino com tipo, meta e mapa escolhidos.
  std::string mapName;
  if (training) {
    const std::string mapWhy = checkMapFor(mode, req.mapId, mapName);
    if (!mapWhy.empty()) return refuse(mapWhy);
  }

  const uint64_t queueId = insertQueueEntry(mode, playerId, members, originOf, ratingOf, avg, wager, 0, training,
                                            req.botGroup == kArenaBotGroupElite ? 1 : 0);
  if (queueId == 0) return refuse("Alguém do grupo já está na fila.");
  std::string trainingRules;
  if (training && hasMapColumns_) {
    uint32_t winMode = 0, target = 0, timeSeconds = 0;
    if ((req.flags & kArenaReqFlagCustomRules) != 0) {
      ArenaRoomRules rr;
      rr.winMode = req.winMode == 1 ? ArenaWinMode::Points : ArenaWinMode::Rounds;
      const bool points = rr.winMode == ArenaWinMode::Points;
      rr.target = req.target != 0 ? req.target : (points ? rules.scoreToWin : rules.roundsToWin);
      rr.timeSeconds = req.timeSeconds != 0 ? req.timeSeconds : (points ? rules.matchTimeSeconds : rules.roundTimeSeconds);
      rr = ArenaRules::clampRoomRules(rr, rules);
      winMode = points ? 2 : 1;
      target = rr.target;
      timeSeconds = rr.timeSeconds;
      trainingRules = std::string(points ? "Pontos: " : "Rodadas: ") + std::to_string(target) + " · ";
    }
    uint64_t affected = 0;
    deps_.db->executePreparedUpdate(
        "UPDATE arena_queue SET req_win_mode = ?, req_target = ?, req_time = ?, map_id = ? WHERE queue_id = ?",
        {std::to_string(winMode), std::to_string(target), std::to_string(timeSeconds), std::to_string(req.mapId),
         std::to_string(queueId)},
        affected);
    trainingRules += "mapa: " + mapName;
  }
  Core::Logger::getInstance().info("[ArenaQueue] fila {}: modo {} líder {} ({} jogador(es), rating médio {}{}{})",
                                   queueId, mode, playerId, members.size(), avg, training ? ", treino" : "",
                                   wager > 0 ? ", aposta " + std::to_string(wager) : std::string());
  // O líder vê na hora; os outros (e este canal de novo) pelo polling.
  ArenaQueueStatePayload p;
  p.state = static_cast<uint8_t>(ArenaQueueStateKind::Queued);
  p.mode = mode;
  p.wager = wager;
  p.pot = ArenaRules::wagerPot(wager, static_cast<uint32_t>(mode) * 2);
  p.text = training ? "Treino contra bots (" + (trainingRules.empty() ? std::string("regras do modo") : trainingRules) +
                         "): preparando a partida..."
                    : (wager > 0 ? "Fila com aposta de " + ArenaRules::formatGoldShort(wager) + " por jogador."
                                 : (members.size() > 1 ? "Seu grupo entrou na fila." : "Você entrou na fila."));
  send(playerId, p);
  Sent& s = sent_[playerId];
  s.state = p.state;
  s.mode = mode;
  s.matchId = 0;
  s.sentMs = nowMs();
}

std::string ArenaQueueService::groupOf(uint32_t playerId, uint8_t mode, std::vector<uint32_t>& members) {
  auto& db = *deps_.db;
  members.assign(1, playerId);
  auto party = db.executePreparedQuery(
      "SELECT pm.party_id, p.leader_id FROM party_members pm JOIN parties p ON p.party_id = pm.party_id "
      "WHERE pm.player_id = ? LIMIT 1",
      {std::to_string(playerId)});
  if (!party.empty() && party[0].size() >= 2) {
    if (toU32(party[0][1]) != playerId) return "Só o líder do grupo pode isso.";
    members.clear();
    for (const auto& r : db.executePreparedQuery("SELECT player_id FROM party_members WHERE party_id = ?",
                                                 {party[0][0]})) {
      if (!r.empty() && toU32(r[0]) != 0) members.push_back(toU32(r[0]));
    }
    if (std::find(members.begin(), members.end(), playerId) == members.end()) members.push_back(playerId);
  }
  if (members.size() > mode) {
    return "Grupo grande demais para " + std::to_string(mode) + "x" + std::to_string(mode) + ".";
  }
  return "";
}

std::string ArenaQueueService::checkMembers(const std::vector<uint32_t>& members, uint8_t mode,
                                            const ArenaModeSettings& rules, uint64_t wager,
                                            std::unordered_map<uint32_t, uint32_t>& originOf,
                                            std::unordered_map<uint32_t, int32_t>& ratingOf, int32_t& avg) {
  auto& db = *deps_.db;
  const std::string in = placeholders(members.size());
  const auto params = idParams(members);
  const uint32_t minLevel = wager > 0 ? std::max(rules.minLevel, rules.wagerMinLevel) : rules.minLevel;
  for (const auto& r : db.executePreparedQuery(
           "SELECT id, level, COALESCE(current_server_id, 0), character_name, gold FROM players WHERE id IN (" + in +
               ")",
           params)) {
    if (r.size() < 5) continue;
    const uint32_t id = toU32(r[0]);
    if (toU32(r[2]) == 0) return r[3] + " está offline.";
    if (toU32(r[1]) < minLevel) {
      return r[3] + " está abaixo do nível " + std::to_string(minLevel) + (wager > 0 ? " (aposta)." : ".");
    }
    // Só checagem: o débito é no fim do ready check (escrow), numa transação.
    if (wager > 0 && static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[4]))) < wager) {
      return r[3] + " não tem " + ArenaRules::formatGoldShort(wager) + " de ouro.";
    }
    originOf[id] = toU32(r[2]);
  }
  if (originOf.size() != members.size()) return "Integrante do grupo não encontrado.";

  auto queued = db.executePreparedQuery(
      "SELECT p.character_name FROM arena_queue_players qp JOIN players p ON p.id = qp.player_id "
      "WHERE qp.player_id IN (" + in + ") LIMIT 1",
      params);
  if (!queued.empty() && !queued[0].empty()) return queued[0][0] + " já está na fila.";
  auto playing = db.executePreparedQuery(
      "SELECT p.character_name FROM arena_match_players amp JOIN arena_matches am ON am.match_id = amp.match_id "
      "JOIN players p ON p.id = amp.player_id WHERE amp.player_id IN (" + in + ") "
      "AND am.status IN ('ready_check', 'waiting', 'running') LIMIT 1",
      params);
  if (!playing.empty() && !playing[0].empty()) return playing[0][0] + " já está numa partida.";
  if (hasRoomTables_) {
    auto inRoom = db.executePreparedQuery(
        "SELECT p.character_name FROM arena_room_players rp JOIN players p ON p.id = rp.player_id "
        "WHERE rp.player_id IN (" + in + ") LIMIT 1",
        params);
    if (!inRoom.empty() && !inRoom[0].empty()) return inRoom[0][0] + " está numa sala de arena.";
  }
  auto penalty = db.executePreparedQuery(
      "SELECT p.character_name, TIMESTAMPDIFF(SECOND, NOW(), qpn.until_at) FROM arena_queue_penalties qpn "
      "JOIN players p ON p.id = qpn.player_id WHERE qpn.player_id IN (" + in + ") AND qpn.until_at > NOW() LIMIT 1",
      params);
  if (!penalty.empty() && penalty[0].size() >= 2) {
    return penalty[0][0] + " não pode entrar na fila por mais " +
           std::to_string(std::max<int64_t>(1, toI64(penalty[0][1]))) + " s (recusou uma partida).";
  }

  // Rating de cada um na temporada ativa.
  const Season season = activeSeason();
  int64_t sum = 0;
  for (uint32_t m : members) {
    ratingOf[m] = loadRating(m, mode, season, static_cast<int32_t>(rules.ratingInitial));
    sum += ratingOf[m];
  }
  avg = static_cast<int32_t>(sum / static_cast<int64_t>(std::max<size_t>(members.size(), 1)));
  return "";
}

uint64_t ArenaQueueService::insertQueueEntry(uint8_t mode, uint32_t leaderId, const std::vector<uint32_t>& members,
                                             const std::unordered_map<uint32_t, uint32_t>& originOf,
                                             const std::unordered_map<uint32_t, int32_t>& ratingOf, int32_t avg,
                                             uint64_t wager, uint32_t challengeId, bool training, uint8_t botGroup) {
  auto& db = *deps_.db;
  std::string cols = "mode, leader_id, member_count, avg_rating, wager, state";
  std::string vals = "?, ?, ?, ?, ?, 'waiting'";
  std::vector<std::string> args{std::to_string(mode), std::to_string(leaderId), std::to_string(members.size()),
                                std::to_string(avg), std::to_string(wager)};
  if (training) {
    cols += ", is_training";
    vals += ", 1";
    if (hasBotGroupColumn_) {
      cols += ", bot_group";
      vals += ", ?";
      args.push_back(std::to_string(botGroup));
    }
  }
  if (challengeId != 0) {
    cols += ", challenge_id";
    vals += ", ?";
    args.push_back(std::to_string(challengeId));
  }
  uint64_t queueId = 0;
  if (!db.executePreparedInsert("INSERT INTO arena_queue (" + cols + ") VALUES (" + vals + ")", args, queueId) ||
      queueId == 0) {
    return 0;
  }
  std::string values;
  std::vector<std::string> insParams;
  for (uint32_t m : members) {
    values += values.empty() ? "(?, ?, ?, ?)" : ", (?, ?, ?, ?)";
    insParams.push_back(std::to_string(m));
    insParams.push_back(std::to_string(queueId));
    auto o = originOf.find(m);
    insParams.push_back(std::to_string(o != originOf.end() ? o->second : 0));
    auto r = ratingOf.find(m);
    insParams.push_back(std::to_string(r != ratingOf.end() ? r->second : avg));
  }
  // PK em player_id: dois pedidos ao mesmo tempo não colocam ninguém duas vezes.
  if (!db.executePreparedInsert(
          "INSERT INTO arena_queue_players (player_id, queue_id, origin_server_id, rating) VALUES " + values,
          insParams)) {
    uint64_t affected = 0;
    db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ?", {std::to_string(queueId)}, affected);
    return 0;
  }
  return queueId;
}

void ArenaQueueService::sendConfirmWager(uint32_t playerId, const ArenaQueueRequestPayload& req,
                                         const std::string& text) {
  ArenaQueueStatePayload p;
  p.state = static_cast<uint8_t>(ArenaQueueStateKind::ConfirmWager);
  p.mode = req.mode;
  p.wager = req.wager;
  p.ticketPrice = req.ticketPrice;
  p.refId = req.action;  // qual pedido reenviar (1 = fila, 5 = desafio)
  p.flags = kArenaQueueFlagHighWager;
  p.text = text;
  send(playerId, p);
}

void ArenaQueueService::handleLeave(uint32_t playerId, bool gone) {
  auto& db = *deps_.db;
  auto rows = db.executePreparedQuery(
      "SELECT q.queue_id, q.state, q.mode FROM arena_queue_players qp JOIN arena_queue q ON q.queue_id = qp.queue_id "
      "WHERE qp.player_id = ? LIMIT 1",
      {std::to_string(playerId)});
  if (rows.empty() || rows[0].size() < 3) {
    if (!gone) sendState(playerId, ArenaQueueStateKind::Idle, 0, "");
    return;
  }
  if (rows[0][1] == "matched") {
    // Durante o ready check, sair (ou cair) = recusar.
    handleReady(playerId, false);
    return;
  }
  uint64_t affected = 0;
  db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ? AND state = 'waiting'", {rows[0][0]},
                           affected);
  if (affected == 0) return;  // o matchmaker pegou agora: vale o ready check
  db.executePreparedUpdate("DELETE FROM arena_queue_players WHERE queue_id = ?", {rows[0][0]}, affected);
  Core::Logger::getInstance().info("[ArenaQueue] fila {} encerrada por {} ({})", rows[0][0], playerId,
                                   gone ? "desconectou" : "saiu");
  if (!gone) {
    sendState(playerId, ArenaQueueStateKind::Idle, static_cast<uint8_t>(toU32(rows[0][2])), "Você saiu da fila.");
    sent_.erase(playerId);
  }
}

void ArenaQueueService::handleReady(uint32_t playerId, bool accept) {
  uint64_t affected = 0;
  deps_.db->executePreparedUpdate(
      "UPDATE arena_match_players amp JOIN arena_matches am ON am.match_id = amp.match_id "
      "SET amp.accept_state = ? WHERE amp.player_id = ? AND am.status = 'ready_check' AND amp.accept_state = 0",
      {accept ? "1" : "2", std::to_string(playerId)}, affected);
  if (affected > 0) lastOriginPollMs_ = 0;  // mostra o "aceitos x/N" já no próximo giro
}

// ---------------- Origem: estado (152) e viagem ----------------

void ArenaQueueService::pollOrigin() {
  auto& db = *deps_.db;
  const uint32_t sid = serverId();
  if (sid == 0 || !deps_.movement) return;
  const std::string sidStr = std::to_string(sid);
  const int64_t now = nowMs();

  // Partidas prontas: pede a viagem de quem saiu deste canal.
  auto ready = db.executePreparedQuery(
      "SELECT amp.match_id, amp.player_id, am.mode FROM arena_match_players amp "
      "JOIN arena_matches am ON am.match_id = amp.match_id WHERE amp.origin_server_id = ? AND amp.transfer_state = 0 "
      "AND amp.is_bot = 0 AND am.status = 'waiting'",
      {sidStr});
  for (const auto& r : ready) {
    if (r.size() < 3) continue;
    uint64_t affected = 0;
    db.executePreparedUpdate(
        "UPDATE arena_match_players SET transfer_state = 1 WHERE match_id = ? AND player_id = ? AND transfer_state = 0",
        {r[0], r[1]}, affected);
    if (affected == 0) continue;
    const uint32_t pid = toU32(r[1]);
    const uint8_t mode = static_cast<uint8_t>(toU32(r[2]));
    sent_.erase(pid);
    if (deps_.movement->getClientIdForPlayer(pid) == 0) continue;  // caiu: a partida segue sem ele
    const std::string why = deps_.transfer ? deps_.transfer->requestArenaTravel(pid, true) : "viagem indisponível";
    if (why.empty()) {
      sendState(pid, ArenaQueueStateKind::Transferring, mode, "Partida pronta! Indo para a arena...");
    } else {
      sendState(pid, ArenaQueueStateKind::Cancelled, mode, "Não foi possível ir para a arena: " + why);
    }
    Core::Logger::getInstance().info("[ArenaQueue] partida {}: viagem do player {} ({})", r[0], pid,
                                     why.empty() ? "agendada" : why);
  }

  // Quem está na fila ou no ready check.
  const bool wagerCols = hasWagerTables_;
  auto rows = db.executePreparedQuery(
      std::string("SELECT qp.player_id, q.mode, q.state, q.match_id, TIMESTAMPDIFF(SECOND, q.created_at, NOW(3)), "
                  "COALESCE(TIMESTAMPDIFF(SECOND, NOW(), am.ready_deadline), 0), COALESCE(amp.accept_state, 0), "
                  "q.wager, ") +
          (wagerCols ? "qp.client_ip" : "''") +
          " FROM arena_queue_players qp JOIN arena_queue q ON q.queue_id = qp.queue_id "
      "LEFT JOIN arena_matches am ON am.match_id = q.match_id AND q.state = 'matched' "
      "LEFT JOIN arena_match_players amp ON amp.match_id = q.match_id AND amp.player_id = qp.player_id "
      "WHERE qp.origin_server_id = ?",
      {sidStr});
  std::unordered_map<uint32_t, std::pair<uint8_t, uint8_t>> counts;  // match -> (aceitos, total)
  std::unordered_map<uint32_t, uint32_t> humansOf;                    // match -> humanos (pote da aposta)
  std::vector<uint32_t> matchIds;
  for (const auto& r : rows) {
    if (r.size() >= 4 && r[2] == "matched" && toU32(r[3]) != 0) matchIds.push_back(toU32(r[3]));
  }
  std::sort(matchIds.begin(), matchIds.end());
  matchIds.erase(std::unique(matchIds.begin(), matchIds.end()), matchIds.end());
  if (!matchIds.empty()) {
    for (const auto& c : db.executePreparedQuery(
             "SELECT match_id, SUM(accept_state = 1), COUNT(*), SUM(is_bot = 0) FROM arena_match_players "
             "WHERE match_id IN (" + placeholders(matchIds.size()) + ") GROUP BY match_id",
             idParams(matchIds))) {
      if (c.size() >= 4) {
        counts[toU32(c[0])] = {static_cast<uint8_t>(std::min<uint32_t>(toU32(c[1]), 255)),
                               static_cast<uint8_t>(std::min<uint32_t>(toU32(c[2]), 255))};
        humansOf[toU32(c[0])] = toU32(c[3]);
      }
    }
  }

  std::unordered_set<uint32_t> seen;
  for (const auto& r : rows) {
    if (r.size() < 9) continue;
    const uint32_t pid = toU32(r[0]);
    seen.insert(pid);
    const uint32_t cid = deps_.movement->getClientIdForPlayer(pid);
    if (cid == 0) continue;
    // Etapa E1 (anticonluio): o IP de cada um é gravado pelo canal onde ele está.
    if (wagerCols && r[8].empty()) {
      const std::string ip = deps_.movement->clientAddress(cid);
      if (!ip.empty()) {
        uint64_t affected = 0;
        db.executePreparedUpdate("UPDATE arena_queue_players SET client_ip = ? WHERE player_id = ? AND client_ip = ''",
                                 {ip.substr(0, 45), r[0]}, affected);
      }
    }
    ArenaQueueStatePayload p;
    p.wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[7])));
    p.mode = static_cast<uint8_t>(toU32(r[1]));
    p.elapsedSeconds = static_cast<uint16_t>(std::clamp<int64_t>(toI64(r[4]), 0, 65535));
    const bool matched = r[2] == "matched";
    const uint32_t matchId = matched ? toU32(r[3]) : 0;
    p.state = static_cast<uint8_t>(matched ? ArenaQueueStateKind::MatchFound : ArenaQueueStateKind::Queued);
    if (matched) {
      p.readySecondsLeft = static_cast<uint8_t>(std::clamp<int64_t>(toI64(r[5]), 0, 255));
      auto c = counts.find(matchId);
      if (c != counts.end()) {
        p.accepted = c->second.first;
        p.total = c->second.second;
      }
      p.youAccepted = toU32(r[6]) == 1 ? 1 : 0;
      auto h = humansOf.find(matchId);
      p.pot = ArenaRules::wagerPot(p.wager, h != humansOf.end() ? h->second : p.total);
    } else {
      p.pot = ArenaRules::wagerPot(p.wager, static_cast<uint32_t>(p.mode) * 2);
    }
    Sent& s = sent_[pid];
    const bool changed = s.state != p.state || s.matchId != matchId || s.accepted != p.accepted ||
                         s.total != p.total || s.youAccepted != p.youAccepted || s.mode != p.mode;
    if (!changed && now - s.sentMs < kResendMs) continue;
    if (s.state == static_cast<uint8_t>(ArenaQueueStateKind::MatchFound) && !matched) {
      p.text = "Alguém não aceitou a partida. Você voltou à fila.";
      if (wagerCols && s.matchId != 0) {
        auto why = db.executePreparedQuery("SELECT cancel_reason FROM arena_matches WHERE match_id = ?",
                                           {std::to_string(s.matchId)});
        if (!why.empty() && !why[0].empty() && !why[0][0].empty()) p.text = why[0][0] + " Você voltou à fila.";
      }
    } else if (matched && s.matchId != matchId) {
      p.text = p.wager > 0 ? "Partida encontrada! Aposta de " + ArenaRules::formatGoldShort(p.wager) +
                                 " por jogador (pote " + ArenaRules::formatGoldShort(p.pot) + ")."
                           : "Partida encontrada!";
    }
    send(pid, p);
    s.state = p.state;
    s.mode = p.mode;
    s.matchId = matchId;
    s.accepted = p.accepted;
    s.total = p.total;
    s.youAccepted = p.youAccepted;
    if (matchId != 0) s.lastMatchId = matchId;
    s.sentMs = now;
  }

  // Saíram da fila sem viagem (grupo saiu, recusaram, canal do grupo caiu...).
  for (auto it = sent_.begin(); it != sent_.end();) {
    if (seen.count(it->first) > 0) {
      ++it;
      continue;
    }
    const uint32_t pid = it->first;
    const bool wasReadyCheck = it->second.state == static_cast<uint8_t>(ArenaQueueStateKind::MatchFound);
    const uint8_t mode = it->second.mode;
    const uint32_t lastMatch = it->second.lastMatchId;
    it = sent_.erase(it);
    if (deps_.movement->getClientIdForPlayer(pid) == 0) continue;
    std::string why = "Você saiu da fila.";
    if (wasReadyCheck) {
      auto pen = db.executePreparedQuery(
          "SELECT TIMESTAMPDIFF(SECOND, NOW(), until_at) FROM arena_queue_penalties WHERE player_id = ? "
          "AND until_at > NOW()",
          {std::to_string(pid)});
      why = !pen.empty() && !pen[0].empty()
                ? "Você não aceitou a partida: fora da fila por " + std::to_string(toI64(pen[0][0])) + " s."
                : "Seu grupo não aceitou a partida e saiu da fila.";
      if (wagerCols && lastMatch != 0) {
        auto reason = db.executePreparedQuery("SELECT cancel_reason FROM arena_matches WHERE match_id = ?",
                                              {std::to_string(lastMatch)});
        if (!reason.empty() && !reason[0].empty() && !reason[0][0].empty()) why = reason[0][0] + " Você saiu da fila.";
      }
    }
    sendState(pid, ArenaQueueStateKind::Cancelled, mode, why);
  }
}

// ---------------- Servidor de arena: matchmaker ----------------

void ArenaQueueService::hostMatchmake() {
  auto& db = *deps_.db;
  if (!deps_.arena) return;
  const uint32_t sid = serverId();
  if (sid == 0) return;
  const bool trainingCol = hasTrainingColumn_;
  for (uint8_t mode : kModes) {
    const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
    if (!rules.enabled) continue;
    // Etapa E1: fila com aposta (passada própria por valor exato).
    if (hasWagerTables_ && rules.queueEnabled) hostMatchWagers(mode, rules);
    auto rows = db.executePreparedQuery(
        std::string("SELECT queue_id, member_count, avg_rating, TIMESTAMPDIFF(MICROSECOND, created_at, NOW(3)) DIV 1000, ") +
            (trainingCol ? "is_training" : "0") + (hasBotGroupColumn_ ? ", bot_group" : ", 0") +
            " FROM arena_queue WHERE mode = ? AND state = 'waiting' AND wager = 0" +
            (hasWagerTables_ ? " AND challenge_id = 0" : "") + " ORDER BY created_at LIMIT 100",
        {std::to_string(mode)});
    if (rows.empty()) continue;
    if (!deps_.arena->hasTemplateFor(mode)) {
      int64_t& warned = noTemplateWarnMs_[mode];
      if (nowMs() - warned > 60000) {
        warned = nowMs();
        Core::Logger::getInstance().warn("[ArenaQueue] modo {}: há fila mas nenhum mapa de arena aceita o modo "
                                         "(Manager → Instâncias)",
                                         mode);
      }
      continue;
    }
    std::vector<ArenaRules::QueueGroup> groups;
    std::vector<ArenaRules::QueueGroup> trainings;
    for (const auto& r : rows) {
      if (r.size() < 5) continue;
      ArenaRules::QueueGroup g;
      g.queueId = toI64(r[0]);
      g.size = static_cast<uint8_t>(std::min<uint32_t>(toU32(r[1], 1), 255));
      g.rating = static_cast<int32_t>(toI64(r[2], rules.ratingInitial));
      g.waitedMs = toI64(r[3]);
      const bool isTraining = toU32(r[4]) != 0;
      g.botGroup = isTraining && r.size() > 5 && toU32(r[5]) == 1 ? kArenaBotGroupElite : kArenaBotGroupNormal;
      (isTraining ? trainings : groups).push_back(g);
    }

    // Treino (D4): abre na hora, contra bots. Modo que fechou o treino depois do pedido: a entrada sai.
    for (const auto& t : trainings) {
      if (!rules.botsEnabled || !rules.trainingEnabled) {
        uint64_t affected = 0;
        db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ? AND state = 'waiting'",
                                 {std::to_string(t.queueId)}, affected);
        continue;
      }
      ArenaRules::BotFillPlan plan;
      if (!ArenaRules::planTraining(mode, t.size, plan)) continue;
      openBotMatch(mode, rules, {t}, plan, true);
    }

    if (!rules.queueEnabled) continue;
    const Season season = activeSeason();
    ArenaRules::TeamSplit split;
    while (groups.size() >= 2 && ArenaRules::formMatch(groups, mode, rules, split)) {
      uint64_t matchId = 0;
      if (!db.executePreparedInsert(
              "INSERT INTO arena_matches (mode, win_mode, instance_template_id, server_id, status, is_test, is_ranked, "
              "season_id, ready_deadline) VALUES (?, ?, 0, ?, 'ready_check', 0, 1, ?, NOW() + INTERVAL ? SECOND)",
              {std::to_string(mode), rules.winMode == ArenaWinMode::Points ? "points" : "rounds", std::to_string(sid),
               std::to_string(season.id), std::to_string(rules.readyCheckSeconds)},
              matchId) ||
          matchId == 0) {
        Core::Logger::getInstance().error("[ArenaQueue] falha ao criar o ready check (modo {})", mode);
        return;
      }
      bool ok = true;
      std::vector<size_t> taken;
      auto claim = [&](const std::vector<size_t>& team, uint8_t teamNo) {
        for (size_t idx : team) {
          if (!ok) return;
          const std::string qid = std::to_string(groups[idx].queueId);
          uint64_t affected = 0;
          db.executePreparedUpdate(
              "UPDATE arena_queue SET state = 'matched', match_id = ? WHERE queue_id = ? AND state = 'waiting'",
              {std::to_string(matchId), qid}, affected);
          if (affected == 0) {  // saiu da fila neste instante
            ok = false;
            return;
          }
          taken.push_back(idx);
          db.executePreparedUpdate(
              "INSERT INTO arena_match_players (match_id, player_id, team, is_bot, origin_server_id, queue_id, "
              "accept_state, rating_before) SELECT ?, player_id, ?, 0, origin_server_id, queue_id, 0, rating "
              "FROM arena_queue_players WHERE queue_id = ?",
              {std::to_string(matchId), std::to_string(teamNo), qid}, affected);
        }
      };
      claim(split.teamA, 1);
      claim(split.teamB, 2);
      if (!ok) {
        // Desfaz: quem foi pego volta à fila com o horário original.
        uint64_t affected = 0;
        db.executePreparedUpdate("UPDATE arena_queue SET state = 'waiting', match_id = 0 WHERE match_id = ?",
                                 {std::to_string(matchId)}, affected);
        db.executePreparedUpdate("DELETE FROM arena_match_players WHERE match_id = ?", {std::to_string(matchId)},
                                 affected);
        db.executePreparedUpdate("DELETE FROM arena_matches WHERE match_id = ?", {std::to_string(matchId)}, affected);
        groups.clear();  // relê a fila no próximo giro
        break;
      }
      Core::Logger::getInstance().info("[ArenaQueue] ready check {}: modo {} ({} x {} entrada(s))", matchId, mode,
                                       split.teamA.size(), split.teamB.size());
      // Tira as entradas usadas e tenta formar mais uma partida no mesmo giro.
      std::vector<size_t> used = split.teamA;
      used.insert(used.end(), split.teamB.begin(), split.teamB.end());
      std::sort(used.rbegin(), used.rend());
      for (size_t idx : used) groups.erase(groups.begin() + static_cast<std::ptrdiff_t>(idx));
    }

    // Completa com bots quem esperou demais sem par (D4).
    if (!rules.botsEnabled || rules.botsFillAfterSeconds == 0) continue;
    const int64_t fillMs = static_cast<int64_t>(rules.botsFillAfterSeconds) * 1000;
    ArenaRules::BotFillPlan plan;
    for (size_t n = 0; n < ArenaRules::kBotFillPerRoundMax && ArenaRules::planBotFill(groups, mode, fillMs, plan);
         ++n) {
      if (!openBotMatch(mode, rules, groups, plan, false)) break;
      std::vector<size_t> used = plan.humansA;
      std::sort(used.rbegin(), used.rend());
      for (size_t idx : used) groups.erase(groups.begin() + static_cast<std::ptrdiff_t>(idx));
    }
  }
}

bool ArenaQueueService::openBotMatch(uint8_t mode, const ArenaModeSettings& rules,
                                     const std::vector<ArenaRules::QueueGroup>& groups,
                                     const ArenaRules::BotFillPlan& plan, bool training, uint64_t wager) {
  auto& db = *deps_.db;
  const uint32_t sid = serverId();
  const size_t botCount = static_cast<size_t>(plan.botsA) + plan.botsB;
  auto warnNoBots = [&](const std::string& why) {
    int64_t& warned = noBotsWarnMs_[mode];
    if (nowMs() - warned > 60000) {
      warned = nowMs();
      Core::Logger::getInstance().warn("[ArenaQueue] modo {}: {} sem bots: {}", mode,
                                       training ? "treino" : "fila", why);
    }
  };
  if (!deps_.bots) {
    warnNoBots("BotService indisponível (zone sem MySQL?)");
    return false;
  }

  // Níveis dos humanos (perfil em espelho) e rating de referência dos bots.
  std::vector<std::string> qids;
  for (size_t idx : plan.humansA) {
    if (idx < groups.size()) qids.push_back(std::to_string(groups[idx].queueId));
  }
  if (qids.empty()) return false;
  BotService::ReserveRequest req;
  req.count = botCount;
  req.showTag = rules.showBotTag;
  // Treino com Elite: perfis do grupo "elite" (a fila normal só usa os normais).
  if (training && plan.humansA.front() < groups.size() &&
      groups[plan.humansA.front()].botGroup == kArenaBotGroupElite) {
    req.group = "elite";
  }
  for (const auto& r : db.executePreparedQuery(
           "SELECT p.level FROM arena_queue_players qp JOIN players p ON p.id = qp.player_id WHERE qp.queue_id IN (" +
               placeholders(qids.size()) + ")",
           qids)) {
    if (!r.empty()) req.humanLevels.push_back(static_cast<int32_t>(toI64(r[0], 1)));
  }
  const int32_t botRating =
      ArenaRules::botReferenceRating(groups, plan.humansA, static_cast<int32_t>(rules.ratingInitial));
  const auto reserved = deps_.bots->reserve(req, kBotParkX, kBotParkY, 0.f);
  if (!reserved.ok) {
    warnNoBots(reserved.message);
    return false;
  }
  // Aposta (E1) nunca mexe no rating.
  const bool ranked = !training && rules.ratingWithBots && wager == 0;
  const Season season = activeSeason();
  uint64_t matchId = 0;
  if (!db.executePreparedInsert(
          "INSERT INTO arena_matches (mode, win_mode, instance_template_id, server_id, status, is_test, is_ranked, "
          "season_id, ready_deadline) VALUES (?, ?, 0, ?, 'ready_check', 0, ?, ?, NOW() + INTERVAL ? SECOND)",
          {std::to_string(mode), rules.winMode == ArenaWinMode::Points ? "points" : "rounds", std::to_string(sid),
           ranked ? "1" : "0", std::to_string(season.id), std::to_string(rules.readyCheckSeconds)},
          matchId) ||
      matchId == 0) {
    deps_.bots->release(reserved.botIds);
    Core::Logger::getInstance().error("[ArenaQueue] falha ao criar o ready check com bots (modo {})", mode);
    return false;
  }
  const std::string mid = std::to_string(matchId);
  uint64_t affected = 0;
  if (wager > 0) {
    db.executePreparedUpdate("UPDATE arena_matches SET wager_per_player = ? WHERE match_id = ?",
                             {std::to_string(wager), mid}, affected);
  }
  bool ok = true;
  for (const auto& qid : qids) {
    db.executePreparedUpdate(
        "UPDATE arena_queue SET state = 'matched', match_id = ? WHERE queue_id = ? AND state = 'waiting'", {mid, qid},
        affected);
    if (affected == 0) {  // saiu da fila neste instante
      ok = false;
      break;
    }
    db.executePreparedUpdate(
        "INSERT INTO arena_match_players (match_id, player_id, team, is_bot, origin_server_id, queue_id, "
        "accept_state, rating_before) SELECT ?, player_id, 1, 0, origin_server_id, queue_id, 0, rating "
        "FROM arena_queue_players WHERE queue_id = ?",
        {mid, qid}, affected);
  }
  if (!ok) {
    db.executePreparedUpdate("UPDATE arena_queue SET state = 'waiting', match_id = 0 WHERE match_id = ?", {mid},
                             affected);
    db.executePreparedUpdate("DELETE FROM arena_match_players WHERE match_id = ?", {mid}, affected);
    db.executePreparedUpdate("DELETE FROM arena_matches WHERE match_id = ?", {mid}, affected);
    deps_.bots->release(reserved.botIds);
    return false;
  }
  // Fase F2/F3: tipo, meta e mapa escolhidos no treino vão para a partida.
  if (training && hasMapColumns_) {
    auto choice = db.executePreparedQuery(
        "SELECT req_win_mode, req_target, req_time, map_id FROM arena_queue WHERE queue_id = ?", {qids.front()});
    if (!choice.empty() && choice[0].size() >= 4) {
      const uint32_t wm = toU32(choice[0][0]);
      db.executePreparedUpdate(
          "UPDATE arena_matches SET win_mode = IF(? = 0, win_mode, IF(? = 2, 'points', 'rounds')), custom_target = ?, "
          "custom_time = ?, instance_template_id = ? WHERE match_id = ?",
          {std::to_string(wm), std::to_string(wm), choice[0][1], choice[0][2], choice[0][3], mid}, affected);
    }
  }
  // Treino: quem pediu já aceitou (solo vai direto); o resto do grupo confirma no ready check.
  if (training) {
    db.executePreparedUpdate(
        "UPDATE arena_match_players amp JOIN arena_queue q ON q.queue_id = amp.queue_id SET amp.accept_state = 1 "
        "WHERE amp.match_id = ? AND amp.player_id = q.leader_id",
        {mid}, affected);
  }
  const std::string sidStr = std::to_string(sid);
  const std::string rating = std::to_string(botRating);
  for (size_t i = 0; i < reserved.botIds.size(); ++i) {
    const std::string team = i < plan.botsA ? "1" : "2";
    db.executePreparedUpdate(
        "INSERT INTO arena_match_players (match_id, player_id, team, is_bot, origin_server_id, queue_id, "
        "accept_state, rating_before) VALUES (?, ?, ?, 1, ?, 0, 1, ?)",
        {mid, std::to_string(reserved.botIds[i]), team, sidStr, rating}, affected);
  }
  Core::Logger::getInstance().info(
      "[ArenaQueue] ready check {}: modo {} {} ({} jogador(es) + {} bot(s) x {} bot(s), {})", matchId, mode,
      training ? "treino" : "com bots", plan.humanCount, plan.botsA, plan.botsB, ranked ? "vale rating" : "sem rating");
  return true;
}

void ArenaQueueService::hostResolveReadyChecks() {
  auto& db = *deps_.db;
  if (!deps_.arena) return;
  const std::string sid = std::to_string(serverId());
  auto rows = db.executePreparedQuery(
      "SELECT am.match_id, am.mode, am.season_id, SUM(amp.accept_state = 1), SUM(amp.accept_state = 2), COUNT(*), "
      "(am.ready_deadline <= NOW()), am.is_ranked FROM arena_matches am "
      "JOIN arena_match_players amp ON amp.match_id = am.match_id "
      "WHERE am.status = 'ready_check' AND am.server_id = ? GROUP BY am.match_id, am.mode, am.season_id, "
      "am.ready_deadline, am.is_ranked",
      {sid});
  for (const auto& r : rows) {
    if (r.size() < 8) continue;
    const uint32_t matchId = toU32(r[0]);
    const uint8_t mode = static_cast<uint8_t>(toU32(r[1]));
    const uint32_t seasonId = toU32(r[2]);
    const uint32_t accepted = toU32(r[3]);
    const uint32_t declined = toU32(r[4]);
    const uint32_t total = toU32(r[5]);
    const bool expired = toU32(r[6]) != 0;
    // Partida com bots (D4) só vale rating com rating_with_bots; treino nunca.
    const bool ranked = toU32(r[7], 1) != 0;
    if (declined > 0 || (expired && accepted < total)) {
      cancelReadyCheck(matchId, mode, true);
      continue;
    }
    if (accepted < total) continue;

    // Etapa E1: aposta e bilheteria da partida; a aposta sai do ouro de cada humano agora (escrow).
    uint64_t wager = 0, ticketPrice = 0;
    uint32_t challengeId = 0;
    if (hasWagerTables_) {
      auto eco = db.executePreparedQuery(
          std::string("SELECT wager_per_player, challenge_id, ") + (hasSpectatorTables_ ? "ticket_price" : "0") +
              " FROM arena_matches WHERE match_id = ?",
          {std::to_string(matchId)});
      if (!eco.empty() && eco[0].size() >= 3) {
        wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(eco[0][0])));
        challengeId = toU32(eco[0][1]);
        ticketPrice = static_cast<uint64_t>(std::max<int64_t>(0, toI64(eco[0][2])));
      }
      if (wager > 0) {
        uint32_t failedPlayer = 0;
        const std::string why = hostEscrow(matchId, wager, failedPlayer);
        if (!why.empty()) {
          uint64_t affected = 0;
          db.executePreparedUpdate("UPDATE arena_matches SET cancel_reason = ? WHERE match_id = ?",
                                   {why.substr(0, 128), std::to_string(matchId)}, affected);
          // O grupo de quem não tinha o ouro sai da fila; o resto volta (sem penalidade).
          if (failedPlayer != 0) {
            auto q = db.executePreparedQuery(
                "SELECT queue_id FROM arena_match_players WHERE match_id = ? AND player_id = ?",
                {std::to_string(matchId), std::to_string(failedPlayer)});
            if (!q.empty() && !q[0].empty() && toU32(q[0][0]) != 0) {
              db.executePreparedUpdate("DELETE FROM arena_queue_players WHERE queue_id = ?", {q[0][0]}, affected);
              db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ?", {q[0][0]}, affected);
            }
          }
          Core::Logger::getInstance().info("[ArenaQueue] partida {}: aposta não debitada ({})", matchId, why);
          cancelReadyCheck(matchId, mode, false, why);
          continue;
        }
      }
    }

    // Todos aceitaram: abre a cópia e espera a viagem de cada um.
    std::vector<uint32_t> teamA, teamB;
    std::unordered_map<uint32_t, ArenaService::RankInfo> rank;
    for (const auto& p : db.executePreparedQuery(
             "SELECT player_id, team, rating_before FROM arena_match_players WHERE match_id = ?",
             {std::to_string(matchId)})) {
      if (p.size() < 3) continue;
      const uint32_t pid = toU32(p[0]);
      (toU32(p[1]) == 2 ? teamB : teamA).push_back(pid);
      rank[pid].rating = static_cast<int32_t>(toI64(p[2], 1500));
    }
    std::vector<uint32_t> all(teamA);
    all.insert(all.end(), teamB.begin(), teamB.end());
    if (!all.empty()) {
      for (const auto& h : db.executePreparedQuery(
               "SELECT player_id, honor FROM arena_honor_daily WHERE day = CURDATE() AND player_id IN (" +
                   placeholders(all.size()) + ")",
               idParams(all))) {
        if (h.size() >= 2) rank[toU32(h[0])].honorToday = toU32(h[1]);
      }
    }
    // Fases F2/F3: mapa pedido (treino, desafio) e regras escolhidas no treino.
    uint32_t wantedMap = 0;
    bool hasCustom = false;
    ArenaModeSettings customRules;
    if (hasMapColumns_) {
      auto ex = db.executePreparedQuery(
          "SELECT instance_template_id, custom_target, custom_time, win_mode FROM arena_matches WHERE match_id = ?",
          {std::to_string(matchId)});
      if (!ex.empty() && ex[0].size() >= 4) {
        wantedMap = toU32(ex[0][0]);
        if (toU32(ex[0][1]) > 0) {
          const ArenaModeSettings base = deps_.arena->settingsFor(mode);
          ArenaRoomRules rr;
          rr.winMode = ex[0][3] == "points" ? ArenaWinMode::Points : ArenaWinMode::Rounds;
          rr.target = toU32(ex[0][1]);
          rr.timeSeconds = toU32(ex[0][2]);
          if (rr.timeSeconds == 0) {
            rr.timeSeconds = rr.winMode == ArenaWinMode::Points ? base.matchTimeSeconds : base.roundTimeSeconds;
          }
          customRules = ArenaRules::applyRoomRules(base, rr);
          hasCustom = true;
        }
      }
    }
    // Sala personalizada: regras do dono, nunca rating nem honra.
    bool fromRoom = false;
    ArenaModeSettings roomRules;
    uint64_t roomTicket = 0;
    bool roomSpectate = true;
    if (hasRoomTables_) {
      auto room = db.executePreparedQuery(
          std::string("SELECT win_mode, target, time_seconds, ") +
              (hasMapColumns_ ? "map_id, ticket_price, spectate_open" : "0, 0, 1") +
              " FROM arena_rooms WHERE match_id = ? LIMIT 1",
          {std::to_string(matchId)});
      if (!room.empty() && room[0].size() >= 6) {
        ArenaRoomRules rr;
        rr.winMode = room[0][0] == "points" ? ArenaWinMode::Points : ArenaWinMode::Rounds;
        rr.target = toU32(room[0][1], 2);
        rr.timeSeconds = toU32(room[0][2], 120);
        roomRules = ArenaRules::applyRoomRules(deps_.arena->settingsFor(mode), rr);
        fromRoom = true;
        wantedMap = toU32(room[0][3]);
        roomTicket = static_cast<uint64_t>(std::max<int64_t>(0, toI64(room[0][4])));
        roomSpectate = toU32(room[0][5], 1) != 0;
      }
    }
    const ArenaModeSettings* overrideRules = fromRoom ? &roomRules : (hasCustom ? &customRules : nullptr);
    const auto res = deps_.arena->startQueuedMatch(matchId, mode, teamA, teamB, rank, ranked && !fromRoom, seasonId,
                                                   overrideRules, wantedMap);
    uint64_t affected = 0;
    if (!res.ok) {
      Core::Logger::getInstance().warn("[ArenaQueue] partida {} não abriu: {} (todos voltam à fila)", matchId,
                                       res.message);
      cancelReadyCheck(matchId, mode, false, "A partida não abriu: " + res.message);
      continue;
    }
    db.executePreparedUpdate(
        "DELETE FROM arena_queue_players WHERE queue_id IN (SELECT queue_id FROM arena_queue WHERE match_id = ?)",
        {std::to_string(matchId)}, affected);
    db.executePreparedUpdate("DELETE FROM arena_queue WHERE match_id = ?", {std::to_string(matchId)}, affected);
    // Fase F1: espectadores. Sala = escolha do dono; resto = regra do modo (desafio com ingresso sempre aceita).
    if (hasMapColumns_) {
      bool spectate = ticketPrice > 0;
      if (fromRoom) {
        spectate = roomSpectate;
        if (ticketPrice == 0) ticketPrice = roomTicket;
      } else {
        const ArenaModeSettings modeRules = deps_.arena->settingsFor(mode);
        if (modeRules.spectateOpen) spectate = true;
        if (ticketPrice == 0 && modeRules.spectateOpen) ticketPrice = modeRules.spectateTicket;
      }
      if (!spectate) ticketPrice = 0;
      db.executePreparedUpdate("UPDATE arena_matches SET spectate_open = ?, ticket_price = ? WHERE match_id = ?",
                               {spectate ? "1" : "0", std::to_string(ticketPrice), std::to_string(matchId)},
                               affected);
    }
    // Etapa E: aposta (honra sem rating) e bilheteria. Desafio amistoso (valor 0): nem rating nem honra.
    if (wager > 0 || ticketPrice > 0) deps_.arena->setMatchEconomy(matchId, wager, ticketPrice, wager > 0);
    Core::Logger::getInstance().info("[ArenaQueue] partida {} aceita por todos: {}{}", matchId, res.message,
                                     challengeId != 0 ? " (desafio " + std::to_string(challengeId) + ")"
                                                      : std::string());
  }
}

void ArenaQueueService::cancelReadyCheck(uint32_t matchId, uint8_t mode, bool penalize,
                                         const std::string& roomMessage) {
  auto& db = *deps_.db;
  const std::string mid = std::to_string(matchId);
  uint64_t affected = 0;
  db.executePreparedUpdate(
      "UPDATE arena_matches SET status = 'aborted', end_reason = ?, ended_at = NOW() WHERE match_id = ? "
      "AND status = 'ready_check'",
      {std::to_string(static_cast<int>(ArenaEndReason::Aborted)), mid}, affected);
  if (affected == 0) return;
  // Sala personalizada: volta a 'open' com o aviso.
  if (hasRoomTables_) {
    db.executePreparedUpdate(
        "UPDATE arena_rooms SET state = 'open', match_id = 0, revision = revision + 1, last_message = ? "
        "WHERE match_id = ?",
        {roomMessage.empty() ? std::string("A partida foi cancelada.") : roomMessage.substr(0, 128), mid}, affected);
  }
  // Bots do ready check (D4) voltam ao pool.
  if (deps_.bots) {
    std::vector<uint32_t> bots;
    for (const auto& r : db.executePreparedQuery(
             "SELECT player_id FROM arena_match_players WHERE match_id = ? AND is_bot = 1", {mid})) {
      if (!r.empty() && toU32(r[0]) != 0) bots.push_back(toU32(r[0]));
    }
    if (!bots.empty()) deps_.bots->release(bots);
  }
  // Treino que não abriu sai da fila (não volta a tentar sozinho).
  if (hasTrainingColumn_) {
    db.executePreparedUpdate("DELETE qp FROM arena_queue_players qp JOIN arena_queue q ON q.queue_id = qp.queue_id "
                             "WHERE q.match_id = ? AND q.is_training = 1",
                             {mid}, affected);
    db.executePreparedUpdate("DELETE FROM arena_queue WHERE match_id = ? AND is_training = 1", {mid}, affected);
  }
  std::vector<std::string> badQueues;
  if (penalize) {
    const ArenaModeSettings rules = deps_.arena ? deps_.arena->settingsFor(mode) : ArenaRules::defaultsFor(mode);
    for (const auto& r : db.executePreparedQuery(
             "SELECT player_id, queue_id FROM arena_match_players WHERE match_id = ? AND accept_state <> 1", {mid})) {
      if (r.size() < 2) continue;
      if (rules.declinePenaltySeconds > 0) {
        db.executePreparedUpdate(
            "INSERT INTO arena_queue_penalties (player_id, until_at) VALUES (?, NOW() + INTERVAL ? SECOND) "
            "ON DUPLICATE KEY UPDATE until_at = VALUES(until_at)",
            {r[0], std::to_string(rules.declinePenaltySeconds)}, affected);
      }
      badQueues.push_back(r[1]);
    }
  }
  // Grupo de quem recusou sai da fila; o resto volta com o horário original (prioridade).
  for (const auto& q : badQueues) {
    db.executePreparedUpdate("DELETE FROM arena_queue_players WHERE queue_id = ?", {q}, affected);
    db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ?", {q}, affected);
  }
  // Etapa E1: desafio não volta à fila (os dois lados desafiam de novo se quiserem).
  if (hasWagerTables_) {
    db.executePreparedUpdate("DELETE qp FROM arena_queue_players qp JOIN arena_queue q ON q.queue_id = qp.queue_id "
                             "WHERE q.match_id = ? AND q.challenge_id <> 0",
                             {mid}, affected);
    db.executePreparedUpdate("DELETE FROM arena_queue WHERE match_id = ? AND challenge_id <> 0", {mid}, affected);
  }
  db.executePreparedUpdate("UPDATE arena_queue SET state = 'waiting', match_id = 0 WHERE match_id = ?", {mid},
                           affected);
  Core::Logger::getInstance().info("[ArenaQueue] ready check {} cancelado ({} entrada(s) fora da fila)", matchId,
                                   badQueues.size());
}

void ArenaQueueService::hostCleanup() {
  auto& db = *deps_.db;
  uint64_t affected = 0;
  // Canal de origem caiu (sem heartbeat): a entrada sai da fila (o grupo inteiro).
  db.executePreparedUpdate(
      "DELETE q FROM arena_queue q JOIN arena_queue_players qp ON qp.queue_id = q.queue_id "
      "LEFT JOIN game_servers gs ON gs.server_id = qp.origin_server_id "
      "WHERE q.state = 'waiting' AND (gs.server_id IS NULL OR gs.last_heartbeat IS NULL "
      "OR gs.last_heartbeat < NOW(3) - INTERVAL 30 SECOND)",
      {}, affected);
  db.executePreparedUpdate(
      "DELETE qp FROM arena_queue_players qp LEFT JOIN arena_queue q ON q.queue_id = qp.queue_id "
      "WHERE q.queue_id IS NULL",
      {}, affected);
  db.executePreparedUpdate("DELETE FROM arena_queue_penalties WHERE until_at < NOW()", {}, affected);
  // Etapa E1: desafios respondidos/expirados com mais de um dia saem da tabela.
  if (hasWagerTables_) {
    db.executePreparedUpdate(
        "DELETE FROM arena_challenges WHERE state <> 'pending' AND created_at < NOW() - INTERVAL 1 DAY", {}, affected);
  }
  if (!hasRoomTables_) return;
  // Salas: quem ficou offline sai das salas abertas; sala vazia fecha; dono que saiu passa a vez.
  std::vector<std::string> touched;
  for (const auto& r : db.executeQuery(
           "SELECT DISTINCT rp.room_id FROM arena_room_players rp JOIN arena_rooms r ON r.room_id = rp.room_id "
           "LEFT JOIN players p ON p.id = rp.player_id WHERE r.state = 'open' AND COALESCE(p.current_server_id, 0) = 0")) {
    if (!r.empty()) touched.push_back(r[0]);
  }
  db.executePreparedUpdate(
      "DELETE rp FROM arena_room_players rp JOIN arena_rooms r ON r.room_id = rp.room_id "
      "LEFT JOIN players p ON p.id = rp.player_id WHERE r.state = 'open' AND COALESCE(p.current_server_id, 0) = 0",
      {}, affected);
  db.executePreparedUpdate(
      "DELETE r FROM arena_rooms r LEFT JOIN arena_room_players rp ON rp.room_id = r.room_id "
      "WHERE rp.player_id IS NULL AND r.state <> 'starting'",
      {}, affected);
  for (const auto& roomId : touched) {
    db.executePreparedUpdate(
        "UPDATE arena_rooms r SET r.owner_id = (SELECT rp.player_id FROM arena_room_players rp "
        "WHERE rp.room_id = r.room_id ORDER BY rp.joined_at LIMIT 1) WHERE r.room_id = ? AND NOT EXISTS "
        "(SELECT 1 FROM arena_room_players rp2 WHERE rp2.room_id = r.room_id AND rp2.player_id = r.owner_id)",
        {roomId}, affected);
    bumpRoom(toU32(roomId), "");
  }
}

// ---------------- Salas personalizadas (151 ações 8-14, 156/157) ----------------

std::string ArenaQueueService::checkAtArenaMaster(uint32_t playerId, uint32_t npcInstanceId) {
  if (isHost()) return "Você já está no servidor de arena.";
  NpcManager::PortalInfo master;
  if (!deps_.combat || !deps_.combat->getNpcArenaMasterInfo(npcInstanceId, master)) {
    return "Fale com o Mestre da Arena.";
  }
  float px = 0.f, py = 0.f, pz = 0.f;
  if (!deps_.movement || !deps_.movement->tryGetPlayerPosition(playerId, px, py, pz)) return "Posição indisponível.";
  if (deps_.movement->getPlayerLayer(playerId) != 0) return "Fale com o Mestre da Arena.";
  const float dx = px - master.x;
  const float dy = py - master.y;
  const float maxDist = master.interactionRadius + kMasterRangeSlack;
  if (dx * dx + dy * dy > maxDist * maxDist) return "Você está longe do Mestre da Arena.";
  if (!deps_.directory || !deps_.directory->pickArenaHost()) return "Arena indisponível no momento.";
  if (deps_.transfer) {
    const ChannelSwitchStatus st = deps_.transfer->checkArenaQueueConditions(playerId);
    if (st != ChannelSwitchStatus::Ok) return leaveStatusText(st);
  }
  return "";
}

std::string ArenaQueueService::checkFreeForArena(uint32_t playerId, uint32_t minLevel) {
  auto& db = *deps_.db;
  const std::string pid = std::to_string(playerId);
  auto me = db.executePreparedQuery("SELECT level, COALESCE(current_server_id, 0) FROM players WHERE id = ?", {pid});
  if (me.empty() || me[0].size() < 2 || toU32(me[0][1]) == 0) return "Personagem não encontrado.";
  if (toU32(me[0][0]) < minLevel) return "Você precisa do nível " + std::to_string(minLevel) + ".";
  if (!db.executePreparedQuery("SELECT 1 FROM arena_queue_players WHERE player_id = ?", {pid}).empty()) {
    return "Saia da fila da arena antes.";
  }
  if (!db.executePreparedQuery("SELECT 1 FROM arena_match_players amp JOIN arena_matches am ON am.match_id = "
                               "amp.match_id WHERE amp.player_id = ? AND am.status IN ('ready_check', 'waiting', "
                               "'running') LIMIT 1",
                               {pid})
           .empty()) {
    return "Você já está numa partida.";
  }
  if (!db.executePreparedQuery("SELECT 1 FROM arena_room_players WHERE player_id = ?", {pid}).empty()) {
    return "Você já está numa sala. Saia dela antes.";
  }
  return "";
}

ArenaQueueService::RoomRef ArenaQueueService::roomOf(uint32_t playerId) {
  RoomRef ref;
  auto rows = deps_.db->executePreparedQuery(
      "SELECT r.room_id, r.owner_id, r.state, r.mode, r.bots_fill FROM arena_room_players rp "
      "JOIN arena_rooms r ON r.room_id = rp.room_id WHERE rp.player_id = ? LIMIT 1",
      {std::to_string(playerId)});
  if (!rows.empty() && rows[0].size() >= 5) {
    ref.roomId = toU32(rows[0][0]);
    ref.ownerId = toU32(rows[0][1]);
    ref.state = rows[0][2];
    ref.mode = static_cast<uint8_t>(toU32(rows[0][3]));
    ref.botsFill = toU32(rows[0][4]) != 0;
  }
  return ref;
}

void ArenaQueueService::bumpRoom(uint32_t roomId, const std::string& message) {
  uint64_t affected = 0;
  deps_.db->executePreparedUpdate(
      "UPDATE arena_rooms SET revision = revision + 1, last_message = ? WHERE room_id = ?",
      {message.substr(0, 128), std::to_string(roomId)}, affected);
  lastOriginPollMs_ = 0;  // este canal reenvia o 157 já no próximo giro
}

bool ArenaQueueService::buildRoomState(uint32_t roomId, ArenaRoomStatePayload& out) {
  auto& db = *deps_.db;
  const std::string rid = std::to_string(roomId);
  const bool ext = hasMapColumns_;
  auto rows = db.executePreparedQuery(
      std::string("SELECT r.state, r.mode, r.win_mode, r.target, r.time_seconds, r.bots_fill, r.bot_group, "
                  "(r.password_hash <> ''), r.owner_id, r.name, COALESCE(p.character_name, ''), r.last_message, ") +
          (ext ? "r.map_id, r.wager_per_player, r.ticket_price, r.spectate_open, "
                 "COALESCE(NULLIF(it.arena_display_name, ''), it.name, '') "
               : "0, 0, 0, 1, '' ") +
          "FROM arena_rooms r LEFT JOIN players p ON p.id = r.owner_id " +
          (ext ? "LEFT JOIN instance_templates it ON it.instance_template_id = r.map_id " : "") +
          "WHERE r.room_id = ?",
      {rid});
  if (rows.empty() || rows[0].size() < 17) return false;
  const auto& r = rows[0];
  out = ArenaRoomStatePayload{};
  out.info.roomId = roomId;
  out.info.state = static_cast<uint8_t>(r[0] == "playing"    ? ArenaRoomStateKind::Playing
                                        : r[0] == "starting" ? ArenaRoomStateKind::Starting
                                                             : ArenaRoomStateKind::Open);
  out.info.mode = static_cast<uint8_t>(toU32(r[1]));
  out.info.winMode = r[2] == "points" ? 1 : 0;
  out.info.target = static_cast<uint16_t>(std::min<uint32_t>(toU32(r[3]), 65535));
  out.info.timeSeconds = static_cast<uint16_t>(std::min<uint32_t>(toU32(r[4]), 65535));
  out.info.botsFill = toU32(r[5]) != 0 ? 1 : 0;
  out.info.botGroup = toU32(r[6]) == 1 ? 1 : 0;
  out.info.locked = toU32(r[7]) != 0 ? 1 : 0;
  out.info.ownerId = toU32(r[8]);
  out.info.name = r[9];
  out.info.ownerName = r[10];
  out.text = r[11];
  out.info.mapId = toU32(r[12]);
  out.info.wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[13])));
  out.info.ticketPrice = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[14])));
  out.info.spectate = toU32(r[15], 1) != 0 ? 1 : 0;
  out.info.mapName = out.info.mapId == 0 || r[16].empty() ? std::string("Aleatório") : r[16];
  for (const auto& m : db.executePreparedQuery(
           "SELECT rp.player_id, rp.team, p.level, p.class_id, p.character_name FROM arena_room_players rp "
           "JOIN players p ON p.id = rp.player_id WHERE rp.room_id = ? ORDER BY rp.joined_at",
           {rid})) {
    if (m.size() < 5) continue;
    ArenaRoomMemberWire w;
    w.playerId = toU32(m[0]);
    w.team = toU32(m[1]) == 2 ? 2 : 1;
    w.level = static_cast<uint16_t>(std::min<uint32_t>(toU32(m[2]), 65535));
    w.classId = static_cast<uint8_t>(std::min<uint32_t>(toU32(m[3]), 255));
    w.name = m[4];
    out.members.push_back(std::move(w));
  }
  out.info.humans = static_cast<uint8_t>(std::min<size_t>(out.members.size(), 255));
  return true;
}

void ArenaQueueService::sendRoomLeft(uint32_t playerId, const std::string& text) {
  roomSent_.erase(playerId);
  ArenaRoomStatePayload p;
  p.text = text;
  if (deps_.movement) deps_.movement->sendToPlayer(playerId, encodeArenaRoomState(p));
}

void ArenaQueueService::handleRoomCreate(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  auto& db = *deps_.db;
  const uint8_t mode = req.mode;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, mode, why); };
  if (!ArenaRules::isValidMode(mode) || !deps_.arena) return refuse("Escolha 1x1, 3x3 ou 5x5.");
  const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
  if (!rules.enabled || !rules.roomsEnabled) return refuse("Salas fechadas neste modo.");
  std::string why = checkAtArenaMaster(playerId, req.npcInstanceId);
  if (why.empty()) why = checkFreeForArena(playerId, rules.minLevel);
  if (!why.empty()) return refuse(why);
  RoomChoice choice;
  why = parseRoomChoice(playerId, mode, req, rules, choice);
  if (!why.empty()) return refuse(why);
  const ArenaRoomRules& rr = choice.rules;

  std::string name = req.name;
  while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) name.pop_back();
  while (!name.empty() && (name.front() == ' ' || name.front() == '\t')) name.erase(name.begin());
  if (name.empty()) {
    auto me = db.executePreparedQuery("SELECT character_name FROM players WHERE id = ?", {std::to_string(playerId)});
    name = "Sala de " + (!me.empty() && !me[0].empty() ? me[0][0] : std::string("jogador"));
  }
  if (name.size() > 48) name.resize(48);

  uint64_t roomId = 0;
  const std::string pid = std::to_string(playerId);
  const std::string pass = req.password;
  const std::string insert =
      pass.empty()
          ? "INSERT INTO arena_rooms (name, owner_id, mode, win_mode, target, time_seconds, bots_fill, bot_group, "
            "password_hash) VALUES (?, ?, ?, ?, ?, ?, ?, ?, '')"
          : "INSERT INTO arena_rooms (name, owner_id, mode, win_mode, target, time_seconds, bots_fill, bot_group, "
            "password_hash) VALUES (?, ?, ?, ?, ?, ?, ?, ?, SHA2(?, 256))";
  std::vector<std::string> args{name,
                                pid,
                                std::to_string(mode),
                                rr.winMode == ArenaWinMode::Points ? "points" : "rounds",
                                std::to_string(rr.target),
                                std::to_string(rr.timeSeconds),
                                choice.botsFill ? "1" : "0",
                                choice.eliteBots ? "1" : "0"};
  if (!pass.empty()) args.push_back(pass);
  if (!db.executePreparedInsert(insert, args, roomId) || roomId == 0) return refuse("Falha ao abrir a sala.");
  const uint32_t sid = serverId();
  if (!db.executePreparedInsert(
          "INSERT INTO arena_room_players (player_id, room_id, team, origin_server_id) VALUES (?, ?, 1, ?)",
          {pid, std::to_string(roomId), std::to_string(sid)})) {
    uint64_t affected = 0;
    db.executePreparedUpdate("DELETE FROM arena_rooms WHERE room_id = ?", {std::to_string(roomId)}, affected);
    return refuse("Você já está numa sala.");
  }
  if (hasMapColumns_) {
    uint64_t affected = 0;
    db.executePreparedUpdate(
        "UPDATE arena_rooms SET map_id = ?, wager_per_player = ?, ticket_price = ?, spectate_open = ? WHERE room_id = ?",
        {std::to_string(choice.mapId), std::to_string(choice.wager), std::to_string(choice.ticketPrice),
         choice.spectate ? "1" : "0", std::to_string(roomId)},
        affected);
    recordRoomIp(playerId);
  }
  Core::Logger::getInstance().info(
      "[ArenaRoom] sala {} '{}' aberta por {} (modo {}, {} {}, {} s, bots {}, mapa {}, aposta {}, ingresso {})", roomId,
      name, playerId, mode, rr.winMode == ArenaWinMode::Points ? "pontos" : "rodadas", rr.target, rr.timeSeconds,
      choice.botsFill ? "sim" : "não", choice.mapId, choice.wager, choice.ticketPrice);
  bumpRoom(static_cast<uint32_t>(roomId), "Sala aberta. Chame os jogadores e inicie quando quiser.");
}

void ArenaQueueService::handleRoomJoin(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  auto& db = *deps_.db;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, 0, why); };
  const std::string rid = std::to_string(req.roomId);
  auto rows = db.executePreparedQuery(
      std::string("SELECT mode, state, (password_hash = '' OR password_hash = SHA2(?, 256)), ") +
          (hasMapColumns_ ? "wager_per_player" : "0") + " FROM arena_rooms WHERE room_id = ?",
      {req.password, rid});
  if (rows.empty() || rows[0].size() < 4) return refuse("Essa sala não existe mais.");
  const uint64_t roomWager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(rows[0][3])));
  const uint8_t mode = static_cast<uint8_t>(toU32(rows[0][0]));
  if (rows[0][1] != "open") return refuse("A partida dessa sala já começou.");
  if (toU32(rows[0][2]) == 0) return refuse("Senha incorreta.");
  const ArenaModeSettings rules = deps_.arena ? deps_.arena->settingsFor(mode) : ArenaRules::defaultsFor(mode);
  std::string why = checkAtArenaMaster(playerId, req.npcInstanceId);
  if (why.empty()) why = checkFreeForArena(playerId, rules.minLevel);
  if (why.empty() && roomWager > 0) why = checkWagerAbility(playerId, roomWager, rules);
  if (!why.empty()) return refuse(why);

  uint32_t countA = 0, countB = 0;
  for (const auto& r :
       db.executePreparedQuery("SELECT team, COUNT(*) FROM arena_room_players WHERE room_id = ? GROUP BY team", {rid})) {
    if (r.size() < 2) continue;
    (toU32(r[0]) == 2 ? countB : countA) = toU32(r[1]);
  }
  if (countA >= mode && countB >= mode) return refuse("A sala está cheia.");
  const std::string team = countA <= countB && countA < mode ? "1" : "2";
  if (!db.executePreparedInsert(
          "INSERT INTO arena_room_players (player_id, room_id, team, origin_server_id) VALUES (?, ?, ?, ?)",
          {std::to_string(playerId), rid, team, std::to_string(serverId())})) {
    return refuse("Você já está numa sala.");
  }
  if (hasMapColumns_) recordRoomIp(playerId);
  auto me = db.executePreparedQuery("SELECT character_name FROM players WHERE id = ?", {std::to_string(playerId)});
  bumpRoom(req.roomId, (!me.empty() && !me[0].empty() ? me[0][0] : std::string("Alguém")) + " entrou na sala." +
                           (roomWager > 0 ? " Aposta: " + ArenaRules::formatGoldShort(roomWager) + " por jogador."
                                          : std::string()));
}

void ArenaQueueService::handleRoomLeave(uint32_t playerId, bool gone) {
  auto& db = *deps_.db;
  // Saída do servidor de arena = volta da partida: a sala continua.
  if (gone && isHost()) return;
  const RoomRef ref = roomOf(playerId);
  if (ref.roomId == 0) {
    if (!gone) sendRoomLeft(playerId, "");
    return;
  }
  // Caiu ou trocou de canal com a partida montando/rodando: continua na sala (a viagem é da própria arena).
  if (gone && ref.state != "open") return;
  const std::string rid = std::to_string(ref.roomId);
  uint64_t affected = 0;
  db.executePreparedUpdate("DELETE FROM arena_room_players WHERE player_id = ?", {std::to_string(playerId)},
                           affected);
  auto left = db.executePreparedQuery(
      "SELECT player_id FROM arena_room_players WHERE room_id = ? ORDER BY joined_at LIMIT 1", {rid});
  if (left.empty() || left[0].empty()) {
    db.executePreparedUpdate("DELETE FROM arena_rooms WHERE room_id = ? AND state <> 'starting'", {rid}, affected);
    Core::Logger::getInstance().info("[ArenaRoom] sala {} fechada (vazia)", ref.roomId);
  } else {
    if (ref.ownerId == playerId) {
      db.executePreparedUpdate("UPDATE arena_rooms SET owner_id = ? WHERE room_id = ?", {left[0][0], rid}, affected);
    }
    auto me = db.executePreparedQuery("SELECT character_name FROM players WHERE id = ?", {std::to_string(playerId)});
    bumpRoom(ref.roomId, (!me.empty() && !me[0].empty() ? me[0][0] : std::string("Alguém")) + " saiu da sala.");
  }
  if (!gone) sendRoomLeft(playerId, "Você saiu da sala.");
}

void ArenaQueueService::handleRoomTeam(uint32_t playerId, uint8_t team) {
  auto& db = *deps_.db;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, 0, why); };
  const RoomRef ref = roomOf(playerId);
  if (ref.roomId == 0) return refuse("Você não está numa sala.");
  if (ref.state != "open") return refuse("A partida já começou.");
  if (team != 1 && team != 2) return;
  auto count = db.executePreparedQuery(
      "SELECT COUNT(*) FROM arena_room_players WHERE room_id = ? AND team = ? AND player_id <> ?",
      {std::to_string(ref.roomId), std::to_string(team), std::to_string(playerId)});
  if (!count.empty() && !count[0].empty() && toU32(count[0][0]) >= ref.mode) return refuse("Esse time está cheio.");
  uint64_t affected = 0;
  db.executePreparedUpdate("UPDATE arena_room_players SET team = ? WHERE player_id = ?",
                           {std::to_string(team), std::to_string(playerId)}, affected);
  if (affected > 0) bumpRoom(ref.roomId, "");
}

void ArenaQueueService::handleRoomKick(uint32_t playerId, uint32_t targetId) {
  auto& db = *deps_.db;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, 0, why); };
  const RoomRef ref = roomOf(playerId);
  if (ref.roomId == 0) return refuse("Você não está numa sala.");
  if (ref.ownerId != playerId) return refuse("Só o dono da sala pode expulsar.");
  if (ref.state != "open") return refuse("A partida já começou.");
  if (targetId == 0 || targetId == playerId) return;
  uint64_t affected = 0;
  db.executePreparedUpdate("DELETE FROM arena_room_players WHERE player_id = ? AND room_id = ?",
                           {std::to_string(targetId), std::to_string(ref.roomId)}, affected);
  if (affected == 0) return refuse("Esse jogador não está na sala.");
  bumpRoom(ref.roomId, "Um jogador foi expulso da sala.");
  // No mesmo canal: avisa na hora; em outro canal, o pollRooms de lá manda o 157 de saída.
  if (deps_.movement && deps_.movement->getClientIdForPlayer(targetId) != 0) {
    sendRoomLeft(targetId, "Você foi expulso da sala.");
  }
}

void ArenaQueueService::handleRoomStart(uint32_t playerId) {
  auto& db = *deps_.db;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, 0, why); };
  const RoomRef ref = roomOf(playerId);
  if (ref.roomId == 0) return refuse("Você não está numa sala.");
  if (ref.ownerId != playerId) return refuse("Só o dono da sala pode iniciar.");
  if (ref.state != "open") return refuse("A partida já está começando.");
  if (!deps_.directory || !deps_.directory->pickArenaHost()) return refuse("Arena indisponível no momento.");
  if (deps_.transfer) {
    const ChannelSwitchStatus st = deps_.transfer->checkArenaQueueConditions(playerId);
    if (st != ChannelSwitchStatus::Ok) return refuse(leaveStatusText(st));
  }
  uint32_t countA = 0, countB = 0;
  for (const auto& r : db.executePreparedQuery(
           "SELECT team, COUNT(*) FROM arena_room_players WHERE room_id = ? GROUP BY team",
           {std::to_string(ref.roomId)})) {
    if (r.size() < 2) continue;
    (toU32(r[0]) == 2 ? countB : countA) = toU32(r[1]);
  }
  if (!ref.botsFill && (countA == 0 || countB == 0)) {
    return refuse("Cada time precisa de pelo menos um jogador (ou ligue os bots).");
  }
  if (countA > ref.mode || countB > ref.mode) return refuse("Um dos times está acima do limite.");
  uint64_t affected = 0;
  db.executePreparedUpdate(
      "UPDATE arena_rooms SET state = 'starting', revision = revision + 1, last_message = ? "
      "WHERE room_id = ? AND state = 'open'",
      {"Montando a partida...", std::to_string(ref.roomId)}, affected);
  if (affected == 0) return refuse("A partida já está começando.");
  lastOriginPollMs_ = 0;
  Core::Logger::getInstance().info("[ArenaRoom] sala {}: {} iniciou ({} x {} jogador(es))", ref.roomId, playerId,
                                   countA, countB);
}

void ArenaQueueService::handleRoomList(uint32_t playerId) {
  std::vector<ArenaRoomInfoWire> rooms;
  const bool ext = hasMapColumns_;
  for (const auto& r : deps_.db->executeQuery(
           std::string("SELECT r.room_id, r.state, r.mode, r.win_mode, r.target, r.time_seconds, r.bots_fill, "
                       "r.bot_group, (r.password_hash <> ''), COUNT(rp.player_id), r.owner_id, r.name, "
                       "COALESCE(p.character_name, ''), ") +
           (ext ? "r.map_id, r.wager_per_player, r.ticket_price, r.spectate_open, "
                  "COALESCE(NULLIF(it.arena_display_name, ''), it.name, '') "
                : "0, 0, 0, 1, '' ") +
           "FROM arena_rooms r LEFT JOIN arena_room_players rp ON rp.room_id = r.room_id "
           "LEFT JOIN players p ON p.id = r.owner_id " +
           (ext ? "LEFT JOIN instance_templates it ON it.instance_template_id = r.map_id " : "") +
           "GROUP BY r.room_id, r.state, r.mode, r.win_mode, r.target, r.time_seconds, r.bots_fill, r.bot_group, "
           "r.password_hash, r.owner_id, r.name, p.character_name, r.created_at" +
           (ext ? ", r.map_id, r.wager_per_player, r.ticket_price, r.spectate_open, it.arena_display_name, it.name"
                : "") +
           " ORDER BY (r.state = 'open') DESC, r.created_at DESC LIMIT 40")) {
    if (r.size() < 18) continue;
    ArenaRoomInfoWire w;
    w.roomId = toU32(r[0]);
    w.state = static_cast<uint8_t>(r[1] == "playing"    ? ArenaRoomStateKind::Playing
                                   : r[1] == "starting" ? ArenaRoomStateKind::Starting
                                                        : ArenaRoomStateKind::Open);
    w.mode = static_cast<uint8_t>(toU32(r[2]));
    w.winMode = r[3] == "points" ? 1 : 0;
    w.target = static_cast<uint16_t>(std::min<uint32_t>(toU32(r[4]), 65535));
    w.timeSeconds = static_cast<uint16_t>(std::min<uint32_t>(toU32(r[5]), 65535));
    w.botsFill = toU32(r[6]) != 0 ? 1 : 0;
    w.botGroup = toU32(r[7]) == 1 ? 1 : 0;
    w.locked = toU32(r[8]) != 0 ? 1 : 0;
    w.humans = static_cast<uint8_t>(std::min<uint32_t>(toU32(r[9]), 255));
    w.ownerId = toU32(r[10]);
    w.name = r[11];
    w.ownerName = r[12];
    w.mapId = toU32(r[13]);
    w.wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[14])));
    w.ticketPrice = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[15])));
    w.spectate = toU32(r[16], 1) != 0 ? 1 : 0;
    w.mapName = w.mapId == 0 || r[17].empty() ? std::string("Aleatório") : r[17];
    rooms.push_back(std::move(w));
  }
  if (deps_.movement) deps_.movement->sendToPlayer(playerId, encodeArenaRoomList(rooms));
}

void ArenaQueueService::pollRooms() {
  auto& db = *deps_.db;
  const uint32_t sid = serverId();
  if (sid == 0 || !deps_.movement) return;
  // Membros que estão neste canal agora (vale também na volta da arena, que pode ser outro canal).
  auto rows = db.executePreparedQuery(
      "SELECT rp.player_id, rp.room_id, r.revision FROM arena_room_players rp "
      "JOIN arena_rooms r ON r.room_id = rp.room_id JOIN players p ON p.id = rp.player_id "
      "WHERE p.current_server_id = ?",
      {std::to_string(sid)});
  std::unordered_set<uint32_t> seen;
  std::unordered_map<uint32_t, std::vector<uint8_t>> built;
  for (const auto& r : rows) {
    if (r.size() < 3) continue;
    const uint32_t pid = toU32(r[0]);
    const uint32_t roomId = toU32(r[1]);
    const uint32_t cid = deps_.movement->getClientIdForPlayer(pid);
    if (cid == 0) continue;
    seen.insert(pid);
    const std::string sig = r[1] + ":" + r[2] + ":" + std::to_string(cid);
    auto it = roomSent_.find(pid);
    if (it != roomSent_.end() && it->second == sig) continue;
    auto b = built.find(roomId);
    if (b == built.end()) {
      ArenaRoomStatePayload p;
      if (!buildRoomState(roomId, p)) continue;
      b = built.emplace(roomId, encodeArenaRoomState(p)).first;
    }
    deps_.movement->sendToPlayer(pid, b->second);
    roomSent_[pid] = sig;
  }
  // Saiu da sala por outro canal (expulso, sala fechou): avisa quem ainda está conectado aqui.
  for (auto it = roomSent_.begin(); it != roomSent_.end();) {
    if (seen.count(it->first) > 0) {
      ++it;
      continue;
    }
    const uint32_t pid = it->first;
    it = roomSent_.erase(it);
    if (deps_.movement->getClientIdForPlayer(pid) == 0) continue;
    ArenaRoomStatePayload p;
    p.text = "Você não está mais na sala.";
    deps_.movement->sendToPlayer(pid, encodeArenaRoomState(p));
  }
}

void ArenaQueueService::hostStartRooms() {
  auto& db = *deps_.db;
  if (!deps_.arena) return;
  const uint32_t sid = serverId();
  if (sid == 0) return;
  auto rooms = db.executeQuery(
      std::string("SELECT room_id, mode, win_mode, bots_fill, bot_group, ") +
      (hasMapColumns_ ? "wager_per_player" : "0") + " FROM arena_rooms WHERE state = 'starting' LIMIT 10");
  for (const auto& room : rooms) {
    if (room.size() < 6) continue;
    const uint64_t roomWager = hasWagerTables_ ? static_cast<uint64_t>(std::max<int64_t>(0, toI64(room[5]))) : 0;
    const uint32_t roomId = toU32(room[0]);
    const std::string rid = room[0];
    const uint8_t mode = static_cast<uint8_t>(toU32(room[1]));
    const bool botsFill = toU32(room[3]) != 0;
    uint64_t affected = 0;
    auto backToOpen = [&](const std::string& why) {
      db.executePreparedUpdate(
          "UPDATE arena_rooms SET state = 'open', match_id = 0, revision = revision + 1, last_message = ? "
          "WHERE room_id = ? AND state = 'starting'",
          {why.substr(0, 128), rid}, affected);
      Core::Logger::getInstance().info("[ArenaRoom] sala {} não iniciou: {}", roomId, why);
    };
    if (!ArenaRules::isValidMode(mode) || !deps_.arena->hasTemplateFor(mode)) {
      backToOpen("Nenhum mapa de arena aceita este modo agora.");
      continue;
    }
    const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
    // Só quem está online entra; a origem de cada um é o canal em que está agora.
    struct Member {
      uint32_t id = 0;
      uint8_t team = 1;
      uint32_t origin = 0;
      int32_t level = 1;
      uint32_t account = 0;
      std::string ip;
      std::string name;
    };
    std::vector<Member> members;
    for (const auto& m : db.executePreparedQuery(
             std::string("SELECT rp.player_id, rp.team, COALESCE(p.current_server_id, 0), p.level, p.account_id, ") +
                 (hasMapColumns_ ? "rp.client_ip" : "''") +
                 ", p.character_name FROM arena_room_players rp "
                 "JOIN players p ON p.id = rp.player_id WHERE rp.room_id = ? ORDER BY rp.joined_at",
             {rid})) {
      if (m.size() < 7 || toU32(m[2]) == 0) continue;
      Member mb;
      mb.id = toU32(m[0]);
      mb.team = toU32(m[1]) == 2 ? 2 : 1;
      mb.origin = toU32(m[2]);
      mb.level = static_cast<int32_t>(toI64(m[3], 1));
      mb.account = toU32(m[4]);
      mb.ip = m[5];
      mb.name = m[6];
      members.push_back(mb);
    }
    size_t humansA = 0, humansB = 0;
    for (const auto& m : members) (m.team == 2 ? humansB : humansA)++;
    if (humansA + humansB == 0) {
      backToOpen("Ninguém da sala está online.");
      continue;
    }
    if (humansA > mode || humansB > mode) {
      backToOpen("Um dos times está acima do limite.");
      continue;
    }
    const size_t botsA = botsFill ? mode - humansA : 0;
    const size_t botsB = botsFill ? mode - humansB : 0;
    if (humansA + botsA == 0 || humansB + botsB == 0) {
      backToOpen("Cada time precisa de pelo menos um jogador (ou ligue os bots).");
      continue;
    }
    // Fase F2: aposta na sala (o débito acontece no ready check, como na fila).
    if (roomWager > 0) {
      const std::string econ = ArenaRules::roomEconomyRefusal(roomWager, 0, botsA + botsB > 0, rules);
      if (!econ.empty()) {
        backToOpen(econ);
        continue;
      }
      std::string colluding;
      for (const auto& a : members) {
        if (a.team != 1 || !colluding.empty()) continue;
        for (const auto& b : members) {
          if (b.team != 2) continue;
          if (ArenaRules::sameOwner(a.account, a.ip, b.account, b.ip, rules.wagerBlockSameIp)) {
            colluding = a.name + " e " + b.name;
            break;
          }
        }
      }
      if (!colluding.empty()) {
        backToOpen("Aposta recusada: mesma conta ou mesma rede nos dois times (" + colluding + ").");
        continue;
      }
    }
    BotService::ReserveResult reserved;
    reserved.ok = true;
    if (botsA + botsB > 0) {
      if (!deps_.bots || !rules.botsEnabled) {
        backToOpen("Bots indisponíveis neste modo.");
        continue;
      }
      BotService::ReserveRequest req;
      req.count = botsA + botsB;
      req.showTag = rules.showBotTag;
      if (toU32(room[4]) == 1) req.group = "elite";
      for (const auto& m : members) req.humanLevels.push_back(m.level);
      reserved = deps_.bots->reserve(req, kBotParkX, kBotParkY, 0.f);
      if (!reserved.ok) {
        backToOpen("Sem bots livres no momento: " + reserved.message);
        continue;
      }
    }
    uint64_t matchId = 0;
    if (!db.executePreparedInsert(
            "INSERT INTO arena_matches (mode, win_mode, instance_template_id, server_id, status, is_test, is_ranked, "
            "season_id, ready_deadline) VALUES (?, ?, 0, ?, 'ready_check', 0, 0, 0, NOW() + INTERVAL 60 SECOND)",
            {std::to_string(mode), room[2] == "points" ? "points" : "rounds", std::to_string(sid)}, matchId) ||
        matchId == 0) {
      if (!reserved.botIds.empty()) deps_.bots->release(reserved.botIds);
      backToOpen("Falha ao montar a partida.");
      continue;
    }
    const std::string mid = std::to_string(matchId);
    const std::string rating = std::to_string(rules.ratingInitial);
    if (roomWager > 0) {
      db.executePreparedUpdate("UPDATE arena_matches SET wager_per_player = ? WHERE match_id = ?",
                               {std::to_string(roomWager), mid}, affected);
    }
    for (const auto& m : members) {
      db.executePreparedUpdate(
          "INSERT INTO arena_match_players (match_id, player_id, team, is_bot, origin_server_id, queue_id, "
          "accept_state, rating_before) VALUES (?, ?, ?, 0, ?, 0, 1, ?)",
          {mid, std::to_string(m.id), std::to_string(m.team), std::to_string(m.origin), rating}, affected);
    }
    for (size_t i = 0; i < reserved.botIds.size(); ++i) {
      db.executePreparedUpdate(
          "INSERT INTO arena_match_players (match_id, player_id, team, is_bot, origin_server_id, queue_id, "
          "accept_state, rating_before) VALUES (?, ?, ?, 1, ?, 0, 1, ?)",
          {mid, std::to_string(reserved.botIds[i]), i < botsA ? "1" : "2", std::to_string(sid), rating}, affected);
    }
    db.executePreparedUpdate(
        "UPDATE arena_rooms SET state = 'playing', match_id = ?, revision = revision + 1, last_message = ? "
        "WHERE room_id = ? AND state = 'starting'",
        {mid, "Partida pronta! Indo para a arena...", rid}, affected);
    if (affected == 0) {
      // A sala fechou neste instante: desfaz.
      cancelReadyCheck(static_cast<uint32_t>(matchId), mode, false);
      continue;
    }
    Core::Logger::getInstance().info("[ArenaRoom] sala {}: partida {} montada ({}+{} bot(s) x {}+{} bot(s), sem rating)",
                                     roomId, matchId, humansA, botsA, humansB, botsB);
  }
}

void ArenaQueueService::hostReopenRooms() {
  uint64_t affected = 0;
  deps_.db->executePreparedUpdate(
      "UPDATE arena_rooms r LEFT JOIN arena_matches am ON am.match_id = r.match_id "
      "SET r.state = 'open', r.match_id = 0, r.revision = r.revision + 1, r.last_message = ? "
      "WHERE r.state = 'playing' AND (am.match_id IS NULL OR am.status NOT IN ('ready_check', 'waiting', 'running'))",
      {"Partida encerrada. O dono pode iniciar outra."}, affected);
  if (affected > 0) {
    // Sala vazia (todos saíram durante a partida) fecha aqui.
    deps_.db->executePreparedUpdate(
        "DELETE r FROM arena_rooms r LEFT JOIN arena_room_players rp ON rp.room_id = r.room_id "
        "WHERE rp.player_id IS NULL AND r.state = 'open'",
        {}, affected);
  }
}

// ---------------- Temporada e rating ----------------

ArenaQueueService::Season ArenaQueueService::activeSeason() {
  const int64_t now = nowMs();
  if (seasonLoadedMs_ != 0 && now - seasonLoadedMs_ < kSeasonCacheMs) return season_;
  seasonLoadedMs_ = now;
  season_ = Season{};
  auto rows = deps_.db->executeQuery(
      "SELECT season_id, soft_reset_percent FROM arena_seasons WHERE is_active = 1 ORDER BY season_id DESC LIMIT 1");
  if (!rows.empty() && rows[0].size() >= 2) {
    season_.id = toU32(rows[0][0]);
    season_.softResetPercent = toU32(rows[0][1], 50);
  }
  return season_;
}

int32_t ArenaQueueService::loadRating(uint32_t playerId, uint8_t mode, const Season& season, int32_t initial) {
  const std::string pid = std::to_string(playerId);
  const std::string m = std::to_string(mode);
  auto cur = deps_.db->executePreparedQuery(
      "SELECT rating FROM arena_ratings WHERE player_id = ? AND mode = ? AND season_id = ? LIMIT 1",
      {pid, m, std::to_string(season.id)});
  if (!cur.empty() && !cur[0].empty()) return static_cast<int32_t>(toI64(cur[0][0], initial));
  // Primeira partida da temporada: parte do rating anterior, aproximado do inicial (reset suave).
  auto prev = deps_.db->executePreparedQuery(
      "SELECT rating FROM arena_ratings WHERE player_id = ? AND mode = ? AND season_id < ? "
      "ORDER BY season_id DESC LIMIT 1",
      {pid, m, std::to_string(season.id)});
  if (!prev.empty() && !prev[0].empty()) {
    return ArenaRules::softReset(static_cast<int32_t>(toI64(prev[0][0], initial)), initial, season.softResetPercent);
  }
  return initial;
}

// ---------------- Etapa E1: aposta e desafio (servidor de arena) ----------------

uint32_t ArenaQueueService::openReadyCheck(uint8_t mode, const ArenaModeSettings& rules,
                                           const std::vector<uint64_t>& teamA, const std::vector<uint64_t>& teamB,
                                           uint64_t wager, uint32_t challengeId, uint64_t ticketPrice,
                                           uint32_t templateId) {
  auto& db = *deps_.db;
  const Season season = activeSeason();
  uint64_t matchId = 0;
  // Aposta e desafio nunca mexem no rating (is_ranked = 0).
  if (!db.executePreparedInsert(
          "INSERT INTO arena_matches (mode, win_mode, instance_template_id, server_id, status, is_test, is_ranked, "
          "season_id, ready_deadline) VALUES (?, ?, 0, ?, 'ready_check', 0, 0, ?, NOW() + INTERVAL ? SECOND)",
          {std::to_string(mode), rules.winMode == ArenaWinMode::Points ? "points" : "rounds",
           std::to_string(serverId()), std::to_string(season.id), std::to_string(rules.readyCheckSeconds)},
          matchId) ||
      matchId == 0) {
    Core::Logger::getInstance().error("[ArenaQueue] falha ao criar o ready check (modo {}, aposta/desafio)", mode);
    return 0;
  }
  const std::string mid = std::to_string(matchId);
  uint64_t affected = 0;
  db.executePreparedUpdate("UPDATE arena_matches SET wager_per_player = ?, challenge_id = ? WHERE match_id = ?",
                           {std::to_string(wager), std::to_string(challengeId), mid}, affected);
  if (ticketPrice > 0 && hasSpectatorTables_) {
    db.executePreparedUpdate("UPDATE arena_matches SET ticket_price = ? WHERE match_id = ?",
                             {std::to_string(ticketPrice), mid}, affected);
  }
  // Fase F3: mapa escolhido no desafio (validado de novo ao abrir a partida).
  if (templateId != 0) {
    db.executePreparedUpdate("UPDATE arena_matches SET instance_template_id = ? WHERE match_id = ?",
                             {std::to_string(templateId), mid}, affected);
  }
  bool ok = true;
  auto claim = [&](const std::vector<uint64_t>& team, uint8_t teamNo) {
    for (uint64_t q : team) {
      if (!ok) return;
      const std::string qid = std::to_string(q);
      db.executePreparedUpdate(
          "UPDATE arena_queue SET state = 'matched', match_id = ? WHERE queue_id = ? AND state = 'waiting'",
          {mid, qid}, affected);
      if (affected == 0) {
        ok = false;
        return;
      }
      db.executePreparedUpdate(
          "INSERT INTO arena_match_players (match_id, player_id, team, is_bot, origin_server_id, queue_id, "
          "accept_state, rating_before) SELECT ?, player_id, ?, 0, origin_server_id, queue_id, 0, rating "
          "FROM arena_queue_players WHERE queue_id = ?",
          {mid, std::to_string(teamNo), qid}, affected);
    }
  };
  claim(teamA, 1);
  claim(teamB, 2);
  if (!ok) {
    db.executePreparedUpdate("UPDATE arena_queue SET state = 'waiting', match_id = 0 WHERE match_id = ?", {mid},
                             affected);
    db.executePreparedUpdate("DELETE FROM arena_match_players WHERE match_id = ?", {mid}, affected);
    db.executePreparedUpdate("DELETE FROM arena_matches WHERE match_id = ?", {mid}, affected);
    return 0;
  }
  return static_cast<uint32_t>(matchId);
}

std::string ArenaQueueService::colludingPair(const std::vector<uint64_t>& queueA, const std::vector<uint64_t>& queueB,
                                             bool blockIp, bool& ipPending) {
  ipPending = false;
  std::vector<std::string> qids;
  for (uint64_t q : queueA) qids.push_back(std::to_string(q));
  for (uint64_t q : queueB) qids.push_back(std::to_string(q));
  if (qids.empty()) return "";
  struct Who {
    uint8_t side = 0;
    uint32_t account = 0;
    std::string ip;
    std::string name;
  };
  std::vector<Who> all;
  for (const auto& r : deps_.db->executePreparedQuery(
           "SELECT qp.queue_id, p.account_id, qp.client_ip, p.character_name FROM arena_queue_players qp "
           "JOIN players p ON p.id = qp.player_id WHERE qp.queue_id IN (" + placeholders(qids.size()) + ")",
           qids)) {
    if (r.size() < 4) continue;
    Who w;
    const uint64_t q = static_cast<uint64_t>(toI64(r[0]));
    w.side = std::find(queueA.begin(), queueA.end(), q) != queueA.end() ? 1 : 2;
    w.account = toU32(r[1]);
    w.ip = r[2];
    w.name = r[3];
    if (blockIp && w.ip.empty()) ipPending = true;
    all.push_back(std::move(w));
  }
  for (const auto& a : all) {
    if (a.side != 1) continue;
    for (const auto& b : all) {
      if (b.side != 2) continue;
      if (ArenaRules::sameOwner(a.account, a.ip, b.account, b.ip, blockIp)) return a.name + " e " + b.name;
    }
  }
  return "";
}

void ArenaQueueService::hostMatchWagers(uint8_t mode, const ArenaModeSettings& rules) {
  auto& db = *deps_.db;
  uint64_t affected = 0;
  if (!rules.wagerEnabled) {
    // Aposta fechada depois do pedido: as entradas saem (o cliente vê "Você saiu da fila").
    db.executePreparedUpdate("DELETE qp FROM arena_queue_players qp JOIN arena_queue q ON q.queue_id = qp.queue_id "
                             "WHERE q.mode = ? AND q.state = 'waiting' AND q.wager > 0 AND q.challenge_id = 0",
                             {std::to_string(mode)}, affected);
    db.executePreparedUpdate(
        "DELETE FROM arena_queue WHERE mode = ? AND state = 'waiting' AND wager > 0 AND challenge_id = 0",
        {std::to_string(mode)}, affected);
    return;
  }
  auto rows = db.executePreparedQuery(
      "SELECT queue_id, member_count, avg_rating, TIMESTAMPDIFF(MICROSECOND, created_at, NOW(3)) DIV 1000, wager "
      "FROM arena_queue WHERE mode = ? AND state = 'waiting' AND wager > 0 AND challenge_id = 0 "
      "ORDER BY created_at LIMIT 200",
      {std::to_string(mode)});
  if (rows.empty() || !deps_.arena->hasTemplateFor(mode)) return;
  // Uma fila por valor exato (a ordem de chegada fica dentro de cada valor).
  std::map<uint64_t, std::vector<ArenaRules::QueueGroup>> byValue;
  for (const auto& r : rows) {
    if (r.size() < 5) continue;
    ArenaRules::QueueGroup g;
    g.queueId = static_cast<uint64_t>(toI64(r[0]));
    g.size = static_cast<uint8_t>(std::min<uint32_t>(toU32(r[1], 1), 255));
    g.rating = static_cast<int32_t>(toI64(r[2], rules.ratingInitial));
    g.waitedMs = toI64(r[3]);
    byValue[static_cast<uint64_t>(toI64(r[4]))].push_back(g);
  }
  for (auto& [wager, groups] : byValue) {
    ArenaRules::TeamSplit split;
    size_t guard = 0;
    while (groups.size() >= 2 && guard++ < 20 && ArenaRules::formMatch(groups, mode, rules, split)) {
      std::vector<uint64_t> qa, qb;
      for (size_t i : split.teamA) qa.push_back(groups[i].queueId);
      for (size_t i : split.teamB) qb.push_back(groups[i].queueId);
      bool ipPending = false;
      const std::string who = colludingPair(qa, qb, rules.wagerBlockSameIp, ipPending);
      if (ipPending) break;  // o canal ainda não gravou o IP de alguém: próximo giro
      if (!who.empty()) {
        // Mesma conta ou mesmo IP em lados opostos: a âncora não enfrenta esse grupo; segue a fila.
        Core::Logger::getInstance().info("[ArenaQueue] aposta {}: {} não podem apostar um contra o outro", wager, who);
        groups.erase(groups.begin() + static_cast<std::ptrdiff_t>(split.teamA.front()));
        continue;
      }
      const uint32_t matchId = openReadyCheck(mode, rules, qa, qb, wager, 0, 0);
      if (matchId == 0) break;  // alguém saiu agora: relê no próximo giro
      Core::Logger::getInstance().info("[ArenaQueue] ready check {}: modo {} com aposta {} ({} x {} entrada(s))",
                                       matchId, mode, wager, qa.size(), qb.size());
      std::vector<size_t> used = split.teamA;
      used.insert(used.end(), split.teamB.begin(), split.teamB.end());
      std::sort(used.rbegin(), used.rend());
      for (size_t idx : used) groups.erase(groups.begin() + static_cast<std::ptrdiff_t>(idx));
    }
    // Bots só com wager_allow_bots (o bot não paga nem recebe).
    if (!rules.wagerAllowBots || !rules.botsEnabled || rules.botsFillAfterSeconds == 0) continue;
    const int64_t fillMs = static_cast<int64_t>(rules.botsFillAfterSeconds) * 1000;
    ArenaRules::BotFillPlan plan;
    for (size_t n = 0; n < ArenaRules::kBotFillPerRoundMax && ArenaRules::planBotFill(groups, mode, fillMs, plan);
         ++n) {
      if (!openBotMatch(mode, rules, groups, plan, false, wager)) break;
      std::vector<size_t> used = plan.humansA;
      std::sort(used.rbegin(), used.rend());
      for (size_t idx : used) groups.erase(groups.begin() + static_cast<std::ptrdiff_t>(idx));
    }
  }
}

void ArenaQueueService::hostMatchChallenges() {
  auto& db = *deps_.db;
  uint64_t affected = 0;
  auto rows = db.executeQuery(
      "SELECT queue_id, challenge_id, mode, leader_id, wager, TIMESTAMPDIFF(SECOND, created_at, NOW(3)) "
      "FROM arena_queue WHERE state = 'waiting' AND challenge_id <> 0 ORDER BY challenge_id, queue_id LIMIT 200");
  struct Entry {
    uint64_t queueId = 0;
    uint8_t mode = 0;
    uint32_t leaderId = 0;
    uint64_t wager = 0;
    int64_t ageS = 0;
  };
  std::map<uint32_t, std::vector<Entry>> byChallenge;
  for (const auto& r : rows) {
    if (r.size() < 6) continue;
    Entry e;
    e.queueId = static_cast<uint64_t>(toI64(r[0]));
    e.mode = static_cast<uint8_t>(toU32(r[2]));
    e.leaderId = toU32(r[3]);
    e.wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[4])));
    e.ageS = toI64(r[5]);
    byChallenge[toU32(r[1])].push_back(e);
  }
  for (const auto& [challengeId, entries] : byChallenge) {
    if (entries.size() != 2) {
      // Sobrou um lado (o outro saiu): depois de 60 s a entrada sai da fila.
      for (const auto& e : entries) {
        if (e.ageS < 60) continue;
        db.executePreparedUpdate("DELETE FROM arena_queue_players WHERE queue_id = ?", {std::to_string(e.queueId)},
                                 affected);
        db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ? AND state = 'waiting'",
                                 {std::to_string(e.queueId)}, affected);
      }
      continue;
    }
    const uint8_t mode = entries[0].mode;
    if (!ArenaRules::isValidMode(mode) || !deps_.arena->hasTemplateFor(mode)) continue;
    const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
    auto ch = db.executePreparedQuery(
        std::string("SELECT challenger_id, ") + (hasSpectatorTables_ ? "ticket_price" : "0") +
            (hasMapColumns_ ? ", map_id" : ", 0") + " FROM arena_challenges WHERE challenge_id = ?",
        {std::to_string(challengeId)});
    if (ch.empty() || ch[0].size() < 3) continue;
    const uint32_t challenger = toU32(ch[0][0]);
    const uint64_t ticketPrice = static_cast<uint64_t>(std::max<int64_t>(0, toI64(ch[0][1])));
    const uint32_t challengeMap = toU32(ch[0][2]);
    const Entry& a = entries[0].leaderId == challenger ? entries[0] : entries[1];
    const Entry& b = entries[0].leaderId == challenger ? entries[1] : entries[0];
    bool ipPending = false;
    const bool blockIp = a.wager > 0 && rules.wagerBlockSameIp;
    const std::string who = colludingPair({a.queueId}, {b.queueId}, blockIp, ipPending);
    if (ipPending) continue;
    if (!who.empty()) {
      for (const auto& e : entries) {
        db.executePreparedUpdate("DELETE FROM arena_queue_players WHERE queue_id = ?", {std::to_string(e.queueId)},
                                 affected);
        db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ?", {std::to_string(e.queueId)}, affected);
      }
      db.executePreparedUpdate(
          "UPDATE arena_challenges SET state = 'cancelled', notified = 0, message = ? WHERE challenge_id = ?",
          {std::string("Desafio cancelado: mesma conta ou mesma rede nos dois lados."), std::to_string(challengeId)},
          affected);
      Core::Logger::getInstance().info("[ArenaQueue] desafio {} cancelado (anticonluio: {})", challengeId, who);
      continue;
    }
    const uint32_t matchId =
        openReadyCheck(mode, rules, {a.queueId}, {b.queueId}, a.wager, challengeId, ticketPrice, challengeMap);
    if (matchId == 0) continue;
    // Os dois líderes já disseram sim no desafio: só os outros membros confirmam o ready check.
    db.executePreparedUpdate(
        "UPDATE arena_match_players amp JOIN arena_queue q ON q.queue_id = amp.queue_id SET amp.accept_state = 1 "
        "WHERE amp.match_id = ? AND amp.player_id = q.leader_id",
        {std::to_string(matchId)}, affected);
    Core::Logger::getInstance().info("[ArenaQueue] ready check {}: desafio {} (modo {}, aposta {}, ingresso {})",
                                     matchId, challengeId, mode, a.wager, ticketPrice);
  }
}

std::string ArenaQueueService::hostEscrow(uint32_t matchId, uint64_t wager, uint32_t& failedPlayer) {
  auto& db = *deps_.db;
  failedPlayer = 0;
  const std::string mid = std::to_string(matchId);
  // Já debitado (o servidor caiu entre o débito e a abertura): não debita de novo.
  auto done = db.executePreparedQuery("SELECT COUNT(*) FROM arena_wagers WHERE match_id = ?", {mid});
  if (!done.empty() && !done[0].empty() && toU32(done[0][0]) > 0) return "";
  struct Human {
    uint32_t id = 0;
    std::string team;
    std::string name;
  };
  std::vector<Human> humans;
  for (const auto& r : db.executePreparedQuery(
           "SELECT amp.player_id, amp.team, p.character_name FROM arena_match_players amp "
           "JOIN players p ON p.id = amp.player_id WHERE amp.match_id = ? AND amp.is_bot = 0",
           {mid})) {
    if (r.size() >= 3) humans.push_back({toU32(r[0]), r[1], r[2]});
  }
  if (humans.empty()) return "";
  const std::string w = std::to_string(wager);
  std::vector<Database::MySQLConnector::TxStep> steps;
  for (const auto& h : humans) {
    const std::string pid = std::to_string(h.id);
    steps.push_back({"UPDATE players SET gold = gold - ? WHERE id = ? AND gold >= ?", {w, pid, w}, 1});
    steps.push_back({"INSERT INTO arena_wagers (match_id, player_id, team, amount) VALUES (?, ?, ?, ?)",
                     {mid, pid, h.team, w},
                     1});
  }
  int failed = -1;
  const auto res = db.executePreparedTransaction(steps, failed);
  if (res == Database::MySQLConnector::WriteResult::Ok) {
    Core::Logger::getInstance().info("[ArenaQueue] partida {}: aposta de {} debitada de {} jogador(es) (pote {})",
                                     matchId, wager, humans.size(),
                                     ArenaRules::wagerPot(wager, static_cast<uint32_t>(humans.size())));
    return "";
  }
  if (failed >= 0 && static_cast<size_t>(failed / 2) < humans.size()) {
    const Human& h = humans[static_cast<size_t>(failed / 2)];
    failedPlayer = h.id;
    return "Ouro insuficiente: " + h.name + ".";
  }
  return "Falha ao debitar a aposta.";
}

void ArenaQueueService::hostSettle() {
  auto& db = *deps_.db;
  if (!deps_.arena) return;
  const std::string sid = std::to_string(serverId());
  const bool tickets = hasSpectatorTables_;
  auto rows = db.executePreparedQuery(
      std::string("SELECT match_id, status, winner_team, wager_per_player, ") + (tickets ? "ticket_price" : "0") +
          ", mode FROM arena_matches WHERE server_id = ? AND settled = 0 AND status IN ('finished', 'aborted') "
          "AND (wager_per_player > 0" + (tickets ? " OR ticket_price > 0" : "") +
          ") AND (status = 'aborted' OR ended_at <= NOW() - INTERVAL 3 SECOND) ORDER BY match_id LIMIT 20",
      {sid});
  for (const auto& r : rows) {
    if (r.size() < 6) continue;
    const std::string mid = r[0];
    const bool aborted = r[1] == "aborted";
    const uint8_t winner = static_cast<uint8_t>(toU32(r[2]));
    const uint8_t mode = static_cast<uint8_t>(toU32(r[5]));
    const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
    // Resultado de cada um ainda na fila de gravação do combate: acerta no próximo giro.
    if (!aborted) {
      auto pending = db.executePreparedQuery(
          "SELECT COUNT(*) FROM arena_match_players WHERE match_id = ? AND is_bot = 0 AND result = 'pending'", {mid});
      if (!pending.empty() && !pending[0].empty() && toU32(pending[0][0]) > 0) continue;
    }
    struct Stake {
      std::string pid;
      uint64_t amount = 0;
      bool won = false;
    };
    std::vector<Stake> stakes;
    uint64_t pot = 0;
    uint32_t winners = 0;
    for (const auto& w : db.executePreparedQuery(
             "SELECT w.player_id, w.amount, COALESCE(amp.result, 'pending') FROM arena_wagers w "
             "LEFT JOIN arena_match_players amp ON amp.match_id = w.match_id AND amp.player_id = w.player_id "
             "WHERE w.match_id = ? AND w.state = 'escrowed'",
             {mid})) {
      if (w.size() < 3) continue;
      Stake s;
      s.pid = w[0];
      s.amount = static_cast<uint64_t>(std::max<int64_t>(0, toI64(w[1])));
      s.won = w[2] == "win";
      pot += s.amount;
      if (s.won) ++winners;
      stakes.push_back(std::move(s));
    }
    std::vector<std::pair<std::string, uint64_t>> ticketRows;
    uint64_t ticketPot = 0;
    std::vector<std::string> finishers;
    if (tickets) {
      for (const auto& t : db.executePreparedQuery(
               "SELECT player_id, price FROM arena_tickets WHERE match_id = ? AND state = 'escrowed'", {mid})) {
        if (t.size() < 2) continue;
        const uint64_t price = static_cast<uint64_t>(std::max<int64_t>(0, toI64(t[1])));
        ticketRows.emplace_back(t[0], price);
        ticketPot += price;
      }
      if (!ticketRows.empty() && !aborted) {
        for (const auto& f : db.executePreparedQuery(
                 "SELECT player_id FROM arena_match_players WHERE match_id = ? AND is_bot = 0 "
                 "AND result IN ('win', 'loss', 'draw')",
                 {mid})) {
          if (!f.empty()) finishers.push_back(f[0]);
        }
      }
    }

    std::vector<Database::MySQLConnector::TxStep> steps;
    std::map<std::string, uint64_t> credit;
    // Aposta: empate, cancelada ou sem vencedor presente = devolve tudo.
    const bool refund = aborted || winner == 0 || winners == 0;
    const ArenaRules::PotSplit split = ArenaRules::splitPot(pot, refund ? 0 : winners, rules.wagerTaxPct);
    for (const auto& s : stakes) {
      const char* state = refund ? "refunded" : (s.won ? "paid" : "lost");
      const uint64_t payout = refund ? s.amount : (s.won ? split.perWinner : 0);
      if (payout > 0) credit[s.pid] += payout;
      steps.push_back({"UPDATE arena_wagers SET state = ?, payout = ?, settled_at = NOW() WHERE match_id = ? "
                       "AND player_id = ? AND state = 'escrowed'",
                       {state, std::to_string(payout), mid, s.pid},
                       1});
    }
    // Bilheteria: dividida entre os combatentes humanos que terminaram; cancelada = devolve aos espectadores.
    const bool refundTickets = aborted || finishers.empty();
    const ArenaRules::PotSplit tsplit = ArenaRules::splitPot(
        ticketPot, refundTickets ? 0 : static_cast<uint32_t>(finishers.size()), rules.ticketTaxPct);
    for (const auto& [pid, price] : ticketRows) {
      if (refundTickets) credit[pid] += price;
      steps.push_back({"UPDATE arena_tickets SET state = ?, settled_at = NOW() WHERE match_id = ? AND player_id = ? "
                       "AND state = 'escrowed'",
                       {refundTickets ? "refunded" : "paid", mid, pid},
                       1});
    }
    if (!refundTickets) {
      for (const auto& f : finishers) {
        if (tsplit.perWinner > 0) credit[f] += tsplit.perWinner;
      }
    }
    for (const auto& [pid, amount] : credit) {
      steps.push_back({"UPDATE players SET gold = gold + ? WHERE id = ?", {std::to_string(amount), pid}, -1});
    }
    steps.push_back({"UPDATE arena_matches SET settled = 1 WHERE match_id = ? AND settled = 0", {mid}, 1});
    int failed = -1;
    if (db.executePreparedTransaction(steps, failed) != Database::MySQLConnector::WriteResult::Ok) {
      if (nowMs() - lastSettleWarnMs_ > 60000) {
        lastSettleWarnMs_ = nowMs();
        Core::Logger::getInstance().error("[ArenaQueue] acerto da partida {} falhou no passo {} (tenta de novo)", mid,
                                          failed);
      }
      continue;
    }
    Core::Logger::getInstance().info(
        "[ArenaQueue] partida {} acertada: aposta {} (pote {}, {} vencedor(es), {} cada, casa {}); bilheteria {} "
        "({} combatente(s), {} cada, casa {})",
        mid, refund ? "devolvida" : "paga", pot, winners, refund ? 0 : split.perWinner, refund ? 0 : split.tax,
        refundTickets ? "devolvida" : "paga", finishers.size(), tsplit.perWinner, tsplit.tax);
  }
}

// ---------------- Etapa E2: espectadores (servidor de arena) ----------------

void ArenaQueueService::hostPollSpectators() {
  auto& db = *deps_.db;
  if (!deps_.arena || !deps_.movement) return;
  const std::string sid = std::to_string(serverId());
  uint64_t affected = 0;
  for (const auto& r : db.executePreparedQuery(
           "SELECT t.match_id, t.player_id, am.status FROM arena_tickets t JOIN arena_matches am "
           "ON am.match_id = t.match_id WHERE am.server_id = ? AND t.placed = 0 "
           "AND t.created_at > NOW() - INTERVAL 2 HOUR LIMIT 200",
           {sid})) {
    if (r.size() < 3) continue;
    const uint32_t matchId = toU32(r[0]);
    const uint32_t pid = toU32(r[1]);
    if (deps_.movement->getClientIdForPlayer(pid) == 0) continue;  // ainda viajando
    const bool live = r[2] == "waiting" || r[2] == "running";
    if (live && deps_.arena->expectSpectator(matchId, pid)) continue;
    // A partida acabou antes de ele chegar: volta para o canal de origem.
    db.executePreparedUpdate("UPDATE arena_tickets SET placed = 1 WHERE match_id = ? AND player_id = ?", {r[0], r[1]},
                             affected);
    deps_.arena->sendHome(pid);
  }
  for (const auto& r : db.executePreparedQuery(
           "SELECT t.match_id, SUM(t.price) FROM arena_tickets t JOIN arena_matches am ON am.match_id = t.match_id "
           "WHERE am.server_id = ? AND am.status IN ('waiting', 'running') GROUP BY t.match_id",
           {sid})) {
    if (r.size() >= 2) {
      deps_.arena->setTicketPot(toU32(r[0]), static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[1]))));
    }
  }
}

// ---------------- Etapa E1: desafio direto (origem) ----------------

void ArenaQueueService::handleChallenge(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  auto& db = *deps_.db;
  const uint8_t mode = req.mode;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, mode, why); };
  if (!ArenaRules::isValidMode(mode) || !deps_.arena) return refuse("Modo inválido.");
  const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
  if (!rules.enabled) return refuse("Este modo está fechado no momento.");
  const uint64_t wager = req.wager;
  const uint64_t ticketPrice = hasSpectatorTables_ ? req.ticketPrice : 0;
  std::string why = ArenaRules::wagerRefusal(wager, rules);
  if (!why.empty()) return refuse(why);
  why = ArenaRules::ticketRefusal(ticketPrice, rules);
  if (!why.empty()) return refuse(why);
  why = checkAtArenaMaster(playerId, req.npcInstanceId);
  if (!why.empty()) return refuse(why);
  std::string challengeMapName;
  why = checkMapFor(mode, req.mapId, challengeMapName);
  if (!why.empty()) return refuse(why);

  std::string name = req.name;
  while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
  while (!name.empty() && std::isspace(static_cast<unsigned char>(name.front()))) name.erase(name.begin());
  if (name.empty()) return refuse("Digite o nome de quem você quer desafiar.");
  auto target = db.executePreparedQuery(
      "SELECT id, account_id, COALESCE(current_server_id, 0), COALESCE(is_bot, 0), character_name FROM players "
      "WHERE character_name = ? LIMIT 1",
      {name});
  if (target.empty() || target[0].size() < 5) return refuse("Personagem não encontrado: " + name + ".");
  const uint32_t targetId = toU32(target[0][0]);
  if (targetId == playerId) return refuse("Você não pode desafiar a si mesmo.");
  if (toU32(target[0][3]) != 0) return refuse("Não é possível desafiar esse personagem.");
  if (toU32(target[0][2]) == 0) return refuse(target[0][4] + " está offline.");
  auto me = db.executePreparedQuery("SELECT account_id FROM players WHERE id = ?", {std::to_string(playerId)});
  if (!me.empty() && !me[0].empty() && me[0][0] == target[0][1]) {
    return refuse("Você não pode desafiar outro personagem da sua conta.");
  }

  std::vector<uint32_t> members;
  why = groupOf(playerId, mode, members);
  if (!why.empty()) return refuse(why == "Só o líder do grupo pode isso." ? "Só o líder do grupo pode desafiar." : why);
  if (std::find(members.begin(), members.end(), targetId) != members.end()) {
    return refuse("Não dá para desafiar alguém do seu grupo.");
  }
  std::unordered_map<uint32_t, uint32_t> originOf;
  std::unordered_map<uint32_t, int32_t> ratingOf;
  int32_t avg = 0;
  why = checkMembers(members, mode, rules, wager, originOf, ratingOf, avg);
  if (!why.empty()) return refuse(why);
  const std::string a = std::to_string(playerId);
  const std::string b = std::to_string(targetId);
  if (!db.executePreparedQuery("SELECT 1 FROM arena_challenges WHERE state = 'pending' AND expires_at > NOW() AND "
                               "(challenger_id IN (?, ?) OR target_id IN (?, ?)) LIMIT 1",
                               {a, b, a, b})
           .empty()) {
    return refuse("Já existe um desafio pendente com você ou com " + target[0][4] + ".");
  }
  if (ArenaRules::isHighWager(wager, rules) && req.value != 1) {
    return sendConfirmWager(playerId, req,
                            "Desafiar " + target[0][4] + " valendo " + ArenaRules::formatGoldShort(wager) +
                                " de ouro por jogador?");
  }
  uint64_t challengeId = 0;
  const bool withTicket = hasSpectatorTables_;
  const bool withMap = hasMapColumns_;
  std::vector<std::string> args{std::to_string(mode), a, b, std::to_string(wager)};
  if (withTicket) args.push_back(std::to_string(ticketPrice));
  if (withMap) args.push_back(std::to_string(req.mapId));
  if (!db.executePreparedInsert(std::string("INSERT INTO arena_challenges (mode, challenger_id, target_id, wager") +
                                    (withTicket ? ", ticket_price" : "") + (withMap ? ", map_id" : "") +
                                    ", expires_at) VALUES (?, ?, ?, ?" + (withTicket ? ", ?" : "") +
                                    (withMap ? ", ?" : "") + ", NOW() + INTERVAL " +
                                    std::to_string(ArenaRules::kChallengeSeconds) + " SECOND)",
                                args, challengeId) ||
      challengeId == 0) {
    return refuse("Falha ao enviar o desafio.");
  }
  lastOriginPollMs_ = 0;  // entrega já no próximo giro (se o desafiado estiver neste canal)
  Core::Logger::getInstance().info("[ArenaQueue] desafio {}: {} -> {} (modo {}, aposta {}, ingresso {})", challengeId,
                                   playerId, targetId, mode, wager, ticketPrice);
  refuse("Desafio enviado a " + target[0][4] + " (" + std::to_string(mode) + "x" + std::to_string(mode) + ", " +
         (wager > 0 ? "valendo " + ArenaRules::formatGoldShort(wager) : std::string("amistoso")) +
         "). Aguardando resposta...");
}

void ArenaQueueService::pollChallenges() {
  auto& db = *deps_.db;
  if (!deps_.movement) return;
  uint64_t affected = 0;
  db.executePreparedUpdate(
      "UPDATE arena_challenges c JOIN players p ON p.id = c.target_id SET c.state = 'expired', "
      "c.message = CONCAT(p.character_name, ' não respondeu ao desafio.') "
      "WHERE c.state = 'pending' AND c.expires_at <= NOW()",
      {}, affected);
  const bool withTicket = hasSpectatorTables_;
  for (const auto& r : db.executeQuery(
           std::string("SELECT c.challenge_id, c.target_id, c.mode, c.wager, ") +
           (withTicket ? "c.ticket_price" : "0") +
           ", p.character_name, GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), c.expires_at)) FROM arena_challenges c "
           "JOIN players p ON p.id = c.challenger_id WHERE c.state = 'pending' AND c.delivered = 0 LIMIT 50")) {
    if (r.size() < 7) continue;
    const uint32_t targetId = toU32(r[1]);
    if (deps_.movement->getClientIdForPlayer(targetId) == 0) continue;  // outro canal entrega
    db.executePreparedUpdate("UPDATE arena_challenges SET delivered = 1 WHERE challenge_id = ? AND delivered = 0",
                             {r[0]}, affected);
    if (affected == 0) continue;
    const uint8_t mode = static_cast<uint8_t>(toU32(r[2]));
    const ArenaModeSettings rules = deps_.arena ? deps_.arena->settingsFor(mode) : ArenaRules::defaultsFor(mode);
    ArenaQueueStatePayload p;
    p.state = static_cast<uint8_t>(ArenaQueueStateKind::ChallengeIn);
    p.mode = mode;
    p.wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[3])));
    p.pot = ArenaRules::wagerPot(p.wager, static_cast<uint32_t>(mode) * 2);
    p.ticketPrice = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[4])));
    p.refId = toU32(r[0]);
    p.readySecondsLeft = static_cast<uint8_t>(std::clamp<int64_t>(toI64(r[6]), 0, 255));
    p.flags = ArenaRules::isHighWager(p.wager, rules) ? kArenaQueueFlagHighWager : 0;
    p.text = r[5] + " desafiou você para " + std::to_string(mode) + "x" + std::to_string(mode) +
             (p.wager > 0 ? " valendo " + ArenaRules::formatGoldShort(p.wager) + " de ouro por jogador"
                          : std::string(" (amistoso)")) +
             (p.ticketPrice > 0 ? ", com bilheteria de " + ArenaRules::formatGoldShort(p.ticketPrice) : std::string()) +
             ".";
    send(targetId, p);
  }
  for (const auto& r : db.executeQuery(
           "SELECT challenge_id, challenger_id, message FROM arena_challenges WHERE notified = 0 "
           "AND state <> 'pending' LIMIT 50")) {
    if (r.size() < 3) continue;
    const uint32_t challenger = toU32(r[1]);
    if (deps_.movement->getClientIdForPlayer(challenger) == 0) continue;
    db.executePreparedUpdate("UPDATE arena_challenges SET notified = 1 WHERE challenge_id = ? AND notified = 0",
                             {r[0]}, affected);
    if (affected > 0 && !r[2].empty()) sendState(challenger, ArenaQueueStateKind::Notice, 0, r[2]);
  }
}

void ArenaQueueService::handleChallengeReply(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  auto& db = *deps_.db;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, 0, why); };
  const std::string cid = std::to_string(req.refId);
  const bool withTicket = hasSpectatorTables_;
  auto c = db.executePreparedQuery(
      std::string("SELECT c.mode, c.challenger_id, c.wager, ") + (withTicket ? "c.ticket_price" : "0") +
          ", p.character_name FROM arena_challenges c JOIN players p ON p.id = c.target_id WHERE c.challenge_id = ? "
          "AND c.target_id = ? AND c.state = 'pending' AND c.expires_at > NOW()",
      {cid, std::to_string(playerId)});
  if (c.empty() || c[0].size() < 5) return refuse("Esse desafio não vale mais.");
  const uint8_t mode = static_cast<uint8_t>(toU32(c[0][0]));
  const uint32_t challenger = toU32(c[0][1]);
  const uint64_t wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(c[0][2])));
  const std::string myName = c[0][4];
  uint64_t affected = 0;
  auto cancel = [&](const std::string& why) {
    db.executePreparedUpdate(
        "UPDATE arena_challenges SET state = 'cancelled', message = ? WHERE challenge_id = ? AND state = 'pending'",
        {("Desafio cancelado: " + why).substr(0, 128), cid}, affected);
    refuse("Desafio cancelado: " + why);
  };
  if (req.value != 1) {
    db.executePreparedUpdate(
        "UPDATE arena_challenges SET state = 'declined', message = ? WHERE challenge_id = ? AND state = 'pending'",
        {myName + " recusou o desafio.", cid}, affected);
    return refuse("Desafio recusado.");
  }
  if (!ArenaRules::isValidMode(mode) || !deps_.arena) return cancel("modo inválido.");
  const ArenaModeSettings rules = deps_.arena->settingsFor(mode);
  if (!rules.enabled) return cancel("este modo está fechado no momento.");
  std::string why = ArenaRules::wagerRefusal(wager, rules);
  if (!why.empty()) return cancel(why);
  if (isHost()) return refuse("Você já está no servidor de arena.");
  if (deps_.transfer) {
    const ChannelSwitchStatus st = deps_.transfer->checkArenaQueueConditions(playerId);
    if (st != ChannelSwitchStatus::Ok) return refuse(leaveStatusText(st));
  }
  std::vector<uint32_t> mine, theirs;
  why = groupOf(playerId, mode, mine);
  if (!why.empty()) return refuse(why == "Só o líder do grupo pode isso." ? "Só o líder do grupo pode aceitar." : why);
  why = groupOf(challenger, mode, theirs);
  if (!why.empty()) return cancel("o grupo de quem desafiou mudou.");
  if (mine.size() != theirs.size()) {
    return cancel("os grupos precisam ter o mesmo tamanho (" + std::to_string(theirs.size()) + " x " +
                  std::to_string(mine.size()) + ").");
  }
  for (uint32_t m : mine) {
    if (std::find(theirs.begin(), theirs.end(), m) != theirs.end()) return cancel("vocês estão no mesmo grupo.");
  }
  std::unordered_map<uint32_t, uint32_t> originA, originB;
  std::unordered_map<uint32_t, int32_t> ratingA, ratingB;
  int32_t avgA = 0, avgB = 0;
  why = checkMembers(theirs, mode, rules, wager, originA, ratingA, avgA);
  if (!why.empty()) return cancel(why);
  why = checkMembers(mine, mode, rules, wager, originB, ratingB, avgB);
  if (!why.empty()) return cancel(why);
  // Anticonluio (conta): o IP é conferido no servidor de arena quando há aposta.
  std::vector<uint32_t> all(theirs);
  all.insert(all.end(), mine.begin(), mine.end());
  std::unordered_map<uint32_t, uint32_t> accountOf;
  for (const auto& r : db.executePreparedQuery(
           "SELECT id, account_id FROM players WHERE id IN (" + placeholders(all.size()) + ")", idParams(all))) {
    if (r.size() >= 2) accountOf[toU32(r[0])] = toU32(r[1]);
  }
  for (uint32_t x : theirs) {
    for (uint32_t y : mine) {
      if (accountOf[x] != 0 && accountOf[x] == accountOf[y]) return cancel("mesma conta nos dois lados.");
    }
  }
  db.executePreparedUpdate(
      "UPDATE arena_challenges SET state = 'accepted', message = ? WHERE challenge_id = ? AND state = 'pending' "
      "AND expires_at > NOW()",
      {myName + " aceitou o desafio! Preparando a partida...", cid}, affected);
  if (affected == 0) return refuse("Esse desafio não vale mais.");
  const uint64_t qa = insertQueueEntry(mode, challenger, theirs, originA, ratingA, avgA, wager, req.refId, false, 0);
  const uint64_t qb =
      qa != 0 ? insertQueueEntry(mode, playerId, mine, originB, ratingB, avgB, wager, req.refId, false, 0) : 0;
  if (qa == 0 || qb == 0) {
    if (qa != 0) {
      db.executePreparedUpdate("DELETE FROM arena_queue_players WHERE queue_id = ?", {std::to_string(qa)}, affected);
      db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ?", {std::to_string(qa)}, affected);
    }
    db.executePreparedUpdate("UPDATE arena_challenges SET state = 'cancelled', message = ? WHERE challenge_id = ?",
                             {std::string("Desafio cancelado: alguém entrou em outra fila."), cid}, affected);
    return refuse("Desafio cancelado: alguém entrou em outra fila.");
  }
  Core::Logger::getInstance().info("[ArenaQueue] desafio {} aceito por {} (filas {} x {})", req.refId, playerId, qa,
                                   qb);
  ArenaQueueStatePayload p;
  p.state = static_cast<uint8_t>(ArenaQueueStateKind::Queued);
  p.mode = mode;
  p.wager = wager;
  p.pot = ArenaRules::wagerPot(wager, static_cast<uint32_t>(mine.size() + theirs.size()));
  p.text = "Desafio aceito! Preparando a partida...";
  send(playerId, p);
  Sent& s = sent_[playerId];
  s.state = p.state;
  s.mode = mode;
  s.matchId = 0;
  s.sentMs = nowMs();
}

// ---------------- Etapa E2: bilheteria (origem) ----------------

void ArenaQueueService::handleLiveList(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  (void)req;
  auto& db = *deps_.db;
  std::vector<ArenaLiveMatchWire> list;
  std::vector<uint32_t> ids;
  const bool ext = hasMapColumns_;
  for (const auto& r : db.executeQuery(
           std::string("SELECT am.match_id, am.mode, am.status, am.ticket_price, am.wager_per_player, "
                       "(SELECT COUNT(*) FROM arena_tickets t WHERE t.match_id = am.match_id), ") +
           (ext ? "am.is_ranked, am.challenge_id, COALESCE(NULLIF(it.arena_display_name, ''), it.name, ''), "
                  "(SELECT COUNT(*) FROM arena_rooms ar WHERE ar.match_id = am.match_id) "
                : "1, 0, '', 0 ") +
           "FROM arena_matches am LEFT JOIN instance_templates it ON it.instance_template_id = am.instance_template_id "
           "WHERE " +
           (ext ? "(am.ticket_price > 0 OR am.spectate_open = 1)" : "am.ticket_price > 0") +
           " AND COALESCE(it.spectator_spawns_json, '') LIKE '%{%' AND am.status IN ('waiting', 'running') "
           "ORDER BY am.match_id DESC LIMIT 20")) {
    if (r.size() < 10) continue;
    ArenaLiveMatchWire m;
    m.matchId = toU32(r[0]);
    m.mode = static_cast<uint8_t>(toU32(r[1], 1));
    m.status = r[2] == "running" ? 1 : 0;
    m.ticketPrice = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[3])));
    m.wager = static_cast<uint64_t>(std::max<int64_t>(0, toI64(r[4])));
    m.spectators = static_cast<uint16_t>(std::min<uint32_t>(toU32(r[5]), 0xFFFF));
    const ArenaModeSettings rules = deps_.arena ? deps_.arena->settingsFor(m.mode) : ArenaRules::defaultsFor(m.mode);
    m.spectatorMax = static_cast<uint16_t>(std::min<uint32_t>(rules.spectatorMax, 0xFFFF));
    // 0 = fila (vale rating), 1 = treino/sem rating, 2 = sala, 3 = desafio/aposta.
    m.kind = toU32(r[9]) > 0 ? 2 : (toU32(r[7]) > 0 || m.wager > 0) ? 3 : toU32(r[6], 1) != 0 ? 0 : 1;
    m.mapName = r[8];
    ids.push_back(m.matchId);
    list.push_back(std::move(m));
  }
  if (!ids.empty()) {
    // Nome de cada lado: o primeiro do time e "+N" pelos outros.
    std::map<std::pair<uint32_t, uint32_t>, std::pair<std::string, uint32_t>> sides;
    for (const auto& r : db.executePreparedQuery(
             "SELECT amp.match_id, amp.team, p.character_name FROM arena_match_players amp JOIN players p "
             "ON p.id = amp.player_id WHERE amp.match_id IN (" + placeholders(ids.size()) + ") "
             "ORDER BY amp.match_id, amp.team, amp.is_bot, p.id",
             idParams(ids))) {
      if (r.size() < 3) continue;
      auto& side = sides[{toU32(r[0]), toU32(r[1])}];
      if (side.second++ == 0) side.first = r[2];
    }
    auto label = [&](uint32_t mid, uint32_t team) {
      auto it = sides.find({mid, team});
      if (it == sides.end()) return std::string("?");
      return it->second.second > 1 ? it->second.first + " +" + std::to_string(it->second.second - 1)
                                   : it->second.first;
    };
    for (auto& m : list) {
      m.nameA = label(m.matchId, 1);
      m.nameB = label(m.matchId, 2);
    }
  }
  if (deps_.movement) deps_.movement->sendToPlayer(playerId, encodeArenaLiveList(list));
}

void ArenaQueueService::handleSpectate(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  auto& db = *deps_.db;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, 0, why); };
  std::string why = checkAtArenaMaster(playerId, req.npcInstanceId);
  if (!why.empty()) return refuse(why);
  const std::string mid = std::to_string(req.refId);
  const std::string pid = std::to_string(playerId);
  auto m = db.executePreparedQuery(
      std::string("SELECT am.mode, am.status, am.ticket_price, COALESCE(it.spectator_spawns_json, ''), ") +
          (hasMapColumns_ ? "am.spectate_open" : "0") +
          " FROM arena_matches am LEFT JOIN instance_templates it ON it.instance_template_id = am.instance_template_id "
          "WHERE am.match_id = ?",
      {mid});
  if (m.empty() || m[0].size() < 5 || (m[0][1] != "waiting" && m[0][1] != "running")) {
    return refuse("Essa partida já acabou.");
  }
  const uint8_t mode = static_cast<uint8_t>(toU32(m[0][0], 1));
  const uint64_t price = static_cast<uint64_t>(std::max<int64_t>(0, toI64(m[0][2])));
  // Fase F1: partida normal aberta a espectadores entra de graça (price 0).
  if (price == 0 && toU32(m[0][4]) == 0) return refuse("Essa partida não aceita espectadores.");
  if (m[0][3].find('{') == std::string::npos) return refuse("Este mapa ainda não tem arquibancada.");
  const ArenaModeSettings rules = deps_.arena ? deps_.arena->settingsFor(mode) : ArenaRules::defaultsFor(mode);
  why = checkFreeForArena(playerId, rules.minLevel);
  if (!why.empty()) return refuse(why);
  if (!db.executePreparedQuery("SELECT 1 FROM arena_match_players WHERE match_id = ? AND player_id = ?", {mid, pid})
           .empty()) {
    return refuse("Você está nessa partida.");
  }
  auto me = db.executePreparedQuery("SELECT account_id, gold FROM players WHERE id = ?", {pid});
  if (me.empty() || me[0].size() < 2) return refuse("Personagem não encontrado.");
  if (!db.executePreparedQuery("SELECT 1 FROM arena_match_players amp JOIN players p ON p.id = amp.player_id "
                               "WHERE amp.match_id = ? AND p.account_id = ? LIMIT 1",
                               {mid, me[0][0]})
           .empty()) {
    return refuse("Outro personagem da sua conta está lutando nessa partida.");
  }
  if (!db.executePreparedQuery("SELECT 1 FROM arena_tickets t JOIN arena_matches am ON am.match_id = t.match_id "
                               "WHERE t.player_id = ? AND am.status IN ('waiting', 'running') LIMIT 1",
                               {pid})
           .empty()) {
    return refuse("Você já tem ingresso de uma partida.");
  }
  if (static_cast<uint64_t>(std::max<int64_t>(0, toI64(me[0][1]))) < price) {
    return refuse("Ouro insuficiente para o ingresso (" + ArenaRules::formatGoldShort(price) + ").");
  }
  const std::string p = std::to_string(price);
  std::vector<Database::MySQLConnector::TxStep> steps;
  if (price > 0) steps.push_back({"UPDATE players SET gold = gold - ? WHERE id = ? AND gold >= ?", {p, pid, p}, 1});
  // Lotação conferida na mesma transação (dois compradores ao mesmo tempo não passam do limite).
  // Entrada grátis já nasce 'paid' (nada a acertar no fim).
  steps.push_back({"INSERT INTO arena_tickets (match_id, player_id, account_id, price, origin_server_id, state) "
                   "SELECT ?, ?, ?, ?, ?, ? FROM DUAL WHERE (SELECT COUNT(*) FROM arena_tickets t2 WHERE t2.match_id = ?) "
                   "< ?",
                   {mid, pid, me[0][0], p, std::to_string(serverId()), price > 0 ? "escrowed" : "paid", mid,
                    std::to_string(rules.spectatorMax)},
                   1});
  int failed = -1;
  if (db.executePreparedTransaction(steps, failed) != Database::MySQLConnector::WriteResult::Ok) {
    return refuse(failed == 0 && price > 0 ? "Ouro insuficiente para o ingresso." : "Arquibancada lotada.");
  }
  const std::string travel = deps_.transfer ? deps_.transfer->requestArenaTravel(playerId, true) : "viagem indisponível";
  if (!travel.empty()) {
    std::vector<Database::MySQLConnector::TxStep> back;
    back.push_back({"DELETE FROM arena_tickets WHERE match_id = ? AND player_id = ? AND placed = 0", {mid, pid}, 1});
    if (price > 0) back.push_back({"UPDATE players SET gold = gold + ? WHERE id = ?", {p, pid}, 1});
    db.executePreparedTransaction(back, failed);
    return refuse("Não foi possível ir para a arena: " + travel + (price > 0 ? " (ingresso devolvido)." : "."));
  }
  Core::Logger::getInstance().info("[ArenaQueue] partida {}: ingresso de {} vendido a {}", req.refId, price, playerId);
  ArenaQueueStatePayload st;
  st.state = static_cast<uint8_t>(ArenaQueueStateKind::Spectating);
  st.mode = mode;
  st.refId = req.refId;
  st.ticketPrice = price;
  st.text = price > 0 ? "Ingresso comprado (" + ArenaRules::formatGoldShort(price) + "). Indo para a arquibancada..."
                      : std::string("Entrada grátis. Indo para a arquibancada...");
  send(playerId, st);
}

void ArenaQueueService::handleSpectateLeave(uint32_t playerId) {
  if (!deps_.arena || !deps_.arena->leaveSpectator(playerId)) {
    sendState(playerId, ArenaQueueStateKind::Notice, 0, "Você não está assistindo a nenhuma partida.");
  }
}

// ---------------- Fases F1-F3: mapas, regras da sala e do treino ----------------

std::string ArenaQueueService::checkMapFor(uint8_t mode, uint32_t mapId, std::string& name) {
  name = "Aleatório";
  if (mapId == 0) return "";
  if (!hasMapColumns_) return "Escolha de mapa indisponível no momento.";
  auto rows = deps_.db->executePreparedQuery(
      "SELECT COALESCE(NULLIF(arena_display_name, ''), name), COALESCE(arena_modes, '') FROM instance_templates "
      "WHERE instance_template_id = ? AND is_arena = 1 AND is_active = 1 AND map_path <> ''",
      {std::to_string(mapId)});
  if (rows.empty() || rows[0].size() < 2) return "Esse mapa não está disponível.";
  name = rows[0][0];
  if (!ArenaRules::mapAcceptsMode(ArenaRules::arenaModesMask(rows[0][1]), mode)) {
    return "O mapa " + name + " não aceita " + std::to_string(mode) + "x" + std::to_string(mode) + ".";
  }
  return "";
}

std::string ArenaQueueService::checkWagerAbility(uint32_t playerId, uint64_t wager, const ArenaModeSettings& rules) {
  if (wager == 0) return "";
  auto me = deps_.db->executePreparedQuery("SELECT level, gold FROM players WHERE id = ?", {std::to_string(playerId)});
  if (me.empty() || me[0].size() < 2) return "Personagem não encontrado.";
  const uint32_t minLevel = std::max(rules.minLevel, rules.wagerMinLevel);
  if (toU32(me[0][0]) < minLevel) return "Aposta só a partir do nível " + std::to_string(minLevel) + ".";
  if (static_cast<uint64_t>(std::max<int64_t>(0, toI64(me[0][1]))) < wager) {
    return "Ouro insuficiente para a aposta da sala (" + ArenaRules::formatGoldShort(wager) + ").";
  }
  return "";
}

std::string ArenaQueueService::parseRoomChoice(uint32_t playerId, uint8_t mode, const ArenaQueueRequestPayload& req,
                                               const ArenaModeSettings& rules, RoomChoice& out) {
  out = RoomChoice{};
  out.botsFill = req.botsFill != 0;
  out.eliteBots = req.botGroup == kArenaBotGroupElite;
  if (out.botsFill && !rules.botsEnabled) return "Bots desligados neste modo.";
  out.rules.winMode = req.winMode == 1 ? ArenaWinMode::Points : ArenaWinMode::Rounds;
  const bool points = out.rules.winMode == ArenaWinMode::Points;
  out.rules.target = req.target != 0 ? req.target : (points ? rules.scoreToWin : rules.roundsToWin);
  out.rules.timeSeconds =
      req.timeSeconds != 0 ? req.timeSeconds : (points ? rules.matchTimeSeconds : rules.roundTimeSeconds);
  out.rules = ArenaRules::clampRoomRules(out.rules, rules);
  if (!hasMapColumns_) {
    // Banco sem add_arena_spectate_maps.sql: sala como antes (sem mapa, aposta nem ingresso).
    if (req.mapId != 0 || req.wager > 0 || req.ticketPrice > 0) {
      return "Mapa, aposta e ingresso na sala indisponíveis no momento.";
    }
    return "";
  }
  std::string why = checkMapFor(mode, req.mapId, out.mapName);
  if (!why.empty()) return why;
  out.mapId = req.mapId;
  out.spectate = (req.flags & kArenaReqFlagSpectate) != 0;
  out.wager = req.wager;
  out.ticketPrice = out.spectate ? req.ticketPrice : 0;
  why = ArenaRules::roomEconomyRefusal(out.wager, out.ticketPrice, out.botsFill, rules);
  if (!why.empty()) return why;
  return checkWagerAbility(playerId, out.wager, rules);
}

void ArenaQueueService::recordRoomIp(uint32_t playerId) {
  if (!deps_.movement) return;
  const uint32_t cid = deps_.movement->getClientIdForPlayer(playerId);
  if (cid == 0) return;
  const std::string ip = deps_.movement->clientAddress(cid);
  uint64_t affected = 0;
  deps_.db->executePreparedUpdate("UPDATE arena_room_players SET client_ip = ? WHERE player_id = ?",
                                  {ip.substr(0, 45), std::to_string(playerId)}, affected);
}

void ArenaQueueService::handleRoomEdit(uint32_t playerId, const ArenaQueueRequestPayload& req) {
  auto& db = *deps_.db;
  auto refuse = [&](const std::string& why) { sendState(playerId, ArenaQueueStateKind::Notice, 0, why); };
  if (!hasMapColumns_) return refuse("Editar a sala está indisponível no momento.");
  const RoomRef ref = roomOf(playerId);
  if (ref.roomId == 0) return refuse("Você não está numa sala.");
  if (ref.ownerId != playerId) return refuse("Só o dono da sala pode mudar as regras.");
  if (ref.state != "open") return refuse("A partida já está começando.");
  if (!deps_.arena) return refuse("Arena indisponível no momento.");
  // O modo (tamanho do time) não muda: os times já estão montados.
  const ArenaModeSettings rules = deps_.arena->settingsFor(ref.mode);
  RoomChoice choice;
  const std::string why = parseRoomChoice(playerId, ref.mode, req, rules, choice);
  if (!why.empty()) return refuse(why);
  uint64_t affected = 0;
  if (!db.executePreparedUpdate(
          "UPDATE arena_rooms SET win_mode = ?, target = ?, time_seconds = ?, bots_fill = ?, bot_group = ?, map_id = ?, "
          "wager_per_player = ?, ticket_price = ?, spectate_open = ? WHERE room_id = ? AND state = 'open'",
          {choice.rules.winMode == ArenaWinMode::Points ? "points" : "rounds", std::to_string(choice.rules.target),
           std::to_string(choice.rules.timeSeconds), choice.botsFill ? "1" : "0", choice.eliteBots ? "1" : "0",
           std::to_string(choice.mapId), std::to_string(choice.wager), std::to_string(choice.ticketPrice),
           choice.spectate ? "1" : "0", std::to_string(ref.roomId)},
          affected)) {
    return refuse("Falha ao salvar as regras da sala.");
  }
  std::string text = std::string("Regras: ") +
                     (choice.rules.winMode == ArenaWinMode::Points ? "Pontos " : "Rodadas ") +
                     std::to_string(choice.rules.target) + " · mapa " + choice.mapName;
  if (choice.wager > 0) text += " · aposta " + ArenaRules::formatGoldShort(choice.wager);
  text += choice.spectate ? (choice.ticketPrice > 0 ? " · ingresso " + ArenaRules::formatGoldShort(choice.ticketPrice)
                                                    : std::string(" · plateia grátis"))
                          : std::string(" · sem plateia");
  Core::Logger::getInstance().info("[ArenaRoom] sala {}: regras alteradas por {} ({})", ref.roomId, playerId, text);
  bumpRoom(ref.roomId, text);
}

void ArenaQueueService::handleMapList(uint32_t playerId) {
  std::vector<ArenaMapWire> maps;
  if (hasMapColumns_) {
    for (const auto& r : deps_.db->executeQuery(
             "SELECT instance_template_id, COALESCE(NULLIF(arena_display_name, ''), name), code, arena_thumb_path, "
             "COALESCE(arena_modes, ''), arena_in_rotation, (COALESCE(spectator_spawns_json, '') LIKE '%{%') "
             "FROM instance_templates WHERE is_arena = 1 AND is_active = 1 AND map_path <> '' "
             "ORDER BY instance_template_id LIMIT 32")) {
      if (r.size() < 7) continue;
      ArenaMapWire m;
      m.mapId = toU32(r[0]);
      m.name = r[1];
      m.code = r[2];
      m.thumbPath = r[3];
      m.modesMask = ArenaRules::arenaModesMask(r[4]);
      m.inRotation = toU32(r[5], 1) != 0 ? 1 : 0;
      m.hasStands = toU32(r[6]) != 0 ? 1 : 0;
      maps.push_back(std::move(m));
    }
  }
  if (deps_.movement) deps_.movement->sendToPlayer(playerId, encodeArenaMapList(maps));
}

// ---------------- Envio ----------------

void ArenaQueueService::send(uint32_t playerId, const ArenaQueueStatePayload& p) {
  if (deps_.movement) deps_.movement->sendToPlayer(playerId, encodeArenaQueueState(p));
}

void ArenaQueueService::sendState(uint32_t playerId, ArenaQueueStateKind state, uint8_t mode,
                                  const std::string& text) {
  ArenaQueueStatePayload p;
  p.state = static_cast<uint8_t>(state);
  p.mode = mode;
  p.text = text;
  send(playerId, p);
}

}  // namespace Zone
}  // namespace Umbra
