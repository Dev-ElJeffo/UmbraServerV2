// test_arena_rules.cpp — regras puras da arena (etapa B): relação de times, rodadas, pontos, kill/assist,
// spawns do molde e protocolo 153/154. Etapa C: fila (formMatch), Elo, temporada, honra e 151/152.
#include <gtest/gtest.h>

#include <cstdlib>

#include "zone/ArenaRules.hpp"
#include "zone/InstanceManager.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/CombatImpactFeel.hpp"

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
  // Frame sem o flags e sem o trailing da etapa E (21 bytes) continua válido, com flags = 0.
  auto noFlags = data;
  noFlags.resize(noFlags.size() - 21);
  ArenaMatchStatePayload old;
  ASSERT_TRUE(decodeArenaMatchState(noFlags, old));
  EXPECT_EQ(old.flags, 0);
  EXPECT_EQ(old.roster.size(), 1u);
  // Frame truncado no roster é recusado.
  auto cut = data;
  cut.resize(cut.size() - 24);  // 3 bytes dentro do roster (depois dos 21 do trailing)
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
  // frame da arena: termina no npcRoleFlags (sem o kit quadrúpede: 2 f32 + string vazia,
  // nem o JSON de clipes de reação: string vazia)
  data.resize(data.size() - 12);
  NpcSpawnPayload arena;
  ASSERT_TRUE(decodeNpcSpawnNotify(data, arena));
  EXPECT_EQ(arena.npcRoleFlags, kNpcRoleArenaMaster);
  EXPECT_FLOAT_EQ(arena.walkRefSpeed, 0.f);
  data.resize(data.size() - 1);
  NpcSpawnPayload old;
  ASSERT_TRUE(decodeNpcSpawnNotify(data, old));
  EXPECT_EQ(old.npcRoleFlags, 0);
}

TEST(NpcSpawnProtocol, QuadrupedKitFieldsAreTrailing) {
  NpcSpawnPayload p;
  p.npcId = 21;
  p.templateId = 510;
  p.npcName = "Grimfang";
  p.walkRefSpeed = 232.f;
  p.runRefSpeed = 591.f;
  p.spawnAnimPath = "/Game/Enemies/BoneHound/Anims/A_BoneHound_Spawn.A_BoneHound_Spawn";
  auto data = encodeNpcSpawnNotify(p);
  NpcSpawnPayload out;
  ASSERT_TRUE(decodeNpcSpawnNotify(data, out));
  EXPECT_FLOAT_EQ(out.walkRefSpeed, 232.f);
  EXPECT_FLOAT_EQ(out.runRefSpeed, 591.f);
  EXPECT_EQ(out.spawnAnimPath, p.spawnAnimPath);
  // frame antigo (até o npcRoleFlags): campos novos zerados (+2 do JSON de reação vazio)
  data.resize(data.size() - (8 + 2 + p.spawnAnimPath.size() + 2));
  NpcSpawnPayload old;
  ASSERT_TRUE(decodeNpcSpawnNotify(data, old));
  EXPECT_FLOAT_EQ(old.walkRefSpeed, 0.f);
  EXPECT_FLOAT_EQ(old.runRefSpeed, 0.f);
  EXPECT_TRUE(old.spawnAnimPath.empty());
}

// ---------------- Etapa E: aposta, bilheteria e espectadores ----------------

