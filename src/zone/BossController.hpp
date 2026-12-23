#pragma once
// BossController.hpp — chefes com fases (etapa 5b, opcode 140).
//
// Config por TEMPLATE de NPC (npc_boss_configs/phases/phase_skills/phase_adds). Estado de cada chefe
// fica no próprio NpcRuntimeInstance (bossPhase, multiplicadores, enrage...). Tudo que muda a lista de
// NPCs (adds) ou depende da ordem do dano roda no combat worker (CombatCoreEngine::enqueueWorldOp),
// serializado com o processamento de combate.

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "zone/BossMechanicRules.hpp"
#include "zone/NpcManager.hpp"

namespace Umbra {
namespace Database {
class MySQLConnector;
}
namespace Zone {

class MovementServer;
class CombatCoreEngine;

struct BossPhaseDef {
  uint8_t order = 1;
  std::string name;
  /** Entra quando a vida <= X% (a fase 1 ignora). */
  uint8_t hpThresholdPct = 100;
  float damageMult = 1.f;
  float speedMult = 1.f;
  float attackCooldownMult = 1.f;
  uint32_t invulnerableMs = 0;
  std::string announce;
  std::string animPath;
  std::string vfxPath;
  /** Vazio = skills do template. */
  std::vector<NpcRuntimeInstance::NpcBoundSkill> skills;
  struct Add {
    uint32_t templateId = 0;
    uint32_t count = 1;
    float radius = 400.f;
  };
  std::vector<Add> adds;
  /** E6b: mecânicas da fase (npc_boss_phase_mechanics), em ordem. */
  std::vector<BossMech::MechanicDef> mechanics;
};

struct BossConfigDef {
  uint32_t templateId = 0;
  uint32_t enrageSeconds = 0;
  float enrageDamageMult = 2.f;
  std::string enrageText;
  bool resetOnLeash = true;
  bool showBar = true;
  /** Ordenadas por phase_order; [0] = fase 1. Vazio = só barra/enrage. */
  std::vector<BossPhaseDef> phases;
};

// ---- Funções puras (tests/test_boss_phases.cpp) ----

/** Índice da fase mais profunda alcançada com essa vida (0 = fase 1). Fases só avançam: o chamador
 *  aplica do índice atual + 1 até o retornado. */
size_t bossPhaseIndexForHealth(const std::vector<BossPhaseDef>& phases, int32_t currentHealth, int32_t maxHealth);

/** Enrage vence? (enrageSeconds 0 = nunca). */
bool bossEnrageDue(uint32_t enrageSeconds, int64_t combatElapsedMs);

class BossController {
 public:
  BossController(std::shared_ptr<Database::MySQLConnector> db, NpcManager* npcs, MovementServer* movement,
                 CombatCoreEngine* combat);

  /** npc_boss_* → memória. Retorna quantos templates são chefes. */
  size_t reload();
  bool isBossTemplate(uint32_t templateId) const;

  /** NPC tomou dano (qualquer thread): enfileira a checagem de fase no combat worker. */
  void onNpcDamaged(uint32_t npcInstanceId, uint32_t attackerPlayerId);
  /** NPC morreu (qualquer thread): esconde a barra e remove os adds do chefe (no combat worker). */
  void onNpcDied(uint32_t npcInstanceId);
  /** 1 s (tick da zone): enfileira a varredura de entrada em combate, enrage e reset. */
  void tick();

  /** 140 dos chefes em combate na camada, só para o cliente (quem entra/troca de camada). */
  void sendSnapshotToClient(uint32_t clientId, uint32_t layer);

  /**
   * E6b: tick fino (thread do tick da zone). A cada ~50 ms, se algum chefe tem mecânica, enfileira o
   * processamento no combat worker (onde fica todo o estado das mecânicas).
   */
  void tickMechanics(int64_t nowMs);

 private:
  /** E6b: uma mecânica rodando (ondas já avisadas e acertos pendentes). */
  struct MechRun {
    BossMech::MechanicDef def;
    uint16_t runId = 0;
    uint32_t seed = 1;
    /** Posição e yaw do chefe no início (centro da sala; base da rotação de linhas e cones). */
    float roomX = 0.f, roomY = 0.f, roomZ = 0.f, roomYaw = 0.f;
    uint8_t nextWave = 0;
    int64_t nextWaveAtMs = 0;
    struct PendingWave {
      int64_t hitAtMs = 0;
      std::vector<BossMech::MechShape> shapes;
      /** Flag 2: o chefe salta no círculo um pouco antes do acerto (chega junto com o dano). */
      bool leap = false;
      int64_t leapAtMs = 0;
    };
    std::vector<PendingWave> pending;
  };
  /** E6b: relógios das mecânicas da fase atual de um chefe em combate (só no combat worker). */
  struct MechState {
    uint32_t templateId = 0;
    size_t phaseIdx = 0;
    std::vector<BossMech::MechanicDef> mechanics;
    /** Próximo início de cada mecânica (ms); -1 = já usou (gatilho único) ou espera a vida. */
    std::vector<int64_t> nextAtMs;
    std::vector<bool> done;
    bool hasRun = false;
    MechRun run;
  };

  struct ScanEntry {
    uint32_t npcId = 0;
    uint32_t templateId = 0;
    uint32_t layer = 0;
    bool chasing = false;
    bool inCombat = false;
    bool enraged = false;
    int64_t combatMs = 0;
  };

  bool getConfig(uint32_t templateId, BossConfigDef& out) const;
  void processDamage(uint32_t npcInstanceId, uint32_t attackerPlayerId);
  void processDeath(uint32_t npcInstanceId);
  void processScan();
  void resetBoss(uint32_t npcInstanceId, const BossConfigDef& cfg);
  BossStatePayload buildState(const NpcRuntimeInstance& inst, const BossConfigDef& cfg) const;
  void broadcastState(uint32_t layer, const BossStatePayload& p);
  /** E6b (combat worker): liga os relógios das mecânicas da fase (entrada em combate ou troca de fase). */
  void startPhaseMechanics(uint32_t npcInstanceId, uint32_t templateId, size_t phaseIdx,
                           const std::vector<BossMech::MechanicDef>& mechanics);
  /** E6b (combat worker): para as mecânicas (morte, reset) e solta o chefe. */
  void stopMechanics(uint32_t npcInstanceId);
  void processMechanics(int64_t nowMs);
  /** Manda o 162 da onda e agenda o acerto. false = onda vazia (ninguém perto no padrão 1). */
  bool emitWave(uint32_t npcInstanceId, uint32_t layer, MechRun& run, float bx, float by, float bz, float byaw,
                int64_t nowMs);
  void resolveWave(uint32_t npcInstanceId, const MechRun& run, const MechRun::PendingWave& wave);

  std::shared_ptr<Database::MySQLConnector> db_;
  NpcManager* npcs_ = nullptr;
  MovementServer* movement_ = nullptr;
  CombatCoreEngine* combat_ = nullptr;

  mutable std::mutex mu_;
  std::unordered_map<uint32_t, BossConfigDef> configs_;

  /** E6b: só no combat worker. activeMechBosses_ deixa o tick da zone barato sem tocar no mapa. */
  std::unordered_map<uint32_t, MechState> mech_;
  std::atomic<size_t> activeMechBosses_{0};
  std::atomic<bool> mechQueued_{false};
  int64_t lastMechTickMs_ = 0;
  uint16_t nextRunId_ = 1;
};

}  // namespace Zone
}  // namespace Umbra
