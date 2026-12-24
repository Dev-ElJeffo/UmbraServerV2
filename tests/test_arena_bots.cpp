// test_arena_bots.cpp — regras puras dos bots da arena (etapa D1): visual do 117, atributos,
// rank automático e nível. Ver src/zone/BotRules.hpp.
#include <gtest/gtest.h>

#include "zone/ArenaRules.hpp"
#include "zone/BotRules.hpp"

using namespace Umbra::Zone;
using namespace Umbra::Zone::BotRules;

TEST(BotVisual, SlotStringsMapToUeEnum) {
  EXPECT_EQ(visualSlotToWire("head"), 1);
  EXPECT_EQ(visualSlotToWire("chest"), 2);
  EXPECT_EQ(visualSlotToWire("legs"), 3);
  EXPECT_EQ(visualSlotToWire("feet"), 4);
  EXPECT_EQ(visualSlotToWire("hands"), 5);
  EXPECT_EQ(visualSlotToWire("main_hand"), 6);
  EXPECT_EQ(visualSlotToWire("off_hand"), 7);
  EXPECT_EQ(visualSlotToWire("ring"), 0);  // sem malha no UE
  EXPECT_EQ(visualSlotToWire(""), 0);
}

TEST(BotVisual, ByClassBeatsDefaultAndLegacy) {
  const std::string json =
      R"({"default":[{"slot":"chest","path":"/Game/A.A"}],"by_class":{"3":[{"slot":"chest","path":"/Game/B.B"}]}})";
  auto mage = resolveItemVisual("chest", json, "/Game/Legacy.Legacy", 3);
  ASSERT_EQ(mage.size(), 1u);
  EXPECT_EQ(mage[0].path, "/Game/B.B");
  auto barb = resolveItemVisual("chest", json, "/Game/Legacy.Legacy", 1);
  ASSERT_EQ(barb.size(), 1u);
  EXPECT_EQ(barb[0].path, "/Game/A.A");
  auto legacy = resolveItemVisual("chest", "", "/Game/Legacy.Legacy", 1);
  ASSERT_EQ(legacy.size(), 1u);
  EXPECT_EQ(legacy[0].slot, "chest");
  EXPECT_TRUE(resolveItemVisual("none", "", "/Game/Legacy.Legacy", 1).empty());
}

TEST(BotVisual, ItemOfTheSameSlotWinsAndKeepsAllParts) {
  // Elmo (slot head) e peitoral que também desenha cabeça: na cabeça vence o elmo (prioridade 1).
  std::vector<EquippedItemRow> rows;
  rows.push_back({10, "chest",
                  R"({"default":[{"slot":"chest","path":"/Game/Top.Top"},{"slot":"chest","path":"/Game/Bottom.Bottom","material":"Bottom"},)"
                  R"({"slot":"head","path":"/Game/Hood.Hood","hide_hair":true}]})",
                  "", 7});
  rows.push_back({11, "head", R"({"default":[{"slot":"head","path":"/Game/Helm.Helm","hide_body_slots":"Hair; Ears,Hair",)"
                  R"("material":"/Game/M/MI_Red.MI_Red"}]})",
                  "", 2});
  const auto out = buildEquippedVisual(rows, 1);
  ASSERT_EQ(out.size(), 3u);
  // Ordem por slot: head (1) antes de chest (2).
  EXPECT_EQ(out[0].equipSlot, 1);
  EXPECT_EQ(out[0].meshPath, "/Game/Helm.Helm");
  EXPECT_EQ(out[0].flags, 0);
  EXPECT_EQ(out[0].refinementLevel, 2);
  EXPECT_EQ(out[0].hideBodySlots, "Hair,Ears");
  EXPECT_EQ(out[0].materialPath, "/Game/M/MI_Red.MI_Red");
  EXPECT_EQ(out[1].equipSlot, 2);
  EXPECT_EQ(out[1].meshPath, "/Game/Top.Top");
  EXPECT_EQ(out[2].meshPath, "/Game/Bottom.Bottom");
  EXPECT_EQ(out[2].refinementLevel, 7);
  // Sem material, ou material fora de /Game/ → vazio (o da malha).
  EXPECT_TRUE(out[1].materialPath.empty());
  EXPECT_TRUE(out[2].materialPath.empty());
}

TEST(BotVisual, AtMostSixPartsPerSlot) {
  std::string parts;
  for (int i = 0; i < 9; ++i) {
    if (!parts.empty()) parts += ",";
    parts += R"({"slot":"legs","path":"/Game/P)" + std::to_string(i) + R"(.P"})";
  }
  std::vector<EquippedItemRow> rows{{1, "legs", "{\"default\":[" + parts + "]}", "", 0}};
  const auto out = buildEquippedVisual(rows, 1);
  EXPECT_EQ(out.size(), kMaxVisualPartsPerSlot);
}

