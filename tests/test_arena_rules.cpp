// test_arena_rules.cpp — regras puras da arena (etapa B): relação de times, rodadas, pontos, kill/assist,
// spawns do molde e protocolo 153/154. Etapa C: fila (formMatch), Elo, temporada, honra e 151/152.
#include <gtest/gtest.h>

#include <cstdlib>

#include "zone/ArenaRules.hpp"
#include "zone/InstanceManager.hpp"
#include "zone/MovementProtocol.hpp"

using namespace Umbra::Zone;

TEST(ArenaRules, RelationOutsideMatchFallsBackToWorldRules) {
  EXPECT_EQ(ArenaRules::relationOf(0, 0, true, 0, 0, true, ArenaPhase::Fight), ArenaRelation::None);
  // Um dentro e outro fora (ou outra partida): bloqueado para tudo.
  EXPECT_EQ(ArenaRules::relationOf(7, 1, true, 0, 0, true, ArenaPhase::Fight), ArenaRelation::Blocked);
  EXPECT_EQ(ArenaRules::relationOf(7, 1, true, 8, 2, true, ArenaPhase::Fight), ArenaRelation::Blocked);
}

TEST(ArenaRules, EnemiesOnlyHurtEachOtherDuringFight) {
  EXPECT_EQ(ArenaRules::relationOf(7, 1, true, 7, 2, true, ArenaPhase::Fight), ArenaRelation::Enemy);
  EXPECT_EQ(ArenaRules::relationOf(7, 1, true, 7, 2, true, ArenaPhase::SuddenDeath), ArenaRelation::Enemy);
  for (ArenaPhase p : {ArenaPhase::Waiting, ArenaPhase::Prep, ArenaPhase::Countdown, ArenaPhase::RoundEnd,
                       ArenaPhase::Result}) {
    EXPECT_EQ(ArenaRules::relationOf(7, 1, true, 7, 2, true, p), ArenaRelation::Blocked);
  }
  EXPECT_TRUE(ArenaRules::canAffect(ArenaRelation::Enemy, true));
  EXPECT_FALSE(ArenaRules::canAffect(ArenaRelation::Enemy, false));  // não cura nem dá buff no inimigo
}

TEST(ArenaRules, AlliesOnlyHealAndBuffEvenInPrep) {
  EXPECT_EQ(ArenaRules::relationOf(7, 1, true, 7, 1, true, ArenaPhase::Prep), ArenaRelation::Ally);
  EXPECT_TRUE(ArenaRules::canAffect(ArenaRelation::Ally, false));
  EXPECT_FALSE(ArenaRules::canAffect(ArenaRelation::Ally, true));
  // Aliado morto ou que saiu: nada (sem cura em quem está fora da rodada).
  EXPECT_EQ(ArenaRules::relationOf(7, 1, true, 7, 1, false, ArenaPhase::Fight), ArenaRelation::Blocked);
  EXPECT_FALSE(ArenaRules::canAffect(ArenaRelation::Blocked, false));
  EXPECT_FALSE(ArenaRules::canAffect(ArenaRelation::Blocked, true));
}

TEST(ArenaRules, RoundTimeoutByHpPercent) {
  EXPECT_EQ(ArenaRules::roundWinnerOnTimeout(1.4f, 0.9f, false), 1);
  EXPECT_EQ(ArenaRules::roundWinnerOnTimeout(0.2f, 0.6f, false), 2);
  EXPECT_EQ(ArenaRules::roundWinnerOnTimeout(0.5f, 0.5f, false), 0);
  EXPECT_EQ(ArenaRules::roundWinnerOnTimeout(1.4f, 0.9f, true), 0);  // timeout_rule = draw
}

TEST(ArenaRules, RoundsBestOf) {
  EXPECT_EQ(ArenaRules::roundsMatchWinner(1, 1, 2), 0);
  EXPECT_EQ(ArenaRules::roundsMatchWinner(2, 1, 2), 1);
  EXPECT_EQ(ArenaRules::roundsMatchWinner(0, 2, 2), 2);
  EXPECT_EQ(ArenaRules::roundsMatchWinner(3, 3, 2), 0);  // não acontece, mas não escolhe ninguém
}

TEST(ArenaRules, PointsReachedAndTieBreak) {
  EXPECT_EQ(ArenaRules::pointsReached(9, 4, 10), 0);
  EXPECT_EQ(ArenaRules::pointsReached(10, 4, 10), 1);
  EXPECT_EQ(ArenaRules::pointsReached(10, 11, 10), 2);  // os dois passaram no mesmo golpe: o maior
  EXPECT_EQ(ArenaRules::pointsReached(10, 10, 10), 0);
  EXPECT_EQ(ArenaRules::higherScore(3, 3), 0);
  EXPECT_EQ(ArenaRules::higherScore(4, 3), 1);
}

