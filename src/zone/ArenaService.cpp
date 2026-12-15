// ArenaService.cpp — partidas da arena (etapa B, opcodes 153/154). Ver ArenaService.hpp.
#include "zone/ArenaService.hpp"

#include <algorithm>
#include <cmath>

#include "core/Logger.hpp"
#include "database/MySQLConnector.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "zone/InstanceManager.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/MovementServer.hpp"

namespace Umbra {
namespace Zone {

namespace {

uint32_t toU32(const std::string& s, uint32_t def) {
  try {
    return s.empty() ? def : static_cast<uint32_t>(std::stoul(s));
  } catch (...) {
    return def;
  }
}

uint64_t toU64(const std::string& s, uint64_t def) {
  try {
    return s.empty() ? def : static_cast<uint64_t>(std::stoull(s));
  } catch (...) {
    return def;
  }
}

/** Folga no raio da arquibancada antes de puxar o espectador de volta. */
constexpr float kStandSlack = 100.f;
/** Espectador que pagou e não chegou em 2 min sai da espera (o ingresso fica pago). */
constexpr int64_t kSpectatorArriveMs = 120000;

/** 153 de manutenção (relógio do cliente) mesmo sem mudança. */
constexpr int64_t kBroadcastIntervalMs = 2000;
/** Intervalo mínimo entre duas devoluções ao spawn (preparação). */
constexpr int64_t kLeashCooldownMs = 1000;
/** Folga no raio do spawn antes de puxar de volta. */
constexpr float kLeashSlack = 150.f;

constexpr uint8_t kArenaModes[] = {1, 3, 5};

const char* resultName(uint8_t winnerTeam, const char* fallback, uint8_t team, bool left) {
  if (left) return "left";
  if (winnerTeam == 0) return fallback;
  return winnerTeam == team ? "win" : "loss";
}

}  // namespace

ArenaService::ArenaService(std::shared_ptr<Database::MySQLConnector> db, uint32_t zoneId, MovementServer* movement,
                           CombatCoreEngine* combat, InstanceManager* instances)
    : db_(std::move(db)), zoneId_(zoneId), movement_(movement), combat_(combat), instances_(instances) {
  for (uint8_t mode : kArenaModes) settings_[mode] = ArenaRules::defaultsFor(mode);
}

int64_t ArenaService::nowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
}

bool ArenaService::reload() {
  std::unordered_map<uint8_t, ArenaModeSettings> loaded;
  for (uint8_t mode : kArenaModes) loaded[mode] = ArenaRules::defaultsFor(mode);
  bool ok = false;
  if (db_ && db_->isConnected() && !db_->executeQuery("SHOW TABLES LIKE 'arena_settings'").empty()) {
    const auto rows = db_->executeQuery(
        "SELECT mode, enabled, win_mode, min_level, wait_players_seconds, prep_seconds, countdown_seconds, "
        "rounds_to_win, round_time_seconds, round_end_seconds, timeout_rule, reset_cooldowns_each_round, "
        "match_time_seconds, points_per_kill, points_per_assist, score_to_win, respawn_seconds, tie_rule, "
        "sudden_death_seconds, assist_window_seconds, result_screen_seconds FROM arena_settings");
    for (const auto& r : rows) {
      if (r.size() < 21) continue;
      const uint32_t mode = toU32(r[0], 0);
      if (!ArenaRules::isValidMode(mode)) continue;
      ArenaModeSettings s = ArenaRules::defaultsFor(static_cast<uint8_t>(mode));
      s.enabled = toU32(r[1], 1) != 0;
      s.winMode = r[2] == "points" ? ArenaWinMode::Points : ArenaWinMode::Rounds;
      s.minLevel = toU32(r[3], s.minLevel);
      s.waitPlayersSeconds = toU32(r[4], s.waitPlayersSeconds);
      s.prepSeconds = toU32(r[5], s.prepSeconds);
      s.countdownSeconds = toU32(r[6], s.countdownSeconds);
      s.roundsToWin = toU32(r[7], s.roundsToWin);
      s.roundTimeSeconds = toU32(r[8], s.roundTimeSeconds);
      s.roundEndSeconds = toU32(r[9], s.roundEndSeconds);
      s.timeoutDraw = r[10] == "draw";
      s.resetCooldownsEachRound = toU32(r[11], 1) != 0;
      s.matchTimeSeconds = toU32(r[12], s.matchTimeSeconds);
      s.pointsPerKill = toU32(r[13], s.pointsPerKill);
      s.pointsPerAssist = toU32(r[14], s.pointsPerAssist);
      s.scoreToWin = toU32(r[15], s.scoreToWin);
      s.respawnSeconds = toU32(r[16], s.respawnSeconds);
      s.tieSuddenDeath = r[17] != "draw";
      s.suddenDeathSeconds = toU32(r[18], s.suddenDeathSeconds);
      s.assistWindowSeconds = toU32(r[19], s.assistWindowSeconds);
      s.resultScreenSeconds = toU32(r[20], s.resultScreenSeconds);
      ArenaRules::clampSettings(s);
      loaded[static_cast<uint8_t>(mode)] = s;
    }
    // Etapa C (create_arena_queue.sql): fila, rating e honra.
    if (!db_->executeQuery("SHOW COLUMNS FROM arena_settings LIKE 'queue_enabled'").empty()) {
      const auto qrows = db_->executeQuery(
          "SELECT mode, queue_enabled, ready_check_seconds, decline_penalty_seconds, rating_initial, k_factor, "
          "rating_window, rating_window_growth, rating_window_growth_seconds, honor_win, honor_loss, honor_per_kill, "
          "honor_daily_cap FROM arena_settings");
      for (const auto& r : qrows) {
        if (r.size() < 13) continue;
        const uint32_t mode = toU32(r[0], 0);
        auto it = loaded.find(static_cast<uint8_t>(mode));
        if (!ArenaRules::isValidMode(mode) || it == loaded.end()) continue;
        ArenaModeSettings& s = it->second;
        s.queueEnabled = toU32(r[1], 1) != 0;
        s.readyCheckSeconds = toU32(r[2], s.readyCheckSeconds);
        s.declinePenaltySeconds = toU32(r[3], s.declinePenaltySeconds);
        s.ratingInitial = toU32(r[4], s.ratingInitial);
        s.kFactor = toU32(r[5], s.kFactor);
        s.ratingWindow = toU32(r[6], s.ratingWindow);
        s.ratingWindowGrowth = toU32(r[7], s.ratingWindowGrowth);
        s.ratingWindowGrowthSeconds = toU32(r[8], s.ratingWindowGrowthSeconds);
        s.honorWin = toU32(r[9], s.honorWin);
        s.honorLoss = toU32(r[10], s.honorLoss);
        s.honorPerKill = toU32(r[11], s.honorPerKill);
        s.honorDailyCap = toU32(r[12], s.honorDailyCap);
        ArenaRules::clampSettings(s);
      }
    }
    // Etapa D (create_arena_bots.sql): bots.
    if (!db_->executeQuery("SHOW COLUMNS FROM arena_settings LIKE 'bots_enabled'").empty()) {
      const auto brows = db_->executeQuery(
          "SELECT mode, bots_enabled, bots_fill_after_seconds, rating_with_bots, show_bot_tag, training_enabled "
          "FROM arena_settings");
      for (const auto& r : brows) {
        if (r.size() < 6) continue;
        const uint32_t mode = toU32(r[0], 0);
        auto it = loaded.find(static_cast<uint8_t>(mode));
        if (!ArenaRules::isValidMode(mode) || it == loaded.end()) continue;
        ArenaModeSettings& s = it->second;
        s.botsEnabled = toU32(r[1], 1) != 0;
        s.botsFillAfterSeconds = toU32(r[2], s.botsFillAfterSeconds);
        s.ratingWithBots = toU32(r[3], 0) != 0;
        s.showBotTag = toU32(r[4], 1) != 0;
        s.trainingEnabled = toU32(r[5], 1) != 0;
        ArenaRules::clampSettings(s);
      }
    }
    // add_arena_settings_respawn_protect.sql: proteção ao renascer.
    if (!db_->executeQuery("SHOW COLUMNS FROM arena_settings LIKE 'respawn_protect_seconds'").empty()) {
      for (const auto& r : db_->executeQuery("SELECT mode, respawn_protect_seconds FROM arena_settings")) {
        if (r.size() < 2) continue;
        const uint32_t mode = toU32(r[0], 0);
        auto it = loaded.find(static_cast<uint8_t>(mode));
        if (!ArenaRules::isValidMode(mode) || it == loaded.end()) continue;
        it->second.respawnProtectSeconds = toU32(r[1], it->second.respawnProtectSeconds);
        ArenaRules::clampSettings(it->second);
      }
    }
    // create_arena_rooms.sql: salas personalizadas.
    if (!db_->executeQuery("SHOW COLUMNS FROM arena_settings LIKE 'room_max_score'").empty()) {
      for (const auto& r :
           db_->executeQuery("SELECT mode, rooms_enabled, room_max_minutes, room_max_score FROM arena_settings")) {
        if (r.size() < 4) continue;
        const uint32_t mode = toU32(r[0], 0);
        auto it = loaded.find(static_cast<uint8_t>(mode));
        if (!ArenaRules::isValidMode(mode) || it == loaded.end()) continue;
        it->second.roomsEnabled = toU32(r[1], 1) != 0;
        it->second.roomMaxMinutes = toU32(r[2], it->second.roomMaxMinutes);
        it->second.roomMaxScore = toU32(r[3], it->second.roomMaxScore);
        ArenaRules::clampSettings(it->second);
      }
    }
    // add_arena_wagers.sql (etapa E1): aposta.
    if (!db_->executeQuery("SHOW COLUMNS FROM arena_settings LIKE 'wager_block_same_ip'").empty()) {
      for (const auto& r : db_->executeQuery(
               "SELECT mode, wager_enabled, wager_min_level, wager_min, wager_max, wager_tax_pct, wager_honor_mult_pct, "
               "wager_allow_bots, wager_block_same_ip FROM arena_settings")) {
        if (r.size() < 9) continue;
        const uint32_t mode = toU32(r[0], 0);
        auto it = loaded.find(static_cast<uint8_t>(mode));
        if (!ArenaRules::isValidMode(mode) || it == loaded.end()) continue;
        ArenaModeSettings& s = it->second;
        s.wagerEnabled = toU32(r[1], 0) != 0;
        s.wagerMinLevel = toU32(r[2], s.wagerMinLevel);
        s.wagerMin = toU64(r[3], s.wagerMin);
        s.wagerMax = toU64(r[4], s.wagerMax);
        s.wagerTaxPct = toU32(r[5], s.wagerTaxPct);
        s.wagerHonorMultPct = toU32(r[6], s.wagerHonorMultPct);
        s.wagerAllowBots = toU32(r[7], 0) != 0;
        s.wagerBlockSameIp = toU32(r[8], 1) != 0;
        ArenaRules::clampSettings(s);
      }
    }
    // add_arena_spectators.sql (etapa E2): bilheteria e espectadores.
    if (!db_->executeQuery("SHOW COLUMNS FROM arena_settings LIKE 'spectator_max'").empty()) {
      for (const auto& r : db_->executeQuery(
               "SELECT mode, ticket_min, ticket_max, ticket_tax_pct, spectator_max FROM arena_settings")) {
        if (r.size() < 5) continue;
        const uint32_t mode = toU32(r[0], 0);
        auto it = loaded.find(static_cast<uint8_t>(mode));
        if (!ArenaRules::isValidMode(mode) || it == loaded.end()) continue;
        ArenaModeSettings& s = it->second;
        s.ticketMin = toU64(r[1], s.ticketMin);
        s.ticketMax = toU64(r[2], s.ticketMax);
        s.ticketTaxPct = toU32(r[3], s.ticketTaxPct);
        s.spectatorMax = toU32(r[4], s.spectatorMax);
        ArenaRules::clampSettings(s);
      }
    }
    // add_arena_spectate_maps.sql (fase F1): espectador em partida normal.
    if (!db_->executeQuery("SHOW COLUMNS FROM arena_settings LIKE 'spectate_ticket'").empty()) {
      for (const auto& r : db_->executeQuery("SELECT mode, spectate_open, spectate_ticket FROM arena_settings")) {
        if (r.size() < 3) continue;
        const uint32_t mode = toU32(r[0], 0);
        auto it = loaded.find(static_cast<uint8_t>(mode));
        if (!ArenaRules::isValidMode(mode) || it == loaded.end()) continue;
        ArenaModeSettings& s = it->second;
        s.spectateOpen = toU32(r[1], 1) != 0;
        s.spectateTicket = toU64(r[2], 0);
        ArenaRules::clampSettings(s);
      }
    }
    ok = true;
  } else {
    Core::Logger::getInstance().warn(
        "[ArenaService] tabela arena_settings ausente: rode www/umbra_api/scripts/create_arena.sql (usando padrões)");
  }
  {
    std::lock_guard<std::mutex> lock(mu_);
    settings_ = std::move(loaded);
  }
  Core::Logger::getInstance().info("[ArenaService] regras da arena carregadas (zone {})", zoneId_);
  return ok;
}

ArenaModeSettings ArenaService::settingsFor(uint8_t mode) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = settings_.find(mode);
  return it != settings_.end() ? it->second : ArenaRules::defaultsFor(mode);
}