TEST(BotStats, SplitIsExactAndFollowsWeights) {
  const auto s = splitStatPoints(490, 60, 0, 0, 30, 10);
  EXPECT_EQ(s.sum(), 490u);
  EXPECT_EQ(s.str, 294u);
  EXPECT_EQ(s.vit, 147u);
  EXPECT_EQ(s.luck, 49u);
  EXPECT_EQ(s.dex, 0u);
  // Sobras: 10 pontos em 3 pesos iguais = 4/3/3.
  const auto r = splitStatPoints(10, 1, 1, 1, 0, 0);
  EXPECT_EQ(r.sum(), 10u);
  EXPECT_EQ(r.str, 4u);
  EXPECT_EQ(r.dex, 3u);
  EXPECT_EQ(r.intel, 3u);
  // Sem peso: divisão igual.
  const auto e = splitStatPoints(12, 0, 0, 0, 0, 0);
  EXPECT_EQ(e.sum(), 12u);
  EXPECT_EQ(e.str, 3u);
  EXPECT_EQ(e.luck, 2u);
}

TEST(BotSkills, AutoRankByLevel) {
  EXPECT_EQ(autoSkillRank(4, 5, 3, 10), 0);   // ainda não aprendeu
  EXPECT_EQ(autoSkillRank(5, 5, 3, 10), 1);
  EXPECT_EQ(autoSkillRank(10, 5, 3, 10), 2);  // 1 + 5/3
  EXPECT_EQ(autoSkillRank(50, 1, 3, 10), 10); // teto max_rank
  EXPECT_EQ(autoSkillRank(20, 1, 0, 5), 5);   // passo 0 vira 1
}

TEST(BotLevel, MirrorFixedAndClamp) {
  EXPECT_EQ(resolveBotLevel(false, 20, 5, {30, 40}, 50), 20);
  EXPECT_EQ(resolveBotLevel(true, 20, 0, {30, 41}, 50), 36);  // média 35,5 arredonda para 36
  EXPECT_EQ(resolveBotLevel(true, 20, -3, {30}, 50), 27);
  EXPECT_EQ(resolveBotLevel(true, 20, 0, {}, 50), 20);  // sem humanos = fixo
  EXPECT_EQ(resolveBotLevel(true, 20, 30, {45}, 50), 50);
  EXPECT_EQ(resolveBotLevel(false, 0, 0, {}, 50), 1);
}

// ---------------- rodízio e refino do kit ----------------

namespace {
// 2 classes x 2 perfis x 2 bots. Perfil = classe * 10 + conjunto.
std::vector<RotationCandidate> rotationPool() {
  std::vector<RotationCandidate> pool;
  uint32_t id = 1;
  for (uint32_t cls : {1u, 2u}) {
    for (uint32_t set : {1u, 2u}) {
      for (int i = 0; i < 2; ++i) pool.push_back({id++, cls, cls * 10 + set, 0});
    }
  }
  return pool;
}
// Uma partida: escolhe, carimba e devolve os perfis escolhidos.
std::vector<RotationCandidate> playRound(std::vector<RotationCandidate>& pool, size_t count, uint64_t& seq) {
  RotationHistory history;
  for (const auto& b : pool) {
    history.byClass[b.classId] = std::max(history.byClass[b.classId], b.lastUsed);
    history.byProfile[b.profileId] = std::max(history.byProfile[b.profileId], b.lastUsed);
  }
  std::vector<RotationCandidate> out;
  for (size_t i : pickByRotation(pool, history, count)) {
    pool[i].lastUsed = ++seq;
    out.push_back(pool[i]);
  }
  return out;
}
}  // namespace

TEST(BotRotation, OneBotMatchesAlternateClassThenSetThenBot) {
  auto pool = rotationPool();
  uint64_t seq = 0;
  std::vector<uint32_t> profiles;
  std::vector<uint32_t> bots;
  for (int round = 0; round < 8; ++round) {
    const auto picked = playRound(pool, 1, seq);
    ASSERT_EQ(picked.size(), 1u);
    profiles.push_back(picked[0].profileId);
    bots.push_back(picked[0].playerId);
  }
  EXPECT_EQ(profiles, (std::vector<uint32_t>{11, 21, 12, 22, 11, 21, 12, 22}));
  std::sort(bots.begin(), bots.end());
  EXPECT_EQ(std::unique(bots.begin(), bots.end()), bots.end());  // ninguém repete antes de todos jogarem
}