TEST(ArenaWager, TaxAndPotSplitSendRemainderToHouse) {
  EXPECT_EQ(ArenaRules::taxOf(1000, 5), 50u);
  EXPECT_EQ(ArenaRules::taxOf(999, 5), 49u);  // arredonda para baixo
  EXPECT_EQ(ArenaRules::taxOf(UINT64_MAX, 100), UINT64_MAX);  // sem estourar
  // 1x1 de 1000: pote 2000, taxa 5% = 100, vencedor leva 1900.
  auto s = ArenaRules::splitPot(2000, 1, 5);
  EXPECT_EQ(s.perWinner, 1900u);
  EXPECT_EQ(s.tax, 100u);
  // 3x3 de 1000 com um vencedor desconectado: pote 6000, taxa 300, 5700 / 2 = 2850.
  s = ArenaRules::splitPot(6000, 2, 5);
  EXPECT_EQ(s.perWinner, 2850u);
  EXPECT_EQ(s.tax, 300u);
  // Resto da divisão fica com a casa: 1000 - 0% = 1000 / 3 = 333 cada, casa 1.
  s = ArenaRules::splitPot(1000, 3, 0);
  EXPECT_EQ(s.perWinner, 333u);
  EXPECT_EQ(s.tax, 1u);
  EXPECT_EQ(s.perWinner * 3 + s.tax, 1000u);
  // Ninguém para receber: nada é dividido (o chamador devolve).
  s = ArenaRules::splitPot(5000, 0, 5);
  EXPECT_EQ(s.perWinner, 0u);
  EXPECT_EQ(ArenaRules::wagerPot(1000, 6), 6000u);
  EXPECT_EQ(ArenaRules::wagerPot(UINT64_MAX, 2), UINT64_MAX);  // satura
}

TEST(ArenaWager, RefusalLimitsAndHighValue) {
  ArenaModeSettings s = ArenaRules::defaultsFor(1);
  EXPECT_EQ(ArenaRules::wagerRefusal(0, s), "");  // amistoso sempre vale
  EXPECT_FALSE(ArenaRules::wagerRefusal(5000, s).empty());  // aposta fechada por padrão
  s.wagerEnabled = true;
  s.wagerMin = 1000;
  s.wagerMax = 1000000;
  EXPECT_FALSE(ArenaRules::wagerRefusal(999, s).empty());
  EXPECT_EQ(ArenaRules::wagerRefusal(1000, s), "");
  EXPECT_FALSE(ArenaRules::wagerRefusal(1000001, s).empty());
  EXPECT_FALSE(ArenaRules::isHighWager(10000, s));  // 10x o mínimo ainda não pede confirmação
  EXPECT_TRUE(ArenaRules::isHighWager(10001, s));
  EXPECT_FALSE(ArenaRules::isHighWager(0, s));
  // Limites do Manager absurdos voltam à faixa.
  s.wagerMin = 0;
  s.wagerMax = 999999999999999ull;
  s.wagerTaxPct = 90;
  ArenaRules::clampSettings(s);
  EXPECT_GE(s.wagerMin, 1u);
  EXPECT_LE(s.wagerMax, ArenaRules::kWagerHardMax);
  EXPECT_LE(s.wagerTaxPct, 50u);
}

TEST(ArenaWager, NetGoldAndHonorMultiplier) {
  // Venceu 1x1 de 1000 (prêmio 1900): +900. Perdeu: -1000. Empate (devolvido): 0.
  EXPECT_EQ(ArenaRules::netGoldFor(1000, 1900, 0), 900);
  EXPECT_EQ(ArenaRules::netGoldFor(1000, 0, 0), -1000);
  EXPECT_EQ(ArenaRules::netGoldFor(1000, 1000, 0), 0);
  // Amistoso com bilheteria: só a parte dos ingressos.
  EXPECT_EQ(ArenaRules::netGoldFor(0, 0, 450), 450);
  ArenaModeSettings s = ArenaRules::defaultsFor(1);
  s.wagerHonorMultPct = 150;
  EXPECT_EQ(ArenaRules::wagerHonor(20, s), 30u);
  s.wagerHonorMultPct = 0;
  EXPECT_EQ(ArenaRules::wagerHonor(20, s), 0u);
}

TEST(ArenaWager, FormatGoldShort) {
  EXPECT_EQ(ArenaRules::formatGoldShort(950), "950");
  EXPECT_EQ(ArenaRules::formatGoldShort(1000), "1k");
  EXPECT_EQ(ArenaRules::formatGoldShort(1500), "1,5k");
  EXPECT_EQ(ArenaRules::formatGoldShort(12000), "12k");
  EXPECT_EQ(ArenaRules::formatGoldShort(1500000), "1,5kk");
  EXPECT_EQ(ArenaRules::formatGoldShort(2000000000ull), "2kkk");
  EXPECT_EQ(ArenaRules::formatGoldShort(250000), "250k");  // sem casa decimal acima de 100
}