void ArenaService::recoverStaleMatches() {
  if (!db_ || !db_->isConnected() || !serverId_) return;
  const uint32_t sid = serverId_();
  if (sid == 0 || db_->executeQuery("SHOW TABLES LIKE 'arena_matches'").empty()) return;
  uint64_t affected = 0;
  db_->executePreparedUpdate(
      "UPDATE arena_matches SET status = 'aborted', end_reason = ?, ended_at = NOW() "
      "WHERE server_id = ? AND status IN ('waiting', 'running')",
      {std::to_string(static_cast<int>(ArenaEndReason::Aborted)), std::to_string(sid)}, affected);
  if (affected > 0) {
    Core::Logger::getInstance().warn("[ArenaService] {} partida(s) aberta(s) de antes do reinício marcada(s) como "
                                     "aborted",
                                     affected);
  }
}

bool ArenaService::hasTemplateFor(uint8_t mode) const {
  return instances_ && instances_->pickArenaTemplate(mode) != 0;
}

// ---------------- Criação ----------------

ArenaService::CreateResult ArenaService::createMatch(uint8_t mode, uint32_t templateId,
                                                     const std::vector<uint32_t>& teamA,
                                                     const std::vector<uint32_t>& teamB, bool isTest) {
  return createMatchImpl(mode, templateId, teamA, teamB, isTest, 0, nullptr, false, 0);
}

ArenaService::CreateResult ArenaService::startQueuedMatch(uint32_t matchId, uint8_t mode,
                                                          const std::vector<uint32_t>& teamA,
                                                          const std::vector<uint32_t>& teamB,
                                                          const std::unordered_map<uint32_t, RankInfo>& rank,
                                                          bool isRanked, uint32_t seasonId,
                                                          const ArenaModeSettings* rulesOverride,
                                                          uint32_t templateId) {
  if (matchId == 0) {
    CreateResult res;
    res.message = "Partida da fila sem id.";
    return res;
  }
  return createMatchImpl(mode, templateId, teamA, teamB, false, matchId, &rank, isRanked, seasonId, rulesOverride);
}