TEST(BotRotation, SameMatchSpreadsClassesAndSets) {
  auto pool = rotationPool();
  uint64_t seq = 0;
  const auto picked = playRound(pool, 4, seq);
  ASSERT_EQ(picked.size(), 4u);
  std::vector<uint32_t> profiles;
  for (const auto& p : picked) profiles.push_back(p.profileId);
  std::sort(profiles.begin(), profiles.end());
  EXPECT_EQ(profiles, (std::vector<uint32_t>{11, 12, 21, 22}));
}

TEST(BotRotation, ReturnsWhatExistsWhenShort) {
  EXPECT_TRUE(pickByRotation({}, {}, 3).empty());
  EXPECT_EQ(pickByRotation({{1, 1, 11, 0}, {2, 1, 11, 0}}, {}, 5).size(), 2u);
}

TEST(BotKit, RefineBonusMatchesPlayerRefine) {
  const auto bonus = nlohmann::json::parse(refineBonusJson(R"({"attack": 200, "dodge": 3, "movement": 1})", 1.3));
  EXPECT_EQ(bonus.value("attack", 0), 60);
  EXPECT_EQ(bonus.value("dodge", 0), 1);
  EXPECT_FALSE(bonus.contains("movement"));  // 0,3 arredonda para 0
  EXPECT_EQ(refineBonusJson(R"({"attack": 200})", 1.0), "{}");
  EXPECT_EQ(refineBonusJson("", 1.5), "{}");
}

// ---------------- D2: cérebro (BotBrainRules.hpp) ----------------
#include "zone/BotBrainRules.hpp"

using namespace Umbra::Zone::BotBrain;

TEST(BotBrainTarget, PoliciesPickTheRightEnemy) {
  std::vector<TargetCandidate> c{{1, 300.f, 0.9f, false, 0}, {2, 800.f, 0.2f, true, 0}, {3, 500.f, 0.5f, false, 4}};
  EXPECT_EQ(pickTarget(TargetPolicy::Nearest, c, 0, 0.f, 0.9f), 1u);
  EXPECT_EQ(pickTarget(TargetPolicy::LowestHp, c, 0, 0.f, 0.9f), 2u);
  EXPECT_EQ(pickTarget(TargetPolicy::HealerFirst, c, 0, 0.f, 0.9f), 2u);
  EXPECT_EQ(pickTarget(TargetPolicy::Threat, c, 0, 0.f, 0.9f), 3u);
  EXPECT_EQ(pickTarget(TargetPolicy::Nearest, {}, 1, 0.f, 0.9f), 0u);
}

TEST(BotBrainTarget, FocusKeepsTheCurrentTargetUnlessClearlyWorse) {
  // Atual a 400, melhor a 300: com foco alto (folga 0,45*400) não troca; sem foco troca.
  std::vector<TargetCandidate> c{{1, 300.f, 1.f, false, 0}, {2, 400.f, 1.f, false, 0}};
  EXPECT_EQ(pickTarget(TargetPolicy::Nearest, c, 2, 0.9f, 0.99f), 2u);
  EXPECT_EQ(pickTarget(TargetPolicy::Nearest, c, 2, 0.f, 0.99f), 1u);
  // Atual a 1200 contra 300: troca mesmo com foco alto.
  std::vector<TargetCandidate> far{{1, 300.f, 1.f, false, 0}, {2, 1200.f, 1.f, false, 0}};
  EXPECT_EQ(pickTarget(TargetPolicy::Nearest, far, 2, 0.9f, 0.99f), 1u);
  // Sorteio abaixo de foco/2: nem reavalia.
  EXPECT_EQ(pickTarget(TargetPolicy::Nearest, far, 2, 0.9f, 0.1f), 2u);
  // Alvo atual sumiu: pega o melhor.
  EXPECT_EQ(pickTarget(TargetPolicy::Nearest, c, 9, 0.9f, 0.99f), 1u);
}

TEST(BotBrainAim, LeadPointFollowsVelocity) {
  float x = 0.f, y = 0.f;
  // Alvo a 1000 cm, andando 500 cm/s de lado; projétil 2000 cm/s, sem cast: t exato = 0,516 s (y = 258).
  leadPoint(0.f, 0.f, 1000.f, 0.f, 0.f, 500.f, 2000.f, 0.f, x, y);
  EXPECT_NEAR(x, 1000.f, 0.1f);
  EXPECT_NEAR(y, 258.2f, 2.f);
  // Instantâneo com cast de 1 s: anda 500.
  leadPoint(0.f, 0.f, 1000.f, 0.f, 0.f, 500.f, 0.f, 1.f, x, y);
  EXPECT_NEAR(y, 500.f, 0.1f);
  // Parado: o próprio alvo.
  leadPoint(0.f, 0.f, 700.f, 300.f, 0.f, 0.f, 1800.f, 0.5f, x, y);
  EXPECT_NEAR(x, 700.f, 0.01f);
  EXPECT_NEAR(y, 300.f, 0.01f);
}