TEST(ArenaWager, AntiCollusionAccountAndIp) {
  EXPECT_TRUE(ArenaRules::sameOwner(7, "1.2.3.4", 7, "5.6.7.8", true));  // mesma conta
  EXPECT_TRUE(ArenaRules::sameOwner(7, "1.2.3.4", 8, "1.2.3.4", true));  // mesmo IP
  EXPECT_FALSE(ArenaRules::sameOwner(7, "1.2.3.4", 8, "1.2.3.4", false));  // IP liberado (teste local)
  EXPECT_FALSE(ArenaRules::sameOwner(7, "", 8, "", true));  // IP desconhecido não conta
  EXPECT_FALSE(ArenaRules::sameOwner(0, "a", 0, "b", true));
}

TEST(ArenaSpectators, TicketLimitsAndStands) {
  ArenaModeSettings s = ArenaRules::defaultsFor(3);
  EXPECT_EQ(ArenaRules::ticketRefusal(0, s), "");
  EXPECT_FALSE(ArenaRules::ticketRefusal(s.ticketMin - 1, s).empty());
  EXPECT_EQ(ArenaRules::ticketRefusal(s.ticketMin, s), "");
  s.ticketMax = 0;  // bilheteria desligada no modo
  EXPECT_FALSE(ArenaRules::ticketRefusal(500, s).empty());
  const std::vector<ArenaRules::StandPoint> stands = {{0.f, 6000.f}, {3000.f, 6000.f}};
  EXPECT_TRUE(ArenaRules::insideStands(stands, 1200.f, 100.f, 6200.f));
  EXPECT_TRUE(ArenaRules::insideStands(stands, 1200.f, 3500.f, 5500.f));
  EXPECT_FALSE(ArenaRules::insideStands(stands, 1200.f, 0.f, 0.f));  // desceu para o ringue
  EXPECT_TRUE(ArenaRules::insideStands({}, 1200.f, 0.f, 0.f));  // sem arquibancada: não prende
  EXPECT_EQ(ArenaRules::nearestStand(stands, 2900.f, 0.f), 1u);
}

TEST(ArenaProtocol, MatchStateSpectatorTrailing) {
  ArenaMatchStatePayload p;
  p.matchId = 9;
  p.spectators = 2;
  p.ticketPot = 5000000000ull;
  p.youAreSpectator = 1;
  p.wagerPerPlayer = 1500000;
  p.spectatorIds = {101, 102};
  const auto data = encodeArenaMatchState(p);
  ArenaMatchStatePayload out;
  ASSERT_TRUE(decodeArenaMatchState(data, out));
  EXPECT_EQ(out.spectators, 2);
  EXPECT_EQ(out.ticketPot, 5000000000ull);
  EXPECT_EQ(out.youAreSpectator, 1);
  EXPECT_EQ(out.wagerPerPlayer, 1500000u);
  ASSERT_EQ(out.spectatorIds.size(), 2u);
  EXPECT_EQ(out.spectatorIds[1], 102u);
}