TEST(ArenaRules, KillGoesToEnemyHitterOrLastEnemyInWindow) {
  // Vítima 10 (time 1). Inimigos: 20 e 21. Aliado: 11.
  auto isEnemy = [](uint32_t id) { return id == 20 || id == 21; };
  std::vector<ArenaRules::DamageMark> marks = {{20, 10, 1000}, {21, 10, 5000}, {11, 10, 5500}};
  EXPECT_EQ(ArenaRules::resolveKiller(marks, 10, 20, 6000, 10000, isEnemy), 20u);  // golpe do inimigo
  EXPECT_EQ(ArenaRules::resolveKiller(marks, 10, 10, 6000, 10000, isEnemy), 21u);  // DOT próprio: último inimigo
  EXPECT_EQ(ArenaRules::resolveKiller(marks, 10, 0, 20000, 10000, isEnemy), 0u);   // ninguém na janela
  const auto assists = ArenaRules::resolveAssists(marks, 10, 21, 6000, 10000, isEnemy);
  ASSERT_EQ(assists.size(), 1u);
  EXPECT_EQ(assists[0], 20u);  // aliado 11 não conta, killer não repete
  // Fora da janela não conta assistência.
  EXPECT_TRUE(ArenaRules::resolveAssists(marks, 10, 21, 12000, 5000, isEnemy).empty());
  ArenaRules::pruneMarks(marks, 12000, 5000);
  EXPECT_TRUE(marks.empty());
}

TEST(ArenaRules, SettingsClampAndDefaults) {
  ArenaModeSettings s = ArenaRules::defaultsFor(5);
  EXPECT_EQ(s.winMode, ArenaWinMode::Points);
  EXPECT_EQ(s.scoreToWin, 30u);
  s.roundsToWin = 0;
  s.roundTimeSeconds = 1;
  s.pointsPerKill = 0;
  s.pointsPerAssist = 0;
  s.resultScreenSeconds = 9999;
  ArenaRules::clampSettings(s);
  EXPECT_EQ(s.roundsToWin, 1u);
  EXPECT_EQ(s.roundTimeSeconds, 15u);
  EXPECT_EQ(s.pointsPerKill, 1u);  // partida de pontos sem ponto nenhum não termina
  EXPECT_EQ(s.resultScreenSeconds, 120u);
  EXPECT_FALSE(ArenaRules::isValidMode(2));
}

TEST(ArenaRules, SpawnSharingAndLeash) {
  EXPECT_EQ(ArenaRules::spawnIndexFor(0, 3), 0u);
  EXPECT_EQ(ArenaRules::spawnIndexFor(4, 3), 1u);
  EXPECT_EQ(ArenaRules::spawnIndexFor(2, 0), 0u);
  EXPECT_FALSE(ArenaRules::outsideLeash(0.f, 0.f, 300.f, 400.f, 500.f));  // 500 exatos
  EXPECT_TRUE(ArenaRules::outsideLeash(0.f, 0.f, 300.f, 401.f, 500.f));
}

TEST(ArenaTemplate, SpawnsJsonAndModes) {
  const auto pts = parseArenaSpawnsJson(R"([{"x":-1200,"y":50,"z":100,"yaw":90},{"x":1,"y":2},{"bad":1},"x"])");
  ASSERT_EQ(pts.size(), 2u);
  EXPECT_FLOAT_EQ(pts[0].x, -1200.f);
  EXPECT_FLOAT_EQ(pts[0].yaw, 90.f);
  EXPECT_FLOAT_EQ(pts[1].z, 0.f);
  EXPECT_TRUE(parseArenaSpawnsJson("not json").empty());
  EXPECT_TRUE(parseArenaSpawnsJson("").empty());

  InstanceTemplateDef t;
  t.arenaModes = "1,3";
  EXPECT_TRUE(arenaTemplateAcceptsMode(t, 1));
  EXPECT_FALSE(arenaTemplateAcceptsMode(t, 5));
  t.arenaModes = "";
  EXPECT_TRUE(arenaTemplateAcceptsMode(t, 5));  // vazio = todos
}