ArenaService::CreateResult ArenaService::createMatchImpl(uint8_t mode, uint32_t templateId,
                                                         const std::vector<uint32_t>& teamA,
                                                         const std::vector<uint32_t>& teamB, bool isTest,
                                                         uint32_t existingMatchId,
                                                         const std::unordered_map<uint32_t, RankInfo>* rank,
                                                         bool isRanked, uint32_t seasonId,
                                                         const ArenaModeSettings* rulesOverride) {
  CreateResult res;
  if (!isArenaHost_ || !isArenaHost_()) {
    res.message = "Este servidor não é o servidor de arena (marque Arena no Manager → Canais).";
    return res;
  }
  if (!ArenaRules::isValidMode(mode)) {
    res.message = "Modo inválido (use 1, 3 ou 5).";
    return res;
  }
  if (teamA.empty() || teamB.empty() || teamA.size() > mode || teamB.size() > mode) {
    res.message = "Cada time precisa de 1 a " + std::to_string(mode) + " jogador(es).";
    return res;
  }
  std::vector<uint32_t> all(teamA);
  all.insert(all.end(), teamB.begin(), teamB.end());
  for (size_t i = 0; i < all.size(); ++i) {
    if (all[i] == 0 || std::count(all.begin(), all.end(), all[i]) > 1) {
      res.message = "Jogador repetido ou inválido: " + std::to_string(all[i]) + ".";
      return res;
    }
  }
  {
    std::lock_guard<std::mutex> lock(mu_);
    for (uint32_t pid : all) {
      if (matchByPlayer_.count(pid) > 0) {
        res.message = "O jogador " + std::to_string(pid) + " já está numa partida.";
        return res;
      }
    }
  }
  if (!instances_ || !db_ || !db_->isConnected()) {
    res.message = "Servidor sem banco ou sem instâncias.";
    return res;
  }
  // Partida da fila/sala (F3): o mapa pedido vale se ainda aceitar o modo; senão sorteia no rodízio.
  // Teste do Manager: o molde informado vale como está (erro claro se não servir).
  const uint32_t tplId = existingMatchId != 0 ? instances_->pickArenaTemplate(mode, templateId)
                                              : (templateId != 0 ? templateId : instances_->pickArenaTemplate(mode));
  InstanceTemplateDef tpl;
  if (tplId == 0 || !instances_->getArenaTemplate(tplId, tpl)) {
    res.message = "Nenhum mapa de arena ativo para o modo (Manager → Instâncias, marque Arena).";
    return res;
  }
  if (!arenaTemplateAcceptsMode(tpl, mode)) {
    res.message = "O mapa '" + tpl.code + "' não aceita o modo " + std::to_string(mode) + "x" + std::to_string(mode) +
                  ".";
    return res;
  }
  // Sala personalizada: tipo, meta e tempo do dono (ArenaRules::applyRoomRules).
  const ArenaModeSettings rules = rulesOverride ? *rulesOverride : settingsFor(mode);
  float ox = 0.f, oy = 0.f, oz = 0.f;
  const uint32_t instanceId = instances_->createArenaCopy(tpl.id, ox, oy, oz);
  if (instanceId == 0) {
    res.message = "Sem cópia livre do mapa de arena (máximo de cópias do molde).";
    return res;
  }

  uint64_t matchId = 0;
  const uint32_t sid = serverId_ ? serverId_() : 0;
  if (existingMatchId != 0) {
    // Etapa C: a linha (e os jogadores) já existem desde o ready check.
    uint64_t affected = 0;
    if (!db_->executePreparedUpdate(
            "UPDATE arena_matches SET status = 'waiting', win_mode = ?, instance_template_id = ?, server_id = ? "
            "WHERE match_id = ? AND status = 'ready_check'",
            {rules.winMode == ArenaWinMode::Points ? "points" : "rounds", std::to_string(tpl.id), std::to_string(sid),
             std::to_string(existingMatchId)},
            affected) ||
        affected == 0) {
      instances_->closeInstance(instanceId, std::string("Partida cancelada."));
      res.message = "A partida " + std::to_string(existingMatchId) + " não está mais no ready check.";
      return res;
    }
    matchId = existingMatchId;
  } else if (!db_->executePreparedInsert(
          "INSERT INTO arena_matches (mode, win_mode, instance_template_id, server_id, status, is_test) "
          "VALUES (?, ?, ?, ?, 'waiting', ?)",
          {std::to_string(mode), rules.winMode == ArenaWinMode::Points ? "points" : "rounds", std::to_string(tpl.id),
           std::to_string(sid), isTest ? "1" : "0"},
          matchId) ||
      matchId == 0) {
    instances_->closeInstance(instanceId, std::string("Partida cancelada."));
    res.message = "Falha ao gravar arena_matches (rode create_arena.sql).";
    return res;
  }

  Match m;
  m.matchId = static_cast<uint32_t>(matchId);
  m.mode = mode;
  m.rules = rules;
  m.templateId = tpl.id;
  m.instanceId = instanceId;
  m.originX = ox;
  m.originY = oy;
  m.originZ = oz;
  m.spawnRadius = tpl.spawnRadius;
  m.isTest = isTest;
  m.isRanked = isRanked && !isTest;
  m.seasonId = seasonId;
  // Etapa E2: arquibancada do molde (pontos absolutos na cópia).
  for (const auto& sp : tpl.spectatorSpawns) {
    m.stands.push_back({ox + sp.x, oy + sp.y});
    m.standZ.push_back(oz + sp.z);
    m.standYaw.push_back(sp.yaw);
  }
  m.standRadius = tpl.spectatorRadius;
  const int64_t now = nowMs();
  m.createdMs = now;
  m.phase = ArenaPhase::Waiting;
  m.phaseEndMs = now + static_cast<int64_t>(rules.waitPlayersSeconds) * 1000;

  auto addTeam = [&](const std::vector<uint32_t>& ids, uint8_t team,
                     const std::vector<InstanceTemplateDef::SpawnPoint>& points) {
    for (size_t slot = 0; slot < ids.size(); ++slot) {
      MatchPlayer p;
      p.playerId = ids[slot];
      p.team = team;
      p.slot = slot;
      p.isBot = isBot_ && isBot_(p.playerId);
      InstanceTemplateDef::SpawnPoint sp;
      if (!points.empty()) {
        sp = points[ArenaRules::spawnIndexFor(slot, points.size())];
        // Mais vagas que pontos: os que repetem o ponto ficam lado a lado.
        const float spread = static_cast<float>(slot / points.size()) * 150.f;
        sp.y += spread;
      } else {
        // Sem spawns no molde: entrada do molde, times em lados opostos.
        sp.x = tpl.entryX + (team == 1 ? -600.f : 600.f);
        sp.y = tpl.entryY + static_cast<float>(slot) * 150.f;
        sp.z = tpl.entryZ;
        sp.yaw = team == 1 ? 0.f : 180.f;
      }
      p.spawnX = ox + sp.x;
      p.spawnY = oy + sp.y;
      p.spawnZ = oz + sp.z;
      p.spawnYaw = sp.yaw;
      if (rank) {
        auto r = rank->find(p.playerId);
        p.ratingBefore = r != rank->end() ? r->second.rating : static_cast<int32_t>(rules.ratingInitial);
        p.honorToday = r != rank->end() ? r->second.honorToday : 0;
      }
      m.players.push_back(std::move(p));
    }
  };
  addTeam(teamA, 1, tpl.teamASpawns);
  addTeam(teamB, 2, tpl.teamBSpawns);

  for (const auto& p : m.players) {
    if (existingMatchId != 0) break;  // etapa C: o matchmaker já gravou os jogadores
    db_->executePreparedInsert(
        "INSERT INTO arena_match_players (match_id, player_id, team, is_bot) VALUES (?, ?, ?, ?)",
        {std::to_string(m.matchId), std::to_string(p.playerId), std::to_string(p.team), p.isBot ? "1" : "0"});
  }

  {
    std::lock_guard<std::mutex> lock(mu_);
    for (uint32_t pid : all) {
      if (matchByPlayer_.count(pid) > 0) {
        res.message = "O jogador " + std::to_string(pid) + " entrou em outra partida agora.";
        break;
      }
    }
    if (res.message.empty()) {
      for (uint32_t pid : all) matchByPlayer_[pid] = m.matchId;
      res.matchId = m.matchId;
      matches_.emplace(m.matchId, std::move(m));
      res.ok = true;
    }
  }
  if (!res.ok) {
    instances_->closeInstance(instanceId, std::string("Partida cancelada."));
    if (combat_) {
      combat_->enqueueDbWritePublic("UPDATE arena_matches SET status = 'aborted', end_reason = " +
                                    std::to_string(static_cast<int>(ArenaEndReason::Aborted)) +
                                    ", ended_at = NOW() WHERE match_id = " + std::to_string(matchId));
    }
    return res;
  }
  res.message = "Partida " + std::to_string(res.matchId) + " criada (" + std::to_string(mode) + "x" +
                std::to_string(mode) + ", mapa " + tpl.code + ").";
  Core::Logger::getInstance().info("[ArenaService] partida {} criada: modo {} mapa {} cópia {} ({} x {} jogador(es))",
                                   res.matchId, mode, tpl.id, instanceId, teamA.size(), teamB.size());
  return res;
}

// ---------------- Consultas ----------------

ArenaService::Match* ArenaService::matchOfLocked(uint32_t playerId) {
  auto it = matchByPlayer_.find(playerId);
  if (it == matchByPlayer_.end()) return nullptr;
  auto m = matches_.find(it->second);
  return m == matches_.end() ? nullptr : &m->second;
}

const ArenaService::Match* ArenaService::matchOfLocked(uint32_t playerId) const {
  auto it = matchByPlayer_.find(playerId);
  if (it == matchByPlayer_.end()) return nullptr;
  auto m = matches_.find(it->second);
  return m == matches_.end() ? nullptr : &m->second;
}

ArenaService::MatchPlayer* ArenaService::playerInLocked(Match& m, uint32_t playerId) {
  for (auto& p : m.players) {
    if (p.playerId == playerId) return &p;
  }
  return nullptr;
}

const ArenaService::MatchPlayer* ArenaService::playerInLocked(const Match& m, uint32_t playerId) const {
  for (const auto& p : m.players) {
    if (p.playerId == playerId) return &p;
  }
  return nullptr;
}

ArenaRelation ArenaService::relation(uint32_t a, uint32_t b) const {
  std::lock_guard<std::mutex> lock(mu_);
  if (matchByPlayer_.empty() && matchBySpectator_.empty()) return ArenaRelation::None;
  // Etapa E2: espectador não afeta nem é afetado por ninguém (dano, cura, buff, área).
  if (matchBySpectator_.count(a) > 0 || matchBySpectator_.count(b) > 0) return ArenaRelation::Blocked;
  const Match* ma = matchOfLocked(a);
  const Match* mb = matchOfLocked(b);
  if (!ma && !mb) return ArenaRelation::None;
  if (!ma || !mb || ma != mb) return ArenaRelation::Blocked;
  const MatchPlayer* pa = playerInLocked(*ma, a);
  const MatchPlayer* pb = playerInLocked(*ma, b);
  if (!pa || !pb) return ArenaRelation::Blocked;
  const bool aliveA = pa->placed && pa->alive && !pa->left;
  const bool aliveB = pb->placed && pb->alive && !pb->left;
  return ArenaRules::relationOf(ma->matchId, pa->team, aliveA, mb->matchId, pb->team, aliveB, ma->phase);
}

bool ArenaService::isInMatch(uint32_t playerId) const {
  std::lock_guard<std::mutex> lock(mu_);
  return matchByPlayer_.count(playerId) > 0;
}