TEST(ArenaProtocol, QueueRequestAndStateTrailingOfStageE) {
  ArenaQueueRequestPayload r;
  r.action = static_cast<uint8_t>(ArenaQueueAction::Spectate);
  r.ticketPrice = 2500;
  r.refId = 314;
  ArenaQueueRequestPayload rout;
  ASSERT_TRUE(decodeArenaQueueRequest(encodeArenaQueueRequest(r), rout));
  EXPECT_EQ(rout.ticketPrice, 2500u);
  EXPECT_EQ(rout.refId, 314u);
  // Ação 19 (MapList, fases F1-F3) é a última válida.
  std::vector<uint8_t> leave = {151, static_cast<uint8_t>(ArenaQueueAction::SpectateLeave)};
  ASSERT_TRUE(decodeArenaQueueRequest(leave, rout));
  std::vector<uint8_t> tooHigh = {151, 20};
  EXPECT_FALSE(decodeArenaQueueRequest(tooHigh, rout));

  ArenaQueueStatePayload p;
  p.state = static_cast<uint8_t>(ArenaQueueStateKind::ChallengeIn);
  p.wager = 1000000;
  p.text = "Fulano desafiou você";
  p.refId = 55;
  p.ticketPrice = 300;
  p.flags = kArenaQueueFlagHighWager;
  auto data = encodeArenaQueueState(p);
  ArenaQueueStatePayload out;
  ASSERT_TRUE(decodeArenaQueueState(data, out));
  EXPECT_EQ(out.refId, 55u);
  EXPECT_EQ(out.ticketPrice, 300u);
  EXPECT_EQ(out.flags, kArenaQueueFlagHighWager);
  // Frame antigo (sem os 13 bytes trailing): campos novos zerados.
  data.resize(data.size() - 13);
  ASSERT_TRUE(decodeArenaQueueState(data, out));
  EXPECT_EQ(out.refId, 0u);
  EXPECT_EQ(out.text, "Fulano desafiou você");
}

TEST(ArenaProtocol, LiveListRoundTrip) {
  std::vector<ArenaLiveMatchWire> list(2);
  list[0].matchId = 7;
  list[0].mode = 3;
  list[0].status = 1;
  list[0].spectators = 4;
  list[0].spectatorMax = 20;
  list[0].ticketPrice = 1000;
  list[0].wager = 50000;
  list[0].nameA = "Ávila +2";
  list[0].nameB = "Brás +2";
  list[1].matchId = 8;
  const auto data = encodeArenaLiveList(list);
  ASSERT_EQ(data[0], 158);
  std::vector<ArenaLiveMatchWire> out;
  ASSERT_TRUE(decodeArenaLiveList(data, out));
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0].ticketPrice, 1000u);
  EXPECT_EQ(out[0].wager, 50000u);
  EXPECT_EQ(out[0].nameB, "Brás +2");
  EXPECT_EQ(out[1].matchId, 8u);
  auto cut = data;
  cut.resize(cut.size() - 2);
  EXPECT_FALSE(decodeArenaLiveList(cut, out));
}

// ---- Fases F1-F3: espectador em partida normal, sala com aposta e mapas ----

TEST(ArenaMaps, ModesMaskAndAccept) {
  EXPECT_EQ(ArenaRules::arenaModesMask("1,3,5"), 0x07);
  EXPECT_EQ(ArenaRules::arenaModesMask("3"), 0x02);
  EXPECT_EQ(ArenaRules::arenaModesMask(""), 0x07);  // vazio = todos
  EXPECT_TRUE(ArenaRules::mapAcceptsMode(0x05, 1));
  EXPECT_FALSE(ArenaRules::mapAcceptsMode(0x05, 3));
  EXPECT_TRUE(ArenaRules::mapAcceptsMode(0x05, 5));
  EXPECT_FALSE(ArenaRules::mapAcceptsMode(0x07, 2));
}

TEST(ArenaSpectators, NormalMatchTicketFollowsBoxOffice) {
  ArenaModeSettings s = ArenaRules::defaultsFor(1);
  s.spectateTicket = 50'000'000;
  s.ticketMax = 1000;
  ArenaRules::clampSettings(s);
  EXPECT_EQ(s.spectateTicket, 1000u);
  s.ticketMax = 0;  // bilheteria fechada: partida normal só de graça
  s.spectateTicket = 500;
  ArenaRules::clampSettings(s);
  EXPECT_EQ(s.spectateTicket, 0u);
}