TEST(ArenaProtocol, MatchStateRoundTrip) {
  ArenaMatchStatePayload p;
  p.matchId = 42;
  p.mode = 3;
  p.winMode = 1;
  p.phase = static_cast<uint8_t>(ArenaPhase::Fight);
  p.phaseMsLeft = 95000;
  p.round = 0;
  p.roundsToWin = 2;
  p.scoreA = 7;
  p.scoreB = 12;
  p.scoreToWin = 15;
  ArenaRosterEntryWire e;
  e.playerId = 9001;
  e.team = 2;
  e.classId = 4;
  e.state = static_cast<uint8_t>(ArenaPlayerState::Dead);
  e.kills = 3;
  e.deaths = 1;
  e.assists = 5;
  e.name = "Mestre Ávila";
  p.roster.push_back(e);
  p.flags = kArenaFlagResetCooldownsEachRound;
  const auto data = encodeArenaMatchState(p);
  ASSERT_EQ(data[0], 153);
  ArenaMatchStatePayload out;
  ASSERT_TRUE(decodeArenaMatchState(data, out));
  EXPECT_EQ(out.matchId, 42u);
  EXPECT_EQ(out.phaseMsLeft, 95000u);
  EXPECT_EQ(out.scoreB, 12);
  ASSERT_EQ(out.roster.size(), 1u);
  EXPECT_EQ(out.roster[0].playerId, 9001u);
  EXPECT_EQ(out.roster[0].assists, 5);
  EXPECT_EQ(out.roster[0].name, "Mestre Ávila");
  EXPECT_EQ(out.flags, kArenaFlagResetCooldownsEachRound);
  // Frame sem o flags (trailing) continua válido, com flags = 0.
  auto noFlags = data;
  noFlags.pop_back();
  ArenaMatchStatePayload old;
  ASSERT_TRUE(decodeArenaMatchState(noFlags, old));
  EXPECT_EQ(old.flags, 0);
  EXPECT_EQ(old.roster.size(), 1u);
  // Frame truncado no roster é recusado.
  auto cut = data;
  cut.resize(cut.size() - 3);
  EXPECT_FALSE(decodeArenaMatchState(cut, out));
}

TEST(ArenaProtocol, MatchResultRoundTripAndOldFrame) {
  ArenaMatchResultPayload r;
  r.matchId = 77;
  r.winnerTeam = 1;
  r.yourTeam = 2;
  r.reason = static_cast<uint8_t>(ArenaEndReason::Score);
  r.ratingBefore = 1500;
  r.ratingAfter = 1484;
  r.honor = -3;
  r.gold = 2500000000LL;  // acima de 32 bits
  r.kills = 2;
  r.deaths = 4;
  r.assists = 1;
  const auto data = encodeArenaMatchResult(r);
  ASSERT_EQ(data[0], 154);
  ArenaMatchResultPayload out;
  ASSERT_TRUE(decodeArenaMatchResult(data, out));
  EXPECT_EQ(out.ratingAfter, 1484);
  EXPECT_EQ(out.honor, -3);
  EXPECT_EQ(out.gold, 2500000000LL);
  EXPECT_EQ(out.deaths, 4);
  // Sem o K/D/A trailing (frame antigo): decodifica com zeros.
  auto oldFrame = data;
  oldFrame.resize(data.size() - 6);
  ASSERT_TRUE(decodeArenaMatchResult(oldFrame, out));
  EXPECT_EQ(out.kills, 0);
}

// ---------------- Etapa C: fila, rating e honra ----------------

using ArenaRules::QueueGroup;

namespace {
QueueGroup qg(uint64_t id, uint8_t size, int32_t rating, int64_t waitedMs = 0) {
  QueueGroup g;
  g.queueId = id;
  g.size = size;
  g.rating = rating;
  g.waitedMs = waitedMs;
  return g;
}
}  // namespace

TEST(ArenaQueue, RatingWindowGrowsWithTimeAndCaps) {
  ArenaModeSettings s;  // janela 100, +50 a cada 30 s
  EXPECT_EQ(ArenaRules::ratingWindowFor(s, 0), 100u);
  EXPECT_EQ(ArenaRules::ratingWindowFor(s, 29999), 100u);
  EXPECT_EQ(ArenaRules::ratingWindowFor(s, 30000), 150u);
  EXPECT_EQ(ArenaRules::ratingWindowFor(s, 95000), 250u);
  EXPECT_EQ(ArenaRules::ratingWindowFor(s, 100LL * 3600 * 1000), ArenaRules::kRatingWindowMax);
}