std::vector<uint32_t> ArenaService::teammatesOf(uint32_t playerId) const {
  std::vector<uint32_t> out;
  std::lock_guard<std::mutex> lock(mu_);
  if (matchByPlayer_.empty()) return out;
  const Match* m = matchOfLocked(playerId);
  if (!m) return out;
  const MatchPlayer* self = playerInLocked(*m, playerId);
  if (!self) return out;
  for (const MatchPlayer& p : m->players) {
    if (p.team == self->team && !p.left) out.push_back(p.playerId);
  }
  return out;
}

void ArenaService::onPlayerDamaged(uint32_t sourceId, uint32_t targetId, int32_t amount) {
  if (amount <= 0 || sourceId == targetId) return;
  std::lock_guard<std::mutex> lock(mu_);
  Match* m = matchOfLocked(targetId);
  if (!m || matchOfLocked(sourceId) != m || !ArenaRules::isCombatPhase(m->phase)) return;
  MatchPlayer* src = playerInLocked(*m, sourceId);
  if (!src) return;
  src->damageDone += static_cast<uint64_t>(amount);
  m->marks.push_back({sourceId, targetId, nowMs()});
  if (m->marks.size() > 512) m->marks.erase(m->marks.begin(), m->marks.begin() + 256);
}

void ArenaService::onPlayerHealed(uint32_t sourceId, uint32_t targetId, int32_t amount) {
  if (amount <= 0 || sourceId == targetId) return;
  std::lock_guard<std::mutex> lock(mu_);
  Match* m = matchOfLocked(targetId);
  if (!m || matchOfLocked(sourceId) != m) return;
  if (MatchPlayer* src = playerInLocked(*m, sourceId)) src->healingDone += static_cast<uint64_t>(amount);
}

void ArenaService::onPlayerKilled(uint32_t victimId, uint32_t sourceId) {
  // 155 montado sob o lock e enviado depois de soltar (o envio não segura mu_).
  std::shared_ptr<std::vector<uint8_t>> killFrame;
  std::vector<uint32_t> killRecipients;
  {
    std::lock_guard<std::mutex> lock(mu_);
    Match* m = matchOfLocked(victimId);
    if (!m || !ArenaRules::isCombatPhase(m->phase)) return;
    MatchPlayer* victim = playerInLocked(*m, victimId);
    if (!victim || !victim->alive || victim->left) return;
    const int64_t now = nowMs();
    victim->alive = false;
    ++victim->deaths;
    const uint8_t victimTeam = victim->team;
    auto isEnemy = [m, victimTeam](uint32_t id) {
      for (const auto& p : m->players) {
        if (p.playerId == id) return p.team != victimTeam;
      }
      return false;
    };
    const int64_t windowMs = static_cast<int64_t>(m->rules.assistWindowSeconds) * 1000;
    const uint32_t killerId = ArenaRules::resolveKiller(m->marks, victimId, sourceId, now, windowMs, isEnemy);
    const auto assists = ArenaRules::resolveAssists(m->marks, victimId, killerId, now, windowMs, isEnemy);
    const uint8_t scorerTeam = victimTeam == 1 ? 2 : 1;
    uint32_t points = 0;
    if (MatchPlayer* killer = killerId != 0 ? playerInLocked(*m, killerId) : nullptr) {
      ++killer->kills;
      points += m->rules.pointsPerKill;
    }
    for (uint32_t aid : assists) {
      if (MatchPlayer* a = playerInLocked(*m, aid)) {
        ++a->assists;
        points += m->rules.pointsPerAssist;
      }
    }
    if (m->rules.winMode == ArenaWinMode::Points) {
      // Morte sem autor inimigo (queda, DOT próprio) ainda vale o ponto do kill para o outro time.
      if (killerId == 0) points += m->rules.pointsPerKill;
      if (scorerTeam == 1) m->scoreA += points;
      else m->scoreB += points;
      victim->respawnAtMs = now + static_cast<int64_t>(m->rules.respawnSeconds) * 1000;
    }
    m->dirty = true;
    Core::Logger::getInstance().info("[ArenaService] partida {}: {} morreu (killer={}, assist={}, placar {}x{})",
                                     m->matchId, victimId, killerId, assists.size(), m->scoreA, m->scoreB);

    ArenaKillEventPayload ev;
    ev.matchId = m->matchId;
    ev.victimId = victimId;
    ev.killerId = killerId;
    ev.victimTeam = victimTeam;
    ev.points = static_cast<uint16_t>(std::min<uint32_t>(
        m->rules.winMode == ArenaWinMode::Points ? points : 0, 0xFFFF));
    ev.assistIds.assign(assists.begin(), assists.end());
    for (const auto& mp : m->players) {
      if (mp.placed && !mp.left && !mp.isBot) killRecipients.push_back(mp.playerId);
    }
    if (!killRecipients.empty()) killFrame = std::make_shared<std::vector<uint8_t>>(encodeArenaKillEvent(ev));
  }
  if (killFrame && movement_) {
    for (uint32_t pid : killRecipients) movement_->sendToPlayer(pid, *killFrame);
  }
}

std::vector<ArenaService::BotMatchView> ArenaService::snapshotBotMatches() const {
  std::vector<BotMatchView> out;
  std::lock_guard<std::mutex> lock(mu_);
  for (const auto& [id, m] : matches_) {
    if (m.closed) continue;
    bool hasBot = false;
    for (const auto& p : m.players) hasBot = hasBot || p.isBot;
    if (!hasBot) continue;
    BotMatchView v;
    v.matchId = id;
    v.instanceId = m.instanceId;
    v.phase = m.phase;
    for (const auto& p : m.players) {
      v.members.push_back({p.playerId, p.team, p.isBot, p.placed && p.alive && !p.left});
    }
    for (const auto& mk : m.marks) v.recentHits.emplace_back(mk.sourceId, mk.targetId);
    out.push_back(std::move(v));
  }
  return out;
}

void ArenaService::onPlayerGone(uint32_t playerId) {
  std::lock_guard<std::mutex> lock(mu_);
  // Espectador desconectou: sai da arquibancada (o ingresso fica pago).
  auto sp = matchBySpectator_.find(playerId);
  if (sp != matchBySpectator_.end()) {
    auto mit = matches_.find(sp->second);
    if (mit != matches_.end()) {
      auto& v = mit->second.spectators;
      v.erase(std::remove_if(v.begin(), v.end(), [playerId](const Spectator& s) { return s.playerId == playerId; }),
              v.end());
      mit->second.dirty = true;
    }
    matchBySpectator_.erase(sp);
    return;
  }
  Match* m = matchOfLocked(playerId);
  if (!m) return;
  MatchPlayer* p = playerInLocked(*m, playerId);
  if (!p || p->left) return;
  p->left = true;
  p->alive = false;
  m->dirty = true;
  Core::Logger::getInstance().info("[ArenaService] partida {}: {} saiu (desconectou)", m->matchId, playerId);
}

std::vector<uint32_t> ArenaService::presentIdsLocked(const Match& m) const {
  std::vector<uint32_t> out;
  for (const auto& p : m.players) {
    if (p.placed && !p.left) out.push_back(p.playerId);
  }
  return out;
}

uint32_t ArenaService::aliveCountLocked(const Match& m, uint8_t team) const {
  uint32_t n = 0;
  for (const auto& p : m.players) {
    if (p.team == team && p.placed && p.alive && !p.left) ++n;
  }
  return n;
}

bool ArenaService::teamGoneLocked(const Match& m, uint8_t team) const {
  for (const auto& p : m.players) {
    if (p.team == team && !p.left) return false;
  }
  return true;
}

// ---------------- Ações ----------------

void ArenaService::resetPlayersLocked(const Match& m, const std::vector<uint32_t>& ids, bool resetCooldowns,
                                      std::vector<Action>& actions) {
  (void)m;
  if (ids.empty() || !combat_) return;
  actions.push_back([this, ids, resetCooldowns]() { combat_->enqueueArenaReset(ids, resetCooldowns); });
}

