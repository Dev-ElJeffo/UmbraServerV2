#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "zone/nav/MobSlots.hpp"
#include "zone/nav/NpcNavigator.hpp"

namespace Umbra {
namespace Zone {

class NpcManager;
class MovementServer;
class CombatCoreEngine;

/**
 * AI autoritativa de mobs: wander circular, aggro por raio/dano, chase, leash e basic attack.
 * Roda no tick da zone; sync de posição via opcode 102 (throttle).
 * N2 (docs_main/GUIA_NAVMESH_UE561.md §10): com navmesh no level da camada, todo movimento segue a malha;
 * sem malha, linha reta como antes.
 * Vagas (§11): vários mobs no mesmo jogador ficam em posições diferentes em volta dele.
 */
class NpcAiSystem {
public:
  /** Preenche camada → contexto de navmesh (0 = level do canal; >0 = cópia de instância/arena). */
  using NavContextResolver = std::function<void(std::unordered_map<uint32_t, Nav::NavContext>&)>;

  NpcAiSystem(NpcManager* npcManager, MovementServer* movementServer, CombatCoreEngine* combat);

  void tick(float deltaSeconds);

  /** Liga a navmesh (pode ser chamado com o worker do combate rodando). resolver vazio = desliga. */
  void setNavigation(NavContextResolver resolver);

private:
  /** Refaz o cache de contextos (no máximo 1x/s), antes do forEachAlive (sem lock dos NPCs). */
  void refreshNavContexts(const std::chrono::steady_clock::time_point& now);

  NpcManager* npcManager_ = nullptr;
  MovementServer* movementServer_ = nullptr;
  CombatCoreEngine* combat_ = nullptr;

  std::mutex navMu_;
  NavContextResolver navResolver_;
  std::atomic<bool> navDirty_{true};
  // Só a thread do tick lê/escreve estes dois.
  std::unordered_map<uint32_t, Nav::NavContext> navContexts_;
  std::chrono::steady_clock::time_point navContextsAt_{};

  // Vagas em volta do alvo (GUIA_NAVMESH_UE561.md §11). Só a thread do tick usa.
  // Posições dos mobs em perseguição/combate: as do tick anterior entram no cálculo das vagas deste tick.
  std::vector<Nav::SlotInput> slotInputs_;
  std::vector<Nav::SlotInput> prevSlotInputs_;
  std::unordered_map<uint32_t, Nav::SlotAssign> slots_;

  // ---- E5: cérebro dos mobs (GUIA_IA_MOBS_UE561.md). Só a thread do tick usa. ----
  /** Velocidade estimada de cada jogador (mira prevista do círculo no chão). */
  struct PlayerTrack {
    float x = 0.f, y = 0.f;
    float vx = 0.f, vy = 0.f;
    int64_t atMs = 0;
  };
  std::unordered_map<uint32_t, PlayerTrack> tracks_;
  /** Chamadas de pack: "camada|grupo" -> jogador. As deste tick são lidas no próximo. */
  struct PackPull {
    uint32_t playerId = 0;
    float x = 0.f, y = 0.f;  // posição de quem chamou (o pack só vem até pack_link_radius)
  };
  std::unordered_map<std::string, PackPull> packPulls_;
  std::unordered_map<std::string, PackPull> packPullsNext_;
  // Os ajustes do cérebro vêm do perfil de cada NPC (NpcRuntimeInstance::aiProfile, npc_ai_profiles).
};

}  // namespace Zone
}  // namespace Umbra