TEST(BotBrainDodge, ShapesAndEscapeDirection) {
  Threat line;
  line.aimMode = 3;  // LINE saindo de (0,0) para +X, 1000 x 200
  line.length = 1000.f;
  line.width = 200.f;
  EXPECT_TRUE(threatCovers(line, 500.f, 50.f, 55.f));
  EXPECT_FALSE(threatCovers(line, 500.f, 200.f, 55.f));
  EXPECT_NEAR(dodgeYaw(line, 500.f, 50.f), 90.f, 0.01f);    // está à esquerda (+Y): sai para +Y
  EXPECT_NEAR(dodgeYaw(line, 500.f, -50.f), -90.f, 0.01f);
  Threat circle;
  circle.aimMode = 1;
  circle.ox = 100.f;
  circle.oy = 100.f;
  circle.radius = 300.f;
  EXPECT_TRUE(threatCovers(circle, 300.f, 100.f, 55.f));
  EXPECT_FALSE(threatCovers(circle, 500.f, 100.f, 55.f));
  EXPECT_NEAR(dodgeYaw(circle, 300.f, 100.f), 0.f, 0.01f);  // para longe do centro
  Threat cone;
  cone.aimMode = 5;
  cone.length = 600.f;
  cone.angleDeg = 60.f;
  EXPECT_TRUE(threatCovers(cone, 400.f, 50.f, 40.f));
  EXPECT_FALSE(threatCovers(cone, 0.f, 400.f, 40.f));
  Threat classic;
  classic.aimMode = 0;
  EXPECT_FALSE(threatCovers(classic, 0.f, 0.f, 55.f));
}

TEST(BotBrainRole, RangeAndReaction) {
  EXPECT_TRUE(isRangedKit(600.f, {}));
  EXPECT_FALSE(isRangedKit(200.f, {300.f, 250.f}));
  EXPECT_TRUE(isRangedKit(200.f, {800.f, 900.f, 300.f}));
  EXPECT_NEAR(desiredRange(false, 250.f, {}, 0.f), 175.f, 0.01f);
  EXPECT_NEAR(desiredRange(true, 600.f, {1000.f}, 0.f), 800.f, 0.01f);
  EXPECT_NEAR(desiredRange(true, 600.f, {5000.f}, 0.f), 900.f, 0.01f);
  EXPECT_NEAR(desiredRange(true, 600.f, {}, 650.f), 650.f, 0.01f);
  EXPECT_EQ(jitteredReactionMs(400, 0.f), 280);
  EXPECT_EQ(jitteredReactionMs(400, 1.f), 520);
}

// ---------------- D4: bots na fila e treino ----------------

namespace {
Umbra::Zone::ArenaRules::QueueGroup qg(uint64_t id, uint8_t size, int32_t rating, int64_t waitedMs) {
  Umbra::Zone::ArenaRules::QueueGroup g;
  g.queueId = id;
  g.size = size;
  g.rating = rating;
  g.waitedMs = waitedMs;
  return g;
}
}  // namespace

TEST(ArenaBotFill, WaitsUntilFillTime) {
  using namespace Umbra::Zone::ArenaRules;
  BotFillPlan plan;
  EXPECT_FALSE(planBotFill({qg(1, 1, 1500, 59000)}, 1, 60000, plan));
  EXPECT_FALSE(planBotFill({qg(1, 1, 1500, 999999)}, 1, 0, plan));  // 0 = nunca completa
  ASSERT_TRUE(planBotFill({qg(1, 1, 1500, 60000)}, 1, 60000, plan));
  EXPECT_EQ(plan.humansA, std::vector<size_t>({0}));
  EXPECT_EQ(plan.humanCount, 1);
  EXPECT_EQ(plan.botsA, 0);
  EXPECT_EQ(plan.botsB, 1);
}