void ArenaService::broadcastLocked(Match& m, int64_t now, std::vector<Action>& actions) {
  ArenaMatchStatePayload p;
  p.matchId = m.matchId;
  p.mode = m.mode;
  p.winMode = static_cast<uint8_t>(m.rules.winMode);
  p.phase = static_cast<uint8_t>(m.phase);
  p.phaseMsLeft = static_cast<uint32_t>(std::max<int64_t>(0, m.phaseEndMs - now));
  p.round = m.round;
  p.roundsToWin = static_cast<uint8_t>(std::min<uint32_t>(m.rules.roundsToWin, 255));
  p.scoreA = static_cast<uint16_t>(std::min<uint32_t>(m.scoreA, 0xFFFF));
  p.scoreB = static_cast<uint16_t>(std::min<uint32_t>(m.scoreB, 0xFFFF));
  p.scoreToWin = static_cast<uint16_t>(std::min<uint32_t>(m.rules.scoreToWin, 0xFFFF));
  p.flags = m.rules.resetCooldownsEachRound ? kArenaFlagResetCooldownsEachRound : 0;
  // Etapa E: aposta, bilheteria e quem está na arquibancada (o cliente deixa esses pawns sem seleção).
  p.wagerPerPlayer = m.wagerPerPlayer;
  p.ticketPot = m.ticketPot;
  std::vector<uint32_t> specRecipients;
  for (const auto& s : m.spectators) {
    if (!s.placed) continue;
    p.spectatorIds.push_back(s.playerId);
    specRecipients.push_back(s.playerId);
  }
  p.spectators = static_cast<uint16_t>(std::min<size_t>(p.spectatorIds.size(), 0xFFFF));
  std::vector<uint32_t> recipients;
  for (const auto& mp : m.players) {
    ArenaRosterEntryWire e;
    e.playerId = mp.playerId;
    e.team = mp.team;
    e.classId = mp.classId;
    e.isBot = mp.isBot ? 1 : 0;
    e.state = static_cast<uint8_t>(mp.left ? ArenaPlayerState::Left
                                           : (mp.alive ? ArenaPlayerState::Alive : ArenaPlayerState::Dead));
    e.kills = static_cast<uint16_t>(std::min<uint32_t>(mp.kills, 0xFFFF));
    e.deaths = static_cast<uint16_t>(std::min<uint32_t>(mp.deaths, 0xFFFF));
    e.assists = static_cast<uint16_t>(std::min<uint32_t>(mp.assists, 0xFFFF));
    e.name = mp.name.empty() ? ("Jogador " + std::to_string(mp.playerId)) : mp.name;
    p.roster.push_back(std::move(e));
    if (mp.placed && !mp.left && !mp.isBot) recipients.push_back(mp.playerId);
  }
  m.dirty = false;
  m.lastBroadcastMs = now;
  if (!movement_) return;
  if (!recipients.empty()) {
    auto frame = std::make_shared<std::vector<uint8_t>>(encodeArenaMatchState(p));
    actions.push_back([this, recipients, frame]() {
      for (uint32_t pid : recipients) movement_->sendToPlayer(pid, *frame);
    });
  }
  if (!specRecipients.empty()) {
    p.youAreSpectator = 1;
    auto frame = std::make_shared<std::vector<uint8_t>>(encodeArenaMatchState(p));
    actions.push_back([this, specRecipients, frame]() {
      for (uint32_t pid : specRecipients) movement_->sendToPlayer(pid, *frame);
    });
  }
}

void ArenaService::startPrepLocked(Match& m, int64_t now, std::vector<Action>& actions) {
  m.phase = ArenaPhase::Prep;
  m.phaseEndMs = now + static_cast<int64_t>(m.rules.prepSeconds) * 1000;
  m.round = m.rules.winMode == ArenaWinMode::Rounds ? 1 : 0;
  for (auto& p : m.players) {
    if (p.placed && !p.left) p.alive = true;
  }
  resetPlayersLocked(m, presentIdsLocked(m), true, actions);
  if (combat_) {
    combat_->enqueueDbWritePublic("UPDATE arena_matches SET status = 'running' WHERE match_id = " +
                                  std::to_string(m.matchId));
  }
  m.dirty = true;
  Core::Logger::getInstance().info("[ArenaService] partida {}: preparação ({}s)", m.matchId, m.rules.prepSeconds);
}

void ArenaService::startFightLocked(Match& m, int64_t now) {
  m.phase = ArenaPhase::Fight;
  const uint32_t secs =
      m.rules.winMode == ArenaWinMode::Rounds ? m.rules.roundTimeSeconds : m.rules.matchTimeSeconds;
  m.phaseEndMs = now + static_cast<int64_t>(secs) * 1000;
  m.marks.clear();
  m.dirty = true;
}

void ArenaService::endRoundLocked(Match& m, int64_t now, uint8_t roundWinner) {
  if (roundWinner == 1) ++m.scoreA;
  if (roundWinner == 2) ++m.scoreB;
  m.phase = ArenaPhase::RoundEnd;
  m.phaseEndMs = now + static_cast<int64_t>(m.rules.roundEndSeconds) * 1000;
  m.dirty = true;
  Core::Logger::getInstance().info("[ArenaService] partida {}: rodada {} vencida por {} (rodadas {}x{})", m.matchId,
                                   m.round, roundWinner, m.scoreA, m.scoreB);
}

void ArenaService::finishLocked(Match& m, int64_t now, uint8_t winnerTeam, ArenaEndReason reason,
                                std::vector<Action>& actions) {
  if (m.phase == ArenaPhase::Result) return;
  m.phase = ArenaPhase::Result;
  m.winnerTeam = winnerTeam;
  m.endReason = reason;
  m.phaseEndMs = now + static_cast<int64_t>(m.rules.resultScreenSeconds) * 1000;
  m.dirty = true;
  const bool aborted = reason == ArenaEndReason::Aborted;

  // Todos saem inteiros: revive e enche quem continua no servidor (cooldowns também).
  resetPlayersLocked(m, presentIdsLocked(m), true, actions);

  // Etapa C: rating e honra (só partida da fila; cancelada não conta). Aposta (E1): só honra.
  std::unordered_map<uint32_t, RankedOutcome> ranked;
  if ((m.isRanked || m.honorOnly) && !aborted) applyRankedResultLocked(m, winnerTeam, ranked);

  // Etapa E: ouro de cada um (o acerto de verdade é a transação do worker da fila, com a mesma conta).
  uint32_t payers = 0, winnersPresent = 0, finishers = 0;
  for (const auto& p : m.players) {
    if (p.isBot) continue;
    ++payers;
    if (!p.left) ++finishers;
    if (!p.left && winnerTeam != 0 && p.team == winnerTeam) ++winnersPresent;
  }
  const ArenaRules::PotSplit wagerSplit = ArenaRules::splitPot(ArenaRules::wagerPot(m.wagerPerPlayer, payers),
                                                               winnersPresent, m.rules.wagerTaxPct);
  const ArenaRules::PotSplit ticketSplit =
      aborted ? ArenaRules::PotSplit{} : ArenaRules::splitPot(m.ticketPot, finishers, m.rules.ticketTaxPct);

  // 154 para cada jogador presente.
  if (movement_) {
    for (const auto& p : m.players) {
      if (!p.placed || p.left || p.isBot) continue;
      ArenaMatchResultPayload r;
      r.matchId = m.matchId;
      r.winnerTeam = winnerTeam;
      r.yourTeam = p.team;
      r.reason = static_cast<uint8_t>(reason);
      r.kills = static_cast<uint16_t>(std::min<uint32_t>(p.kills, 0xFFFF));
      r.deaths = static_cast<uint16_t>(std::min<uint32_t>(p.deaths, 0xFFFF));
      r.assists = static_cast<uint16_t>(std::min<uint32_t>(p.assists, 0xFFFF));
      auto rk = ranked.find(p.playerId);
      if (rk != ranked.end()) {
        r.ratingBefore = static_cast<uint16_t>(std::clamp<int32_t>(rk->second.ratingBefore, 0, 0xFFFF));
        r.ratingAfter = static_cast<uint16_t>(std::clamp<int32_t>(rk->second.ratingAfter, 0, 0xFFFF));
        r.honor = static_cast<int32_t>(rk->second.honor);
        if (!m.isRanked) r.ratingBefore = r.ratingAfter = 0;  // aposta: sem rating
      }
      if (m.wagerPerPlayer > 0 || m.ticketPot > 0) {
        r.wager = m.wagerPerPlayer > 0 ? 1 : 0;
        // Empate, cancelada ou sem vencedor presente: a aposta volta (prêmio = a própria aposta).
        const bool refund = aborted || winnerTeam == 0 || winnersPresent == 0;
        const uint64_t prize = refund ? m.wagerPerPlayer : (p.team == winnerTeam ? wagerSplit.perWinner : 0);
        r.gold = ArenaRules::netGoldFor(m.wagerPerPlayer, prize, ticketSplit.perWinner);
      }
      auto frame = std::make_shared<std::vector<uint8_t>>(encodeArenaMatchResult(r));
      const uint32_t pid = p.playerId;
      actions.push_back([this, pid, frame]() { movement_->sendToPlayer(pid, *frame); });
    }
  }

  // Banco (fila de gravação do combate).
  if (combat_) {
    const int64_t durationSec = std::max<int64_t>(0, (now - m.createdMs) / 1000);
    combat_->enqueueDbWritePublic(
        "UPDATE arena_matches SET status = '" + std::string(aborted ? "aborted" : "finished") +
        "', winner_team = " + std::to_string(winnerTeam) + ", end_reason = " +
        std::to_string(static_cast<int>(reason)) + ", score_a = " + std::to_string(m.scoreA) +
        ", score_b = " + std::to_string(m.scoreB) + ", ended_at = NOW(), duration_seconds = " +
        std::to_string(durationSec) + " WHERE match_id = " + std::to_string(m.matchId));
    for (const auto& p : m.players) {
      const char* result = aborted ? (p.left ? "left" : "draw") : resultName(winnerTeam, "draw", p.team, p.left);
      combat_->enqueueDbWritePublic(
          "UPDATE arena_match_players SET kills = " + std::to_string(p.kills) + ", deaths = " +
          std::to_string(p.deaths) + ", assists = " + std::to_string(p.assists) + ", damage_done = " +
          std::to_string(p.damageDone) + ", healing_done = " + std::to_string(p.healingDone) + ", result = '" +
          result + "' WHERE match_id = " + std::to_string(m.matchId) + " AND player_id = " +
          std::to_string(p.playerId));
    }
  }
  Core::Logger::getInstance().info("[ArenaService] partida {} encerrada: vencedor={} motivo={} placar {}x{}",
                                   m.matchId, winnerTeam, static_cast<int>(reason), m.scoreA, m.scoreB);
}

