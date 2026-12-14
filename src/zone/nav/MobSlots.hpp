#pragma once
// MobSlots.hpp — vagas em anel em volta do alvo: cada mob que persegue/ataca o mesmo jogador fica numa
// posição diferente (sem empilhar). Guia: docs_main/GUIA_NAVMESH_UE561.md §11.
//
// Não depende de NpcManager nem da navmesh: entra a lista de mobs (posição, corpo, raio do anel) e sai
// o ponto de cada um. Quem chama leva o mob até o ponto (pela malha, se houver).
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

namespace Umbra {
namespace Zone {
namespace Nav {

struct SlotInput {
  uint32_t npcId = 0;
  uint32_t layer = 0;     // camada (0 = mundo aberto; >0 = cópia)
  uint32_t targetId = 0;  // jogador perseguido/atacado
  float x = 0.f;
  float y = 0.f;
  float bodyRadius = 45.f;  // raio do corpo do mob (cápsula x escala)
  float ringRadius = 150.f; // distância do jogador na vaga de ataque (anel 1)
};

struct SlotAssign {
  float angle = 0.f;   // radianos, em volta do alvo
  float radius = 0.f;  // distância do alvo
  uint8_t ring = 0;    // 0 = anel de ataque; 1+ = espera (mais longe)
  float x = 0.f;       // ponto da vaga (mundo)
  float y = 0.f;
};

/** Folga entre dois corpos vizinhos no anel (cm). */
inline constexpr float kSlotBodyGap = 20.f;
/** Anéis no máximo (o último recebe todos os que sobrarem, mais apertados). */
inline constexpr int kSlotMaxRings = 3;

/**
 * Calcula as vagas. Agrupa por (camada, alvo, tipo de anel: corpo a corpo ou distância); dentro do grupo,
 * os mais perto do alvo ficam no anel 1 até lotar, o resto vai para os anéis de espera. Em cada anel o mob
 * parte do ângulo em que já está, e os ângulos são afastados até caber o corpo de cada um + a folga.
 * Mob sozinho no grupo: vaga = ângulo atual (nada muda para ele).
 * `targetPos` devolve a posição do alvo; false = alvo sumiu (os mobs dele ficam sem vaga).
 */
std::unordered_map<uint32_t, SlotAssign> computeMobSlots(
    const std::vector<SlotInput>& mobs,
    const std::function<bool(uint32_t layer, uint32_t targetId, float& x, float& y)>& targetPos);

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
