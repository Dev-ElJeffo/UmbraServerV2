#pragma once
// NavMeshService.hpp — navmesh por level na zone: carga em segundo plano e consultas thread-safe.
// Guia: docs_main/GUIA_NAVMESH_UE561.md §4 (cada consulta explicada, com exemplo).
//
// Arquivos em navmesh.dir (padrão data/navmesh, relativo à pasta de onde a zone sobe):
//   <Level>.navgeo   exportado pelo editor (Umbra.Nav.Export) — é a fonte, vai para o git;
//   <Level>.navbin   cache montado pela zone (só acelera a próxima subida; pode apagar).
// Mapa sem .navgeo = sem navmesh: as consultas devolvem false e quem chamou segue como antes.
//
// Coordenadas: todas as consultas recebem e devolvem coordenadas do MUNDO do UE (cm, Z para cima).
// `offset` = origem da cópia quando o level roda como instância deslocada (InstanceManager): a malha
// é a do molde, e o serviço subtrai/soma o offset sozinho.
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "zone/nav/NavGeoFormat.hpp"
#include "zone/nav/NavMeshBuilder.hpp"

namespace Umbra {
namespace Zone {
namespace Nav {

struct NavVec3 {
  float x = 0.f;
  float y = 0.f;
  float z = 0.f;
};

class NavMeshService {
 public:
  struct Settings {
    std::string dir = "data/navmesh";
    bool writeCache = true;
  };

  explicit NavMeshService(Settings settings);
  ~NavMeshService();
  NavMeshService(const NavMeshService&) = delete;
  NavMeshService& operator=(const NavMeshService&) = delete;

  /** Sobe o worker, que carrega todos os .navgeo da pasta (sem travar a subida da zone). */
  void start();
  void stop();
  /** reload_navmesh: o worker relê a pasta (malha nova troca a antiga sem parar as consultas). */
  void requestReload();

  /** Carrega um level agora, nesta thread (testes/ferramentas). */
  bool loadNow(const std::string& levelName, std::string& err);
  /** Monta a partir de geometria em memória (testes). Não grava cache. */
  bool loadFromGeo(const NavGeo& geo, std::string& err);

  bool has(const std::string& levelName) const;
  /**
   * Caminho relativo: procura a pasta a partir de onde a zone subiu e nos diretórios acima (até 4 níveis).
   * O Manager sobe a zone em build/bin/Release, e a pasta fica na raiz do repositório (data/navmesh).
   * Caminho absoluto ou pasta não achada: devolve como veio.
   */
  static std::string resolveDir(const std::string& dir);
  /** "/Game/Maps/X/Lvl_X.Lvl_X" ou "/Game/Maps/X/Lvl_X" → "Lvl_X" (chave das malhas). */
  static std::string levelNameFromPath(const std::string& levelPath);

  // ---- Consultas (qualquer thread; nunca esperam carga) ----

  struct PathResult {
    bool ok = false;       // achou caminho (completo ou parcial)
    bool partial = false;  // o destino não é alcançável: o caminho vai até o ponto mais próximo
    std::vector<NavVec3> points;  // cantos do caminho, do início ao fim (inclui os dois)
  };
  /** Caminho andável de `from` a `to` (cantos onde é preciso virar). */
  PathResult findPath(const std::string& level, const NavVec3& from, const NavVec3& to,
                      const NavVec3& offset = {}, int maxPoints = 64) const;
  /** Altura do chão em (x, y). zHint escolhe o andar certo quando há chão sobreposto (ponte, 2º piso). */
  bool groundZ(const std::string& level, float x, float y, float zHint, float& outZ,
               const NavVec3& offset = {}) const;
  /** Dá para ir em linha reta de `from` a `to` sem sair da navmesh? (parede, pilar e buraco bloqueiam) */
  bool hasLineOfSight(const std::string& level, const NavVec3& from, const NavVec3& to,
                      const NavVec3& offset = {}) const;
  /** Ponto da navmesh mais próximo de `p` (até searchRadius na horizontal). */
  bool nearestPoint(const std::string& level, const NavVec3& p, NavVec3& out, const NavVec3& offset = {},
                    float searchRadius = 300.f) const;
  /** Ponto andável aleatório até `radius` de `center`, alcançável a partir dele (wander). */
  bool randomPointAround(const std::string& level, const NavVec3& center, float radius, NavVec3& out,
                         const NavVec3& offset = {}) const;

  /**
   * Anda de `from` em direção a `to` sem sair da navmesh: na parede desliza ao longo dela e para.
   * `out` traz o ponto final com o z do chão. Feito para passos curtos (um tick); false = sem malha ali.
   */
  bool moveAlongSurface(const std::string& level, const NavVec3& from, const NavVec3& to, NavVec3& out,
                        const NavVec3& offset = {}) const;

  /**
   * Deslocamento forçado em linha reta (knockback, puxão, investida, salto, dash): para na primeira borda
   * da navmesh no caminho (parede, pilar, buraco), sem deslizar, `margin` cm antes dela.
   * `out` traz o ponto final com o z do chão. false = sem malha ou `from` fora dela (use o destino antigo).
   */
  bool clampStraightMove(const std::string& level, const NavVec3& from, const NavVec3& to, NavVec3& out,
                         const NavVec3& offset = {}, float margin = 10.f) const;

  /** nav_status: malhas carregadas, tiles, polígonos, tempo e erros. */
  nlohmann::json statusJson() const;

 private:
  struct Entry {
    uint64_t uid = 0;
    std::string level;
    NavMeshPtr mesh;
    NavAgentParams agent;
    NavBuildStats stats;
  };

  std::shared_ptr<const Entry> find(const std::string& level) const;
  bool loadFile(const std::string& levelName, std::string& err);
  void workerLoop();
  void loadAllFromDir();

  Settings settings_;
  mutable std::mutex mu_;
  std::unordered_map<std::string, std::shared_ptr<const Entry>> meshes_;
  std::unordered_map<std::string, std::string> errors_;  // level -> último erro de carga

  std::mutex workMu_;
  std::condition_variable workCv_;
  bool reloadRequested_ = false;
  std::atomic<bool> stopping_{false};
  std::thread worker_;
};

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