void ArenaService::applyRankedResultLocked(const Match& m, uint8_t winnerTeam,
                                           std::unordered_map<uint32_t, RankedOutcome>& out) {
  // Etapa E1: partida com aposta dá honra (x wager_honor_mult_pct) e não mexe no rating.
  if (!m.isRanked) {
    const std::string mid = std::to_string(m.matchId);
    // Multiplica antes do teto diário (o teto continua valendo).
    ArenaModeSettings hs = m.rules;
    hs.honorWin = ArenaRules::wagerHonor(hs.honorWin, m.rules);
    hs.honorLoss = ArenaRules::wagerHonor(hs.honorLoss, m.rules);
    hs.honorPerKill = ArenaRules::wagerHonor(hs.honorPerKill, m.rules);
    for (const auto& p : m.players) {
      if (p.isBot) continue;
      const bool won = !p.left && winnerTeam != 0 && p.team == winnerTeam;
      RankedOutcome o;
      o.honor = p.left ? 0 : ArenaRules::honorFor(won, p.kills, p.honorToday, hs);
      out[p.playerId] = o;
      if (!combat_ || o.honor == 0) continue;
      const std::string pid = std::to_string(p.playerId);
      const std::string honor = std::to_string(o.honor);
      combat_->enqueueDbWritePublic("UPDATE players SET honor = honor + " + honor + " WHERE id = " + pid);
      combat_->enqueueDbWritePublic("INSERT INTO arena_honor_daily (player_id, day, honor) VALUES (" + pid +
                                    ", CURDATE(), " + honor + ") ON DUPLICATE KEY UPDATE honor = honor + " +
                                    "VALUES(honor)");
      combat_->enqueueDbWritePublic("UPDATE arena_match_players SET honor = " + honor + " WHERE match_id = " + mid +
                                    " AND player_id = " + pid);
    }
    return;
  }
  double sumA = 0.0, sumB = 0.0;
  int countA = 0, countB = 0;
  for (const auto& p : m.players) {
    // D4: com rating_with_bots, o bot entra na média do time com o rating de referência (média dos humanos
    // da fila); sem isso a partida com bots nem chega aqui (is_ranked = 0). Bot nunca ganha rating.
    if (p.isBot && !m.rules.ratingWithBots) continue;
    if (p.team == 1) {
      sumA += p.ratingBefore;
      ++countA;
    } else {
      sumB += p.ratingBefore;
      ++countB;
    }
  }
  if (countA == 0 || countB == 0) return;
  const double avgA = sumA / countA;
  const double avgB = sumB / countB;
  const double scoreA = winnerTeam == 1 ? 1.0 : (winnerTeam == 2 ? 0.0 : 0.5);
  const int32_t deltaA = ArenaRules::eloDelta(avgA, avgB, scoreA, m.rules.kFactor);
  const std::string mid = std::to_string(m.matchId);
  for (const auto& p : m.players) {
    if (p.isBot) continue;
    const bool won = !p.left && winnerTeam != 0 && p.team == winnerTeam;
    // Desconectar = derrota (mesmo que o time vença).
    int32_t delta = p.team == 1 ? deltaA : -deltaA;
    if (p.left) {
      delta = p.team == 1 ? ArenaRules::eloDelta(avgA, avgB, 0.0, m.rules.kFactor)
                          : ArenaRules::eloDelta(avgB, avgA, 0.0, m.rules.kFactor);
    }
    RankedOutcome o;
    o.ratingBefore = p.ratingBefore;
    o.ratingAfter = ArenaRules::applyRatingDelta(p.ratingBefore, delta);
    o.honor = p.left ? 0 : ArenaRules::honorFor(won, p.kills, p.honorToday, m.rules);
    out[p.playerId] = o;
    if (!combat_) continue;
    const bool draw = !p.left && winnerTeam == 0;
    const bool lost = !won && !draw;
    const std::string pid = std::to_string(p.playerId);
    combat_->enqueueDbWritePublic(
        "INSERT INTO arena_ratings (player_id, mode, season_id, rating, wins, losses, draws) VALUES (" + pid + ", " +
        std::to_string(m.mode) + ", " + std::to_string(m.seasonId) + ", " + std::to_string(o.ratingAfter) + ", " +
        (won ? "1" : "0") + ", " + (lost ? "1" : "0") + ", " + (draw ? "1" : "0") +
        ") ON DUPLICATE KEY UPDATE rating = VALUES(rating), wins = wins + VALUES(wins), "
        "losses = losses + VALUES(losses), draws = draws + VALUES(draws)");
    if (o.honor > 0) {
      const std::string honor = std::to_string(o.honor);
      combat_->enqueueDbWritePublic("UPDATE players SET honor = honor + " + honor + " WHERE id = " + pid);
      combat_->enqueueDbWritePublic("INSERT INTO arena_honor_daily (player_id, day, honor) VALUES (" + pid +
                                    ", CURDATE(), " + honor + ") ON DUPLICATE KEY UPDATE honor = honor + " +
                                    "VALUES(honor)");
    }
    combat_->enqueueDbWritePublic("UPDATE arena_match_players SET rating_before = " + std::to_string(o.ratingBefore) +
                                  ", rating_after = " + std::to_string(o.ratingAfter) + ", honor = " +
                                  std::to_string(o.honor) + " WHERE match_id = " + mid + " AND player_id = " + pid);
  }
  Core::Logger::getInstance().info("[ArenaService] partida {} ranqueada: médias {:.0f} x {:.0f}, delta A {:+d}",
                                   m.matchId, avgA, avgB, deltaA);
}

// ---------------- Máquina de fases ----------------

