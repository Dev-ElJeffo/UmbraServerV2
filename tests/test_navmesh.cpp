// test_navmesh.cpp — NavGeoFormat, NavMeshBuilder, NavMeshService, NpcNavigator e MobSlots (GUIA_NAVMESH_UE561.md §7, §10, §11).
//
// Cenário: chão de 20 x 20 m (x e y de -1000 a 1000, z = 50) com um "rio" sem chão de 2 m de largura
// (y de -100 a 100) que vai de x = -1000 até x = 600. Do lado de baixo para o de cima só se passa
// contornando pela ponta do rio (x > 600).
#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

#include "zone/nav/NavGeoFormat.hpp"
#include "zone/nav/NavMeshBuilder.hpp"
#include "zone/nav/NavMeshService.hpp"
#include "zone/nav/MobSlots.hpp"
#include "zone/nav/NpcNavigator.hpp"

using namespace Umbra::Zone::Nav;

namespace {

constexpr float kFloorZ = 50.f;

NavGeo makeRiverMap(const std::string& name = "Lvl_TestRiver") {
  NavGeo g;
  g.levelName = name;
  g.agent = NavAgentParams{35.f, 144.f, 35.f, 44.f, 25.f, 10.f};
  for (int ix = -10; ix < 10; ++ix) {
    for (int iy = -10; iy < 10; ++iy) {
      const float x0 = static_cast<float>(ix) * 100.f;
      const float y0 = static_cast<float>(iy) * 100.f;
      if ((iy == -1 || iy == 0) && x0 < 600.f) continue;  // o rio
      const uint32_t base = static_cast<uint32_t>(g.verts.size() / 3);
      const float quad[4][3] = {{x0, y0, kFloorZ},
                                {x0 + 100.f, y0, kFloorZ},
                                {x0 + 100.f, y0 + 100.f, kFloorZ},
                                {x0, y0 + 100.f, kFloorZ}};
      for (const auto& v : quad) g.verts.insert(g.verts.end(), v, v + 3);
      const uint32_t tris[6] = {base, base + 1, base + 2, base, base + 2, base + 3};
      g.tris.insert(g.tris.end(), tris, tris + 6);
      g.areas.push_back(63);
      g.areas.push_back(63);
    }
  }
  return g;
}

std::filesystem::path tempDir(const std::string& leaf) {
  auto dir = std::filesystem::temp_directory_path() / ("umbra_nav_test_" + leaf);
  std::filesystem::remove_all(dir);
  std::filesystem::create_directories(dir);
  return dir;
}

}  // namespace

TEST(NavMesh, GeoFormatRoundTripAndValidation) {
  const NavGeo g = makeRiverMap();
  const auto bytes = NavGeoFile::encode(g);
  NavGeo back;
  std::string err;
  ASSERT_TRUE(NavGeoFile::decode(bytes.data(), bytes.size(), back, err)) << err;
  EXPECT_EQ(back.levelName, g.levelName);
  EXPECT_EQ(back.verts, g.verts);
  EXPECT_EQ(back.tris, g.tris);
  EXPECT_EQ(back.areas, g.areas);
  EXPECT_FLOAT_EQ(back.agent.cellSize, 25.f);

  auto badMagic = bytes;
  badMagic[0] = 'X';
  EXPECT_FALSE(NavGeoFile::decode(badMagic.data(), badMagic.size(), back, err));

  NavGeo badIndex = g;
  badIndex.tris[0] = 999999;
  const auto badBytes = NavGeoFile::encode(badIndex);
  EXPECT_FALSE(NavGeoFile::decode(badBytes.data(), badBytes.size(), back, err));

  auto truncated = bytes;
  truncated.resize(truncated.size() - 10);
  EXPECT_FALSE(NavGeoFile::decode(truncated.data(), truncated.size(), back, err));
}

TEST(NavMesh, ResolveDirWalksUpParents) {
  const auto root = tempDir("resolve");
  std::filesystem::create_directories(root / "data" / "navmesh");
  std::filesystem::create_directories(root / "build" / "bin" / "Release");
  const auto old = std::filesystem::current_path();
  std::filesystem::current_path(root / "build" / "bin" / "Release");
  const std::string resolved = NavMeshService::resolveDir("data/navmesh");
  std::filesystem::current_path(old);
  EXPECT_TRUE(std::filesystem::equivalent(resolved, root / "data" / "navmesh"));
  EXPECT_EQ(NavMeshService::resolveDir("nao/existe/navmesh"), "nao/existe/navmesh");
  std::filesystem::remove_all(root);
}

