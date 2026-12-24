#pragma once
// ArenaBotBrain.hpp — cérebro dos bots da arena (etapa D2), no tick da zone (arena.bots.tick_hz, padrão 30).
// Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §5.3. Guia: docs_main/GUIA_ARENA_BOTS_UE561.md §2.
//
// A cada tick, para cada bot numa partida em luta:
//  1. percepção: inimigos e aliados da partida (posição, velocidade, HP%, se conjuram), telegraphs;
//  2. esquiva: dentro de um telegraph inimigo → dash para fora (dodge_chance, cooldown real do dash);
//  3. alvo pela política do perfil, com histerese (focus_discipline);
//  4. skill pela lista de prioridade (ou automática) e básica no alcance; tudo pelo mesmo caminho
//     do jogador (enqueueSkillCast/enqueueBasicAttack): cooldown, mana, alcance e CC valem igual;
//  5. movimento pela navmesh da cópia: melee cola, ranged mantém distância, faz kite e strafe.
// A12 (combate action): o básico sai como golpe action (cápsula/projétil na direção do bot, com o
// erro de mira do perfil) e, contra golpe anunciado que não deu para esquivar, o bot ergue a guarda
// (guard_chance) e às vezes cronometra o parry (parry_chance), sempre pelo mesmo 164 do jogador.
// O tempo de reação (reaction_ms ±30%) separa perceber de agir.
//
// Regra da zone: nada de MySQL aqui. Lê movimento, combate (caches) e navmesh.

#include <chrono>
#include <cstdint>
#include <functional>
#include <mutex>
#include <random>
#include <unordered_map>
#include <vector>

#include "zone/BotBrainRules.hpp"
#include "zone/BotService.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/nav/NpcNavigator.hpp"

namespace Umbra {
namespace Zone {

class MovementServer;
class CombatCoreEngine;
class ArenaService;

class ArenaBotBrain {
 public:
  using NavResolver = std::function<void(std::unordered_map<uint32_t, Nav::NavContext>&)>;

  ArenaBotBrain(MovementServer* movement, CombatCoreEngine* combat, ArenaService* arena, BotService* bots);

  void setNavigation(NavResolver resolver) { navResolver_ = std::move(resolver); }
  /** Velocidade de corrida do bot (cm/s), a mesma do personagem do jogador. */
  void setMoveSpeed(float cmPerSec) { moveSpeed_ = std::clamp(cmPerSec, 100.f, 2000.f); }
  /**
   * Altura do pivô do bot sobre o chão (cm): meia altura da cápsula do personagem (UE: 96).
   * Antes era deduzida do Z de entrada da arena (150) e o bot flutuava ~54 cm.
   */
  void setPivotZ(float cm) { pivotZ_ = std::clamp(cm, 0.f, 250.f); }

  /** Cast de jogador anunciado (thread do combate): guarda o telegraph para a esquiva. */
  void onCastObserved(const SkillCastBroadcastPayload& cast);
  /** A12: golpe básico de jogador anunciado (99, thread do combate): guarda para a guarda/parry. */
  void onBasicObserved(const BasicAttackBroadcastPayload& basic);

  /** Tick da zone (10–60 Hz; padrão 30). */
  void tick();

 private:
  struct Track {
    float x = 0.f, y = 0.f, z = 0.f;
    float vx = 0.f, vy = 0.f;
    int64_t atMs = 0;
  };

  struct BotState {
    uint32_t matchId = 0;
    bool loaded = false;
    BotService::Loadout loadout;
    uint16_t basicRange = 250;
    uint32_t basicCooldownMs = 800;
    bool ranged = false;
    float keepRange = 200.f;
    uint32_t targetId = 0;
    int64_t nextDecisionMs = 0;
    int64_t nextBasicMs = 0;
    int64_t castLockUntilMs = 0;  // cast sem mover
    int64_t pauseUntilMs = 0;     // deslocado (knockback, dash): não anda por cima da animação
    Nav::NpcNavState nav;
    float pivotZ = 0.f;
    bool pivotKnown = false;
    bool hasLast = false;
    float lastX = 0.f, lastY = 0.f, lastZ = 0.f, lastYaw = 0.f;
    int64_t lastMoveMs = 0;
    int64_t nextGroundCheckMs = 0;
    float strafeSign = 1.f;
    int64_t strafeUntilMs = 0;
    int64_t nextStrafeMs = 0;
    /** Telegraphs já sorteados (não sorteia o mesmo golpe duas vezes). */
    std::vector<uint64_t> rolledThreats;
    int64_t dashAtMs = 0;
    float dashYaw = 0.f;
    uint32_t skillsCast = 0;
    uint32_t basicsCast = 0;
    uint32_t dashes = 0;
    // A12: guarda planejada contra golpe anunciado (0 = nada planejado).
    int64_t guardAtMs = 0;
    int64_t guardReleaseMs = 0;
    bool guardRaised = false;
    uint32_t guardSourceId = 0;
    uint32_t guards = 0;
    uint32_t parriesPlanned = 0;
    /** Contagem: buffs já usados antes da luta (um de cada, como um jogador faz). */
    std::vector<uint32_t> prebuffed;
    int64_t nextPrebuffMs = 0;
  };