void ArenaService::advanceLocked(Match& m, int64_t now, const std::unordered_map<uint32_t, PlayerSnapshot>& snaps,
                                 std::vector<Action>& actions) {
  if (m.closed) return;

  // Time inteiro fora (desconectou) depois da chegada: o outro vence.
  if (m.phase != ArenaPhase::Waiting && m.phase != ArenaPhase::Result) {
    const bool goneA = teamGoneLocked(m, 1);
    const bool goneB = teamGoneLocked(m, 2);
    if (goneA || goneB) {
      finishLocked(m, now, goneA && goneB ? 0 : (goneA ? 2 : 1),
                   goneA && goneB ? ArenaEndReason::Aborted : ArenaEndReason::Forfeit, actions);
    }
  }

  // Preparação e contagem: preso ao raio do spawn.
  if (ArenaRules::isLeashPhase(m.phase) && movement_) {
    for (auto& p : m.players) {
      if (!p.placed || p.left || p.isBot) continue;
      auto s = snaps.find(p.playerId);
      if (s == snaps.end() || !s->second.online || s->second.layer != m.instanceId) continue;
      if (!ArenaRules::outsideLeash(p.spawnX, p.spawnY, s->second.x, s->second.y, m.spawnRadius + kLeashSlack)) {
        continue;
      }
      if (now - p.lastLeashMs < kLeashCooldownMs) continue;
      p.lastLeashMs = now;
      const uint32_t pid = p.playerId;
      const float x = p.spawnX, y = p.spawnY, z = p.spawnZ;
      actions.push_back([this, pid, x, y, z]() { movement_->teleportPlayer(pid, x, y, z); });
    }
  }

  // Etapa E2: espectador preso à arquibancada (qualquer fase).
  if (movement_ && !m.stands.empty()) {
    for (auto& sp : m.spectators) {
      if (!sp.placed) continue;
      auto s = snaps.find(sp.playerId);
      if (s == snaps.end() || !s->second.online || s->second.layer != m.instanceId) continue;
      if (ArenaRules::insideStands(m.stands, m.standRadius + kStandSlack, s->second.x, s->second.y)) continue;
      if (now - sp.lastLeashMs < kLeashCooldownMs) continue;
      sp.lastLeashMs = now;
      const size_t i = ArenaRules::nearestStand(m.stands, s->second.x, s->second.y);
      const uint32_t pid = sp.playerId;
      const float x = m.stands[i].x, y = m.stands[i].y, z = m.standZ[i];
      actions.push_back([this, pid, x, y, z]() { movement_->teleportPlayer(pid, x, y, z); });
    }
  }

  switch (m.phase) {
    case ArenaPhase::Waiting: {
      bool allPlaced = true;
      bool anyPlaced = false;
      for (const auto& p : m.players) {
        if (p.left) continue;
        if (p.placed) anyPlaced = true;
        else allPlaced = false;
      }
      if (!(allPlaced && anyPlaced) && now < m.phaseEndMs) break;
      // Quem não chegou a tempo fica fora da partida.
      for (auto& p : m.players) {
        if (!p.placed && !p.left) {
          p.left = true;
          p.alive = false;
        }
      }
      if (teamGoneLocked(m, 1) || teamGoneLocked(m, 2)) {
        finishLocked(m, now, 0, ArenaEndReason::Aborted, actions);
        break;
      }
      startPrepLocked(m, now, actions);
      break;
    }
    case ArenaPhase::Prep:
      if (now >= m.phaseEndMs) {
        m.phase = ArenaPhase::Countdown;
        m.phaseEndMs = now + static_cast<int64_t>(m.rules.countdownSeconds) * 1000;
        m.dirty = true;
      }
      break;
    case ArenaPhase::Countdown:
      if (now >= m.phaseEndMs) startFightLocked(m, now);
      break;
    case ArenaPhase::Fight:
    case ArenaPhase::SuddenDeath: {
      ArenaRules::pruneMarks(m.marks, now, static_cast<int64_t>(m.rules.assistWindowSeconds) * 1000);
      if (m.rules.winMode == ArenaWinMode::Rounds) {
        const uint32_t aliveA = aliveCountLocked(m, 1);
        const uint32_t aliveB = aliveCountLocked(m, 2);
        if (aliveA == 0 || aliveB == 0) {
          endRoundLocked(m, now, aliveA == 0 && aliveB == 0 ? 0 : (aliveA == 0 ? 2 : 1));
          break;
        }
        if (now >= m.phaseEndMs) {
          float sumA = 0.f, sumB = 0.f;
          for (const auto& p : m.players) {
            if (!p.placed || p.left || !p.alive) continue;
            auto s = snaps.find(p.playerId);
            const float pct = s != snaps.end() ? s->second.hpPercent : 0.f;
            (p.team == 1 ? sumA : sumB) += pct;
          }
          endRoundLocked(m, now, ArenaRules::roundWinnerOnTimeout(sumA, sumB, m.rules.timeoutDraw));
        }
        break;
      }
      // Pontos: respawn de quem morreu.
      std::vector<uint32_t> revive;
      for (auto& p : m.players) {
        if (!p.placed || p.left || p.alive || p.respawnAtMs == 0 || now < p.respawnAtMs) continue;
        p.alive = true;
        p.respawnAtMs = 0;
        revive.push_back(p.playerId);
      }
      if (!revive.empty()) {
        resetPlayersLocked(m, revive, false, actions);
        // Proteção ao renascer: entra depois do reset (que expira todos os buffs).
        if (combat_ && m.rules.respawnProtectSeconds > 0) {
          const uint32_t ms = m.rules.respawnProtectSeconds * 1000;
          actions.push_back([this, revive, ms]() { combat_->enqueueArenaSpawnProtection(revive, ms); });
        }
        m.dirty = true;
      }
      if (m.phase == ArenaPhase::SuddenDeath) {
        const uint8_t lead = ArenaRules::higherScore(m.scoreA, m.scoreB);
        if (lead != 0) finishLocked(m, now, lead, ArenaEndReason::SuddenDeath, actions);
        else if (now >= m.phaseEndMs) finishLocked(m, now, 0, ArenaEndReason::Draw, actions);
        break;
      }
      if (const uint8_t w = ArenaRules::pointsReached(m.scoreA, m.scoreB, m.rules.scoreToWin)) {
        finishLocked(m, now, w, ArenaEndReason::Score, actions);
        break;
      }
      if (now >= m.phaseEndMs) {
        const uint8_t lead = ArenaRules::higherScore(m.scoreA, m.scoreB);
        if (lead != 0) {
          finishLocked(m, now, lead, ArenaEndReason::Timeout, actions);
        } else if (m.rules.tieSuddenDeath) {
          m.phase = ArenaPhase::SuddenDeath;
          m.phaseEndMs = now + static_cast<int64_t>(m.rules.suddenDeathSeconds) * 1000;
          m.dirty = true;
        } else {
          finishLocked(m, now, 0, ArenaEndReason::Draw, actions);
        }
      }
      break;
    }
    case ArenaPhase::RoundEnd: {
      if (now < m.phaseEndMs) break;
      if (const uint8_t w = ArenaRules::roundsMatchWinner(m.scoreA, m.scoreB, m.rules.roundsToWin)) {
        finishLocked(m, now, w, ArenaEndReason::Rounds, actions);
        break;
      }
      // Limite de segurança: empates seguidos não prendem a partida para sempre.
      if (m.round >= m.rules.roundsToWin * 2 + 3) {
        finishLocked(m, now, ArenaRules::higherScore(m.scoreA, m.scoreB),
                     ArenaRules::higherScore(m.scoreA, m.scoreB) == 0 ? ArenaEndReason::Draw : ArenaEndReason::Rounds,
                     actions);
        break;
      }
      ++m.round;
      for (auto& p : m.players) {
        if (p.placed && !p.left) p.alive = true;
      }
      resetPlayersLocked(m, presentIdsLocked(m), m.rules.resetCooldownsEachRound, actions);
      m.phase = ArenaPhase::Countdown;
      m.phaseEndMs = now + static_cast<int64_t>(m.rules.countdownSeconds) * 1000;
      m.dirty = true;
      break;
    }
    case ArenaPhase::Result: {
      if (now < m.phaseEndMs) break;
      m.closed = true;
      const uint32_t instanceId = m.instanceId;
      std::vector<uint32_t> back;
      std::vector<uint32_t> bots;
      for (const auto& p : m.players) {
        if (p.isBot) bots.push_back(p.playerId);
        else if (p.placed && !p.left) back.push_back(p.playerId);
      }
      // Etapa E2: espectadores também voltam ao canal de origem.
      for (const auto& sp : m.spectators) {
        if (sp.placed) back.push_back(sp.playerId);
      }
      actions.push_back([this, instanceId, back, bots]() {
        if (instances_) instances_->closeInstance(instanceId, std::string("A partida terminou."));
        if (returnHook_) {
          for (uint32_t pid : back) returnHook_(pid);
        }
        // Etapa D: bots saem da zone e voltam ao pool.
        if (releaseBots_ && !bots.empty()) releaseBots_(bots);
      });
      break;
    }
  }

  // Partida fechada: o 153 sairia depois do 135 Left (a ação de fechar roda antes) e o cliente
  // religava o estado da arena no mundo aberto (grupo do time, Mestre da Arena recusando).
  if (!m.closed && (m.dirty || now - m.lastBroadcastMs >= kBroadcastIntervalMs)) broadcastLocked(m, now, actions);
}