TEST(NavMesh, LevelNameFromPath) {
  EXPECT_EQ(NavMeshService::levelNameFromPath("/Game/Maps/Arena/Lvl_Arena_Ring01.Lvl_Arena_Ring01"),
            "Lvl_Arena_Ring01");
  EXPECT_EQ(NavMeshService::levelNameFromPath("/Game/Maps/Lvl_Tutorial_"), "Lvl_Tutorial_");
  EXPECT_EQ(NavMeshService::levelNameFromPath("Lvl_X"), "Lvl_X");
}

TEST(NavMesh, PathGoesAroundTheRiver) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;

  const NavVec3 from{-800.f, -500.f, kFloorZ};
  const NavVec3 to{-800.f, 500.f, kFloorZ};
  const auto path = nav.findPath("Lvl_TestRiver", from, to);
  ASSERT_TRUE(path.ok);
  EXPECT_FALSE(path.partial);
  ASSERT_GT(path.points.size(), 2u);  // em linha reta seriam só 2 pontos
  bool wentAround = false;
  for (const auto& p : path.points) wentAround = wentAround || p.x > 550.f;
  EXPECT_TRUE(wentAround);
  EXPECT_NEAR(path.points.front().x, from.x, 30.f);
  EXPECT_NEAR(path.points.front().y, from.y, 30.f);
  EXPECT_NEAR(path.points.back().x, to.x, 30.f);
  EXPECT_NEAR(path.points.back().y, to.y, 30.f);
}

TEST(NavMesh, GroundZAndHoles) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  float z = 0.f;
  ASSERT_TRUE(nav.groundZ("Lvl_TestRiver", 0.f, -500.f, kFloorZ + 80.f, z));
  EXPECT_NEAR(z, kFloorZ, 12.f);  // tolerância de ~1 célula de altura
  EXPECT_FALSE(nav.groundZ("Lvl_TestRiver", -500.f, 0.f, kFloorZ, z));  // dentro do rio
  EXPECT_FALSE(nav.groundZ("Lvl_TestRiver", 5000.f, 0.f, kFloorZ, z));  // fora do mapa
  EXPECT_FALSE(nav.groundZ("Lvl_NaoExiste", 0.f, 0.f, 0.f, z));         // level sem malha
}

TEST(NavMesh, LineOfSight) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  EXPECT_FALSE(nav.hasLineOfSight("Lvl_TestRiver", {-800.f, -500.f, kFloorZ}, {-800.f, 500.f, kFloorZ}));
  EXPECT_TRUE(nav.hasLineOfSight("Lvl_TestRiver", {-800.f, -500.f, kFloorZ}, {800.f, -500.f, kFloorZ}));
  EXPECT_TRUE(nav.hasLineOfSight("Lvl_TestRiver", {800.f, -500.f, kFloorZ}, {800.f, 500.f, kFloorZ}));
}

TEST(NavMesh, OffsetOfInstanceCopy) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  const NavVec3 off{100000.f, -50000.f, 300.f};
  const auto path = nav.findPath("Lvl_TestRiver", {off.x - 800.f, off.y - 500.f, off.z + kFloorZ},
                                 {off.x - 800.f, off.y + 500.f, off.z + kFloorZ}, off);
  ASSERT_TRUE(path.ok);
  ASSERT_GT(path.points.size(), 2u);
  EXPECT_NEAR(path.points.back().x, off.x - 800.f, 30.f);
  EXPECT_NEAR(path.points.back().y, off.y + 500.f, 30.f);
  float z = 0.f;
  ASSERT_TRUE(nav.groundZ("Lvl_TestRiver", off.x, off.y - 500.f, off.z + kFloorZ, z, off));
  EXPECT_NEAR(z, off.z + kFloorZ, 12.f);
}

TEST(NavMesh, RandomPointStaysNearAndOnGround) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  const NavVec3 center{0.f, -500.f, kFloorZ};
  for (int i = 0; i < 20; ++i) {
    NavVec3 p;
    ASSERT_TRUE(nav.randomPointAround("Lvl_TestRiver", center, 300.f, p));
    EXPECT_LE(std::hypot(p.x - center.x, p.y - center.y), 300.f + 1.f);
    float z = 0.f;
    EXPECT_TRUE(nav.groundZ("Lvl_TestRiver", p.x, p.y, p.z, z));
  }
}