TEST(ArenaQueue, FormMatch1v1RespectsWindow) {
  ArenaModeSettings s;
  ArenaRules::TeamSplit out;
  // 1500 x 1700: fora da janela de 100 no começo.
  std::vector<QueueGroup> groups = {qg(1, 1, 1500), qg(2, 1, 1700)};
  EXPECT_FALSE(ArenaRules::formMatch(groups, 1, s, out));
  // Depois de 2 min a âncora aceita 100 + 4*50 = 300.
  groups[0].waitedMs = 120000;
  ASSERT_TRUE(ArenaRules::formMatch(groups, 1, s, out));
  ASSERT_EQ(out.teamA.size(), 1u);
  ASSERT_EQ(out.teamB.size(), 1u);
  EXPECT_EQ(out.teamA[0], 0u);  // âncora sempre no time A
  EXPECT_EQ(out.teamB[0], 1u);
  // Só uma entrada: nada fecha.
  std::vector<QueueGroup> alone = {qg(1, 1, 1500)};
  EXPECT_FALSE(ArenaRules::formMatch(alone, 1, s, out));
  // Modo inválido.
  EXPECT_FALSE(ArenaRules::formMatch(groups, 4, s, out));
}

TEST(ArenaQueue, FormMatch3v3KeepsGroupsTogetherAndBalances) {
  ArenaModeSettings s;
  s.ratingWindow = 1000;
  ArenaRules::TeamSplit out;
  // Grupo de 2 (1500) + 4 solos: 1600, 1400, 1550, 1450.
  std::vector<QueueGroup> groups = {qg(1, 2, 1500), qg(2, 1, 1600), qg(3, 1, 1400), qg(4, 1, 1550),
                                    qg(5, 1, 1450)};
  ASSERT_TRUE(ArenaRules::formMatch(groups, 3, s, out));
  auto sizeOf = [&](const std::vector<size_t>& team, int64_t& sum) {
    uint32_t n = 0;
    sum = 0;
    for (size_t i : team) {
      n += groups[i].size;
      sum += static_cast<int64_t>(groups[i].rating) * groups[i].size;
    }
    return n;
  };
  int64_t sumA = 0, sumB = 0;
  EXPECT_EQ(sizeOf(out.teamA, sumA), 3u);
  EXPECT_EQ(sizeOf(out.teamB, sumB), 3u);
  EXPECT_EQ(out.teamA[0], 0u);  // o grupo de 2 (âncora) fica inteiro no A
  // Melhor divisão (diferença mínima possível = 100):
  // A = grupo(3000) + 1550 = 4550; B = 1600 + 1400 + 1450 = 4450 => diferença 100;
  // A = grupo(3000) + 1450 = 4450; B = 1600 + 1400 + 1550 = 4550 => diferença 100 também.
  EXPECT_EQ(std::llabs(sumA - sumB), 100);
  // Grupo maior que o modo nunca entra.
  std::vector<QueueGroup> tooBig = {qg(1, 3, 1500), qg(2, 1, 1500)};
  EXPECT_FALSE(ArenaRules::formMatch(tooBig, 1, s, out));
}

TEST(ArenaQueue, EloSoftResetAndFloor) {
  EXPECT_EQ(ArenaRules::eloDelta(1500, 1500, 1.0, 32), 16);
  EXPECT_EQ(ArenaRules::eloDelta(1500, 1500, 0.0, 32), -16);
  EXPECT_EQ(ArenaRules::eloDelta(1500, 1500, 0.5, 32), 0);
  // Favorito ganha pouco; azarão ganha muito.
  EXPECT_EQ(ArenaRules::eloDelta(1900, 1500, 1.0, 32), 3);
  EXPECT_EQ(ArenaRules::eloDelta(1500, 1900, 1.0, 32), 29);
  EXPECT_EQ(ArenaRules::applyRatingDelta(10, -16), 0);
  EXPECT_EQ(ArenaRules::applyRatingDelta(1500, 16), 1516);
  EXPECT_EQ(ArenaRules::softReset(1900, 1500, 50), 1700);
  EXPECT_EQ(ArenaRules::softReset(1100, 1500, 50), 1300);
  EXPECT_EQ(ArenaRules::softReset(1900, 1500, 0), 1500);
  EXPECT_EQ(ArenaRules::softReset(1900, 1500, 250), 1900);  // percent limitado a 100
}