TEST(ArenaWager, RoomEconomyRefusal) {
  ArenaModeSettings s = ArenaRules::defaultsFor(3);
  s.wagerEnabled = true;
  s.wagerMin = 1000;
  s.wagerMax = 100000;
  s.ticketMin = 100;
  s.ticketMax = 5000;
  s.wagerAllowBots = false;
  EXPECT_EQ(ArenaRules::roomEconomyRefusal(0, 0, true, s), "");
  EXPECT_EQ(ArenaRules::roomEconomyRefusal(5000, 0, false, s), "");
  EXPECT_NE(ArenaRules::roomEconomyRefusal(5000, 0, true, s), "");  // aposta com bots fechada
  EXPECT_NE(ArenaRules::roomEconomyRefusal(10, 0, false, s), "");   // abaixo do mínimo
  EXPECT_NE(ArenaRules::roomEconomyRefusal(0, 9000, false, s), ""); // ingresso acima do máximo
  s.wagerAllowBots = true;
  EXPECT_EQ(ArenaRules::roomEconomyRefusal(5000, 200, true, s), "");
  s.wagerEnabled = false;
  EXPECT_NE(ArenaRules::roomEconomyRefusal(5000, 0, false, s), "");
}

TEST(ArenaProtocol, QueueRequestMapAndFlagsTrailing) {
  ArenaQueueRequestPayload r;
  r.action = static_cast<uint8_t>(ArenaQueueAction::RoomEdit);
  r.mode = 3;
  r.winMode = 1;
  r.target = 15;
  r.wager = 5000;
  r.ticketPrice = 300;
  r.mapId = 4;
  r.flags = kArenaReqFlagSpectate | kArenaReqFlagCustomRules;
  const auto data = encodeArenaQueueRequest(r);
  ArenaQueueRequestPayload out;
  ASSERT_TRUE(decodeArenaQueueRequest(data, out));
  EXPECT_EQ(out.action, 18);
  EXPECT_EQ(out.mapId, 4u);
  EXPECT_EQ(out.flags, kArenaReqFlagSpectate | kArenaReqFlagCustomRules);
  EXPECT_EQ(out.wager, 5000u);
  // Frame da etapa E (sem mapa nem flags): decodifica com 0.
  auto old = data;
  old.resize(old.size() - 5);
  ASSERT_TRUE(decodeArenaQueueRequest(old, out));
  EXPECT_EQ(out.mapId, 0u);
  EXPECT_EQ(out.flags, 0);
  r.action = static_cast<uint8_t>(ArenaQueueAction::MapList);
  ASSERT_TRUE(decodeArenaQueueRequest(encodeArenaQueueRequest(r), out));
  r.action = 20;
  EXPECT_FALSE(decodeArenaQueueRequest(encodeArenaQueueRequest(r), out));
}

TEST(ArenaProtocol, RoomListAndStateExtension) {
  std::vector<ArenaRoomInfoWire> rooms(2);
  rooms[0].roomId = 9;
  rooms[0].name = "Sala do Zé";
  rooms[0].mapId = 3;
  rooms[0].wager = 25000;
  rooms[0].ticketPrice = 500;
  rooms[0].spectate = 1;
  rooms[0].mapName = "Coliseu";
  rooms[1].roomId = 10;
  rooms[1].mapName = "Aleatório";
  const auto list = encodeArenaRoomList(rooms);
  std::vector<ArenaRoomInfoWire> out;
  ASSERT_TRUE(decodeArenaRoomList(list, out));
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0].wager, 25000u);
  EXPECT_EQ(out[0].ticketPrice, 500u);
  EXPECT_EQ(out[0].mapName, "Coliseu");
  EXPECT_EQ(out[1].mapName, "Aleatório");
  // Cliente novo lendo frame antigo (sem extensão): campos ficam no padrão.
  std::vector<uint8_t> oldList;
  oldList.push_back(156);
  oldList.push_back(1);
  appendArenaRoomInfo(oldList, rooms[0]);
  ASSERT_TRUE(decodeArenaRoomList(oldList, out));
  EXPECT_EQ(out[0].wager, 0u);
  EXPECT_EQ(out[0].roomId, 9u);

  ArenaRoomStatePayload st;
  st.info = rooms[0];
  st.text = "Regras: Pontos 10";
  ArenaRoomStatePayload sout;
  ASSERT_TRUE(decodeArenaRoomState(encodeArenaRoomState(st), sout));
  EXPECT_EQ(sout.text, "Regras: Pontos 10");
  EXPECT_EQ(sout.info.mapId, 3u);
  EXPECT_EQ(sout.info.wager, 25000u);
  EXPECT_EQ(sout.info.spectate, 1);
}

