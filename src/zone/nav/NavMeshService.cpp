// NavMeshService.cpp — carga das navmesh por level e consultas Detour (caminho, chão, linha de visão).
// Guia: docs_main/GUIA_NAVMESH_UE561.md §4.
#include "zone/nav/NavMeshService.hpp"

#include <algorithm>
#include <cfloat>
#include <chrono>
#include <filesystem>
#include <cmath>
#include <random>
#include <set>

#include "DetourCommon.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "core/Logger.hpp"

namespace Umbra {
namespace Zone {
namespace Nav {

namespace {

namespace fs = std::filesystem;

struct QueryDeleter {
  void operator()(dtNavMeshQuery* q) const {
    if (q) dtFreeNavMeshQuery(q);
  }
};
using QueryPtr = std::unique_ptr<dtNavMeshQuery, QueryDeleter>;

/** Nós de busca do A* por consulta (2048 cobre caminhos longos num mapa médio). */
constexpr int kMaxSearchNodes = 2048;
constexpr int kMaxPathPolys = 256;
/** Caixa de busca do polígono mais próximo (espaço Recast: x, altura, y), em cm. */
constexpr float kNearestExtents[3] = {200.f, 400.f, 200.f};

std::atomic<uint64_t> g_nextUid{1};

/**
 * A dtNavMeshQuery não é thread-safe: cada thread (combate, IA, admin) tem a sua por malha. A chave é o
 * uid da malha, nunca o ponteiro: malha recarregada ganha uid novo e a consulta antiga não é reaproveitada.
 */
dtNavMeshQuery* queryFor(uint64_t uid, const dtNavMesh* mesh) {
  thread_local std::unordered_map<uint64_t, QueryPtr> cache;
  auto it = cache.find(uid);
  if (it != cache.end()) return it->second.get();
  if (cache.size() >= 32) cache.clear();  // malhas antigas (recarregadas) saem daqui
  QueryPtr q(dtAllocNavMeshQuery());
  if (!q || dtStatusFailed(q->init(mesh, kMaxSearchNodes))) return nullptr;
  dtNavMeshQuery* raw = q.get();
  cache.emplace(uid, std::move(q));
  return raw;
}

void worldToRc(const NavVec3& w, const NavVec3& offset, float* rc) {
  const float ue[3] = {w.x - offset.x, w.y - offset.y, w.z - offset.z};
  ueToRc(ue, rc);
}

NavVec3 rcToWorld(const float* rc, const NavVec3& offset) {
  float ue[3];
  rcToUe(rc, ue);
  return NavVec3{ue[0] + offset.x, ue[1] + offset.y, ue[2] + offset.z};
}

/** Sorteio para a Detour (precisa de ponteiro de função simples, no intervalo [0, 1)). */
float frand01() {
  thread_local std::mt19937 rng{std::random_device{}()};
  const float v = std::uniform_real_distribution<float>(0.f, 1.f)(rng);
  return v >= 1.f ? 0.9999f : v;
}

}  // namespace

NavMeshService::NavMeshService(Settings settings) : settings_(std::move(settings)) {}

std::string NavMeshService::resolveDir(const std::string& dir) {
  std::error_code ec;
  const fs::path p(dir);
  if (p.is_absolute()) return dir;
  fs::path base = fs::current_path(ec);
  if (ec) return dir;
  for (int up = 0; up <= 4; ++up) {
    const fs::path candidate = base / p;
    if (fs::is_directory(candidate, ec)) return fs::weakly_canonical(candidate, ec).string();
    if (!base.has_parent_path() || base.parent_path() == base) break;
    base = base.parent_path();
  }
  return dir;
}

NavMeshService::~NavMeshService() {
  stop();
}

void NavMeshService::start() {
  if (worker_.joinable()) return;
  stopping_.store(false);
  worker_ = std::thread([this]() { workerLoop(); });
}

void NavMeshService::stop() {
  stopping_.store(true);
  workCv_.notify_all();
  if (worker_.joinable()) worker_.join();
}

void NavMeshService::requestReload() {
  {
    std::lock_guard<std::mutex> lock(workMu_);
    reloadRequested_ = true;
  }
  workCv_.notify_all();
}

void NavMeshService::workerLoop() {
  loadAllFromDir();
  while (!stopping_.load()) {
    std::unique_lock<std::mutex> lock(workMu_);
    workCv_.wait(lock, [this]() { return reloadRequested_ || stopping_.load(); });
    if (stopping_.load()) break;
    reloadRequested_ = false;
    lock.unlock();
    loadAllFromDir();
  }
}

void NavMeshService::loadAllFromDir() {
  auto& log = Core::Logger::getInstance();
  std::error_code ec;
  if (!fs::is_directory(settings_.dir, ec)) {
    log.info("[NavMesh] pasta '{}' não existe: zone sem navmesh (mobs seguem em linha reta)", settings_.dir);
    return;
  }
  std::set<std::string> found;
  for (const auto& entry : fs::directory_iterator(settings_.dir, ec)) {
    if (stopping_.load()) return;
    if (!entry.is_regular_file() || entry.path().extension() != ".navgeo") continue;
    const std::string level = entry.path().stem().string();
    found.insert(level);
    std::string err;
    if (!loadFile(level, err)) {
      log.error("[NavMesh] {}: {}", level, err);
      std::lock_guard<std::mutex> lock(mu_);
      errors_[level] = err;
    }
  }
  // .navgeo apagado: a malha sai junto.
  std::lock_guard<std::mutex> lock(mu_);
  for (auto it = meshes_.begin(); it != meshes_.end();) {
    if (found.count(it->first) == 0) {
      log.info("[NavMesh] {}: .navgeo removido, malha descarregada", it->first);
      it = meshes_.erase(it);
    } else {
      ++it;
    }
  }
  log.info("[NavMesh] {} malha(s) carregada(s) de '{}'", meshes_.size(), settings_.dir);
}

bool NavMeshService::loadFile(const std::string& levelName, std::string& err) {
  const std::string geoPath = (fs::path(settings_.dir) / (levelName + ".navgeo")).string();
  const std::string binPath = (fs::path(settings_.dir) / (levelName + ".navbin")).string();
  std::vector<uint8_t> bytes;
  if (!NavGeoFile::readFile(geoPath, bytes)) {
    err = "não foi possível ler " + geoPath;
    return false;
  }
  NavGeo geo;
  if (!NavGeoFile::decode(bytes.data(), bytes.size(), geo, err)) return false;
  if (!geo.levelName.empty() && geo.levelName != levelName) {
    Core::Logger::getInstance().warn("[NavMesh] {}.navgeo foi exportado do level '{}' (o nome do arquivo manda)",
                                     levelName, geo.levelName);
  }
  const uint64_t hash = navSourceHash(bytes);

  auto entry = std::make_shared<Entry>();
  std::string cacheErr;
  entry->mesh = loadNavCache(binPath, hash, entry->stats, cacheErr);
  if (!entry->mesh) {
    entry->mesh = buildNavMesh(geo, entry->stats, err, &stopping_);
    if (!entry->mesh) return false;
    if (settings_.writeCache) {
      std::string saveErr;
      if (!saveNavCache(binPath, *entry->mesh, hash, saveErr)) {
        Core::Logger::getInstance().warn("[NavMesh] {}: cache não gravado ({})", levelName, saveErr);
      }
    }
  }
  entry->uid = g_nextUid.fetch_add(1);
  entry->level = levelName;
  entry->agent = geo.agent;
  Core::Logger::getInstance().info("[NavMesh] {}: {} tiles, {} polígonos ({:.0f} ms, {})", levelName,
                                   entry->stats.tiles, entry->stats.polys, entry->stats.ms,
                                   entry->stats.fromCache ? "cache .navbin" : "montada do .navgeo");
  std::lock_guard<std::mutex> lock(mu_);
  meshes_[levelName] = std::move(entry);
  errors_.erase(levelName);
  return true;
}

bool NavMeshService::loadNow(const std::string& levelName, std::string& err) {
  return loadFile(levelName, err);
}

bool NavMeshService::loadFromGeo(const NavGeo& geo, std::string& err) {
  if (geo.levelName.empty()) {
    err = "NavGeo sem levelName";
    return false;
  }
  auto entry = std::make_shared<Entry>();
  entry->mesh = buildNavMesh(geo, entry->stats, err, &stopping_);
  if (!entry->mesh) return false;
  entry->uid = g_nextUid.fetch_add(1);
  entry->level = geo.levelName;
  entry->agent = geo.agent;
  std::lock_guard<std::mutex> lock(mu_);
  meshes_[geo.levelName] = std::move(entry);
  return true;
}

std::shared_ptr<const NavMeshService::Entry> NavMeshService::find(const std::string& level) const {
  std::lock_guard<std::mutex> lock(mu_);
  auto it = meshes_.find(level);
  return it == meshes_.end() ? nullptr : it->second;
}

bool NavMeshService::has(const std::string& levelName) const {
  return find(levelName) != nullptr;
}

std::string NavMeshService::levelNameFromPath(const std::string& levelPath) {
  const size_t slash = levelPath.find_last_of('/');
  std::string name = slash == std::string::npos ? levelPath : levelPath.substr(slash + 1);
  const size_t dot = name.find('.');
  if (dot != std::string::npos) name.resize(dot);
  return name;
}

NavMeshService::PathResult NavMeshService::findPath(const std::string& level, const NavVec3& from,
                                                    const NavVec3& to, const NavVec3& offset, int maxPoints) const {
  PathResult out;
  const auto e = find(level);
  if (!e) return out;
  dtNavMeshQuery* q = queryFor(e->uid, e->mesh.get());
  if (!q) return out;
  const dtQueryFilter filter;
  float s[3];
  float t[3];
  worldToRc(from, offset, s);
  worldToRc(to, offset, t);
  dtPolyRef startRef = 0;
  dtPolyRef endRef = 0;
  float startPt[3];
  float endPt[3];
  if (dtStatusFailed(q->findNearestPoly(s, kNearestExtents, &filter, &startRef, startPt)) || startRef == 0) return out;
  if (dtStatusFailed(q->findNearestPoly(t, kNearestExtents, &filter, &endRef, endPt)) || endRef == 0) return out;

  dtPolyRef polys[kMaxPathPolys];
  int polyCount = 0;
  if (dtStatusFailed(q->findPath(startRef, endRef, startPt, endPt, &filter, polys, &polyCount, kMaxPathPolys)) ||
      polyCount == 0) {
    return out;
  }
  // Destino inalcançável (outra ilha da navmesh): para no ponto mais perto dele no último polígono.
  float goal[3];
  dtVcopy(goal, endPt);
  if (polys[polyCount - 1] != endRef) {
    out.partial = true;
    q->closestPointOnPoly(polys[polyCount - 1], endPt, goal, nullptr);
  }
  const int cap = std::clamp(maxPoints, 2, kMaxPathPolys);
  std::vector<float> straight(static_cast<size_t>(cap) * 3);
  int count = 0;
  if (dtStatusFailed(q->findStraightPath(startPt, goal, polys, polyCount, straight.data(), nullptr, nullptr, &count,
                                         cap)) ||
      count == 0) {
    return out;
  }
  out.points.reserve(static_cast<size_t>(count));
  for (int i = 0; i < count; ++i) out.points.push_back(rcToWorld(&straight[static_cast<size_t>(i) * 3], offset));
  out.ok = true;
  return out;
}

bool NavMeshService::groundZ(const std::string& level, float x, float y, float zHint, float& outZ,
                             const NavVec3& offset) const {
  const auto e = find(level);
  if (!e) return false;
  dtNavMeshQuery* q = queryFor(e->uid, e->mesh.get());
  if (!q) return false;
  const dtQueryFilter filter;
  float p[3];
  worldToRc(NavVec3{x, y, zHint}, offset, p);
  // Caixa estreita na horizontal (o ponto precisa estar sobre a navmesh) e alta na vertical.
  const float extents[3] = {30.f, 1000.f, 30.f};
  dtPolyRef ref = 0;
  float nearest[3];
  bool overPoly = false;
  if (dtStatusFailed(q->findNearestPoly(p, extents, &filter, &ref, nearest, &overPoly)) || ref == 0 || !overPoly) {
    return false;
  }
  float h = nearest[1];
  if (dtStatusFailed(q->getPolyHeight(ref, p, &h))) h = nearest[1];
  outZ = h + offset.z;
  return true;
}

bool NavMeshService::hasLineOfSight(const std::string& level, const NavVec3& from, const NavVec3& to,
                                    const NavVec3& offset) const {
  const auto e = find(level);
  if (!e) return false;
  dtNavMeshQuery* q = queryFor(e->uid, e->mesh.get());
  if (!q) return false;
  const dtQueryFilter filter;
  float s[3];
  float t[3];
  worldToRc(from, offset, s);
  worldToRc(to, offset, t);
  dtPolyRef startRef = 0;
  float startPt[3];
  if (dtStatusFailed(q->findNearestPoly(s, kNearestExtents, &filter, &startRef, startPt)) || startRef == 0) {
    return false;
  }
  float hitT = 0.f;
  float hitNormal[3];
  int pathCount = 0;
  if (dtStatusFailed(q->raycast(startRef, startPt, t, &filter, &hitT, hitNormal, nullptr, &pathCount, 0))) {
    return false;
  }
  // FLT_MAX = chegou ao destino sem bater na borda da navmesh.
  return hitT >= 1.f;
}

bool NavMeshService::nearestPoint(const std::string& level, const NavVec3& p, NavVec3& out, const NavVec3& offset,
                                  float searchRadius) const {
  const auto e = find(level);
  if (!e) return false;
  dtNavMeshQuery* q = queryFor(e->uid, e->mesh.get());
  if (!q) return false;
  const dtQueryFilter filter;
  float c[3];
  worldToRc(p, offset, c);
  const float r = std::max(10.f, searchRadius);
  const float extents[3] = {r, 400.f, r};
  dtPolyRef ref = 0;
  float nearest[3];
  if (dtStatusFailed(q->findNearestPoly(c, extents, &filter, &ref, nearest)) || ref == 0) return false;
  out = rcToWorld(nearest, offset);
  return true;
}

bool NavMeshService::randomPointAround(const std::string& level, const NavVec3& center, float radius, NavVec3& out,
                                       const NavVec3& offset) const {
  const auto e = find(level);
  if (!e) return false;
  dtNavMeshQuery* q = queryFor(e->uid, e->mesh.get());
  if (!q) return false;
  const dtQueryFilter filter;
  float c[3];
  worldToRc(center, offset, c);
  dtPolyRef startRef = 0;
  float startPt[3];
  if (dtStatusFailed(q->findNearestPoly(c, kNearestExtents, &filter, &startRef, startPt)) || startRef == 0) {
    return false;
  }
  const float r = std::max(1.f, radius);
  auto inside = [&](const float* pt) {
    const float dx = pt[0] - startPt[0];
    const float dz = pt[2] - startPt[2];
    return dx * dx + dz * dz <= r * r;
  };
  // 1) Sorteio da Detour: escolhe um polígono que toca o círculo e um ponto DENTRO DELE. Com polígonos
  //    grandes o ponto pode cair longe do círculo, então só vale se ficou dentro do raio.
  for (int attempt = 0; attempt < 6; ++attempt) {
    dtPolyRef randRef = 0;
    float randPt[3];
    if (dtStatusSucceed(q->findRandomPointAroundCircle(startRef, startPt, r, &filter, &frand01, &randRef, randPt)) &&
        randRef != 0 && inside(randPt)) {
      out = rcToWorld(randPt, offset);
      return true;
    }
  }
  // 2) Ponto sorteado no disco, aceito se estiver sobre a navmesh e der para ir em linha reta até ele.
  const float probe[3] = {30.f, 400.f, 30.f};
  for (int attempt = 0; attempt < 10; ++attempt) {
    const float ang = frand01() * 6.2831853f;
    const float dist = r * std::sqrt(frand01());
    const float cand[3] = {startPt[0] + std::cos(ang) * dist, startPt[1], startPt[2] + std::sin(ang) * dist};
    dtPolyRef ref = 0;
    float onMesh[3];
    bool over = false;
    if (dtStatusFailed(q->findNearestPoly(cand, probe, &filter, &ref, onMesh, &over)) || ref == 0 || !over) continue;
    float hitT = 0.f;
    float hitNormal[3];
    int pathCount = 0;
    if (dtStatusSucceed(q->raycast(startRef, startPt, onMesh, &filter, &hitT, hitNormal, nullptr, &pathCount, 0)) &&
        hitT >= 1.f) {
      out = rcToWorld(onMesh, offset);
      return true;
    }
  }
  return false;
}

bool NavMeshService::moveAlongSurface(const std::string& level, const NavVec3& from, const NavVec3& to, NavVec3& out,
                                      const NavVec3& offset) const {
  const auto e = find(level);
  if (!e) return false;
  dtNavMeshQuery* q = queryFor(e->uid, e->mesh.get());
  if (!q) return false;
  const dtQueryFilter filter;
  float s[3];
  float t[3];
  worldToRc(from, offset, s);
  worldToRc(to, offset, t);
  dtPolyRef startRef = 0;
  float startPt[3];
  if (dtStatusFailed(q->findNearestPoly(s, kNearestExtents, &filter, &startRef, startPt)) || startRef == 0) {
    return false;
  }
  // A Detour anda pelos polígonos vizinhos e desliza na borda (parede) em vez de atravessar.
  constexpr int kMaxVisited = 16;
  dtPolyRef visited[kMaxVisited];
  int visitedCount = 0;
  float result[3];
  if (dtStatusFailed(q->moveAlongSurface(startRef, startPt, t, &filter, result, visited, &visitedCount, kMaxVisited)) ||
      visitedCount == 0) {
    return false;
  }
  // A altura devolvida não acompanha o relevo: lê a do polígono onde o movimento terminou.
  float h = result[1];
  if (dtStatusSucceed(q->getPolyHeight(visited[visitedCount - 1], result, &h))) result[1] = h;
  out = rcToWorld(result, offset);
  return true;
}

bool NavMeshService::clampStraightMove(const std::string& level, const NavVec3& from, const NavVec3& to,
                                       NavVec3& out, const NavVec3& offset, float margin) const {
  const auto e = find(level);
  if (!e) return false;
  dtNavMeshQuery* q = queryFor(e->uid, e->mesh.get());
  if (!q) return false;
  const dtQueryFilter filter;
  float s[3];
  float t[3];
  worldToRc(from, offset, s);
  worldToRc(to, offset, t);
  dtPolyRef startRef = 0;
  float startPt[3];
  if (dtStatusFailed(q->findNearestPoly(s, kNearestExtents, &filter, &startRef, startPt)) || startRef == 0) {
    return false;
  }
  // Partida longe da malha (chão sem navmesh): não dá para saber onde está a parede.
  constexpr float kMaxStartOffMesh = 60.f;
  const float offX = startPt[0] - s[0];
  const float offZ = startPt[2] - s[2];
  if (offX * offX + offZ * offZ > kMaxStartOffMesh * kMaxStartOffMesh) return false;

  // Espaço Recast: [0] e [2] são o plano, [1] é a altura.
  const float dx = t[0] - startPt[0];
  const float dz = t[2] - startPt[2];
  const float len = std::sqrt(dx * dx + dz * dz);
  float endPt[3] = {startPt[0], startPt[1], startPt[2]};
  if (len > 0.01f) {
    float hitT = 0.f;
    float hitNormal[3];
    int pathCount = 0;
    if (dtStatusFailed(q->raycast(startRef, startPt, t, &filter, &hitT, hitNormal, nullptr, &pathCount, 0))) {
      return false;
    }
    // FLT_MAX = chegou ao destino sem bater; senão para `margin` antes da borda (nunca para trás).
    const float dist = hitT >= 1.f ? len : std::max(0.f, len * hitT - std::max(0.f, margin));
    endPt[0] = startPt[0] + dx / len * dist;
    endPt[2] = startPt[2] + dz / len * dist;
  }
  // Altura do chão no ponto final (rampa, degrau): o raycast só anda no plano.
  const float probe[3] = {30.f, 400.f, 30.f};
  dtPolyRef endRef = 0;
  float nearest[3];
  if (dtStatusSucceed(q->findNearestPoly(endPt, probe, &filter, &endRef, nearest)) && endRef != 0) {
    float h = nearest[1];
    if (dtStatusSucceed(q->getPolyHeight(endRef, endPt, &h))) endPt[1] = h;
    else endPt[1] = nearest[1];
  }
  out = rcToWorld(endPt, offset);
  return true;
}

nlohmann::json NavMeshService::statusJson() const {
  nlohmann::json j;
  j["dir"] = settings_.dir;
  nlohmann::json list = nlohmann::json::array();
  std::lock_guard<std::mutex> lock(mu_);
  for (const auto& [level, e] : meshes_) {
    list.push_back({{"level", level},
                    {"tiles", e->stats.tiles},
                    {"polys", e->stats.polys},
                    {"ms", static_cast<int64_t>(e->stats.ms)},
                    {"from_cache", e->stats.fromCache},
                    {"agent_radius", e->agent.radius},
                    {"agent_height", e->agent.height},
                    {"cell_size", e->agent.cellSize}});
  }
  j["meshes"] = std::move(list);
  nlohmann::json errs = nlohmann::json::object();
  for (const auto& [level, err] : errors_) errs[level] = err;
  j["errors"] = std::move(errs);
  return j;
}

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