TEST(NavMesh, CacheRoundTripAndInvalidation) {
  const NavGeo g = makeRiverMap();
  NavBuildStats built;
  std::string err;
  auto mesh = buildNavMesh(g, built, err);
  ASSERT_TRUE(mesh) << err;
  EXPECT_GT(built.tiles, 0);
  EXPECT_GT(built.polys, 0);

  const auto dir = tempDir("cache");
  const std::string path = (dir / "Lvl_TestRiver.navbin").string();
  const uint64_t hash = navSourceHash(NavGeoFile::encode(g));
  ASSERT_TRUE(saveNavCache(path, *mesh, hash, err)) << err;

  NavBuildStats loaded;
  auto again = loadNavCache(path, hash, loaded, err);
  ASSERT_TRUE(again) << err;
  EXPECT_TRUE(loaded.fromCache);
  EXPECT_EQ(loaded.tiles, built.tiles);
  EXPECT_EQ(loaded.polys, built.polys);

  NavBuildStats stale;
  EXPECT_FALSE(loadNavCache(path, hash + 1, stale, err));  // .navgeo mudou = remonta
  std::filesystem::remove_all(dir);
}

TEST(NavMesh, ServiceLoadsFromDirectoryAndWritesCache) {
  const auto dir = tempDir("dir");
  const NavGeo g = makeRiverMap("Lvl_TestDir");
  ASSERT_TRUE(NavGeoFile::writeFile((dir / "Lvl_TestDir.navgeo").string(), NavGeoFile::encode(g)));

  NavMeshService::Settings s;
  s.dir = dir.string();
  {
    NavMeshService nav(s);
    std::string err;
    ASSERT_TRUE(nav.loadNow("Lvl_TestDir", err)) << err;
    EXPECT_TRUE(nav.has("Lvl_TestDir"));
    EXPECT_TRUE(std::filesystem::exists(dir / "Lvl_TestDir.navbin"));
    EXPECT_FALSE(nav.statusJson()["meshes"][0]["from_cache"].get<bool>());
  }
  {
    NavMeshService nav(s);
    std::string err;
    ASSERT_TRUE(nav.loadNow("Lvl_TestDir", err)) << err;
    EXPECT_TRUE(nav.statusJson()["meshes"][0]["from_cache"].get<bool>());
    const auto path = nav.findPath("Lvl_TestDir", {-800.f, -500.f, kFloorZ}, {-800.f, 500.f, kFloorZ});
    EXPECT_TRUE(path.ok);
  }
  std::filesystem::remove_all(dir);
}

// ---- N2: movimento dos mobs ----

TEST(NavMesh, MoveAlongSurfaceStopsAtRiverBank) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  NavVec3 out;
  // Andar para dentro do rio: para na margem (y = -100), no chão.
  ASSERT_TRUE(nav.moveAlongSurface("Lvl_TestRiver", {-500.f, -500.f, kFloorZ}, {-500.f, 0.f, kFloorZ}, out));
  EXPECT_NEAR(out.y, -100.f, 30.f);
  EXPECT_NEAR(out.x, -500.f, 30.f);
  EXPECT_NEAR(out.z, kFloorZ, 12.f);
  // Passo livre: chega onde pediu.
  ASSERT_TRUE(nav.moveAlongSurface("Lvl_TestRiver", {-500.f, -500.f, kFloorZ}, {-400.f, -600.f, kFloorZ}, out));
  EXPECT_NEAR(out.x, -400.f, 5.f);
  EXPECT_NEAR(out.y, -600.f, 5.f);
  EXPECT_FALSE(nav.moveAlongSurface("Lvl_NaoExiste", {0.f, 0.f, 0.f}, {10.f, 0.f, 0.f}, out));
}