TEST(ArenaProtocol, LiveListKindAndMapTrailing) {
  std::vector<ArenaLiveMatchWire> list(1);
  list[0].matchId = 12;
  list[0].kind = 2;
  list[0].mapName = "Coliseu";
  std::vector<ArenaLiveMatchWire> out;
  ASSERT_TRUE(decodeArenaLiveList(encodeArenaLiveList(list), out));
  ASSERT_EQ(out.size(), 1u);
  EXPECT_EQ(out[0].kind, 2);
  EXPECT_EQ(out[0].mapName, "Coliseu");
}

TEST(ArenaProtocol, MapListRoundTrip) {
  std::vector<ArenaMapWire> maps(2);
  maps[0].mapId = 2;
  maps[0].modesMask = 0x07;
  maps[0].inRotation = 1;
  maps[0].hasStands = 1;
  maps[0].name = "Ringue";
  maps[0].code = "ARENA_RING01";
  maps[0].thumbPath = "/Game/UI/Arena/T_Map_Ring01.T_Map_Ring01";
  maps[1].mapId = 5;
  maps[1].modesMask = 0x06;
  maps[1].name = "Coliseu";
  const auto data = encodeArenaMapList(maps);
  ASSERT_EQ(data[0], 159);
  std::vector<ArenaMapWire> out;
  ASSERT_TRUE(decodeArenaMapList(data, out));
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0].thumbPath, "/Game/UI/Arena/T_Map_Ring01.T_Map_Ring01");
  EXPECT_EQ(out[1].modesMask, 0x06);
  EXPECT_EQ(out[1].hasStands, 0);
  auto cut = data;
  cut.resize(cut.size() - 1);
  EXPECT_FALSE(decodeArenaMapList(cut, out));
}

// ---------------- F1 (PLANO_FLUIDEZ_COMBATE_UE561): sensação de impacto ----------------

TEST(CombatFeelProtocol, CombatEventImpactIsTrailingAndOptional) {
  CombatEventPayload p;
  p.targetId = 7;
  p.sourceId = 501;
  p.delta = -120;
  p.reason = 1;
  p.isCrit = 1;
  // Sem sensação: frame no tamanho antigo (16 B).
  EXPECT_EQ(encodeCombatEventNotify(p).size(), 16u);
  p.impactShakeTenths = 12;
  p.hitStopMs = 60;
  p.impactFlags = kImpactFlagSourceNpc;
  auto data = encodeCombatEventNotify(p);
  ASSERT_EQ(data.size(), 19u);
  CombatEventPayload out;
  ASSERT_TRUE(decodeCombatEventNotify(data, out));
  EXPECT_EQ(out.isDouble, 0);
  EXPECT_EQ(out.impactShakeTenths, 12);
  EXPECT_EQ(out.hitStopMs, 60);
  EXPECT_EQ(out.impactFlags, kImpactFlagSourceNpc);
  data.resize(16);
  CombatEventPayload old;
  ASSERT_TRUE(decodeCombatEventNotify(data, old));
  EXPECT_EQ(old.impactShakeTenths, 0);
  EXPECT_EQ(old.hitStopMs, 0);
}

TEST(CombatFeelProtocol, NpcCombatEventImpactAfterAnimIndex) {
  NpcCombatEventPayload p;
  p.npcId = 33;
  p.sourcePlayerId = 9;
  p.delta = -50;
  p.animIndex = 2;
  EXPECT_EQ(encodeNpcCombatEvent(p).size(), 17u);
  p.impactShakeTenths = 4;
  p.hitStopMs = 35;
  auto data = encodeNpcCombatEvent(p);
  NpcCombatEventPayload out;
  ASSERT_TRUE(decodeNpcCombatEvent(data, out));
  EXPECT_EQ(out.animIndex, 2);
  EXPECT_EQ(out.impactShakeTenths, 4);
  EXPECT_EQ(out.hitStopMs, 35);
}