TEST(ArenaQueue, HonorRespectsDailyCap) {
  ArenaModeSettings s;  // vitória 20, derrota 5, 2 por abate, teto 500
  EXPECT_EQ(ArenaRules::honorFor(true, 3, 0, s), 26u);
  EXPECT_EQ(ArenaRules::honorFor(false, 0, 0, s), 5u);
  EXPECT_EQ(ArenaRules::honorFor(true, 3, 490, s), 10u);
  EXPECT_EQ(ArenaRules::honorFor(true, 3, 500, s), 0u);
  EXPECT_EQ(ArenaRules::honorFor(true, 3, 9999, s), 0u);
  s.honorDailyCap = 0;  // sem teto
  EXPECT_EQ(ArenaRules::honorFor(true, 3, 9999, s), 26u);
}

TEST(ArenaProtocol, QueueRequestRoundTripAndShortFrame) {
  ArenaQueueRequestPayload p;
  p.action = static_cast<uint8_t>(ArenaQueueAction::Join);
  p.npcInstanceId = 777;
  p.mode = 3;
  p.wager = 123456789012ULL;
  p.name = "Fulano";
  p.value = 1;
  auto data = encodeArenaQueueRequest(p);
  EXPECT_EQ(data[0], 151);
  ArenaQueueRequestPayload out;
  ASSERT_TRUE(decodeArenaQueueRequest(data, out));
  EXPECT_EQ(out.action, p.action);
  EXPECT_EQ(out.npcInstanceId, 777u);
  EXPECT_EQ(out.mode, 3);
  EXPECT_EQ(out.wager, 123456789012ULL);
  EXPECT_EQ(out.name, "Fulano");
  EXPECT_EQ(out.value, 1);
  // Só [151][action] (Leave): resto fica zerado.
  std::vector<uint8_t> shortFrame = {151, static_cast<uint8_t>(ArenaQueueAction::Leave)};
  ArenaQueueRequestPayload s;
  ASSERT_TRUE(decodeArenaQueueRequest(shortFrame, s));
  EXPECT_EQ(s.action, static_cast<uint8_t>(ArenaQueueAction::Leave));
  EXPECT_EQ(s.npcInstanceId, 0u);
  EXPECT_TRUE(s.name.empty());
  // Ação inválida e opcode errado.
  std::vector<uint8_t> bad = {151, 0};
  EXPECT_FALSE(decodeArenaQueueRequest(bad, s));
  std::vector<uint8_t> wrong = {150, 1};
  EXPECT_FALSE(decodeArenaQueueRequest(wrong, s));
}

TEST(ArenaProtocol, QueueStateRoundTrip) {
  ArenaQueueStatePayload p;
  p.state = static_cast<uint8_t>(ArenaQueueStateKind::MatchFound);
  p.mode = 2;
  p.elapsedSeconds = 75;
  p.readySecondsLeft = 14;
  p.accepted = 3;
  p.total = 4;
  p.youAccepted = 1;
  p.wager = 0;
  p.pot = 0;
  p.text = "Partida encontrada!";
  auto data = encodeArenaQueueState(p);
  EXPECT_EQ(data[0], 152);
  ArenaQueueStatePayload out;
  ASSERT_TRUE(decodeArenaQueueState(data, out));
  EXPECT_EQ(out.state, p.state);
  EXPECT_EQ(out.mode, 2);
  EXPECT_EQ(out.elapsedSeconds, 75);
  EXPECT_EQ(out.readySecondsLeft, 14);
  EXPECT_EQ(out.accepted, 3);
  EXPECT_EQ(out.total, 4);
  EXPECT_EQ(out.youAccepted, 1);
  EXPECT_EQ(out.text, "Partida encontrada!");
  // Texto longo é cortado no limite.
  p.text.assign(500, 'x');
  data = encodeArenaQueueState(p);
  ASSERT_TRUE(decodeArenaQueueState(data, out));
  EXPECT_LE(out.text.size(), kArenaQueueTextMaxLen);
}

TEST(ArenaProtocol, NpcSpawnArenaMasterIsTrailing) {
  NpcSpawnPayload p;
  p.npcId = 11;
  p.templateId = 5;
  p.npcName = "Mestre da Arena";
  p.npcRoleFlags = kNpcRoleArenaMaster;
  auto data = encodeNpcSpawnNotify(p);
  NpcSpawnPayload out;
  ASSERT_TRUE(decodeNpcSpawnNotify(data, out));
  EXPECT_EQ(out.npcRoleFlags, kNpcRoleArenaMaster);
  data.resize(data.size() - 1);
  NpcSpawnPayload old;
  ASSERT_TRUE(decodeNpcSpawnNotify(data, old));
  EXPECT_EQ(old.npcRoleFlags, 0);
}
