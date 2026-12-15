#pragma once
// ArenaRules.hpp — regras puras da arena (etapas B e C; testadas em tests/test_arena_rules.cpp).
// Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §3/§4. Sem estado, sem I/O: ArenaService e ArenaQueueService
// chamam estas funções.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace Umbra {
namespace Zone {

/** arena_settings.win_mode. */
enum class ArenaWinMode : uint8_t { Rounds = 0, Points = 1 };

/** Fase da partida (opcode 153). */
enum class ArenaPhase : uint8_t {
  Waiting = 0,      // esperando os jogadores chegarem
  Prep = 1,         // preparação: buffs liberados, dano bloqueado, preso ao spawn
  Countdown = 2,    // contagem antes da luta (mesmas travas da preparação)
  Fight = 3,
  RoundEnd = 4,     // Rodadas: pausa entre o fim de uma rodada e a próxima contagem
  SuddenDeath = 5,  // Pontos: placar empatado no fim do tempo, primeiro ponto vence
  Result = 6,       // tela de resultado (154 já enviado)
};

/** Motivo do fim (154 e arena_matches.end_reason). */
enum class ArenaEndReason : uint8_t {
  None = 0,
  Rounds = 1,       // fez as rodadas necessárias
  Score = 2,        // chegou ao placar
  Timeout = 3,      // tempo da partida esgotado (maior placar)
  Forfeit = 4,      // o outro time inteiro saiu ou caiu
  Draw = 5,         // empate
  Aborted = 6,      // cancelada (ninguém chegou, servidor fechou, administrador)
  SuddenDeath = 7,  // ponto na morte súbita
};

/** Estado de cada jogador no roster do 153. */
enum class ArenaPlayerState : uint8_t { Dead = 0, Alive = 1, Left = 2 };

/** Relação entre dois jogadores para o combate. */
enum class ArenaRelation : uint8_t {
  None = 0,     // nenhum dos dois em partida: valem as regras de fora (duelo / PvP do mundo)
  Ally = 1,     // mesmo time, mesma partida
  Enemy = 2,    // times diferentes, luta valendo
  Blocked = 3,  // outra partida, um fora de partida, preparação/contagem (inimigo) ou alguém morto/fora
};

/** Uma linha de arena_settings, com limites aplicados por clampArenaModeSettings. */
struct ArenaModeSettings {
  uint8_t mode = 1;
  bool enabled = true;
  ArenaWinMode winMode = ArenaWinMode::Rounds;
  uint32_t minLevel = 20;
  uint32_t waitPlayersSeconds = 60;
  uint32_t prepSeconds = 15;
  uint32_t countdownSeconds = 5;
  uint32_t roundsToWin = 2;
  uint32_t roundTimeSeconds = 120;
  uint32_t roundEndSeconds = 4;
  bool timeoutDraw = false;  // timeout_rule = draw (false = hp_percent)
  bool resetCooldownsEachRound = true;
  uint32_t matchTimeSeconds = 600;
  uint32_t pointsPerKill = 1;
  uint32_t pointsPerAssist = 0;
  uint32_t scoreToWin = 10;
  uint32_t respawnSeconds = 5;
  /** Pontos: invulnerável por X s ao renascer (0 = desligado); atacar encerra antes. */
  uint32_t respawnProtectSeconds = 3;
  bool tieSuddenDeath = true;  // tie_rule = sudden_death (false = draw)
  uint32_t suddenDeathSeconds = 60;
  uint32_t assistWindowSeconds = 10;
  uint32_t resultScreenSeconds = 10;
  // ---- Fila, rating e honra (etapa C; create_arena_queue.sql) ----
  bool queueEnabled = true;
  uint32_t readyCheckSeconds = 20;
  uint32_t declinePenaltySeconds = 120;
  uint32_t ratingInitial = 1500;
  uint32_t kFactor = 32;
  uint32_t ratingWindow = 100;
  uint32_t ratingWindowGrowth = 50;
  uint32_t ratingWindowGrowthSeconds = 30;
  uint32_t honorWin = 20;
  uint32_t honorLoss = 5;
  uint32_t honorPerKill = 2;
  uint32_t honorDailyCap = 500;  // 0 = sem teto
  // ---- Bots (etapa D; create_arena_bots.sql) ----
  bool botsEnabled = true;
  uint32_t botsFillAfterSeconds = 60;  // 0 = a fila nunca completa com bots
  bool ratingWithBots = false;
  bool showBotTag = true;
  bool trainingEnabled = true;
  // ---- Salas personalizadas (create_arena_rooms.sql) ----
  bool roomsEnabled = true;
  uint32_t roomMaxMinutes = 30;  // tempo máximo que o dono escolhe (rodada ou partida)
  uint32_t roomMaxScore = 50;    // pontos máximos para vencer (Pontos)
  // ---- Aposta (etapa E1; add_arena_wagers.sql) ----
  bool wagerEnabled = false;
  uint32_t wagerMinLevel = 30;
  uint64_t wagerMin = 1000;
  uint64_t wagerMax = 1000000000ull;
  uint32_t wagerTaxPct = 5;
  uint32_t wagerHonorMultPct = 100;  // honra da partida com aposta (% da normal)
  bool wagerAllowBots = false;       // bot não paga nem recebe
  bool wagerBlockSameIp = true;      // anticonluio (0 só para teste local)
  // ---- Bilheteria e espectadores (etapa E2; add_arena_spectators.sql) ----
  uint64_t ticketMin = 100;
  uint64_t ticketMax = 10000000ull;  // 0 = bilheteria desligada no modo
  uint32_t ticketTaxPct = 10;
  uint32_t spectatorMax = 20;
  // ---- Espectador em partida normal (fase F1; add_arena_spectate_maps.sql) ----
  bool spectateOpen = true;      // partidas da fila e do treino aceitam espectadores
  uint64_t spectateTicket = 0;   // ingresso dessas partidas (0 = grátis)
};

/** Escolhas do dono da sala (151 ação 8). target = rodadas (Rounds) ou pontos (Points). */
struct ArenaRoomRules {
  ArenaWinMode winMode = ArenaWinMode::Rounds;
  uint32_t target = 2;
  uint32_t timeSeconds = 120;
};

namespace ArenaRules {

inline bool isValidMode(uint32_t mode) { return mode == 1 || mode == 3 || mode == 5; }

/** Padrões por modo (iguais ao seed de create_arena.sql). */
inline ArenaModeSettings defaultsFor(uint8_t mode) {
  ArenaModeSettings s;
  s.mode = isValidMode(mode) ? mode : 1;
  if (s.mode == 1) s.scoreToWin = 5;
  if (s.mode == 3) s.scoreToWin = 15;
  if (s.mode == 5) {
    s.winMode = ArenaWinMode::Points;
    s.scoreToWin = 30;
  }
  return s;
}

/** Teto absoluto de aposta e ingresso (10 x 10 jogadores x teto ainda cabe em int64 com folga). */
constexpr uint64_t kWagerHardMax = 100000000000ull;  // 100 bi

/** Valores do Manager fora da faixa voltam a um limite seguro. */
inline void clampSettings(ArenaModeSettings& s) {
  s.botsFillAfterSeconds = std::min<uint32_t>(s.botsFillAfterSeconds, 3600);
  s.minLevel = std::clamp<uint32_t>(s.minLevel, 1, 1000);
  s.waitPlayersSeconds = std::clamp<uint32_t>(s.waitPlayersSeconds, 10, 600);
  s.prepSeconds = std::min<uint32_t>(s.prepSeconds, 120);
  s.countdownSeconds = std::min<uint32_t>(s.countdownSeconds, 30);
  s.roundsToWin = std::clamp<uint32_t>(s.roundsToWin, 1, 10);
  s.roundTimeSeconds = std::clamp<uint32_t>(s.roundTimeSeconds, 15, 1800);
  s.roundEndSeconds = std::clamp<uint32_t>(s.roundEndSeconds, 1, 30);
  s.matchTimeSeconds = std::clamp<uint32_t>(s.matchTimeSeconds, 30, 7200);
  s.pointsPerKill = std::min<uint32_t>(s.pointsPerKill, 100);
  s.pointsPerAssist = std::min<uint32_t>(s.pointsPerAssist, 100);
  if (s.pointsPerKill == 0 && s.pointsPerAssist == 0) s.pointsPerKill = 1;
  s.scoreToWin = std::clamp<uint32_t>(s.scoreToWin, 1, 10000);
  s.respawnSeconds = std::clamp<uint32_t>(s.respawnSeconds, 1, 120);
  s.respawnProtectSeconds = std::min<uint32_t>(s.respawnProtectSeconds, 30);
  s.suddenDeathSeconds = std::clamp<uint32_t>(s.suddenDeathSeconds, 10, 600);
  s.assistWindowSeconds = std::clamp<uint32_t>(s.assistWindowSeconds, 1, 60);
  s.resultScreenSeconds = std::clamp<uint32_t>(s.resultScreenSeconds, 3, 120);
  s.readyCheckSeconds = std::clamp<uint32_t>(s.readyCheckSeconds, 5, 120);
  s.declinePenaltySeconds = std::min<uint32_t>(s.declinePenaltySeconds, 3600);
  s.ratingInitial = std::min<uint32_t>(s.ratingInitial, 5000);
  s.kFactor = std::clamp<uint32_t>(s.kFactor, 1, 200);
  s.ratingWindow = std::min<uint32_t>(s.ratingWindow, 5000);
  s.ratingWindowGrowth = std::min<uint32_t>(s.ratingWindowGrowth, 1000);
  s.ratingWindowGrowthSeconds = std::clamp<uint32_t>(s.ratingWindowGrowthSeconds, 5, 600);
  s.honorWin = std::min<uint32_t>(s.honorWin, 10000);
  s.honorLoss = std::min<uint32_t>(s.honorLoss, 10000);
  s.honorPerKill = std::min<uint32_t>(s.honorPerKill, 10000);
  s.honorDailyCap = std::min<uint32_t>(s.honorDailyCap, 1000000);
  s.roomMaxMinutes = std::clamp<uint32_t>(s.roomMaxMinutes, 1, 120);
  s.roomMaxScore = std::clamp<uint32_t>(s.roomMaxScore, 1, 1000);
  s.wagerMinLevel = std::clamp<uint32_t>(s.wagerMinLevel, 1, 1000);
  s.wagerMax = std::min<uint64_t>(s.wagerMax, kWagerHardMax);
  s.wagerMin = std::clamp<uint64_t>(s.wagerMin, 1, std::max<uint64_t>(s.wagerMax, 1));
  if (s.wagerMax < s.wagerMin) s.wagerMax = s.wagerMin;
  s.wagerTaxPct = std::min<uint32_t>(s.wagerTaxPct, 50);
  s.wagerHonorMultPct = std::min<uint32_t>(s.wagerHonorMultPct, 1000);
  s.ticketMax = std::min<uint64_t>(s.ticketMax, kWagerHardMax);
  s.ticketMin = std::clamp<uint64_t>(s.ticketMin, 1, std::max<uint64_t>(s.ticketMax, 1));
  s.ticketTaxPct = std::min<uint32_t>(s.ticketTaxPct, 50);
  s.spectatorMax = std::min<uint32_t>(s.spectatorMax, 100);
  // Bilheteria desligada no modo (ticket_max 0) = partidas normais só de graça.
  s.spectateTicket = s.ticketMax == 0 ? 0 : std::min<uint64_t>(s.spectateTicket, s.ticketMax);
}

/** Limita as escolhas da sala aos limites do modo (rodadas 1-10, tempo 30 s até room_max_minutes). */
inline ArenaRoomRules clampRoomRules(ArenaRoomRules r, const ArenaModeSettings& s) {
  const uint32_t maxTime = s.roomMaxMinutes * 60;
  if (r.winMode == ArenaWinMode::Rounds) {
    r.target = std::clamp<uint32_t>(r.target, 1, 10);
  } else {
    r.target = std::clamp<uint32_t>(r.target, 1, s.roomMaxScore);
  }
  r.timeSeconds = std::clamp<uint32_t>(r.timeSeconds, std::min<uint32_t>(30, maxTime), maxTime);
  return r;
}

/** Regras da partida da sala: as do modo com o tipo, a meta e o tempo escolhidos pelo dono. */
inline ArenaModeSettings applyRoomRules(ArenaModeSettings s, const ArenaRoomRules& room) {
  const ArenaRoomRules r = clampRoomRules(room, s);
  s.winMode = r.winMode;
  if (r.winMode == ArenaWinMode::Rounds) {
    s.roundsToWin = r.target;
    s.roundTimeSeconds = r.timeSeconds;
  } else {
    s.scoreToWin = r.target;
    s.matchTimeSeconds = r.timeSeconds;
  }
  s.ratingWithBots = false;
  clampSettings(s);
  return s;
}

/** Pode afetar? hostile = dano/debuff; false = cura/buff. Só vale com relação != None. */
inline bool canAffect(ArenaRelation rel, bool hostile) {
  switch (rel) {
    case ArenaRelation::Ally:
      return !hostile;
    case ArenaRelation::Enemy:
      return hostile;
    case ArenaRelation::Blocked:
      return false;
    case ArenaRelation::None:
    default:
      return true;
  }
}

/** Fases em que inimigos podem se ferir (preparação e contagem bloqueiam). */
inline bool isCombatPhase(ArenaPhase p) { return p == ArenaPhase::Fight || p == ArenaPhase::SuddenDeath; }

/** Fases em que o jogador fica preso ao raio do spawn. */
inline bool isLeashPhase(ArenaPhase p) { return p == ArenaPhase::Prep || p == ArenaPhase::Countdown; }

/**
 * Relação entre dois jogadores (os dois já resolvidos pelo serviço):
 * matchA/matchB = id da partida de cada um (0 = fora), teamA/teamB, aliveA/aliveB (vivo e não saiu).
 */
inline ArenaRelation relationOf(uint32_t matchA, uint8_t teamA, bool aliveA, uint32_t matchB, uint8_t teamB,
                                bool aliveB, ArenaPhase phase) {
  if (matchA == 0 && matchB == 0) return ArenaRelation::None;
  if (matchA != matchB || !aliveA || !aliveB) return ArenaRelation::Blocked;
  if (teamA == teamB) return ArenaRelation::Ally;
  return isCombatPhase(phase) ? ArenaRelation::Enemy : ArenaRelation::Blocked;
}

/**
 * Rodadas, tempo esgotado: vence quem tem mais % de HP somado (cada vivo conta o próprio %, de 0 a 1).
 * Retorna 0 (empate), 1 (A) ou 2 (B). timeoutDraw = a regra é sempre empate.
 */
inline uint8_t roundWinnerOnTimeout(float hpPercentSumA, float hpPercentSumB, bool timeoutDraw) {
  if (timeoutDraw) return 0;
  constexpr float kEps = 0.001f;
  if (hpPercentSumA > hpPercentSumB + kEps) return 1;
  if (hpPercentSumB > hpPercentSumA + kEps) return 2;
  return 0;
}

/** Rodadas: alguém já fez as rodadas necessárias? 0 = não, 1 = A, 2 = B. */
inline uint8_t roundsMatchWinner(uint32_t roundsA, uint32_t roundsB, uint32_t roundsToWin) {
  if (roundsA >= roundsToWin && roundsA > roundsB) return 1;
  if (roundsB >= roundsToWin && roundsB > roundsA) return 2;
  return 0;
}

/** Pontos: alguém chegou ao placar? 0 = não, 1 = A, 2 = B (os dois juntos: o maior; igual = 0). */
inline uint8_t pointsReached(uint32_t scoreA, uint32_t scoreB, uint32_t scoreToWin) {
  const bool a = scoreA >= scoreToWin;
  const bool b = scoreB >= scoreToWin;
  if (a && (!b || scoreA > scoreB)) return 1;
  if (b && (!a || scoreB > scoreA)) return 2;
  return 0;
}

/** Maior placar (0 = empate). */
inline uint8_t higherScore(uint32_t scoreA, uint32_t scoreB) {
  if (scoreA > scoreB) return 1;
  if (scoreB > scoreA) return 2;
  return 0;
}

/** Dano de um jogador em outro, para kill e assistência. */
struct DamageMark {
  uint32_t sourceId = 0;
  uint32_t targetId = 0;
  int64_t atMs = 0;
};

/**
 * Quem leva o kill: o autor do golpe se for inimigo da vítima; senão (DOT próprio, NPC, aliado)
 * o último inimigo que feriu a vítima dentro da janela. 0 = ninguém.
 * isEnemyOfVictim(id) diz se o id é do time inimigo da vítima.
 */
template <typename IsEnemyFn>
uint32_t resolveKiller(const std::vector<DamageMark>& marks, uint32_t victimId, uint32_t hitSourceId, int64_t nowMs,
                       int64_t windowMs, IsEnemyFn isEnemyOfVictim) {
  if (hitSourceId != 0 && hitSourceId != victimId && isEnemyOfVictim(hitSourceId)) return hitSourceId;
  uint32_t best = 0;
  int64_t bestAt = -1;
  for (const auto& m : marks) {
    if (m.targetId != victimId || m.sourceId == victimId || nowMs - m.atMs > windowMs) continue;
    if (!isEnemyOfVictim(m.sourceId)) continue;
    if (m.atMs > bestAt) {
      bestAt = m.atMs;
      best = m.sourceId;
    }
  }
  return best;
}

/** Assistências: inimigos da vítima (exceto o killer) que a feriram dentro da janela, sem repetir. */
template <typename IsEnemyFn>
std::vector<uint32_t> resolveAssists(const std::vector<DamageMark>& marks, uint32_t victimId, uint32_t killerId,
                                     int64_t nowMs, int64_t windowMs, IsEnemyFn isEnemyOfVictim) {
  std::vector<uint32_t> out;
  for (const auto& m : marks) {
    if (m.targetId != victimId || m.sourceId == victimId || m.sourceId == killerId) continue;
    if (nowMs - m.atMs > windowMs || !isEnemyOfVictim(m.sourceId)) continue;
    if (std::find(out.begin(), out.end(), m.sourceId) == out.end()) out.push_back(m.sourceId);
  }
  return out;
}

/** Remove marcas mais velhas que a janela (o serviço chama no tick). */
inline void pruneMarks(std::vector<DamageMark>& marks, int64_t nowMs, int64_t windowMs) {
  marks.erase(std::remove_if(marks.begin(), marks.end(),
                             [&](const DamageMark& m) { return nowMs - m.atMs > windowMs; }),
              marks.end());
}

/** Ponto de spawn da vaga `slot` (os jogadores dividem os pontos quando há menos pontos que vagas). */
inline size_t spawnIndexFor(size_t slot, size_t pointCount) { return pointCount == 0 ? 0 : slot % pointCount; }

/** Fora do raio do spawn (preparação/contagem)? Só no plano XY. */
inline bool outsideLeash(float spawnX, float spawnY, float px, float py, float radius) {
  const float dx = px - spawnX;
  const float dy = py - spawnY;
  return dx * dx + dy * dy > radius * radius;
}

// ---------------- Fila e rating (etapa C) ----------------

/** Teto da janela de rating (a janela não cresce além disso). */
constexpr uint32_t kRatingWindowMax = 5000;

/** Diferença de rating aceita depois de waitedMs na fila: abre `growth` a cada `growthSeconds`. */
inline uint32_t ratingWindowFor(const ArenaModeSettings& s, int64_t waitedMs) {
  const int64_t stepMs = static_cast<int64_t>(std::max<uint32_t>(s.ratingWindowGrowthSeconds, 1)) * 1000;
  const int64_t steps = waitedMs > 0 ? waitedMs / stepMs : 0;
  const int64_t w = static_cast<int64_t>(s.ratingWindow) + steps * static_cast<int64_t>(s.ratingWindowGrowth);
  return static_cast<uint32_t>(std::min<int64_t>(w, kRatingWindowMax));
}

/**
 * Elo: variação do lado A. scoreA = 1 vitória, 0.5 empate, 0 derrota. O lado B recebe o negativo
 * (com médias de time, o mesmo delta vale para cada jogador do time).
 */
inline int32_t eloDelta(double ratingA, double ratingB, double scoreA, uint32_t kFactor) {
  const double expected = 1.0 / (1.0 + std::pow(10.0, (ratingB - ratingA) / 400.0));
  return static_cast<int32_t>(std::lround(static_cast<double>(kFactor) * (scoreA - expected)));
}

/** Rating nunca fica negativo. */
inline int32_t applyRatingDelta(int32_t rating, int32_t delta) { return std::max<int32_t>(0, rating + delta); }

/** Começo de temporada: aproxima o rating anterior do inicial (percent = quanto do desvio fica). */
inline int32_t softReset(int32_t previous, int32_t initial, uint32_t percent) {
  const int32_t pct = static_cast<int32_t>(std::min<uint32_t>(percent, 100));
  return initial + (previous - initial) * pct / 100;
}

/**
 * Honra da partida: vitória ou derrota/empate + abates, limitada ao que resta do teto diário
 * (alreadyToday = honra da arena já ganha hoje). Partida cancelada não dá honra (o chamador não chama).
 */
inline uint32_t honorFor(bool won, uint32_t kills, uint32_t alreadyToday, const ArenaModeSettings& s) {
  const uint64_t raw = static_cast<uint64_t>(won ? s.honorWin : s.honorLoss) +
                       static_cast<uint64_t>(kills) * static_cast<uint64_t>(s.honorPerKill);
  uint64_t capped = std::min<uint64_t>(raw, 1000000);
  if (s.honorDailyCap > 0) {
    const uint64_t left = alreadyToday >= s.honorDailyCap ? 0 : s.honorDailyCap - alreadyToday;
    capped = std::min<uint64_t>(capped, left);
  }
  return static_cast<uint32_t>(capped);
}

/** Uma entrada da fila (solo ou grupo), já com o rating médio dos membros. */
struct QueueGroup {
  uint64_t queueId = 0;
  uint8_t size = 1;
  int32_t rating = 1500;
  int64_t waitedMs = 0;
  /** Treino: grupo de bots pedido (0 normal, 1 elite). Fila normal: sempre 0. */
  uint8_t botGroup = 0;
};

/** Times formados: índices em `groups` (a entrada inteira vai para o mesmo time). */
struct TeamSplit {
  std::vector<size_t> teamA;
  std::vector<size_t> teamB;
};

/** Máximo de entradas olhadas por âncora (3^N combinações na busca). */
constexpr size_t kMatchCandidatesMax = 10;
/** Máximo de âncoras por modo e rodada do matchmaker. */
constexpr size_t kMatchAnchorsMax = 20;

namespace detail {
struct SplitSearch {
  const std::vector<QueueGroup>* groups = nullptr;
  std::vector<size_t> cand;
  uint8_t mode = 1;
  std::vector<size_t> curA, curB;
  uint32_t sizeA = 0, sizeB = 0;
  int64_t sumA = 0, sumB = 0;  // rating * tamanho
  bool found = false;
  int64_t bestDiff = 0;
  TeamSplit best;