TEST(CombatFeelProtocol, FeelSyncRoundTrip) {
  CombatFeelSyncPayload p;
  p.shakeScalePct = 150;
  p.nearbyRadius = 2200;
  p.nearbyScalePct = 20;
  p.hitStopScalePct = 0;
  p.critBonusPct = 75;
  p.vfxIntensityPct = 60;
  auto data = encodeCombatFeelSync(p);
  ASSERT_EQ(data.size(), kCombatFeelSyncSize);
  CombatFeelSyncPayload out;
  ASSERT_TRUE(decodeCombatFeelSync(data, out));
  EXPECT_EQ(out.shakeScalePct, 150);
  EXPECT_EQ(out.nearbyRadius, 2200);
  EXPECT_EQ(out.nearbyScalePct, 20);
  EXPECT_EQ(out.hitStopScalePct, 0);
  EXPECT_EQ(out.critBonusPct, 75);
  EXPECT_EQ(out.vfxIntensityPct, 60);
  EXPECT_EQ(out.inputBufferMs, 450);
  EXPECT_EQ(out.comboResetMs, 1600);
  // F2 (15 bytes, sem o reset do combo): padrão 1600.
  p.comboResetMs = 2100;
  data = encodeCombatFeelSync(p);
  ASSERT_TRUE(decodeCombatFeelSync(data, out));
  EXPECT_EQ(out.comboResetMs, 2100);
  data.resize(15);
  ASSERT_TRUE(decodeCombatFeelSync(data, out));
  EXPECT_EQ(out.comboResetMs, 1600);
  // F1 (13 bytes, sem fila de comando): ainda decodifica, com o padrão.
  data.resize(kCombatFeelSyncMinSize);
  out.inputBufferMs = 0;
  ASSERT_TRUE(decodeCombatFeelSync(data, out));
  EXPECT_EQ(out.inputBufferMs, 450);
  data.pop_back();
  EXPECT_FALSE(decodeCombatFeelSync(data, out));
}

TEST(StrikePhaseProtocol, BasicAttackLinkCancelTrailing) {
  BasicAttackBroadcastPayload p;
  p.sourcePlayerId = 7;
  p.classId = 1;
  p.targetId = 99;
  p.hitWindowMs = 380;
  p.castAnimPath = "/Game/A.A";
  p.linkMs = 470;
  p.cancelMs = 640;
  auto data = encodeBasicAttackBroadcast(p);
  BasicAttackBroadcastPayload out;
  ASSERT_TRUE(decodeBasicAttackBroadcast(data, out));
  EXPECT_EQ(out.hitWindowMs, 380u);
  EXPECT_EQ(out.linkMs, 470);
  EXPECT_EQ(out.cancelMs, 640);
  EXPECT_EQ(out.comboStep, 255);  // sem combo
  // Frame antigo (sem as fases nem o combo, nem o trailing A1 de 4 bytes): 0 = automático.
  data.resize(data.size() - 5 - 4);
  ASSERT_TRUE(decodeBasicAttackBroadcast(data, out));
  EXPECT_EQ(out.linkMs, 0);
  EXPECT_EQ(out.cancelMs, 0);
  EXPECT_EQ(out.comboStep, 255);
}

TEST(BasicComboProtocol, ComboStepTrailingAfterPhases) {
  BasicAttackBroadcastPayload p;
  p.sourcePlayerId = 7;
  p.castAnimPath = "/Game/A.A;/Game/B.B";
  p.linkMs = 470;
  p.comboStep = 4;
  auto data = encodeBasicAttackBroadcast(p);
  BasicAttackBroadcastPayload out;
  ASSERT_TRUE(decodeBasicAttackBroadcast(data, out));
  EXPECT_EQ(out.comboStep, 4);
  EXPECT_EQ(out.linkMs, 470);
  // F2 (sem o byte do combo nem o trailing A1 de 4 bytes): fases intactas, combo ausente.
  data.resize(data.size() - 4);
  data.pop_back();
  ASSERT_TRUE(decodeBasicAttackBroadcast(data, out));
  EXPECT_EQ(out.linkMs, 470);
  EXPECT_EQ(out.comboStep, 255);
}

