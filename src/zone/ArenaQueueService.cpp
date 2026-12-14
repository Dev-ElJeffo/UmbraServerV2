// ArenaQueueService.cpp — fila global da arena (etapa C, opcodes 151/152). Ver ArenaQueueService.hpp.
#include "zone/ArenaQueueService.hpp"

#include <algorithm>
#include <chrono>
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
      }
      if (isHost()) {
        if (now - lastResolveMs_ >= kResolveMs) {
          lastResolveMs_ = now;
          hostResolveReadyChecks();
        }
        if (now - lastMatchmakeMs_ >= kMatchmakeMs) {
          lastMatchmakeMs_ = now;
          hostMatchmake();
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
    if (tablesOk_) handleLeave(job.playerId, true);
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
    default:
      sendState(job.playerId, ArenaQueueStateKind::Notice, job.req.mode, "Opção ainda não disponível.");
      break;
  }
}

void ArenaQueueService::handleJoin(uint32_t playerId, const ArenaQueueRequestPayload& req, bool training) {
  auto& db = *deps_.db;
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
  if (isHost()) return refuse("Você já está no servidor de arena.");

  // Perto do Mestre da Arena, no mundo aberto.
  NpcManager::PortalInfo master;
  if (!deps_.combat || !deps_.combat->getNpcArenaMasterInfo(req.npcInstanceId, master)) {
    return refuse("Fale com o Mestre da Arena para entrar na fila.");
  }
  float px = 0.f, py = 0.f, pz = 0.f;
  if (!deps_.movement || !deps_.movement->tryGetPlayerPosition(playerId, px, py, pz)) return;
  if (deps_.movement->getPlayerLayer(playerId) != 0) return refuse("Fale com o Mestre da Arena para entrar na fila.");
  const float dx = px - master.x;
  const float dy = py - master.y;
  const float maxDist = master.interactionRadius + kMasterRangeSlack;
  if (dx * dx + dy * dy > maxDist * maxDist) return refuse("Você está longe do Mestre da Arena.");

  if (!deps_.directory || !deps_.directory->pickArenaHost()) return refuse("Arena indisponível no momento.");
  if (deps_.transfer) {
    const ChannelSwitchStatus st = deps_.transfer->checkArenaQueueConditions(playerId);
    if (st != ChannelSwitchStatus::Ok) return refuse(leaveStatusText(st));
  }

  // Grupo: só o líder entra, com o grupo inteiro (membros podem estar em outros canais: a fila é global).
  std::vector<uint32_t> members{playerId};
  const std::string pid = std::to_string(playerId);
  auto party = db.executePreparedQuery(
      "SELECT pm.party_id, p.leader_id FROM party_members pm JOIN parties p ON p.party_id = pm.party_id "
      "WHERE pm.player_id = ? LIMIT 1",
      {pid});
  if (!party.empty() && party[0].size() >= 2) {
    if (toU32(party[0][1]) != playerId) return refuse("Só o líder do grupo pode entrar na fila.");
    members.clear();
    for (const auto& r : db.executePreparedQuery("SELECT player_id FROM party_members WHERE party_id = ?",
                                                 {party[0][0]})) {
      if (!r.empty() && toU32(r[0]) != 0) members.push_back(toU32(r[0]));
    }
    if (std::find(members.begin(), members.end(), playerId) == members.end()) members.push_back(playerId);
  }
  if (members.size() > mode) {
    return refuse("Grupo grande demais para " + std::to_string(mode) + "x" + std::to_string(mode) + ".");
  }

  const std::string in = placeholders(members.size());
  const auto params = idParams(members);
  std::unordered_map<uint32_t, uint32_t> originOf;
  for (const auto& r : db.executePreparedQuery(
           "SELECT id, level, COALESCE(current_server_id, 0), character_name FROM players WHERE id IN (" + in + ")",
           params)) {
    if (r.size() < 4) continue;
    const uint32_t id = toU32(r[0]);
    if (toU32(r[2]) == 0) return refuse(r[3] + " está offline.");
    if (toU32(r[1]) < rules.minLevel) {
      return refuse(r[3] + " está abaixo do nível " + std::to_string(rules.minLevel) + ".");
    }
    originOf[id] = toU32(r[2]);
  }
  if (originOf.size() != members.size()) return refuse("Integrante do grupo não encontrado.");

  auto queued = db.executePreparedQuery(
      "SELECT p.character_name FROM arena_queue_players qp JOIN players p ON p.id = qp.player_id "
      "WHERE qp.player_id IN (" + in + ") LIMIT 1",
      params);
  if (!queued.empty() && !queued[0].empty()) return refuse(queued[0][0] + " já está na fila.");
  auto playing = db.executePreparedQuery(
      "SELECT p.character_name FROM arena_match_players amp JOIN arena_matches am ON am.match_id = amp.match_id "
      "JOIN players p ON p.id = amp.player_id WHERE amp.player_id IN (" + in + ") "
      "AND am.status IN ('ready_check', 'waiting', 'running') LIMIT 1",
      params);
  if (!playing.empty() && !playing[0].empty()) return refuse(playing[0][0] + " já está numa partida.");
  auto penalty = db.executePreparedQuery(
      "SELECT p.character_name, TIMESTAMPDIFF(SECOND, NOW(), qpn.until_at) FROM arena_queue_penalties qpn "
      "JOIN players p ON p.id = qpn.player_id WHERE qpn.player_id IN (" + in + ") AND qpn.until_at > NOW() LIMIT 1",
      params);
  if (!penalty.empty() && penalty[0].size() >= 2) {
    return refuse(penalty[0][0] + " não pode entrar na fila por mais " +
                  std::to_string(std::max<int64_t>(1, toI64(penalty[0][1]))) + " s (recusou uma partida).");
  }

  // Rating de cada um na temporada ativa.
  const Season season = activeSeason();
  std::unordered_map<uint32_t, int32_t> ratingOf;
  int64_t sum = 0;
  for (uint32_t m : members) {
    ratingOf[m] = loadRating(m, mode, season, static_cast<int32_t>(rules.ratingInitial));
    sum += ratingOf[m];
  }
  const int32_t avg = static_cast<int32_t>(sum / static_cast<int64_t>(members.size()));

  uint64_t queueId = 0;
  const std::string insertQueue =
      training ? "INSERT INTO arena_queue (mode, leader_id, member_count, avg_rating, wager, state, is_training) "
                 "VALUES (?, ?, ?, ?, 0, 'waiting', 1)"
               : "INSERT INTO arena_queue (mode, leader_id, member_count, avg_rating, wager, state) VALUES (?, ?, ?, ?, 0, "
                 "'waiting')";
  if (!db.executePreparedInsert(insertQueue,
                                {std::to_string(mode), pid, std::to_string(members.size()), std::to_string(avg)},
                                queueId) ||
      queueId == 0) {
    return refuse("Falha ao entrar na fila.");
  }
  std::string values;
  std::vector<std::string> insParams;
  for (uint32_t m : members) {
    values += values.empty() ? "(?, ?, ?, ?)" : ", (?, ?, ?, ?)";
    insParams.push_back(std::to_string(m));
    insParams.push_back(std::to_string(queueId));
    insParams.push_back(std::to_string(originOf[m]));
    insParams.push_back(std::to_string(ratingOf[m]));
  }
  // PK em player_id: dois pedidos ao mesmo tempo não colocam ninguém duas vezes.
  if (!db.executePreparedInsert(
          "INSERT INTO arena_queue_players (player_id, queue_id, origin_server_id, rating) VALUES " + values,
          insParams)) {
    uint64_t affected = 0;
    db.executePreparedUpdate("DELETE FROM arena_queue WHERE queue_id = ?", {std::to_string(queueId)}, affected);
    return refuse("Alguém do grupo já está na fila.");
  }
  Core::Logger::getInstance().info("[ArenaQueue] fila {}: modo {} líder {} ({} jogador(es), rating médio {}{})",
                                   queueId, mode, playerId, members.size(), avg, training ? ", treino" : "");
  // O líder vê na hora; os outros (e este canal de novo) pelo polling.
  ArenaQueueStatePayload p;
  p.state = static_cast<uint8_t>(ArenaQueueStateKind::Queued);
  p.mode = mode;
  p.text = training ? "Treino contra bots: preparando a partida..."
                     : (members.size() > 1 ? "Seu grupo entrou na fila." : "Você entrou na fila.");
  send(playerId, p);
  Sent& s = sent_[playerId];
  s.state = p.state;
  s.mode = mode;
  s.matchId = 0;
  s.sentMs = nowMs();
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
  auto rows = db.executePreparedQuery(
      "SELECT qp.player_id, q.mode, q.state, q.match_id, TIMESTAMPDIFF(SECOND, q.created_at, NOW(3)), "
      "COALESCE(TIMESTAMPDIFF(SECOND, NOW(), am.ready_deadline), 0), COALESCE(amp.accept_state, 0) "
      "FROM arena_queue_players qp JOIN arena_queue q ON q.queue_id = qp.queue_id "
      "LEFT JOIN arena_matches am ON am.match_id = q.match_id AND q.state = 'matched' "
      "LEFT JOIN arena_match_players amp ON amp.match_id = q.match_id AND amp.player_id = qp.player_id "
      "WHERE qp.origin_server_id = ?",
      {sidStr});
  std::unordered_map<uint32_t, std::pair<uint8_t, uint8_t>> counts;  // match -> (aceitos, total)
  std::vector<uint32_t> matchIds;
  for (const auto& r : rows) {
    if (r.size() >= 4 && r[2] == "matched" && toU32(r[3]) != 0) matchIds.push_back(toU32(r[3]));
  }
  std::sort(matchIds.begin(), matchIds.end());
  matchIds.erase(std::unique(matchIds.begin(), matchIds.end()), matchIds.end());
  if (!matchIds.empty()) {
    for (const auto& c : db.executePreparedQuery(
             "SELECT match_id, SUM(accept_state = 1), COUNT(*) FROM arena_match_players WHERE match_id IN (" +
                 placeholders(matchIds.size()) + ") GROUP BY match_id",
             idParams(matchIds))) {
      if (c.size() >= 3) {
        counts[toU32(c[0])] = {static_cast<uint8_t>(std::min<uint32_t>(toU32(c[1]), 255)),
                               static_cast<uint8_t>(std::min<uint32_t>(toU32(c[2]), 255))};
      }
    }
  }

  std::unordered_set<uint32_t> seen;
  for (const auto& r : rows) {
    if (r.size() < 7) continue;
    const uint32_t pid = toU32(r[0]);
    seen.insert(pid);
    if (deps_.movement->getClientIdForPlayer(pid) == 0) continue;
    ArenaQueueStatePayload p;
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
    }
    Sent& s = sent_[pid];
    const bool changed = s.state != p.state || s.matchId != matchId || s.accepted != p.accepted ||
                         s.total != p.total || s.youAccepted != p.youAccepted || s.mode != p.mode;
    if (!changed && now - s.sentMs < kResendMs) continue;
    if (s.state == static_cast<uint8_t>(ArenaQueueStateKind::MatchFound) && !matched) {
      p.text = "Alguém não aceitou a partida. Você voltou à fila.";
    } else if (matched && s.matchId != matchId) {
      p.text = "Partida encontrada!";
    }
    send(pid, p);
    s.state = p.state;
    s.mode = p.mode;
    s.matchId = matchId;
    s.accepted = p.accepted;
    s.total = p.total;
    s.youAccepted = p.youAccepted;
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
    auto rows = db.executePreparedQuery(
        std::string("SELECT queue_id, member_count, avg_rating, TIMESTAMPDIFF(MICROSECOND, created_at, NOW(3)) DIV 1000, ") +
            (trainingCol ? "is_training" : "0") +
            " FROM arena_queue WHERE mode = ? AND state = 'waiting' AND wager = 0 ORDER BY created_at LIMIT 100",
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
      (toU32(r[4]) != 0 ? trainings : groups).push_back(g);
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
                                     const ArenaRules::BotFillPlan& plan, bool training) {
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
  const bool ranked = !training && rules.ratingWithBots;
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
    const auto res = deps_.arena->startQueuedMatch(matchId, mode, teamA, teamB, rank, ranked, seasonId);
    uint64_t affected = 0;
    if (!res.ok) {
      Core::Logger::getInstance().warn("[ArenaQueue] partida {} não abriu: {} (todos voltam à fila)", matchId,
                                       res.message);
      cancelReadyCheck(matchId, mode, false);
      continue;
    }
    db.executePreparedUpdate(
        "DELETE FROM arena_queue_players WHERE queue_id IN (SELECT queue_id FROM arena_queue WHERE match_id = ?)",
        {std::to_string(matchId)}, affected);
    db.executePreparedUpdate("DELETE FROM arena_queue WHERE match_id = ?", {std::to_string(matchId)}, affected);
    Core::Logger::getInstance().info("[ArenaQueue] partida {} aceita por todos: {}", matchId, res.message);
  }
}

void ArenaQueueService::cancelReadyCheck(uint32_t matchId, uint8_t mode, bool penalize) {
  auto& db = *deps_.db;
  const std::string mid = std::to_string(matchId);
  uint64_t affected = 0;
  db.executePreparedUpdate(
      "UPDATE arena_matches SET status = 'aborted', end_reason = ?, ended_at = NOW() WHERE match_id = ? "
      "AND status = 'ready_check'",
      {std::to_string(static_cast<int>(ArenaEndReason::Aborted)), mid}, affected);
  if (affected == 0) return;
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