  struct MemberView {
    uint32_t id = 0;
    uint8_t team = 0;
    bool alive = false;
    bool isBot = false;
    bool online = false;
    float x = 0.f, y = 0.f, z = 0.f;
    uint32_t layer = 0;
    float hpPct = 1.f;
    float vx = 0.f, vy = 0.f;
    uint32_t classId = 0;
  };

  void loadBot(uint32_t botId, BotState& st);
  void thinkBot(uint32_t botId, BotState& st, const std::vector<MemberView>& members,
                const std::vector<std::pair<uint32_t, uint32_t>>& hits, const Nav::NavContext* nav, int64_t now,
                float dtSec);
  /** Tenta uma skill da lista; true = mandou o cast. */
  bool tryCastSkill(uint32_t botId, BotState& st, const MemberView& self, const std::vector<MemberView>& members,
                    const MemberView* target, int64_t now);
  void moveBot(uint32_t botId, BotState& st, const MemberView& self, const MemberView* target,
               const Nav::NavContext* nav, int64_t now, float dtSec);
  void faceTarget(uint32_t botId, BotState& st, const MemberView& self, const MemberView* target);
  /** Contagem: usa um buff em si mesmo (não cura, não dano) que ainda não usou nesta contagem. */
  void preBuff(uint32_t botId, BotState& st, const MemberView& self, int64_t now);
  /** Parado: encosta o bot no chão da malha (spawn e respawn vêm com o Z do ponto, acima do chão).
   *  No máximo a cada 500 ms; devolve o z em uso. */
  float snapToGround(uint32_t botId, BotState& st, const MemberView& self, const Nav::NavContext* nav, int64_t now);
  bool isHealerClass(uint32_t classId);
  float roll01();
  float gaussian(float sigma);

  MovementServer* movement_ = nullptr;
  CombatCoreEngine* combat_ = nullptr;
  ArenaService* arena_ = nullptr;
  BotService* bots_ = nullptr;
  NavResolver navResolver_;
  float moveSpeed_ = 600.f;
  float pivotZ_ = 96.f;

  std::unordered_map<uint32_t, BotState> states_;
  std::unordered_map<uint32_t, Track> tracks_;
  std::unordered_map<uint32_t, bool> healerByClass_;
  int64_t lastTickMs_ = 0;
  int64_t lastStatsLogMs_ = 0;
  std::mt19937 rng_{std::random_device{}()};

  /** A12: golpe anunciado sem forma (básico ou skill de alvo), para a guarda. */
  struct StrikeThreat {
    uint32_t sourceId = 0;
    uint32_t targetId = 0;  // 0 = golpe action sem alvo: vale quem estiver no alcance
    float reach = 0.f;      // alcance do golpe (cm) quando targetId = 0
    bool ranged = false;    // básico à distância: soma a viagem estimada do projétil
    int64_t seenAtMs = 0;
    int64_t hitAtMs = 0;
  };
  /** Planeja a guarda (se ainda não há uma) contra o golpe; true = planejou. */
  bool planGuardAgainst(uint32_t botId, BotState& st, uint32_t sourceId, int64_t seenAtMs, int64_t hitAtMs,
                        bool precise);

  std::mutex threatMu_;
  std::vector<BotBrain::Threat> threats_;
  std::vector<StrikeThreat> strikes_;  // sob threatMu_
};

}  // namespace Zone
}  // namespace Umbra
