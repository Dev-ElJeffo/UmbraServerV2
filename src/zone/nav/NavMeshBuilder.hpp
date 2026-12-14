#pragma once
// NavMeshBuilder.hpp — monta a navmesh Detour (em tiles) a partir de um .navgeo e guarda o cache .navbin.
// Guia: docs_main/GUIA_NAVMESH_UE561.md (§3 explica cada etapa da montagem).
//
// Sistemas de coordenadas:
//   UE      x, y, z em cm, Z para cima (é o que o .navgeo, o protocolo e o resto da zone usam);
//   Recast  x, y, z com Y para cima (é o que a Recast/Detour espera).
// A conversão é uma rotação de -90° no eixo X (não espelha, então a ordem dos vértices se mantém).
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "zone/nav/NavGeoFormat.hpp"

class dtNavMesh;

namespace Umbra {
namespace Zone {
namespace Nav {

/** Libera com dtFreeNavMesh (a Detour aloca com o alocador dela). */
struct NavMeshDeleter {
  void operator()(dtNavMesh* mesh) const;
};
using NavMeshPtr = std::unique_ptr<dtNavMesh, NavMeshDeleter>;

/** UE (Z para cima) → Recast (Y para cima). */
inline void ueToRc(const float* ue, float* rc) {
  rc[0] = ue[0];
  rc[1] = ue[2];
  rc[2] = -ue[1];
}

/** Recast (Y para cima) → UE (Z para cima). */
inline void rcToUe(const float* rc, float* ue) {
  ue[0] = rc[0];
  ue[1] = -rc[2];
  ue[2] = rc[1];
}

struct NavBuildStats {
  int tiles = 0;
  int polys = 0;
  double ms = 0.0;
  bool fromCache = false;
};

/** Sobe quando a montagem muda: invalida todos os .navbin antigos. */
inline constexpr uint32_t kNavBuilderVersion = 1;
/** Lado do tile em células (64 x cellSize; com cellSize 25 = 16 m). */
inline constexpr int kNavTileCells = 64;

/**
 * Monta a navmesh. Chamar fora do tick (pode levar segundos em mapa grande).
 * cancel (opcional) é conferido entre os tiles. nullptr = erro em `err`.
 */
NavMeshPtr buildNavMesh(const NavGeo& geo, NavBuildStats& stats, std::string& err,
                        const std::atomic<bool>* cancel = nullptr);

/** Hash do .navgeo (FNV-1a 64) misturado com a versão do builder: muda = o cache é remontado. */
uint64_t navSourceHash(const std::vector<uint8_t>& navgeoBytes);

/** Grava o cache .navbin (tiles prontos da Detour). */
bool saveNavCache(const std::string& path, const dtNavMesh& mesh, uint64_t sourceHash, std::string& err);

/** Lê o cache; nullptr se não existir, estiver corrompido ou o hash não bater (`err` diz o motivo). */
NavMeshPtr loadNavCache(const std::string& path, uint64_t expectedHash, NavBuildStats& stats, std::string& err);

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