TEST(ArenaBotFill, AnchorPullsOtherEntriesIntoTeamA) {
  using namespace Umbra::Zone::ArenaRules;
  BotFillPlan plan;
  // 3x3: âncora solo (esperou), grupo de 3 não cabe, grupo de 2 cabe; o time A fecha com 3 humanos.
  ASSERT_TRUE(planBotFill({qg(1, 1, 1500, 90000), qg(2, 3, 1600, 5000), qg(3, 2, 1400, 1000)}, 3, 60000, plan));
  EXPECT_EQ(plan.humansA, std::vector<size_t>({0, 2}));
  EXPECT_EQ(plan.humanCount, 3);
  EXPECT_EQ(plan.botsA, 0);
  EXPECT_EQ(plan.botsB, 3);
  EXPECT_EQ(botReferenceRating({qg(1, 1, 1500, 0), qg(2, 3, 1600, 0), qg(3, 2, 1400, 0)}, plan.humansA, 1500),
            1433);  // (1500 + 2 * 1400) / 3
}

TEST(ArenaBotFill, SkipsEntriesThatDoNotFitAsAnchor) {
  using namespace Umbra::Zone::ArenaRules;
  BotFillPlan plan;
  // 1x1: grupo de 3 (inválido no modo) esperou mais, mas a âncora é o solo.
  ASSERT_TRUE(planBotFill({qg(1, 3, 1500, 120000), qg(2, 1, 1500, 70000)}, 1, 60000, plan));
  EXPECT_EQ(plan.humansA, std::vector<size_t>({1}));
  EXPECT_FALSE(planBotFill({}, 3, 60000, plan));
}

TEST(ArenaBotFill, TrainingFillsBothSides) {
  using namespace Umbra::Zone::ArenaRules;
  BotFillPlan plan;
  ASSERT_TRUE(planTraining(5, 2, plan));
  EXPECT_EQ(plan.humanCount, 2);
  EXPECT_EQ(plan.botsA, 3);
  EXPECT_EQ(plan.botsB, 5);
  ASSERT_TRUE(planTraining(1, 1, plan));
  EXPECT_EQ(plan.botsA, 0);
  EXPECT_EQ(plan.botsB, 1);
  EXPECT_FALSE(planTraining(1, 2, plan));
  EXPECT_FALSE(planTraining(2, 1, plan));
  EXPECT_EQ(botReferenceRating({}, {}, 1500), 1500);
}

// ---- A12: guarda e parry dos bots (BotBrainRules::planGuard) ----

TEST(BotGuard, NoGuardWhenRollFailsOrReactionIsLate) {
  using Umbra::Zone::BotBrain::planGuard;
  // Sorteio acima da chance: não ergue.
  EXPECT_FALSE(planGuard(0, 600, 100, true, 0.4f, 0.2f, 150, 0.5f, 0.f, 0.f).go);
  // Reação chega depois do golpe (menos de 30 ms de folga): não ergue.
  EXPECT_FALSE(planGuard(0, 300, 280, true, 1.f, 0.f, 150, 0.f, 0.f, 0.f).go);
}

TEST(BotGuard, ParryLandsInsideTheWindow) {
  using Umbra::Zone::BotBrain::planGuard;
  const auto g = planGuard(0, 800, 100, true, 1.f, 1.f, 150, 0.f, 0.f, 0.5f);
  ASSERT_TRUE(g.go);
  EXPECT_TRUE(g.parry);
  EXPECT_LE(800 - g.raiseAtMs, 150);  // dentro da janela do parry
  EXPECT_GT(800 - g.raiseAtMs, 0);
  EXPECT_GT(g.releaseAtMs, 800);
}

TEST(BotGuard, BlockRaisesEarlierAndImpreciseRaisesOnReaction) {
  using Umbra::Zone::BotBrain::planGuard;
  // Bloqueio: 200-450 ms antes do impacto, nunca antes da reação.
  const auto b = planGuard(0, 1000, 100, true, 1.f, 0.f, 150, 0.f, 0.9f, 0.f);
  ASSERT_TRUE(b.go);
  EXPECT_FALSE(b.parry);
  EXPECT_EQ(b.raiseAtMs, 800);
  // Hora estimada (projétil/forma): ergue assim que reage, sem parry, e segura mais.
  const auto i = planGuard(0, 1000, 120, false, 1.f, 1.f, 150, 0.f, 0.f, 0.f);
  ASSERT_TRUE(i.go);
  EXPECT_FALSE(i.parry);
  EXPECT_EQ(i.raiseAtMs, 120);
  EXPECT_EQ(i.releaseAtMs, 1400);
  // Reação tardia mas ainda antes do golpe: ergue na hora em que reage, dentro da janela.
  const auto late = planGuard(0, 400, 350, true, 1.f, 1.f, 100, 0.f, 0.f, 1.f);
  ASSERT_TRUE(late.go);
  EXPECT_EQ(late.raiseAtMs, 350);
  EXPECT_TRUE(late.parry);
}