// §12: deslocamento forçado (knockback, investida, dash) de bot/NPC para na borda, sem deslizar.
TEST(NavMesh, ClampStraightMoveStopsAtRiverBank) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  NavVec3 out;
  // Empurrado na diagonal para dentro do rio: para na margem (y ~ -100) e NÃO desliza ao longo dela.
  ASSERT_TRUE(nav.clampStraightMove("Lvl_TestRiver", {-500.f, -500.f, kFloorZ}, {-100.f, 300.f, kFloorZ}, out));
  EXPECT_LT(out.y, -90.f);
  EXPECT_GT(out.y, -180.f);
  EXPECT_NEAR(out.x, -500.f + (out.y + 500.f) * 0.5f, 25.f);  // continua na reta original
  EXPECT_NEAR(out.z, kFloorZ, 12.f);
  // Caminho livre: chega onde pediu.
  ASSERT_TRUE(nav.clampStraightMove("Lvl_TestRiver", {-500.f, -500.f, kFloorZ}, {-200.f, -700.f, kFloorZ}, out));
  EXPECT_NEAR(out.x, -200.f, 5.f);
  EXPECT_NEAR(out.y, -700.f, 5.f);
  // Já do outro lado da ponta do rio (x > 600) o caminho é livre.
  ASSERT_TRUE(nav.clampStraightMove("Lvl_TestRiver", {800.f, -500.f, kFloorZ}, {800.f, 500.f, kFloorZ}, out));
  EXPECT_NEAR(out.y, 500.f, 5.f);
  // Partida longe da malha ou level sem malha: false (quem chamou mantém o destino antigo).
  EXPECT_FALSE(nav.clampStraightMove("Lvl_TestRiver", {-500.f, 0.f, kFloorZ}, {-500.f, 500.f, kFloorZ}, out));
  EXPECT_FALSE(nav.clampStraightMove("Lvl_NaoExiste", {0.f, 0.f, 0.f}, {10.f, 0.f, 0.f}, out));
}

TEST(NavMesh, NpcNavigatorWalksAroundTheRiver) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  NavContext ctx;
  ctx.service = &nav;
  ctx.level = "Lvl_TestRiver";
  ctx.ready = true;
  NpcNavState st;
  NavVec3 pos{-800.f, -500.f, kFloorZ};
  const NavVec3 goal{-800.f, 500.f, kFloorZ};
  auto now = std::chrono::steady_clock::now();
  bool arrived = false;
  bool enteredRiver = false;
  float maxX = pos.x;
  for (int tick = 0; tick < 400 && !arrived; ++tick) {
    const NavStepResult r = advanceTowards(ctx, st, pos, goal, 50.f, now);
    ASSERT_TRUE(r.handled);
    // Nenhum passo pode ir mais longe que o tamanho do passo.
    EXPECT_LE(std::hypot(r.pos.x - pos.x, r.pos.y - pos.y), 50.5f);
    pos = r.pos;
    maxX = std::max(maxX, pos.x);
    enteredRiver = enteredRiver || (std::fabs(pos.y) < 95.f && pos.x < 595.f);
    arrived = r.arrived;
    now += std::chrono::milliseconds(50);
  }
  EXPECT_TRUE(arrived);
  EXPECT_FALSE(enteredRiver);
  EXPECT_GT(maxX, 550.f);  // contornou pela ponta do rio
  EXPECT_NEAR(pos.x, goal.x, 30.f);
  EXPECT_NEAR(pos.y, goal.y, 30.f);
  EXPECT_NEAR(pos.z, kFloorZ, 12.f);
}

TEST(NavMesh, NpcNavigatorRepathsWhenGoalMoves) {
  NavMeshService nav(NavMeshService::Settings{});
  std::string err;
  ASSERT_TRUE(nav.loadFromGeo(makeRiverMap(), err)) << err;
  NavContext ctx{&nav, "Lvl_TestRiver", {}, true};
  NpcNavState st;
  auto now = std::chrono::steady_clock::now();
  const NavVec3 pos{-800.f, -500.f, kFloorZ};
  // Alvo do mesmo lado: linha de visão livre, caminho reto (2 pontos).
  ASSERT_TRUE(advanceTowards(ctx, st, pos, {800.f, -500.f, kFloorZ}, 10.f, now).handled);
  EXPECT_EQ(st.path.size(), 2u);
  // Alvo andou pouco e cedo: mantém o caminho.
  ASSERT_TRUE(advanceTowards(ctx, st, pos, {800.f, -480.f, kFloorZ}, 10.f, now).handled);
  EXPECT_NEAR(st.goal.y, -500.f, 0.1f);
  // Alvo foi para o outro lado do rio, depois do intervalo: recalcula contornando.
  now += std::chrono::milliseconds(400);
  ASSERT_TRUE(advanceTowards(ctx, st, pos, {-800.f, 500.f, kFloorZ}, 10.f, now).handled);
  EXPECT_GT(st.path.size(), 2u);
  EXPECT_NEAR(st.goal.y, 500.f, 0.1f);
}

TEST(NavMesh, NpcNavigatorWithoutMeshFallsBack) {
  NavMeshService nav(NavMeshService::Settings{});
  NpcNavState st;
  const auto now = std::chrono::steady_clock::now();
  NavContext notReady{&nav, "Lvl_TestRiver", {}, false};
  EXPECT_FALSE(advanceTowards(notReady, st, {0.f, 0.f, 0.f}, {100.f, 0.f, 0.f}, 10.f, now).handled);
  NavContext missing{&nav, "Lvl_NaoExiste", {}, true};
  EXPECT_FALSE(advanceTowards(missing, st, {0.f, 0.f, 0.f}, {100.f, 0.f, 0.f}, 10.f, now).handled);
  NavVec3 out;
  EXPECT_FALSE(slideTo(missing, {0.f, 0.f, 0.f}, {10.f, 0.f, 0.f}, out));
}