void ArenaService::tick() {
  // 1) Chegada: quem está no servidor (mundo aberto) entra na cópia no spawn do time.
  struct Pending {
    uint32_t matchId;
    uint32_t instanceId;
    uint32_t playerId;
    float x, y, z, yaw;
  };
  std::vector<Pending> pending;
  std::vector<Pending> pendingSpectators;
  std::vector<uint32_t> watched;
  {
    std::lock_guard<std::mutex> lock(mu_);
    if (matches_.empty()) return;
    const int64_t now0 = nowMs();
    for (auto& [id, m] : matches_) {
      for (const auto& p : m.players) {
        if (p.left) continue;
        if (!p.placed && m.phase == ArenaPhase::Waiting) {
          pending.push_back({id, m.instanceId, p.playerId, p.spawnX, p.spawnY, p.spawnZ, p.spawnYaw});
        } else if (p.placed) {
          watched.push_back(p.playerId);
        }
      }
      // Etapa E2: espectadores esperados (quem não chega em 2 min sai da espera) e os já sentados.
      for (auto it = m.spectators.begin(); it != m.spectators.end();) {
        if (!it->placed && now0 - it->expectedAtMs > kSpectatorArriveMs) {
          matchBySpectator_.erase(it->playerId);
          it = m.spectators.erase(it);
          continue;
        }
        if (it->placed) {
          watched.push_back(it->playerId);
        } else if (m.phase != ArenaPhase::Result && !m.stands.empty()) {
          const size_t i = static_cast<size_t>(std::distance(m.spectators.begin(), it)) % m.stands.size();
          pendingSpectators.push_back(
              {id, m.instanceId, it->playerId, m.stands[i].x, m.stands[i].y, m.standZ[i], m.standYaw[i]});
        }
        ++it;
      }
    }
  }
  struct Arrived {
    uint32_t matchId;
    uint32_t playerId;
    std::string name;
    uint8_t classId;
  };
  std::vector<Arrived> arrived;
  for (const auto& pd : pending) {
    if (!movement_ || !instances_ || !movement_->isPlayerConnected(pd.playerId)) continue;
    PlayerBrief b;
    if (!movement_->tryGetPlayerBrief(pd.playerId, b) || b.layer != 0) continue;
    if (instances_->placeInArenaCopy(pd.instanceId, pd.playerId, pd.x, pd.y, pd.z, pd.yaw)) {
      arrived.push_back({pd.matchId, pd.playerId, b.name, static_cast<uint8_t>(std::min<uint32_t>(b.classId, 255))});
    }
  }

  std::vector<std::pair<uint32_t, uint32_t>> seated;  // (partida, espectador)
  for (const auto& pd : pendingSpectators) {
    if (!movement_ || !instances_ || !movement_->isPlayerConnected(pd.playerId)) continue;
    PlayerBrief b;
    if (!movement_->tryGetPlayerBrief(pd.playerId, b) || b.layer != 0) continue;
    if (instances_->placeInArenaCopy(pd.instanceId, pd.playerId, pd.x, pd.y, pd.z, pd.yaw)) {
      seated.emplace_back(pd.matchId, pd.playerId);
      if (combat_) {
        combat_->enqueueDbWritePublic("UPDATE arena_tickets SET placed = 1 WHERE match_id = " +
                                      std::to_string(pd.matchId) + " AND player_id = " + std::to_string(pd.playerId));
      }
      Core::Logger::getInstance().info("[ArenaService] partida {}: espectador {} na arquibancada", pd.matchId,
                                       pd.playerId);
    }
  }

  // 2) Estado de fora do lock (posição, camada, % de HP) de quem já está na cópia.
  std::unordered_map<uint32_t, PlayerSnapshot> snaps;
  for (uint32_t pid : watched) {
    PlayerSnapshot s;
    PlayerBrief b;
    if (movement_ && movement_->tryGetPlayerBrief(pid, b)) {
      s.online = true;
      s.x = b.x;
      s.y = b.y;
      s.layer = b.layer;
    }
    if (combat_) {
      if (auto* loader = combat_->getCharacterStateLoader()) {
        Combat::CharacterState st;
        if (loader->tryGetCachedState(pid, st) && st.buffedStats.maxHealth > 0) {
          s.hpPercent = std::clamp(static_cast<float>(st.buffedStats.currentHealth) /
                                       static_cast<float>(st.buffedStats.maxHealth),
                                   0.f, 1.f);
        }
      }
    }
    snaps[pid] = s;
  }

  // 3) Fases (sob lock) e ações (fora).
  std::vector<Action> actions;
  {
    std::lock_guard<std::mutex> lock(mu_);
    for (const auto& a : arrived) {
      auto it = matches_.find(a.matchId);
      if (it == matches_.end()) continue;
      if (MatchPlayer* p = playerInLocked(it->second, a.playerId)) {
        p->placed = true;
        p->name = a.name;
        p->classId = a.classId;
        it->second.dirty = true;
      }
    }
    for (const auto& [mid, pid] : seated) {
      auto it = matches_.find(mid);
      if (it == matches_.end()) continue;
      for (auto& sp : it->second.spectators) {
        if (sp.playerId == pid) sp.placed = true;
      }
      it->second.dirty = true;
    }
    const int64_t now = nowMs();
    for (auto& [id, m] : matches_) advanceLocked(m, now, snaps, actions);
    for (auto it = matches_.begin(); it != matches_.end();) {
      if (it->second.closed) {
        for (const auto& p : it->second.players) {
          auto mb = matchByPlayer_.find(p.playerId);
          if (mb != matchByPlayer_.end() && mb->second == it->first) matchByPlayer_.erase(mb);
        }
        for (const auto& sp : it->second.spectators) {
          auto ms = matchBySpectator_.find(sp.playerId);
          if (ms != matchBySpectator_.end() && ms->second == it->first) matchBySpectator_.erase(ms);
        }
        it = matches_.erase(it);
      } else {
        ++it;
      }
    }
  }
  for (auto& a : actions) a();
}

// ---------------- Etapa E: aposta, bilheteria e espectadores ----------------

void ArenaService::setMatchEconomy(uint32_t matchId, uint64_t wagerPerPlayer, uint64_t ticketPrice, bool honorOnly) {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = matches_.find(matchId);
  if (it == matches_.end()) return;
  it->second.wagerPerPlayer = wagerPerPlayer;
  it->second.ticketPrice = ticketPrice;
  it->second.honorOnly = honorOnly && !it->second.isRanked;
  it->second.dirty = true;
}

bool ArenaService::expectSpectator(uint32_t matchId, uint32_t playerId) {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = matches_.find(matchId);
  if (it == matches_.end() || it->second.closed || it->second.phase == ArenaPhase::Result) return false;
  if (matchByPlayer_.count(playerId) > 0) return false;  // quem luta não assiste
  auto cur = matchBySpectator_.find(playerId);
  if (cur != matchBySpectator_.end()) return cur->second == matchId;
  Spectator sp;
  sp.playerId = playerId;
  sp.expectedAtMs = nowMs();
  it->second.spectators.push_back(sp);
  matchBySpectator_[playerId] = matchId;
  return true;
}

void ArenaService::setTicketPot(uint32_t matchId, uint64_t pot) {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = matches_.find(matchId);
  if (it == matches_.end() || it->second.ticketPot == pot) return;
  // Depois do resultado a parte de cada um já foi mostrada no 154: não muda mais.
  if (it->second.phase == ArenaPhase::Result) return;
  it->second.ticketPot = pot;
  it->second.dirty = true;
}

bool ArenaService::isSpectator(uint32_t playerId) const {
  std::lock_guard<std::mutex> lock(mu_);
  return matchBySpectator_.count(playerId) > 0;
}

bool ArenaService::leaveSpectator(uint32_t playerId) {
  {
    std::lock_guard<std::mutex> lock(mu_);
    auto sp = matchBySpectator_.find(playerId);
    if (sp == matchBySpectator_.end()) return false;
    auto it = matches_.find(sp->second);
    if (it != matches_.end()) {
      auto& v = it->second.spectators;
      v.erase(std::remove_if(v.begin(), v.end(), [playerId](const Spectator& s) { return s.playerId == playerId; }),
              v.end());
      it->second.dirty = true;
    }
    matchBySpectator_.erase(sp);
  }
  Core::Logger::getInstance().info("[ArenaService] espectador {} saiu da arquibancada", playerId);
  if (returnHook_) returnHook_(playerId);
  return true;
}

void ArenaService::sendHome(uint32_t playerId) {
  if (isInMatch(playerId) || isSpectator(playerId)) return;
  if (returnHook_) returnHook_(playerId);
}

// ---------------- Admin ----------------

nlohmann::json ArenaService::listJson() const {
  std::lock_guard<std::mutex> lock(mu_);
  nlohmann::json out = nlohmann::json::array();
  const int64_t now = nowMs();
  for (const auto& [id, m] : matches_) {
    nlohmann::json j;
    j["match_id"] = id;
    j["mode"] = m.mode;
    j["win_mode"] = m.rules.winMode == ArenaWinMode::Points ? "points" : "rounds";
    j["template_id"] = m.templateId;
    j["instance_id"] = m.instanceId;
    j["phase"] = static_cast<int>(m.phase);
    j["phase_seconds_left"] = std::max<int64_t>(0, (m.phaseEndMs - now) / 1000);
    j["round"] = m.round;
    j["score_a"] = m.scoreA;
    j["score_b"] = m.scoreB;
    j["is_test"] = m.isTest;
    j["wager_per_player"] = m.wagerPerPlayer;
    j["ticket_price"] = m.ticketPrice;
    j["ticket_pot"] = m.ticketPot;
    j["spectators"] = m.spectators.size();
    j["age_seconds"] = (now - m.createdMs) / 1000;
    nlohmann::json players = nlohmann::json::array();
    for (const auto& p : m.players) {
      players.push_back({{"player_id", p.playerId},
                         {"name", p.name},
                         {"team", p.team},
                         {"placed", p.placed},
                         {"alive", p.alive},
                         {"left", p.left},
                         {"kills", p.kills},
                         {"deaths", p.deaths},
                         {"assists", p.assists}});
    }
    j["players"] = players;
    out.push_back(std::move(j));
  }
  return out;
}

bool ArenaService::endMatch(uint32_t matchId, const std::string& reason) {
  std::vector<Action> actions;
  {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = matches_.find(matchId);
    if (it == matches_.end()) return false;
    Match& m = it->second;
    if (m.phase == ArenaPhase::Result) {
      m.phaseEndMs = nowMs();  // já no resultado: fecha no próximo tick
      return true;
    }
    finishLocked(m, nowMs(), 0, ArenaEndReason::Aborted, actions);
    broadcastLocked(m, nowMs(), actions);
    Core::Logger::getInstance().info("[ArenaService] partida {} encerrada pelo administrador ({})", matchId,
                                     reason.empty() ? "sem motivo" : reason);
  }
  for (auto& a : actions) a();
  return true;
}

void ArenaService::abortAllOnShutdown() {
  std::lock_guard<std::mutex> lock(mu_);
  if (matches_.empty() || !combat_) return;
  for (const auto& [id, m] : matches_) {
    if (m.phase == ArenaPhase::Result) continue;  // já gravada como encerrada
    combat_->enqueueDbWritePublic("UPDATE arena_matches SET status = 'aborted', end_reason = " +
                                  std::to_string(static_cast<int>(ArenaEndReason::Aborted)) +
                                  ", ended_at = NOW() WHERE match_id = " + std::to_string(id));
  }
  Core::Logger::getInstance().info("[ArenaService] {} partida(s) abortada(s) no desligamento", matches_.size());
}

}  // namespace Zone
}  // namespace Umbra
