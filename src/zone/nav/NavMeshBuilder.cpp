// NavMeshBuilder.cpp — .navgeo → navmesh Detour em tiles (Recast oficial) e cache .navbin.
// Guia: docs_main/GUIA_NAVMESH_UE561.md §3.
#include "zone/nav/NavMeshBuilder.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>

#include "DetourAlloc.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "Recast.h"

namespace Umbra {
namespace Zone {
namespace Nav {

void NavMeshDeleter::operator()(dtNavMesh* mesh) const {
  if (mesh) dtFreeNavMesh(mesh);
}

namespace {

// Libera as estruturas intermediárias da Recast ao sair do escopo (inclusive em erro).
struct TileScratch {
  rcHeightfield* hf = nullptr;
  rcCompactHeightfield* chf = nullptr;
  rcContourSet* cset = nullptr;
  rcPolyMesh* pmesh = nullptr;
  rcPolyMeshDetail* dmesh = nullptr;
  ~TileScratch() {
    rcFreeHeightField(hf);
    rcFreeCompactHeightfield(chf);
    rcFreeContourSet(cset);
    rcFreePolyMesh(pmesh);
    rcFreePolyMeshDetail(dmesh);
  }
};

/**
 * Monta um tile. Devolve os bytes do tile (alocados pela Detour) ou nullptr quando o tile não tem
 * nada andável (normal: tiles nas bordas do mapa). `err` só é preenchido em falha de verdade.
 */
unsigned char* buildTile(rcContext& ctx, const rcConfig& base, const NavAgentParams& agent, const std::vector<float>& rcVerts,
                         const std::vector<int>& tris, const std::vector<float>& triBounds, int tx, int ty,
                         const float* meshMin, float tileWorld, int& dataSize, int& polyCount, std::string& err) {
  rcConfig cfg = base;
  const float border = static_cast<float>(cfg.borderSize) * cfg.cs;
  cfg.bmin[0] = meshMin[0] + static_cast<float>(tx) * tileWorld - border;
  cfg.bmin[1] = base.bmin[1];
  cfg.bmin[2] = meshMin[2] + static_cast<float>(ty) * tileWorld - border;
  cfg.bmax[0] = meshMin[0] + static_cast<float>(tx + 1) * tileWorld + border;
  cfg.bmax[1] = base.bmax[1];
  cfg.bmax[2] = meshMin[2] + static_cast<float>(ty + 1) * tileWorld + border;

  // Só os triângulos que tocam o tile (com a borda) entram na rasterização.
  std::vector<int> tileTris;
  const size_t triCount = tris.size() / 3;
  for (size_t t = 0; t < triCount; ++t) {
    const float* b = &triBounds[t * 4];  // minX, minZ, maxX, maxZ (espaço Recast)
    if (b[2] < cfg.bmin[0] || b[0] > cfg.bmax[0] || b[3] < cfg.bmin[2] || b[1] > cfg.bmax[2]) continue;
    tileTris.push_back(tris[t * 3]);
    tileTris.push_back(tris[t * 3 + 1]);
    tileTris.push_back(tris[t * 3 + 2]);
  }
  if (tileTris.empty()) return nullptr;
  const int nTileTris = static_cast<int>(tileTris.size() / 3);
  // A navmesh do UE já é só chão andável: todo triângulo entra como área andável.
  std::vector<unsigned char> areas(static_cast<size_t>(nTileTris), RC_WALKABLE_AREA);

  TileScratch s;
  s.hf = rcAllocHeightfield();
  if (!s.hf || !rcCreateHeightfield(&ctx, *s.hf, cfg.width, cfg.height, cfg.bmin, cfg.bmax, cfg.cs, cfg.ch)) {
    err = "rcCreateHeightfield falhou";
    return nullptr;
  }
  if (!rcRasterizeTriangles(&ctx, rcVerts.data(), static_cast<int>(rcVerts.size() / 3), tileTris.data(), areas.data(),
                            nTileTris, *s.hf, cfg.walkableClimb)) {
    err = "rcRasterizeTriangles falhou";
    return nullptr;
  }
  // Sem os filtros de borda e de obstáculo da Recast: a entrada não tem paredes (só o chão já
  // aprovado pelo UE) e o filtro de borda comeria uma célula em toda a volta da navmesh.
  s.chf = rcAllocCompactHeightfield();
  if (!s.chf || !rcBuildCompactHeightfield(&ctx, cfg.walkableHeight, cfg.walkableClimb, *s.hf, *s.chf)) {
    err = "rcBuildCompactHeightfield falhou";
    return nullptr;
  }
  rcFreeHeightField(s.hf);
  s.hf = nullptr;
  if (s.chf->spanCount == 0) return nullptr;
  // Sem rcErodeWalkableArea: o UE já afastou a navmesh das paredes pelo raio do agente.
  if (!rcBuildDistanceField(&ctx, *s.chf) ||
      !rcBuildRegions(&ctx, *s.chf, cfg.borderSize, cfg.minRegionArea, cfg.mergeRegionArea)) {
    err = "rcBuildRegions falhou";
    return nullptr;
  }
  s.cset = rcAllocContourSet();
  if (!s.cset || !rcBuildContours(&ctx, *s.chf, cfg.maxSimplificationError, cfg.maxEdgeLen, *s.cset)) {
    err = "rcBuildContours falhou";
    return nullptr;
  }
  if (s.cset->nconts == 0) return nullptr;
  s.pmesh = rcAllocPolyMesh();
  if (!s.pmesh || !rcBuildPolyMesh(&ctx, *s.cset, cfg.maxVertsPerPoly, *s.pmesh)) {
    err = "rcBuildPolyMesh falhou";
    return nullptr;
  }
  s.dmesh = rcAllocPolyMeshDetail();
  if (!s.dmesh ||
      !rcBuildPolyMeshDetail(&ctx, *s.pmesh, *s.chf, cfg.detailSampleDist, cfg.detailSampleMaxError, *s.dmesh)) {
    err = "rcBuildPolyMeshDetail falhou";
    return nullptr;
  }
  if (s.pmesh->nverts == 0 || s.pmesh->npolys == 0) return nullptr;
  if (s.pmesh->nverts >= 0xffff) {
    err = "tile com vértices demais (reduza o tamanho do tile)";
    return nullptr;
  }
  for (int i = 0; i < s.pmesh->npolys; ++i) {
    s.pmesh->areas[i] = 0;  // área Detour 0 = chão comum (custo 1)
    s.pmesh->flags[i] = 1;  // bit0 = andável (o filtro padrão inclui todos os bits)
  }

  dtNavMeshCreateParams params;
  std::memset(&params, 0, sizeof(params));
  params.verts = s.pmesh->verts;
  params.vertCount = s.pmesh->nverts;
  params.polys = s.pmesh->polys;
  params.polyAreas = s.pmesh->areas;
  params.polyFlags = s.pmesh->flags;
  params.polyCount = s.pmesh->npolys;
  params.nvp = s.pmesh->nvp;
  params.detailMeshes = s.dmesh->meshes;
  params.detailVerts = s.dmesh->verts;
  params.detailVertsCount = s.dmesh->nverts;
  params.detailTris = s.dmesh->tris;
  params.detailTriCount = s.dmesh->ntris;
  params.walkableHeight = agent.height;
  params.walkableRadius = agent.radius;
  params.walkableClimb = agent.maxStep;
  params.tileX = tx;
  params.tileY = ty;
  params.tileLayer = 0;
  rcVcopy(params.bmin, s.pmesh->bmin);
  rcVcopy(params.bmax, s.pmesh->bmax);
  params.cs = cfg.cs;
  params.ch = cfg.ch;
  params.buildBvTree = true;

  unsigned char* data = nullptr;
  if (!dtCreateNavMeshData(&params, &data, &dataSize)) {
    err = "dtCreateNavMeshData falhou";
    return nullptr;
  }
  polyCount = s.pmesh->npolys;
  return data;
}

}  // namespace

NavMeshPtr buildNavMesh(const NavGeo& geo, NavBuildStats& stats, std::string& err, const std::atomic<bool>* cancel) {
  const auto t0 = std::chrono::steady_clock::now();
  stats = NavBuildStats{};
  const size_t vertCount = geo.verts.size() / 3;
  const size_t triCount = geo.tris.size() / 3;
  if (vertCount == 0 || triCount == 0) {
    err = "navmesh vazia (nenhum triângulo exportado)";
    return nullptr;
  }

  // Vértices no espaço da Recast e a caixa (AABB em x/z) de cada triângulo para a seleção por tile.
  std::vector<float> rcVerts(vertCount * 3);
  for (size_t i = 0; i < vertCount; ++i) ueToRc(&geo.verts[i * 3], &rcVerts[i * 3]);
  std::vector<int> tris(geo.tris.begin(), geo.tris.end());
  std::vector<float> triBounds(triCount * 4);
  for (size_t t = 0; t < triCount; ++t) {
    const float* a = &rcVerts[static_cast<size_t>(tris[t * 3]) * 3];
    const float* b = &rcVerts[static_cast<size_t>(tris[t * 3 + 1]) * 3];
    const float* c = &rcVerts[static_cast<size_t>(tris[t * 3 + 2]) * 3];
    triBounds[t * 4] = std::min({a[0], b[0], c[0]});
    triBounds[t * 4 + 1] = std::min({a[2], b[2], c[2]});
    triBounds[t * 4 + 2] = std::max({a[0], b[0], c[0]});
    triBounds[t * 4 + 3] = std::max({a[2], b[2], c[2]});
  }
  float bmin[3];
  float bmax[3];
  rcCalcBounds(rcVerts.data(), static_cast<int>(vertCount), bmin, bmax);
  // Folga vertical: a rasterização precisa de espaço acima e abaixo do chão.
  bmin[1] -= geo.agent.cellHeight * 2.f;
  bmax[1] += geo.agent.height;

  const NavAgentParams& agent = geo.agent;
  rcConfig cfg;
  std::memset(&cfg, 0, sizeof(cfg));
  cfg.cs = agent.cellSize;
  cfg.ch = agent.cellHeight;
  cfg.walkableSlopeAngle = agent.maxSlopeDeg;
  cfg.walkableHeight = std::max(3, static_cast<int>(std::ceil(agent.height / cfg.ch)));
  cfg.walkableClimb = std::max(1, static_cast<int>(std::floor(agent.maxStep / cfg.ch)));
  cfg.walkableRadius = 0;  // sem erosão (ver buildTile)
  cfg.maxEdgeLen = static_cast<int>(1200.f / cfg.cs);
  cfg.maxSimplificationError = 1.3f;
  cfg.minRegionArea = 4;     // ilhas menores que 2x2 células somem
  cfg.mergeRegionArea = 400;
  cfg.maxVertsPerPoly = DT_VERTS_PER_POLYGON;
  cfg.tileSize = kNavTileCells;
  cfg.borderSize = 3;
  cfg.width = cfg.tileSize + cfg.borderSize * 2;
  cfg.height = cfg.tileSize + cfg.borderSize * 2;
  cfg.detailSampleDist = cfg.cs * 6.f;
  cfg.detailSampleMaxError = cfg.ch;
  rcVcopy(cfg.bmin, bmin);
  rcVcopy(cfg.bmax, bmax);

  int gridW = 0;
  int gridH = 0;
  rcCalcGridSize(bmin, bmax, cfg.cs, &gridW, &gridH);
  const int tilesX = (gridW + kNavTileCells - 1) / kNavTileCells;
  const int tilesY = (gridH + kNavTileCells - 1) / kNavTileCells;
  const float tileWorld = static_cast<float>(kNavTileCells) * cfg.cs;
  if (tilesX <= 0 || tilesY <= 0 || static_cast<int64_t>(tilesX) * tilesY > (1 << 22)) {
    err = "grade de tiles inválida (mapa grande demais para o tamanho de célula?)";
    return nullptr;
  }

  NavMeshPtr mesh(dtAllocNavMesh());
  if (!mesh) {
    err = "sem memória para a navmesh";
    return nullptr;
  }
  dtNavMeshParams nmParams;
  std::memset(&nmParams, 0, sizeof(nmParams));
  rcVcopy(nmParams.orig, bmin);
  nmParams.tileWidth = tileWorld;
  nmParams.tileHeight = tileWorld;
  nmParams.maxTiles = tilesX * tilesY;
  nmParams.maxPolys = 1 << 16;
  if (dtStatusFailed(mesh->init(&nmParams))) {
    err = "dtNavMesh::init falhou";
    return nullptr;
  }

  rcContext ctx(false);
  for (int ty = 0; ty < tilesY; ++ty) {
    for (int tx = 0; tx < tilesX; ++tx) {
      if (cancel && cancel->load(std::memory_order_relaxed)) {
        err = "montagem cancelada";
        return nullptr;
      }
      int dataSize = 0;
      int polys = 0;
      std::string tileErr;
      unsigned char* data =
          buildTile(ctx, cfg, agent, rcVerts, tris, triBounds, tx, ty, bmin, tileWorld, dataSize, polys, tileErr);
      if (!data) {
        if (!tileErr.empty()) {
          err = "tile (" + std::to_string(tx) + "," + std::to_string(ty) + "): " + tileErr;
          return nullptr;
        }
        continue;
      }
      if (dtStatusFailed(mesh->addTile(data, dataSize, DT_TILE_FREE_DATA, 0, nullptr))) {
        dtFree(data);
        err = "addTile falhou no tile (" + std::to_string(tx) + "," + std::to_string(ty) + ")";
        return nullptr;
      }
      ++stats.tiles;
      stats.polys += polys;
    }
  }
  if (stats.tiles == 0) {
    err = "nenhum tile com chão andável";
    return nullptr;
  }
  stats.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  return mesh;
}

uint64_t navSourceHash(const std::vector<uint8_t>& navgeoBytes) {
  uint64_t h = 1469598103934665603ull;  // FNV-1a 64
  for (uint8_t b : navgeoBytes) {
    h ^= b;
    h *= 1099511628211ull;
  }
  h ^= static_cast<uint64_t>(kNavBuilderVersion) * 0x9E3779B97F4A7C15ull;
  return h;
}

namespace {
constexpr char kCacheMagic[8] = {'U', 'N', 'A', 'V', 'B', 'I', 'N', '1'};
constexpr int32_t kMaxTileBytes = 64 * 1024 * 1024;

template <typename T>
void writePod(std::ofstream& out, const T& v) {
  out.write(reinterpret_cast<const char*>(&v), sizeof(T));
}
template <typename T>
bool readPod(std::ifstream& in, T& v) {
  return static_cast<bool>(in.read(reinterpret_cast<char*>(&v), sizeof(T)));
}
}  // namespace

bool saveNavCache(const std::string& path, const dtNavMesh& mesh, uint64_t sourceHash, std::string& err) {
  // Grava num temporário e troca no fim: um crash no meio não deixa cache pela metade.
  const std::string tmp = path + ".tmp";
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) {
      err = "não foi possível criar " + tmp;
      return false;
    }
    out.write(kCacheMagic, 8);
    writePod(out, kNavBuilderVersion);
    writePod(out, sourceHash);
    const dtNavMeshParams* p = mesh.getParams();
    writePod(out, p->orig[0]);
    writePod(out, p->orig[1]);
    writePod(out, p->orig[2]);
    writePod(out, p->tileWidth);
    writePod(out, p->tileHeight);
    writePod(out, static_cast<int32_t>(p->maxTiles));
    writePod(out, static_cast<int32_t>(p->maxPolys));
    uint32_t tileCount = 0;
    for (int i = 0; i < mesh.getMaxTiles(); ++i) {
      const dtMeshTile* tile = mesh.getTile(i);
      if (tile && tile->header && tile->dataSize > 0) ++tileCount;
    }
    writePod(out, tileCount);
    for (int i = 0; i < mesh.getMaxTiles(); ++i) {
      const dtMeshTile* tile = mesh.getTile(i);
      if (!tile || !tile->header || tile->dataSize <= 0) continue;
      writePod(out, static_cast<uint64_t>(mesh.getTileRef(tile)));
      writePod(out, static_cast<int32_t>(tile->dataSize));
      out.write(reinterpret_cast<const char*>(tile->data), tile->dataSize);
    }
    if (!out) {
      err = "erro de escrita em " + tmp;
      return false;
    }
  }
  std::remove(path.c_str());
  if (std::rename(tmp.c_str(), path.c_str()) != 0) {
    err = "não foi possível renomear " + tmp;
    return false;
  }
  return true;
}

NavMeshPtr loadNavCache(const std::string& path, uint64_t expectedHash, NavBuildStats& stats, std::string& err) {
  const auto t0 = std::chrono::steady_clock::now();
  stats = NavBuildStats{};
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    err = "sem cache";
    return nullptr;
  }
  char magic[8];
  uint32_t version = 0;
  uint64_t hash = 0;
  if (!in.read(magic, 8) || std::memcmp(magic, kCacheMagic, 8) != 0 || !readPod(in, version) ||
      version != kNavBuilderVersion || !readPod(in, hash)) {
    err = "cache de outra versão";
    return nullptr;
  }
  if (hash != expectedHash) {
    err = "cache desatualizado (o .navgeo mudou)";
    return nullptr;
  }
  dtNavMeshParams params;
  std::memset(&params, 0, sizeof(params));
  int32_t maxTiles = 0;
  int32_t maxPolys = 0;
  uint32_t tileCount = 0;
  if (!readPod(in, params.orig[0]) || !readPod(in, params.orig[1]) || !readPod(in, params.orig[2]) ||
      !readPod(in, params.tileWidth) || !readPod(in, params.tileHeight) || !readPod(in, maxTiles) ||
      !readPod(in, maxPolys) || !readPod(in, tileCount) || maxTiles <= 0 || maxPolys <= 0 ||
      tileCount > static_cast<uint32_t>(maxTiles)) {
    err = "cabeçalho do cache inválido";
    return nullptr;
  }
  params.maxTiles = maxTiles;
  params.maxPolys = maxPolys;
  NavMeshPtr mesh(dtAllocNavMesh());
  if (!mesh || dtStatusFailed(mesh->init(&params))) {
    err = "dtNavMesh::init falhou (cache)";
    return nullptr;
  }
  for (uint32_t i = 0; i < tileCount; ++i) {
    uint64_t tileRef = 0;
    int32_t dataSize = 0;
    if (!readPod(in, tileRef) || !readPod(in, dataSize) || dataSize <= 0 || dataSize > kMaxTileBytes) {
      err = "tile do cache inválido";
      return nullptr;
    }
    auto* data = static_cast<unsigned char*>(dtAlloc(static_cast<size_t>(dataSize), DT_ALLOC_PERM));
    if (!data) {
      err = "sem memória (cache)";
      return nullptr;
    }
    if (!in.read(reinterpret_cast<char*>(data), dataSize)) {
      dtFree(data);
      err = "cache truncado";
      return nullptr;
    }
    const auto* header = reinterpret_cast<const dtMeshHeader*>(data);
    const int polys = header->polyCount;
    if (dtStatusFailed(mesh->addTile(data, dataSize, DT_TILE_FREE_DATA, static_cast<dtTileRef>(tileRef), nullptr))) {
      dtFree(data);
      err = "addTile falhou (cache)";
      return nullptr;
    }
    ++stats.tiles;
    stats.polys += polys;
  }
  stats.fromCache = true;
  stats.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  return mesh;
}

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
