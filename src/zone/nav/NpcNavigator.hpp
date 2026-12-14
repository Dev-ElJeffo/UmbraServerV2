#pragma once
// NpcNavigator.hpp — seguidor de caminho dos mobs sobre a navmesh (etapa N2).
// Guia: docs_main/GUIA_NAVMESH_UE561.md §10 (cada movimento explicado).
//
// Não conhece NpcManager nem combate: recebe posição, destino e o tamanho do passo do tick e devolve
// a posição nova (com o z do chão). Quando não há malha no lugar, devolve handled=false e quem chamou
// usa o movimento antigo (linha reta).
#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

#include "zone/nav/NavMeshService.hpp"

namespace Umbra {
namespace Zone {
namespace Nav {

/** Qual malha uma camada usa: level do canal (camada 0) ou do molde da cópia (offset = origem da cópia). */
struct NavContext {
  const NavMeshService* service = nullptr;
  std::string level;
  NavVec3 offset;
  /** Malha carregada no momento em que o contexto foi montado. */
  bool ready = false;
};

/** Estado de navegação de um mob (fica no NpcRuntimeInstance; zera ao renascer ou ser movido). */
struct NpcNavState {
  std::vector<NavVec3> path;  // cantos do caminho atual (mundo)
  size_t next = 0;            // índice do próximo canto a alcançar
  NavVec3 goal;               // destino usado no último cálculo
  bool hasGoal = false;
  bool partial = false;       // o destino não era alcançável: o caminho termina no ponto mais perto
  std::chrono::steady_clock::time_point repathAt{};

  void clear() {
    path.clear();
    next = 0;
    hasGoal = false;
    partial = false;
    repathAt = {};
  }
};

struct NavStepParams {
  /** Intervalo mínimo entre dois cálculos para um destino que se mexe (perseguição). */
  int repathIntervalMs = 300;
  /** O destino precisa ter andado isso (cm, no plano) desde o último cálculo para recalcular. */
  float repathGoalDrift = 75.f;
};

struct NavStepResult {
  /** false = sem malha aqui (ou fora dela): use o movimento antigo. */
  bool handled = false;
  /** Chegou ao fim do caminho (o destino, ou o ponto mais perto dele se `partial`). */
  bool arrived = false;
  bool partial = false;
  /** Posição nova; z = chão da navmesh (sem a altura do pivô do personagem). */
  NavVec3 pos;
  /** Direção do movimento deste tick (para o yaw); 0,0 se não andou. */
  float dirX = 0.f;
  float dirY = 0.f;
};

/**
 * Anda `step` cm de `from` em direção a `goal` pela navmesh.
 * Recalcula o caminho quando não há caminho, quando o destino mudou mais que `repathGoalDrift` (e já
 * passou `repathIntervalMs`), ou quando o passo anterior bateu numa parede. Com linha de visão livre
 * o caminho é a reta (sem A*).
 */
NavStepResult advanceTowards(const NavContext& ctx, NpcNavState& st, const NavVec3& from, const NavVec3& goal,
                             float step, std::chrono::steady_clock::time_point now,
                             const NavStepParams& params = {});

/**
 * Empurrão curto (recuo do ranged, separação do corpo do jogador) sem atravessar parede.
 * false = sem malha: use o empurrão antigo.
 */
bool slideTo(const NavContext& ctx, const NavVec3& from, const NavVec3& to, NavVec3& out);

}  // namespace Nav
}  // namespace Zone
}  // namespace Umbra