  void run(size_t i) {
    if (sizeA == mode && sizeB == mode) {
      // |médiaA - médiaB| * mode (mesmo denominador nos dois times).
      const int64_t diff = sumA > sumB ? sumA - sumB : sumB - sumA;
      if (!found || diff < bestDiff) {
        found = true;
        bestDiff = diff;
        best.teamA = curA;
        best.teamB = curB;
      }
      return;
    }
    if (i >= cand.size()) return;
    const QueueGroup& g = (*groups)[cand[i]];
    if (sizeA + g.size <= mode) {
      curA.push_back(cand[i]);
      sizeA += g.size;
      sumA += static_cast<int64_t>(g.rating) * g.size;
      run(i + 1);
      curA.pop_back();
      sizeA -= g.size;
      sumA -= static_cast<int64_t>(g.rating) * g.size;
    }
    if (sizeB + g.size <= mode) {
      curB.push_back(cand[i]);
      sizeB += g.size;
      sumB += static_cast<int64_t>(g.rating) * g.size;
      run(i + 1);
      curB.pop_back();
      sizeB -= g.size;
      sumB -= static_cast<int64_t>(g.rating) * g.size;
    }
    run(i + 1);  // fica de fora desta partida
  }
};
}  // namespace detail

/**
 * Forma uma partida do modo com as entradas da fila (ordem = mais antiga primeiro). Âncora = a mais
 * antiga que consegue partida; candidatos = entradas dentro da janela de rating da âncora (que abre com
 * o tempo dela). Entre as combinações que fecham mode x mode, escolhe a de médias mais próximas.
 * A âncora vai sempre para o time A. false = ninguém fecha partida agora.
 */
inline bool formMatch(const std::vector<QueueGroup>& groups, uint8_t mode, const ArenaModeSettings& s,
                      TeamSplit& out) {
  if (!isValidMode(mode)) return false;
  const size_t anchors = std::min(groups.size(), kMatchAnchorsMax);
  for (size_t a = 0; a < anchors; ++a) {
    const QueueGroup& anchor = groups[a];
    if (anchor.size == 0 || anchor.size > mode) continue;
    const int64_t window = ratingWindowFor(s, anchor.waitedMs);
    detail::SplitSearch search;
    search.groups = &groups;
    search.mode = mode;
    for (size_t i = 0; i < groups.size() && search.cand.size() < kMatchCandidatesMax; ++i) {
      if (i == a) continue;
      const QueueGroup& g = groups[i];
      if (g.size == 0 || g.size > mode) continue;
      const int64_t diff = static_cast<int64_t>(g.rating) - anchor.rating;
      if ((diff < 0 ? -diff : diff) > window) continue;
      search.cand.push_back(i);
    }
    search.curA.push_back(a);
    search.sizeA = anchor.size;
    search.sumA = static_cast<int64_t>(anchor.rating) * anchor.size;
    search.run(0);
    if (search.found) {
      out = search.best;
      return true;
    }
  }
  return false;
}

// ---------------- Etapa D4: bots na fila e treino ----------------

/** Partida contra bots: entradas humanas no time A (índices em `groups`), o resto das vagas com bots. */
struct BotFillPlan {
  std::vector<size_t> humansA;
  uint8_t humanCount = 0;
  uint8_t botsA = 0;
  uint8_t botsB = 0;
};

/** Máximo de partidas com bot que o matchmaker abre por modo e rodada. */
constexpr size_t kBotFillPerRoundMax = 5;

/**
 * Completa a fila com bots (bots_fill_after_seconds). `groups` em ordem de chegada (a mais antiga
 * primeiro). A entrada mais antiga que esperou >= fillAfterMs é a âncora do time A; as outras entradas
 * que ainda cabem no time A entram junto (por ordem de chegada). Time B só de bots: humanos não
 * enfrentam humanos fora da janela de rating. fillAfterMs <= 0 = nunca completa.
 */
inline bool planBotFill(const std::vector<QueueGroup>& groups, uint8_t mode, int64_t fillAfterMs,
                        BotFillPlan& out) {
  out = BotFillPlan{};
  if (!isValidMode(mode) || fillAfterMs <= 0) return false;
  size_t anchor = groups.size();
  for (size_t i = 0; i < groups.size(); ++i) {
    const QueueGroup& g = groups[i];
    if (g.size == 0 || g.size > mode) continue;
    if (g.waitedMs >= fillAfterMs) {
      anchor = i;
      break;
    }
  }
  if (anchor == groups.size()) return false;
  out.humansA.push_back(anchor);
  uint32_t size = groups[anchor].size;
  for (size_t i = 0; i < groups.size() && size < mode; ++i) {
    if (i == anchor) continue;
    const QueueGroup& g = groups[i];
    if (g.size == 0 || size + g.size > mode) continue;
    out.humansA.push_back(i);
    size += g.size;
  }
  out.humanCount = static_cast<uint8_t>(size);
  out.botsA = static_cast<uint8_t>(mode - size);
  out.botsB = mode;
  return true;
}

/** Treino (151 ação 7): a entrada inteira no time A, completa com bots; time B só de bots. */
inline bool planTraining(uint8_t mode, uint8_t groupSize, BotFillPlan& out) {
  out = BotFillPlan{};
  if (!isValidMode(mode) || groupSize == 0 || groupSize > mode) return false;
  out.humansA.push_back(0);
  out.humanCount = groupSize;
  out.botsA = static_cast<uint8_t>(mode - groupSize);
  out.botsB = mode;
  return true;
}

/** Rating de referência dos bots: média dos humanos ponderada pelo tamanho da entrada. */
inline int32_t botReferenceRating(const std::vector<QueueGroup>& groups, const std::vector<size_t>& idx,
                                  int32_t fallback) {
  int64_t sum = 0;
  int64_t count = 0;
  for (size_t i : idx) {
    if (i >= groups.size()) continue;
    sum += static_cast<int64_t>(groups[i].rating) * groups[i].size;
    count += groups[i].size;
  }
  return count > 0 ? static_cast<int32_t>(sum / count) : fallback;
}

// ---------------- Etapa E1: aposta ----------------

/** Segundos para o desafiado responder ao desafio direto. */
constexpr uint32_t kChallengeSeconds = 30;
/** Aposta "alta": acima de N x o mínimo o cliente pede confirmação. */
constexpr uint64_t kWagerHighMultiplier = 10;

/** Taxa (pct %) de um valor, sem estourar: arredonda para baixo. */
inline uint64_t taxOf(uint64_t amount, uint32_t pct) {
  const uint64_t p = std::min<uint32_t>(pct, 100);
  return amount / 100 * p + (amount % 100) * p / 100;
}

/** "" = valor de aposta aceito no modo; senão o motivo. 0 é sempre aceito (amistoso / sem aposta). */
inline std::string wagerRefusal(uint64_t amount, const ArenaModeSettings& s) {
  if (amount == 0) return "";
  if (!s.wagerEnabled) return "Aposta fechada neste modo.";
  if (amount < s.wagerMin) return "Aposta mínima: " + std::to_string(s.wagerMin) + " de ouro.";
  if (amount > s.wagerMax) return "Aposta máxima: " + std::to_string(s.wagerMax) + " de ouro.";
  return "";
}

/** O cliente pede confirmação acima de 10x o mínimo (mesma conta nos dois lados). */
inline bool isHighWager(uint64_t amount, const ArenaModeSettings& s) {
  return amount > 0 && amount > s.wagerMin * kWagerHighMultiplier;
}

/**
 * Divisão de um pote (aposta ou bilheteria). pot = soma paga; winners = quem recebe.
 * Cada um recebe (pot - taxa) / winners; o resto da divisão fica com a casa (vai para a taxa).
 * winners = 0: ninguém recebe (o chamador devolve tudo).
 */
struct PotSplit {
  uint64_t pot = 0;
  uint64_t tax = 0;  // taxa + resto da divisão
  uint64_t perWinner = 0;
};

inline PotSplit splitPot(uint64_t pot, uint32_t winners, uint32_t taxPct) {
  PotSplit out;
  out.pot = pot;
  if (winners == 0 || pot == 0) return out;
  const uint64_t tax = taxOf(pot, taxPct);
  const uint64_t net = pot - tax;
  out.perWinner = net / winners;
  out.tax = pot - out.perWinner * winners;
  return out;
}

/** Pote da aposta: cada humano que pagou põe `perPlayer` (bots não pagam). Satura no teto. */
inline uint64_t wagerPot(uint64_t perPlayer, uint32_t payers) {
  if (payers == 0 || perPlayer == 0) return 0;
  if (perPlayer > UINT64_MAX / payers) return UINT64_MAX;
  return perPlayer * payers;
}

/**
 * Ouro líquido de um jogador no fim (o que o 154 mostra): vitória = prêmio - aposta; derrota = -aposta;
 * empate ou cancelada = 0 (devolvido). Inclui a parte da bilheteria (ticketShare) se terminou a partida.
 */
inline int64_t netGoldFor(uint64_t stake, uint64_t prize, uint64_t ticketShare) {
  const int64_t s = static_cast<int64_t>(std::min<uint64_t>(stake, static_cast<uint64_t>(INT64_MAX)));
  const int64_t p = static_cast<int64_t>(std::min<uint64_t>(prize + ticketShare, static_cast<uint64_t>(INT64_MAX)));
  return p - s;
}

/** Honra da partida com aposta: a normal x wagerHonorMultPct / 100. */
inline uint32_t wagerHonor(uint32_t honor, const ArenaModeSettings& s) {
  return static_cast<uint32_t>(std::min<uint64_t>(static_cast<uint64_t>(honor) * s.wagerHonorMultPct / 100, 1000000));
}

/** Valor curto para avisos: 950, 1,5k, 12k, 1,5kk, 2kkk (vírgula decimal, uma casa, sem ",0"). */
inline std::string formatGoldShort(uint64_t v) {
  const char* suffix = "";
  uint64_t unit = 1;
  if (v >= 1000000000ull) {
    suffix = "kkk";
    unit = 1000000000ull;
  } else if (v >= 1000000ull) {
    suffix = "kk";
    unit = 1000000ull;
  } else if (v >= 1000ull) {
    suffix = "k";
    unit = 1000ull;
  }
  if (unit == 1) return std::to_string(v);
  const uint64_t whole = v / unit;
  const uint64_t tenth = (v % unit) * 10 / unit;
  std::string out = std::to_string(whole);
  if (tenth != 0 && whole < 100) out += "," + std::to_string(tenth);
  return out + suffix;
}

/** Anticonluio: dois jogadores de times opostos na mesma conta ou no mesmo IP (IP vazio não conta). */
inline bool sameOwner(uint32_t accountA, const std::string& ipA, uint32_t accountB, const std::string& ipB,
                      bool blockSameIp) {
  if (accountA != 0 && accountA == accountB) return true;
  return blockSameIp && !ipA.empty() && ipA == ipB;
}

// ---------------- Etapa E2: bilheteria e espectadores ----------------

/** "" = preço de ingresso aceito no modo; 0 = sem bilheteria (sempre aceito). */
inline std::string ticketRefusal(uint64_t price, const ArenaModeSettings& s) {
  if (price == 0) return "";
  if (s.ticketMax == 0) return "Bilheteria fechada neste modo.";
  if (price < s.ticketMin) return "Ingresso mínimo: " + std::to_string(s.ticketMin) + " de ouro.";
  if (price > s.ticketMax) return "Ingresso máximo: " + std::to_string(s.ticketMax) + " de ouro.";
  return "";
}

/**
 * Fase F2: aposta e ingresso escolhidos pelo dono da sala. "" = ok; senão o motivo.
 * Sala com aposta só completa com bots se o modo permitir (wager_allow_bots).
 */
inline std::string roomEconomyRefusal(uint64_t wager, uint64_t ticketPrice, bool botsFill, const ArenaModeSettings& s) {
  std::string why = wagerRefusal(wager, s);
  if (!why.empty()) return why;
  if (wager > 0 && botsFill && !s.wagerAllowBots) return "Aposta com bots está fechada neste modo.";
  return ticketRefusal(ticketPrice, s);
}

/** Fase F3: arena_modes ("1,3,5") vira máscara (bit0 = 1x1, bit1 = 3x3, bit2 = 5x5); vazio = todos. */
inline uint8_t arenaModesMask(const std::string& modes) {
  uint8_t mask = 0;
  for (char c : modes) {
    if (c == '1') mask |= 0x01;
    if (c == '3') mask |= 0x02;
    if (c == '5') mask |= 0x04;
  }
  return mask == 0 ? 0x07 : mask;
}

/** Fase F3: o mapa (máscara) aceita o modo? */
inline bool mapAcceptsMode(uint8_t modesMask, uint8_t mode) {
  const uint8_t bit = mode == 1 ? 0x01 : mode == 3 ? 0x02 : mode == 5 ? 0x04 : 0;
  return bit != 0 && (modesMask & bit) != 0;
}

/** Espectador dentro da arquibancada: perto (raio) de algum dos pontos (XY). Sem pontos = sempre dentro. */
struct StandPoint {
  float x = 0.f;
  float y = 0.f;
};
inline bool insideStands(const std::vector<StandPoint>& points, float radius, float px, float py) {
  if (points.empty()) return true;
  for (const auto& p : points) {
    if (!outsideLeash(p.x, p.y, px, py, radius)) return true;
  }
  return false;
}

/** Índice do ponto mais perto (para devolver o espectador que saiu da área). */
inline size_t nearestStand(const std::vector<StandPoint>& points, float px, float py) {
  size_t best = 0;
  float bestD = -1.f;
  for (size_t i = 0; i < points.size(); ++i) {
    const float dx = px - points[i].x;
    const float dy = py - points[i].y;
    const float d = dx * dx + dy * dy;
    if (bestD < 0.f || d < bestD) {
      bestD = d;
      best = i;
    }
  }
  return best;
}

}  // namespace ArenaRules
}  // namespace Zone
}  // namespace Umbra