// ---- Vagas em volta do alvo (§11) ----

namespace {
bool targetAtOrigin(uint32_t, uint32_t targetId, float& x, float& y) {
  if (targetId != 7) return false;
  x = 0.f;
  y = 0.f;
  return true;
}
float slotDist(const SlotAssign& a, const SlotAssign& b) { return std::hypot(a.x - b.x, a.y - b.y); }
}  // namespace

TEST(MobSlots, SingleMobKeepsItsAngle) {
  std::vector<SlotInput> mobs{{1, 0, 7, 300.f, 300.f, 45.f, 135.f}};
  const auto slots = computeMobSlots(mobs, targetAtOrigin);
  ASSERT_EQ(slots.size(), 1u);
  const auto& a = slots.at(1);
  EXPECT_EQ(a.ring, 0);
  EXPECT_NEAR(a.radius, 135.f, 0.01f);
  EXPECT_NEAR(std::atan2(a.y, a.x), std::atan2(300.f, 300.f), 0.001f);  // mesma direção em que já estava
}

TEST(MobSlots, TwoMobsFromTheSameSideGetSeparated) {
  // Os dois chegam praticamente do mesmo ponto (era o caso de "parecer um só").
  std::vector<SlotInput> mobs{{1, 0, 7, 500.f, 0.f, 45.f, 135.f}, {2, 0, 7, 500.f, 5.f, 45.f, 135.f}};
  const auto slots = computeMobSlots(mobs, targetAtOrigin);
  ASSERT_EQ(slots.size(), 2u);
  EXPECT_GE(slotDist(slots.at(1), slots.at(2)), 2.f * 45.f);  // corpos não se encostam
  EXPECT_EQ(slots.at(1).ring, 0);
  EXPECT_EQ(slots.at(2).ring, 0);
}

TEST(MobSlots, CrowdOverflowsToWaitingRingAndNobodyOverlaps) {
  std::vector<SlotInput> mobs;
  for (uint32_t i = 0; i < 12; ++i) {
    mobs.push_back({i + 1, 0, 7, 600.f + static_cast<float>(i) * 10.f, static_cast<float>(i), 45.f, 135.f});
  }
  const auto slots = computeMobSlots(mobs, targetAtOrigin);
  ASSERT_EQ(slots.size(), 12u);
  int inner = 0;
  for (const auto& [id, a] : slots) inner += a.ring == 0 ? 1 : 0;
  EXPECT_GT(inner, 0);
  EXPECT_LT(inner, 12);  // nem todos cabem no anel de ataque de 1,35 m
  // Mob mais perto (id 1) fica no anel de ataque.
  EXPECT_EQ(slots.at(1).ring, 0);
  for (const auto& [ia, a] : slots) {
    for (const auto& [ib, b] : slots) {
      if (ia < ib) EXPECT_GE(slotDist(a, b), 2.f * 45.f - 1.f) << ia << " x " << ib;
    }
  }
}

TEST(MobSlots, GroupsByLayerTargetAndRangedRing) {
  std::vector<SlotInput> mobs{
      {1, 0, 7, 500.f, 0.f, 45.f, 135.f},   // corpo a corpo
      {2, 0, 7, 500.f, 0.f, 45.f, 760.f},   // ranged: outro anel, não disputa vaga com o 1
      {3, 5, 7, 500.f, 0.f, 45.f, 135.f},   // outra camada: alvo "não está lá" → sem vaga
      {4, 0, 99, 500.f, 0.f, 45.f, 135.f},  // alvo sumiu → sem vaga
  };
  const auto slots = computeMobSlots(mobs, [](uint32_t layer, uint32_t targetId, float& x, float& y) {
    return layer == 0 && targetAtOrigin(layer, targetId, x, y);
  });
  ASSERT_EQ(slots.size(), 2u);
  EXPECT_NEAR(slots.at(1).radius, 135.f, 0.01f);
  EXPECT_NEAR(slots.at(2).radius, 760.f, 0.01f);
  EXPECT_NEAR(std::atan2(slots.at(1).y, slots.at(1).x), 0.f, 0.001f);  // cada um sozinho no seu anel
}