TEST(BasicComboProtocol, CountPathsAndParseHitList) {
  EXPECT_EQ(countComboPaths(""), 0u);
  EXPECT_EQ(countComboPaths("/Game/A.A"), 1u);
  EXPECT_EQ(countComboPaths("/Game/A.A; /Game/B.B;;/Game/C.C,"), 3u);
  EXPECT_EQ(countComboPaths("a;b;c;d;e;f;g;h;i;j"), 8u);
  EXPECT_TRUE(parseComboHitList("").empty());
  const auto v = parseComboHitList("380, 330,x,,9999");
  ASSERT_EQ(v.size(), 5u);
  EXPECT_EQ(v[0], 380);
  EXPECT_EQ(v[1], 330);
  EXPECT_EQ(v[2], 0);     // inválido = usa o hit_window_ms
  EXPECT_EQ(v[3], 0);
  EXPECT_EQ(v[4], 3000);  // teto
  EXPECT_EQ(parseComboHitList(",330").size(), 2u);
}

TEST(StrikePhaseProtocol, SkillCastStrikeForcesAimBlock) {
  SkillCastBroadcastPayload p;
  p.sourcePlayerId = 3;
  p.skillId = 12;
  p.targetId = 44;
  p.castAnimPath = "/Game/S.S";
  p.hasStrike = true;
  p.contactMs = 300;
  p.linkMs = 420;
  p.cancelMs = 700;
  p.strikeFlags = kStrikeFlagSuperArmor;
  auto data = encodeSkillCastBroadcast(p);
  SkillCastBroadcastPayload out;
  ASSERT_TRUE(decodeSkillCastBroadcast(data, out));
  EXPECT_EQ(out.aimMode, 0);  // bloco da forma vai, mas sem forma
  EXPECT_TRUE(out.hasStrike);
  EXPECT_EQ(out.contactMs, 300);
  EXPECT_EQ(out.linkMs, 420);
  EXPECT_EQ(out.cancelMs, 700);
  EXPECT_EQ(out.strikeFlags, kStrikeFlagSuperArmor);
  // Sem fases e sem forma: frame curto de sempre.
  SkillCastBroadcastPayload legacy = p;
  legacy.hasStrike = false;
  auto shortData = encodeSkillCastBroadcast(legacy);
  EXPECT_EQ(shortData.size() + 33u, data.size());  // forma (26) + fases (7)
  ASSERT_TRUE(decodeSkillCastBroadcast(shortData, out));
  EXPECT_FALSE(out.hasStrike);
}

TEST(CombatFeelProtocol, ScopeResolvesAutoAndRestores) {
  EXPECT_FALSE(currentImpactFeel().any());
  {
    const ImpactFeelScope outer(resolveImpactFeel(-1.f, -1, 0.8f, 45));
    EXPECT_EQ(currentImpactFeel().shakeTenths, 8);
    EXPECT_EQ(currentImpactFeel().hitStopMs, 45);
    {
      const ImpactFeelScope inner(resolveImpactFeel(9.f, 500, 0.f, 0, kImpactFlagSourceNpc));
      EXPECT_EQ(currentImpactFeel().shakeTenths, 50);   // teto 5,0
      EXPECT_EQ(currentImpactFeel().hitStopMs, 200);    // teto 200 ms
      EXPECT_EQ(currentImpactFeel().flags, kImpactFlagSourceNpc);
    }
    EXPECT_EQ(currentImpactFeel().shakeTenths, 8);
    const ImpactFeelScope none(resolveImpactFeel(0.f, 0, 1.2f, 60));  // 0 configurado = sem sensação
    EXPECT_FALSE(currentImpactFeel().any());
  }
  EXPECT_FALSE(currentImpactFeel().any());
}
