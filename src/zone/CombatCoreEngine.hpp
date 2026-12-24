#pragma once

#include "zone/BossMechanicRules.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/CombatImpactFeel.hpp"
#include "zone/LagCompensation.hpp"
#include "zone/ActionVitals.hpp"
#include "zone/NpcStrike.hpp"
#include "zone/PositionBonus.hpp"
#include "zone/PoiseRules.hpp"
#include "zone/StrikeHitShapes.hpp"
#include "zone/NpcManager.hpp"
#include "zone/NpcAiSystem.hpp"
#include "zone/CharacterStateLoader.hpp"
#include "zone/ItemSetService.hpp"
#include "zone/ReactionEngine.hpp"
#include "zone/QuestProgressService.hpp"
#include "zone/LootService.hpp"
#include "SkillService.hpp"
#include "CombatCalculator.hpp"
#include "database/MySQLConnector.hpp"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Umbra {
namespace Zone {

class MovementServer;

/** DOT/HOT ativo sobre uma instancia de NPC (in-memory; NPC nao usa active_dots). */
struct NpcDotInstance {
  uint32_t npcInstanceId = 0;
  uint32_t sourcePlayerId = 0;
  uint32_t skillId = 0;
  uint64_t dotBuffId = 0;
  int32_t tickValue = 0;   // negativo = dano, positivo = cura
  bool restoresMana = false;
  uint32_t intervalMs = 1000;
  uint8_t ticksRemaining = 0;
  int64_t expiresAtMs = 0;
  uint32_t durationMs = 0;
  std::chrono::steady_clock::time_point nextTickAt{};
};

/** DOT/HOT em jogador (in-memory). Evita poll MySQL active_dots no tick da zone (spikes 100–300ms). */
struct PlayerDotInstance {
  uint32_t targetPlayerId = 0;
  uint32_t sourcePlayerId = 0;
  uint32_t skillId = 0;
  uint64_t dotBuffId = 0;
  int32_t tickValue = 0;  // sempre positivo; isHeal decide o sinal
  bool isHeal = false;
  bool restoresMana = false;
  uint32_t intervalMs = 1000;
  uint8_t ticksRemaining = 0;
  int64_t expiresAtMs = 0;
  uint32_t durationMs = 0;
  std::chrono::steady_clock::time_point nextTickAt{};
};

/** Buff/debuff de skill em jogador (in-memory). Evita SELECT/INSERT sync em active_buffs
 *  no combat worker (media 1–3s com expire concorrente → fila → skills em cascata). */
struct PlayerBuffInstance {
  uint32_t targetPlayerId = 0;
  uint32_t sourcePlayerId = 0;
  uint32_t skillId = 0;
  uint8_t effectOrder = 0;
  uint64_t buffId = 0;
  uint8_t buffType = 0;
  uint8_t stacks = 1;
  int32_t valueFlat = 0;
  int16_t valuePercent = 0;
  int64_t expiresAtMs = 0;
  uint32_t durationMs = 0;
  std::string targetStat;
  std::string skillName;
  std::string iconPath;
  std::string effectTypeStr;
};

/** Buff/debuff de skill em NPC (in-memory; NPC nao usa active_buffs MySQL). */
struct NpcBuffInstance {
  uint32_t npcInstanceId = 0;
  uint64_t buffId = 0;
  uint32_t sourcePlayerId = 0;
  uint32_t skillId = 0;
  uint8_t effectOrder = 0;
  uint8_t buffType = 0;
  uint8_t stacks = 1;
  int32_t valueFlat = 0;
  int16_t valuePercent = 0;
  int64_t expiresAtMs = 0;
  uint32_t durationMs = 0;
  std::string targetStat;
  std::string skillName;
  std::string iconPath;
  std::string effectTypeStr;
};

class CombatCoreEngine {
public:
  CombatCoreEngine() = default;
  ~CombatCoreEngine();

  bool initialize(uint32_t zoneId,
                    std::shared_ptr<Database::MySQLConnector> db,
                    MovementServer* movementServer);
  /** Para o worker de combate e drena a fila (idempotente). */
  void shutdown();

  void tick(float deltaSeconds);
  /** Aplica hits adiados por castTimeMs (animation cancel cancela o pendente). */
  void tickPendingSkillHits();
  /** Regeneracao passiva de HP/MP dos jogadores online (tick lento). */
  void tickRegen(float deltaSeconds);
  /** Expira buffs de skill em memória (sem poll MySQL active_buffs). */
  void tickBuffExpirations();
  void sendNpcSnapshotToClient(uint32_t clientId);
  /** Reenvia buffs/DOTs ativos de NPCs (opcode 104) a um cliente que acabou de conectar. */
  void sendNpcBuffSnapshotToClient(uint32_t clientId);
  /** Reenvia buffs/DOTs de jogadores online (opcode 104) a um cliente que acabou de conectar. */
  void sendPlayerBuffSnapshotToClient(uint32_t clientId);
  /** Reenvia buffs/DOTs de um NPC (ou todos se npcInstanceId==0) via opcode 104. */
  void sendNpcBuffSnapshotForNpc(uint32_t clientId, uint32_t npcInstanceId);

  /** Hot spawn: carrega instância do DB e broadcast opcode 100 a todos os clientes. */
  bool spawnNpcInstance(uint32_t npcInstanceId);
  bool despawnNpcInstance(uint32_t npcInstanceId, uint8_t reason = 0);
  /** Move NPC em runtime e rebroadcast spawn (opcode 100). Não grava MySQL (Manager/PHP). */
  bool moveNpcInstance(uint32_t npcInstanceId, float x, float y, float z, float yaw);
  /** Sincroniza instâncias novas do DB e broadcast spawn para cada uma adicionada. */
  size_t reloadMissingInstancesFromDatabase();
  /** Despawn todos → reload MySQL → spawn todos (corrige pos/home/roam em runtime). */
  size_t reloadAllNpcInstancesFromDatabase();
  /** Recarrega definitions de skills (+ skill_rank_scaling) do MySQL em runtime. */
  bool reloadSkills();

  /** Spawn (100) para a camada do NPC (etapa 4: mundo aberto ou instância). */
  /** freshSpawn = surgiu agora (respawn/add de chefe): liga kNpcRoleFreshSpawn para o cliente tocar `spawn`. */
  void broadcastNpcSpawnToAll(const NpcRuntimeInstance& inst, bool freshSpawn = false);
  /** Despawn (101) para a camada do NPC. */
  void broadcastNpcDespawnToAll(uint32_t npcInstanceId, uint8_t reason = 0);

  // ---- Instâncias (etapa 4) ----
  /** Clona os NPCs do molde na camada e manda o spawn a quem estiver nela (no combat worker). */
  void enqueueSpawnInstanceNpcs(uint32_t instanceTemplateId, uint32_t instanceId, float originX, float originY,
                                float originZ, float hpMult = 1.f, float damageMult = 1.f);
  /** Etapa 5: atacáveis/chefes do molde (totais do progresso da dungeon). */
  NpcManager::MoldeRoleCounts instanceMoldeRoleCounts(uint32_t instanceTemplateId) const;
  /**
   * Etapa 5: NPC de cópia morreu (instanceId, npcId, dungeonRole, killerPlayerId). Roda no combat worker;
   * não chamar de volta o CombatCoreEngine sob lock.
   */
  void setInstanceNpcKilledHook(std::function<void(uint32_t, uint32_t, uint8_t, uint32_t)> hook) {
    instanceNpcKilledHook_ = std::move(hook);
  }
  /** Remove os clones da camada e manda o despawn (no combat worker). */
  void enqueueRemoveInstanceNpcs(uint32_t instanceId);
  /** O player trocou de camada: despawn dos NPCs da antiga e snapshot da nova, só para ele (no worker). */
  void enqueueNpcLayerSwitch(uint32_t playerId, uint32_t oldLayer, uint32_t newLayer);
  /** Etapa 5b: tarefa serializada no combat worker (mudança estrutural de NPCs, fases de chefe). */
  void enqueueWorldOp(std::function<void()> op);
  /** Etapa 5b: chefes com fases (dano/morte de NPC e snapshot do 140). */
  void setBossController(class BossController* boss) { bossController_ = boss; }
  /** Etapa 5b: chefe reiniciou (wipe/leash) → remove DOTs e debuffs dos jogadores nele e avisa os clientes. */
  void clearNpcHostileEffects(uint32_t npcInstanceId);
  /** Etapa 6: duelo e regras de PvP (pvp_settings). */
  void setDuelService(class DuelService* duel) { duelService_ = duel; }
  /** Arena (etapa B): times, K/D/A e bloqueio de dano fora da luta (só no servidor de arena). */
  void setArenaService(class ArenaService* arena) { arenaService_ = arena; }
  /**
   * Arena (no combat worker): limpa DOTs/HOTs, buffs e debuffs dos jogadores, cancela casts,
   * zera cooldowns (opcional), enche HP/MP e renasce cada um no spawn da cópia (91).
   */
  void enqueueArenaReset(std::vector<uint32_t> playerIds, bool resetCooldowns);
  /**
   * Arena: proteção ao renascer (INVULNERABLE só em memória, sem skill). Acaba no tempo ou quando o
   * jogador ataca (básico em alvo ou skill de inimigo/área). Ícone e 118 pelo caminho normal de buff.
   */
  void enqueueArenaSpawnProtection(std::vector<uint32_t> playerIds, uint32_t durationMs);
  void endArenaSpawnProtection(uint32_t playerId);
  /** target_stat que marca o buff da proteção (o cliente pode usar para o texto do ícone). */
  static constexpr const char* kArenaSpawnProtectTag = "arena_spawn_protect";
  /**
   * Ponto único de PvP: o jogador src pode afetar tgt? hostile = dano/debuff; false = cura/buff.
   * Hoje: duelo + pvp_settings.open_world_pvp. Futuro: facção e safezones entram aqui.
   */
  bool canAffectPlayer(uint32_t sourcePlayerId, uint32_t targetPlayerId, bool hostile) const;
  /** Lê combat_formula_settings (reload_combat_formulas). false = tabela ausente (padrões). */
  bool reloadCombatFormulas();
  /** Relê os conjuntos de equipamento (reload_item_sets) e recalcula os jogadores online. */
  bool reloadItemSets();
  /**
   * Fim do duelo (no combat worker): remove efeitos de um no outro. restore = volta HP/MP ao que
   * cada um tinha no aceite (hp/mp < 0 = sem foto, não restaura). Rodada 9 (D1): antes enchia
   * tudo, e duelar um amigo e desistir na contagem virava cura e mana completas de graça.
   */
  void enqueueDuelCleanup(uint32_t playerA, uint32_t playerB, bool restore, int32_t hpA = -1, int32_t mpA = -1,
                          int32_t hpB = -1, int32_t mpB = -1);
  /** Recarrega os NPCs dos moldes (reload_instances). */
  size_t reloadInstanceMoldes();
  /** E5: relê o cérebro e os perfis de IA dos mobs (npc_ai_profiles) e aplica nos NPCs vivos (reload_npc_ai). */
  size_t reloadNpcAiProfiles();
  /** Dados do NPC portal (false se não for portal). */
  bool getNpcPortalInfo(uint32_t npcInstanceId, NpcManager::PortalInfo& out) const;
  /** Arena (etapa C): NPC Mestre da Arena (posição e raio para a checagem de distância do 151). */
  bool getNpcArenaMasterInfo(uint32_t npcInstanceId, NpcManager::PortalInfo& out) const;
  size_t instanceMoldeNpcCount(uint32_t instanceTemplateId) const;

  const NpcManager* getNpcManager() const { return npcManager_.get(); }
  /** Etapa 5b: BossController muta NPCs (sempre no combat worker ou sob o lock do NpcManager). */
  NpcManager* getNpcManagerMutable() { return npcManager_.get(); }
  CharacterStateLoader* getCharacterStateLoader() { return stateLoader_.get(); }
  QuestProgressService* getQuestProgressService() { return questProgressService_.get(); }

  void processSkillCast(uint32_t sourcePlayerId, const SkillCastPayload& payload);
  /** Aplica só a resolução de hit (após castTimeMs). Não revalida CD/mana nem rebroadcast 97. */
  void finalizeSkillCastHit(uint32_t sourcePlayerId, const SkillCastPayload& payload);
  void processBasicAttack(uint32_t sourcePlayerId, const BasicAttackPayload& payload);
  /** Basic attack autoritativo do mob (NPC → player). */
  void processNpcBasicAttack(uint32_t npcInstanceId, uint32_t targetPlayerId);
  /** groundAimXY (E5, opcional): centro previsto do círculo no chão (aim 1); nullptr = posição do alvo. */
  void processNpcSkillCast(uint32_t npcInstanceId, uint32_t targetPlayerId, uint32_t npcSkillId,
                           const float* groundAimXY = nullptr);
  /** Skill shot de NPC: forma travada no início do cast (telegraph do opcode 97). mode 0 = alvo único. */
  struct NpcAimLock {
    uint8_t mode = 0;  // Combat::AimMode (1, 2, 3, 5; E6a: 4 investida, 6 projétil, 7 salto)
    float x = 0.f, y = 0.f, z = 0.f;
    float yawDeg = 0.f;
  };
  /** Hit da skill do NPC (imediato ou no fim do cast agendado). */
  void resolveNpcSkillCast(uint32_t npcInstanceId, uint32_t targetPlayerId, uint32_t npcSkillId,
                           uint8_t rank, bool fromPendingCast, const NpcAimLock* aim = nullptr,
                           const float* lockedYawDeg = nullptr);
  /** Dano + efeitos da skill do NPC num player (sem checar alcance). */
  void resolveNpcSkillOnPlayer(uint32_t npcInstanceId, uint32_t targetPlayerId, uint32_t npcSkillId,
                               uint8_t rank, bool applySelfEffects);
  /** E6b: jogadores vivos na camada do NPC até maxDist (mecânicas de chefe), em ordem de id. */
  std::vector<BossMech::MechTarget> listPlayersNearNpc(uint32_t npcInstanceId, float maxDist);
  /** E6b: jogadores da camada do NPC dentro da forma (respeita o i-frame do dash), mais perto primeiro. */
  std::vector<uint32_t> collectNpcShapeTargets(uint32_t npcInstanceId,
                                               const std::function<bool(float, float, float)>& inside,
                                               size_t maxTargets) {
    return collectShapePlayersForNpc(npcInstanceId, inside, maxTargets);
  }
  /** E6b: o chefe salta até o ponto (velocidade da skill; para na parede). to* volta corrigido. */
  bool leapNpcForMechanic(uint32_t npcInstanceId, uint32_t npcSkillId, float& toX, float& toY, float& toZ,
                          float yawDeg);
  /**
   * Resolve path de montage para cast de skill do NPC:
   * skill.cast_anim_path → anim_states_json.casts[] → skill → attacks[].
   * Não usa vfx_key (Niagara separado).
   */
  static std::string resolveNpcSkillCastAnimPath(NpcRuntimeInstance& inst,
                                                  const std::string& skillCastAnimOverride = "");
  /** Round-robin em attacks[] para basic do NPC. */
  static void pickNpcBasicAttackAnim(NpcRuntimeInstance& inst, std::string& outPath,
                                      uint8_t& outAnimIndex);
  /** N2: liga a navmesh na IA dos mobs (docs_main/GUIA_NAVMESH_UE561.md §10). Vazio = desliga. */
  void setNpcNavigation(NpcAiSystem::NavContextResolver resolver) {
    {
      // Cópia para o knockback/dash de bots e NPCs (clampDisplacementToNav).
      std::lock_guard<std::mutex> lock(displaceNavMu_);
      displaceNavResolver_ = resolver;
      displaceNavContexts_.clear();
      displaceNavAtMs_ = 0;
    }
    if (npcAi_) npcAi_->setNavigation(std::move(resolver));
  }
  /** Broadcast opcode 102 (HP + posição) — usado pelo NpcAiSystem. */
  void broadcastNpcStatePublic(const NpcStatePayload& payload, uint32_t layer) { broadcastNpcState(payload, layer); }
  void cancelPendingSkillHit(uint32_t sourcePlayerId);
  /** Aplica AGORA todos os hits pendentes do jogador (animation cancel de combo).
   *  Mana/CD já foram cobrados no cast; commitar evita perder dano do cast anterior. */
  void commitPendingSkillHitsNow(uint32_t sourcePlayerId);
  /** leapTakeoffMs > 0: salto (LEAP) decola nesse ms do cast e pousa no fim, quando sai o dano. */
  void scheduleSkillHit(uint32_t sourcePlayerId, const SkillCastPayload& payload, uint32_t delayMs,
                        int32_t manaCharged = 0, bool canMoveWhileCasting = true,
                        uint32_t leapTakeoffMs = 0);
  /** True se o player tem qualquer hit de cast pendente (sem a folga de isPlayerCasting). */
  bool hasPendingPlayerCast(uint32_t playerId);
  /**
   * Cancela o cast pendente do player e envia o opcode 122. Moved devolve mana e CD;
   * Interrupted/CrowdControl/Died não devolvem. Retorna true se havia cast.
   */
  bool interruptPlayerCast(uint32_t playerId, SkillCastInterruptReason reason);
  /** Cancela o cast pendente do NPC (opcode 122 com sourceType = NPC). */
  bool interruptNpcCast(uint32_t npcInstanceId, SkillCastInterruptReason reason);
  bool interruptCastOf(bool isNpc, uint32_t id, SkillCastInterruptReason reason);
  bool isNpcCasting(uint32_t npcInstanceId) const;
  /** True se o player tem cast em curso (hit pendente vencendo em mais de kCastGraceMs).
   *  Novo cast/ataque básico durante o cast é barrado. */
  bool isPlayerCasting(uint32_t playerId);

  /** Enfileira combate e retorna imediato (não bloqueia a thread de leitura WS). */
  void enqueueSkillCast(uint32_t sourcePlayerId, const SkillCastPayload& payload);
  /** Opcode 149: dash universal (toque duplo na direção). Só enfileira no combat worker. */
  void enqueuePlayerDash(uint32_t playerId, float yawDeg);
  /** Opcode 164 (A2/A3): corrida (kind 0) ou guarda (kind 1) liga/desliga. Só enfileira no combat worker. */
  void enqueueActionInput(uint32_t playerId, uint8_t kind, bool active);
  /** A10 (opcode 169): mira/parar do feixe canalizado. Só enfileira (recv do WS). */
  void enqueueChannelInput(uint32_t playerId, const ChannelBeamClientPayload& payload);

  // ---- Arena, etapa D2: leitura para o cérebro dos bots (thread-safe, sem MySQL) ----
  /** Skills carregadas (definições e cooldowns por player). */
  Combat::SkillService* getSkillService() { return skillService_.get(); }
  /** Alcance e cooldown da básica da classe (cópia sob mutex próprio). false = classe sem básica. */
  bool getBasicAttackInfo(uint32_t classId, uint16_t& rangeMax, uint32_t& cooldownMs) const;
  /** Fim do cooldown do dash (Core::steadyNowMs; 0 = pronto) e distância do dash (combat.dash.*). */
  int64_t getDashReadyAtMs(uint32_t playerId);
  float getDashDistance();
  /**
   * Observa os casts de jogador anunciados (o mesmo payload do broadcast, com a forma travada do
   * skill shot). Roda na thread do combate: quem observa só copia e sai.
   */
  void setPlayerCastObserver(std::function<void(const SkillCastBroadcastPayload&)> cb);
  /** A12: observa o golpe básico de jogador anunciado (99), para os bots erguerem a guarda. Mesma thread/regra. */
  void setPlayerBasicObserver(std::function<void(const BasicAttackBroadcastPayload&)> cb);
  /** A12: janela do parry (combat_formula_settings.parry_window_ms), para o bot cronometrar a guarda. */
  int32_t getParryWindowMs();
  /** True durante os i-frames do dash: formas e projéteis (skill shot) ignoram o player. */
  bool isDashDodging(uint32_t playerId, int64_t nowMs);
  void enqueueBasicAttack(uint32_t sourcePlayerId, const BasicAttackPayload& payload);
  /** Opcode 88 (ForeignVitalsNotify): enfileira o rebroadcast dos vitals do alvo.
   *  O worker relê HP/MP do DB (gravado pelo apply_vitals.php) e ignora os valores do cliente. */
  void enqueueForeignVitals(uint32_t senderPlayerId, const PlayerVitalsPayload& payload);

  /** Usado por ReactionEngine para opcode 104. */
  void broadcastSkillBuffSyncPublic(const SkillBuffSyncPayload& payload);
  void applyReactionBuff(uint32_t targetPlayerId, uint32_t sourcePlayerId, uint32_t skillId,
                         const Combat::SkillEffect& effect);
  void applyReactionCounterDamage(uint32_t ownerPlayerId, uint32_t targetPlayerId, uint32_t skillId,
                                  const Combat::SkillEffect& effect, int32_t fixedDamage = 0);
  void applyDirectPlayerDamage(uint32_t sourcePlayerId, uint32_t targetPlayerId, int32_t damage,
                               uint8_t reason);
  /** Preenche skillName/iconPath em payloads 104 incompletos (ex.: expiração). */
  void enrichSkillBuffSyncPayload(SkillBuffSyncPayload& payload);
  /** Write-behind SQL (ReactionEngine / hot path sem bloquear no MySQL). */
  void enqueueDbWritePublic(std::string sql) { enqueueDbWrite(std::move(sql)); }

  // ---- Canais (Fase 1, docs_main/PLANO_CANAIS_WORLD.md §6.2/§7) ----
  /** Janela de combate: dano dado ou recebido nos últimos 10 s bloqueia a troca de canal. */
  static constexpr int64_t kCombatTagMs = 10000;
  /** Fim da marca de combate em epoch ms (0 = fora de combate). Thread-safe. */
  int64_t getPlayerCombatUntilMs(uint32_t playerId) const;
  /** Restaura a marca vinda de player_runtime_state (fica com a maior). */
  void restorePlayerCombatUntilMs(uint32_t playerId, int64_t untilEpochMs);
  /** Cooldowns de skill ainda correndo: [[skill_id, expira_em_epoch_ms], ...]. */
  std::string exportSkillCooldownsJson(uint32_t playerId);
  /** Restaura cooldowns gravados (os já vencidos são ignorados; não encurta um que já corre). */
  void importSkillCooldownsJson(uint32_t playerId, const std::string& json);
  /**
   * Barreira de gravação: onFlushed roda (na thread de gravação) quando tudo o que o combat
   * worker e a fila de DB receberam ANTES desta chamada já foi gravado. FIFO + escritor único.
   */
  void enqueuePlayerBarrier(std::function<void()> onFlushed);

  /** Recarrega reações armadas quando jogador entra na zone. */
  void onPlayerJoinedZone(uint32_t playerId);
  /** Equip/unequip: recarrega stats do MySQL preservando HP/MP em memória. */
  void onPlayerEquipmentOrStatsChanged(uint32_t playerId);
  /** Se o jogador entrou já morto no DB/cache, força isDead + notify (sem reload de reações). */
  void syncJoinDeathState(uint32_t playerId);

  void setResolvePartyMembersCallback(std::function<std::vector<uint32_t>(uint32_t playerId)> cb);
  void setLootService(LootService* loot) { lootService_ = loot; }

  /** Multiplicador de velocidade (100 = base) para validação de movimento. */
  float getPlayerMovementSpeedPercent(uint32_t playerId);
  bool canPlayerMove(uint32_t playerId);
  bool canNpcMove(uint32_t npcInstanceId);
  bool canNpcMove(const NpcRuntimeInstance& npc);
  bool canNpcAct(uint32_t npcInstanceId, bool usesSkill);
  bool canNpcAct(const NpcRuntimeInstance& npc, bool usesSkill);
  float getNpcMovementSpeedPercent(uint32_t npcInstanceId);
  float getNpcMovementSpeedPercent(const NpcRuntimeInstance& npc);
  /** Players com STEALTH ativo. A IA chama antes do forEachAlive (não aninha locks). */
  std::unordered_set<uint32_t> snapshotStealthedPlayers();

  /** Efeito de um consumível já validado e descontado pelo ConsumableService (opcode 127/elemental). */
  struct ConsumableEffectJob {
    uint32_t playerId = 0;
    uint8_t source = 0;  // ConsumableSource
    uint32_t itemTemplateId = 0;
    uint32_t inventoryId = 0;
    uint32_t quantityRemaining = 0;
    std::string subtype;
    std::string itemName;
    std::string iconPath;
    int32_t healthRestore = 0;
    int32_t manaRestore = 0;
    std::string buffKey;
    int32_t buffValue = 0;
    uint32_t buffDurationMs = 0;
    int64_t buffExpiresAtMs = 0;
    int64_t cooldownExpiresAtMs = 0;
    uint32_t cooldownTotalMs = 0;
  };
  /** Aplica no combat worker: vida/mana (87), número para grupo/AOI (95), buff (85) e o 128 ao dono. */
  void enqueueConsumableEffect(const ConsumableEffectJob& job);

  /** Reenvia o 87 com os vitals do cache (corrige a UI do dono quando o 86 é recusado). */
  void resyncPlayerVitals(uint32_t playerId) { broadcastPlayerVitals(playerId); }

  /**
   * Rodada 9: recarrega os stats do banco (equip/buff) no combat worker e manda o 87/95 com o
   * máximo novo. Antes o 86 e o PartyStatsRefresh faziam esse MySQL no tick da zone.
   */
  void enqueueStatsReload(uint32_t playerId);

private:
  void processConsumableEffect(const ConsumableEffectJob& job);
  bool skillHasEffectType(const Combat::SkillData& skill, Combat::EffectType type,
                          uint8_t skillRank = 1) const;
  void armReactionSkill(uint32_t sourcePlayerId, const Combat::SkillData& skill);
  int32_t computeInstantHealDelta(const Combat::SkillData& skill, uint8_t rank,
                                  const Combat::CharacterState& sourceState,
                                  const Combat::CharacterState& healTarget, bool haveSource) const;
  bool tryGetPlayerPosition(uint32_t playerId, float& outX, float& outY, float& outZ) const;
  bool tryGetTargetPosition(uint8_t targetType, uint32_t targetId, float& outX, float& outY,
                            float& outZ) const;
  /**
   * Corrige targetType quando player_id e npc_instance_id colidem.
   * Se existir NPC vivo com o mesmo id e o caster estiver mais perto dele (ou o
   * "player" for stub em 0,0,0), reinterpreta como Npc.
   */
  void disambiguateTargetType(uint32_t sourcePlayerId, uint8_t& targetType, uint32_t targetId) const;
  bool validateSkillRange(uint32_t sourcePlayerId, const Combat::SkillData& skill,
                          const SkillCastPayload& payload,
                          SkillCastRejectReason* outFailReason = nullptr) const;
  void sendSkillCastRejected(uint32_t playerId, uint32_t skillId, SkillCastRejectReason reason,
                             const std::string& message = {});
  bool validateBasicAttackRange(uint32_t sourcePlayerId, uint8_t targetType, uint32_t targetId,
                                uint16_t rangeMax) const;

  bool loadBasicAttacks();
  bool loadPlayerClassId(uint32_t playerId, uint32_t& outClassId);
  uint8_t loadSkillRank(uint32_t playerId, uint32_t skillId);
  bool applyPlayerDamage(uint32_t sourcePlayerId, uint32_t targetPlayerId, int32_t delta, uint8_t reason,
                         bool isCrit = false, bool isDouble = false);
  void deductPlayerMana(uint32_t playerId, int32_t cost, int32_t knownCurrentHealth = -1,
                        int32_t knownCurrentMana = -1);
  void restorePlayerMana(uint32_t playerId, int32_t amount);
  /** Emite opcode 87. Caminho quente: usa valores conhecidos/cache (0 SELECT). */
  void broadcastPlayerVitals(uint32_t playerId, int32_t knownCurrentHealth = -1,
                             int32_t knownCurrentMana = -1);

  /** Aplica os efeitos DOT/HOT de uma skill no alvo (player via active_dots, NPC in-memory). */
  void applySkillEffects(uint32_t sourcePlayerId, uint8_t targetType, uint32_t targetId,
                         const Combat::SkillData& skill, const Combat::CharacterState& attacker,
                         bool haveAttacker, int32_t appliedDamage = 0);
  void insertPlayerDot(uint32_t sourcePlayerId, uint32_t targetPlayerId, uint32_t skillId,
                       const char* dotType, int32_t tickValue, uint32_t tickIntervalMs,
                       uint32_t ticksTotal, const Combat::SkillData& skill,
                       bool restoresMana = false);
  /** Aplica buff/debuff de player em memória + persistência write-behind (0 MySQL sync). */
  uint64_t applyPlayerBuffInMemory(uint32_t targetPlayerId, uint32_t sourcePlayerId,
                                   uint32_t skillId, const Combat::SkillEffect& effect,
                                   const Combat::SkillData& skill, uint8_t buffTypeCode);
  /** Duração do buff: efeito > skill > 5s, x (100 + buff_duration do caster)% em BUFF/SHIELD. */
  uint32_t effectiveBuffDurationMs(uint32_t sourcePlayerId, const Combat::SkillEffect& effect,
                                   const Combat::SkillData& skill, uint8_t buffTypeCode);
  /** Overlay dos buffs/debuffs/shield em memória sobre CharacterState (cálculo de combate). */
  void overlayRuntimeBuffs(uint32_t playerId, Combat::CharacterState& state);
  void overlayNpcRuntimeBuffs(uint32_t npcInstanceId, Combat::CharacterState& state);
  void hydratePlayerEffects(uint32_t playerId);
  bool hasNpcCrowdControl(uint32_t npcInstanceId, Combat::EffectType type);
  bool hasNpcCrowdControl(const NpcRuntimeInstance& npc, Combat::EffectType type);
  bool hasPlayerCrowdControl(uint32_t playerId, Combat::EffectType type);
  /** Consome pontos de SHIELD em playerBuffs_ após absorção no hit. */
  void consumePlayerShield(uint32_t playerId, int32_t absorbed);
  void tickNpcDots();
  void tickPlayerDots();
  void tickNpcBuffExpirations();
  void tickSummonExpirations();
  uint64_t applyNpcSkillBuff(uint32_t npcInstanceId, uint32_t sourcePlayerId, uint32_t skillId,
                             uint8_t buffType, const Combat::SkillEffect& eff,
                             const Combat::SkillData& skill);
  void writeCombatLog(uint32_t sourcePlayerId, uint32_t targetPlayerId, uint32_t skillId,
                      const char* actionType, int32_t value, bool isCrit, int32_t overkill);
  /** Resolve o defensor a partir do alvo. Retorna false se inválido/morto. */
  bool buildDefenderState(uint8_t targetType, uint32_t targetId, Combat::CharacterState& out,
                          bool& outIsPlayer);
  /** Cooldown server-side do ataque básico por jogador. */
  bool checkAndStampBasicCooldown(uint32_t playerId, uint32_t cooldownMs);
  /** Broadcast de "Miss" (dano 0) para alvo NPC ou player. */
  void broadcastMiss(uint8_t targetType, uint32_t targetId, uint32_t sourcePlayerId,
                     bool triggerDodgeReaction = true);
  void broadcastSkillCast(const SkillCastBroadcastPayload& payload);
  void broadcastBasicAttack(const BasicAttackBroadcastPayload& payload);
  void broadcastNpcCombatEvent(const NpcCombatEventPayload& payload);
  /** layer = instanceId do NPC (etapa 4). Não consulta o NpcManager: pode rodar sob o lock dele. */
  void broadcastNpcState(const NpcStatePayload& payload, uint32_t layer);
  void broadcastSkillBuffSync(const SkillBuffSyncPayload& payload);
  void broadcastCombatControlState(uint8_t targetType, uint32_t targetId);
  /** Guarda o % de velocidade mandado ao player no 118 (o validador de movimento usa o mesmo). */
  void noteSentMoveSpeedPct(uint32_t playerId, int pct);
  /** Opcode 104 action=0 para jogador: targetType=0, enrich e broadcast. */
  void broadcastPlayerSkillBuffApply(SkillBuffSyncPayload& sync);
  void preloadSkillAnimPaths();
  void loadSkillAnimPaths(uint32_t skillId, std::string& anim, std::string& vfx, std::string& sfx,
                           std::string& hitVfx);
  /** Path do opcode 99: skills.cast_anim_path (is_basic_attack) com fallback em basic_attacks. */
  std::string resolveBasicAttackAnimPath(uint32_t classId, const std::string& fallback);
  void handleNpcDamageResult(uint32_t npcInstanceId, int32_t applied, bool npcDied,
                             uint32_t killerPlayerId = 0);
  int32_t computeDoubleBonus(const Combat::CharacterState& attacker,
                             const Combat::CharacterState& defender, bool haveAttacker,
                             int32_t firstHitAbs) const;

  /** Inimigos num raio: NPCs atacáveis vivos + players fora do grupo do caster (caster excluído). */
  std::vector<std::pair<uint8_t, uint32_t>> collectAreaEnemies(uint32_t sourcePlayerId, float cx,
                                                               float cy, float cz, float radius,
                                                               size_t maxTargets);
  /**
   * Skill shot: mesmos filtros do collectAreaEnemies + mesma camada do caster. `inside(x, y, z)`
   * decide a forma; ordena pela distância a (ox, oy, oz).
   */
  std::vector<std::pair<uint8_t, uint32_t>> collectShapeEnemies(
      uint32_t sourcePlayerId, const std::function<bool(float, float, float)>& inside, float ox,
      float oy, float oz, size_t maxTargets);
  /**
   * A1 (combate action): mesmos filtros, mas `inside(type, id, x, y, z)` recebe quem é o alvo
   * (a compensação de latência troca a posição atual pela do histórico).
   */
  std::vector<std::pair<uint8_t, uint32_t>> collectShapeEnemiesTyped(
      uint32_t sourcePlayerId,
      const std::function<bool(uint8_t, uint32_t, float, float, float)>& inside, float ox, float oy,
      float oz, size_t maxTargets);
  /** Players vivos (camada do NPC) dentro da forma: alvo das skills de NPC com telegraph. */
  std::vector<uint32_t> collectShapePlayersForNpc(uint32_t npcInstanceId,
                                                  const std::function<bool(float, float, float)>& inside,
                                                  size_t maxTargets);
  /**
   * Skill shot: trava ponto e yaw no início do cast (clamp de alcance, yaw do personagem quando o
   * cliente não mandou). Falso se a posição do caster é desconhecida.
   */
  bool normalizeAimPayload(uint32_t sourcePlayerId, const Combat::SkillData& skill,
                           SkillCastPayload& payload);
  /** Preenche o trailing de forma do opcode 97 a partir da skill e da mira travada. */
  static void fillBroadcastAim(SkillCastBroadcastPayload& bc, const Combat::SkillData& skill,
                               float x, float y, float z, float yawDeg);
  /** Resolve os modos 1–7 (hostis). rankedSkill já vem escalado pelo rank. */
  void resolveShapedSkill(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                          const Combat::SkillData& rankedSkill, uint8_t rank, float rankFactor,
                          const Combat::CharacterState& sourceState, bool haveSource);
  /** Dano + lifesteal + efeitos nos alvos da forma (efeitos AREA usam a mesma lista). */
  void applyShapedHits(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                       const Combat::SkillData& rankedSkill, float rankFactor,
                       const Combat::CharacterState& sourceState, bool haveSource,
                       const std::vector<std::pair<uint8_t, uint32_t>>& targets, float centerX,
                       float centerY, float centerZ);

  /** Projétil em voo (aim_mode PROJECTILE), simulado no tickPendingSkillHits. */
  struct ActiveProjectile {
    uint32_t projectileId = 0;
    uint32_t sourcePlayerId = 0;
    /** E6a: projétil de mob (sourceNpcId != 0). payload.skillId = npc_skill_id; acerta só players. */
    uint32_t sourceNpcId = 0;
    SkillCastPayload payload{};
    uint8_t rank = 1;
    float originX = 0.f, originY = 0.f, originZ = 0.f;
    float dirX = 1.f, dirY = 0.f;
    float speed = 1800.f;
    float maxDist = 1000.f;
    float radius = 40.f;
    bool pierce = false;
    uint32_t layer = 0;  // camada do caster (broadcast do 148)
    int64_t startedAtMs = 0;
    float traveled = 0.f;
    std::unordered_set<uint64_t> alreadyHit;
    /** A9: projétil do ataque básico à distância (acerto = applyBasicHitToTarget). */
    bool basicAttack = false;
    /** A10: multiplicadores do golpe carregado/fúria levados pelo projétil até o acerto. */
    float boostDamage = 1.f;
    float boostPoise = 1.f;
    /** A10 (aim_mode 8): arremesso em arco — não acerta no caminho; no pouso resolve a skill no ponto. */
    bool lob = false;
    float landX = 0.f, landY = 0.f, landZ = 0.f;
  };
  std::mutex projectilesMu_;
  std::vector<ActiveProjectile> projectiles_;
  uint32_t nextProjectileId_ = 1;
  void spawnProjectile(uint32_t sourcePlayerId, const SkillCastPayload& payload,
                       const Combat::SkillData& skill, uint8_t rank);
  /** A9: projétil do básico à distância (golpe action com BasicAttackDef::projectile). */
  void spawnBasicProjectile(uint32_t sourcePlayerId, const BasicAttackDef& basic, float yawDeg,
                            float boostDamage = 1.f, float boostPoise = 1.f);
  void tickProjectiles(int64_t nowMs);
  /** A10: granada/poção do arremesso (aim_mode 8) — voa em arco até payload.target*, explode no pouso. */
  void spawnLobProjectile(uint32_t sourcePlayerId, const SkillCastPayload& payload, const Combat::SkillData& skill,
                          uint8_t rank);
  /** A10: o arremesso pousou — resolve a skill (dano em círculo ou cura em área) no ponto. */
  void landLobProjectile(const ActiveProjectile& p);
  /** E6a: projétil de skill de mob (aim 6), parado na parede pela navmesh. */
  void spawnNpcProjectile(uint32_t npcInstanceId, uint32_t npcSkillId, uint8_t rank, const Combat::SkillData& skill,
                          float yawDeg);
  /**
   * E6a: investida/salto do próprio mob. Para na parede pela navmesh, move o NPC, trava a IA durante o
   * deslize (displacedUntil) e manda o 147. to* volta com o ponto corrigido. false = não andou.
   */
  bool displaceNpcSelf(uint32_t npcInstanceId, ActorDisplaceKind kind, float& toX, float& toY, float& toZ,
                       float yawDeg, float travelSpeed, float minDurationMs);
  void broadcastProjectileEnd(const ActiveProjectile& p, float x, float y, float z,
                              ProjectileEndReason reason);
  /** Dash universal (149/150): ajustes lidos de combat.dash.* no initialize. */
  struct DashTuning {
    float distance = 450.f;      // uu
    int32_t durationMs = 200;    // tempo do deslize
    int32_t cooldownMs = 5000;
    int32_t dodgeMs = 200;       // i-frames contra skill shot
  };
  DashTuning dashTuning_;  // sob dashMu_ (o reload do Manager troca a quente)
  std::mutex dashMu_;
  DashTuning currentDashTuning();
  std::unordered_map<uint32_t, int64_t> dashReadyAtMs_;    // playerId -> fim do cooldown
  std::unordered_map<uint32_t, int64_t> dashDodgeUntilMs_; // playerId -> fim dos i-frames
  void loadDashTuning();
  /** F1 (PLANO_FLUIDEZ_COMBATE_UE561): sensação de combate global (Fórmulas de combate → feel_*). */
  struct FeelTuning {
    CombatFeelSyncPayload sync;  // vai ao cliente pelo 163
    float npcBasicShake = 0.3f;  // básico de NPC (sem linha de skill)
    int npcBasicHitStopMs = 30;
    /** F2: dano do ataque básico sai no contato do golpe (hit_window_ms), não no clique. */
    bool basicHitAtContact = true;
    /** A1 (PLANO_COMBATE_ACTION_UE561): teto da compensação de latência (ms; 0 = desligada). */
    uint32_t actionLagCompMaxMs = 200;
    /** A1: alvos por golpe action. */
    uint32_t actionMaxTargets = 3;
    /** A1: manda as cápsulas no 99 para o cliente desenhar (depuração). */
    bool actionDebugShapes = false;
  };

  /**
   * F2 (PLANO_FLUIDEZ_COMBATE_UE561 §7): golpe básico aceito esperando o contato. O dash na
   * antecipação cancela (sem dano); morte/CC da origem ou alvo sumido descartam na hora do contato.
   */
  struct PendingBasicHit {
    uint32_t sourcePlayerId = 0;
    BasicAttackPayload payload{};
    int64_t executeAtMs = 0;
    /** A1: etapa do combo do golpe (escolhe as cápsulas); 255 = sem combo. */
    uint8_t comboStep = 255;
  };
  std::mutex pendingBasicHitsMu_;
  std::vector<PendingBasicHit> pendingBasicHits_;

  /** A5 (golpe legível): golpe básico de NPC anunciado (99 + 167), resolvido no impacto. */
  struct PendingNpcStrike {
    uint32_t npcInstanceId = 0;
    uint32_t targetPlayerId = 0;
    int64_t executeAtMs = 0;
    /** Direção travada no anúncio: sair do arco esquiva. */
    float lockedYawDeg = 0.f;
    uint8_t flags = 0;  // NpcStrike::StrikeFlags
  };
  std::mutex pendingNpcStrikesMu_;
  std::vector<PendingNpcStrike> pendingNpcStrikes_;
  void tickPendingNpcStrikes(int64_t nowMs);
  void resolveNpcBasicStrike(const PendingNpcStrike& strike);
  /** Opcode 167 para a AOI do NPC. */
  /** reach/arcDeg/yawDeg: cone do golpe no chão (reach 0 = sem cone). */
  void broadcastNpcStrikeWarning(uint32_t npcInstanceId, NpcStrike::StrikeKind kind, uint32_t impactMs,
                                 uint8_t flags, float reach = 0.f, float arcDeg = 0.f, float yawDeg = 0.f);
  /** "EVADE" sobre o player (golpe do NPC desviado por posição ou i-frames). */
  void broadcastNpcStrikeDodged(uint32_t npcInstanceId, uint32_t targetPlayerId);
  /** A6: 92 reason Evade (desvio por posição ou i-frames) para a AOI do player que desviou. */
  void broadcastEvade(uint32_t targetPlayerId, uint32_t sourceId);
  /** Anti-rajada do Evade (projétil varre a forma a cada tick): 1 aviso por player a cada 300 ms. */
  std::unordered_map<uint32_t, int64_t> lastEvadeMs_;
  std::mutex evadeMu_;
  void scheduleBasicHit(uint32_t sourcePlayerId, const BasicAttackPayload& payload, uint32_t delayMs,
                        uint8_t comboStep = 255);
  /** Cancela o golpe básico pendente da origem (dash na antecipação). true se havia um. */
  bool cancelPendingBasicHit(uint32_t sourcePlayerId);
  void tickPendingBasicHits(int64_t nowMs);
  /** Contato do golpe: valida de novo origem e alvo e aplica o dano (worker). */
  void resolveBasicAttackHit(uint32_t sourcePlayerId, const BasicAttackPayload& payload,
                             uint8_t comboStep = 255);
  /**
   * A1: contato do golpe action. Testa as cápsulas da etapa (posição atual do atacante, direção da
   * mira do clique) contra os alvos onde o atacante os via (histórico, atraso limitado ao teto).
   */
  void resolveActionBasicHit(uint32_t sourcePlayerId, const BasicAttackPayload& payload, uint8_t comboStep);
  /** Dano do básico num alvo já validado (rolagem de acerto, reação, dano, eventos). */
  void applyBasicHitToTarget(uint32_t sourcePlayerId, Combat::CharacterState& attacker,
                             const BasicAttackDef& basic, uint8_t targetType, uint32_t targetId,
                             const float* targetXY = nullptr);
  /** Cápsulas da etapa do básico da classe (JSON do Manager ou a padrão pelo alcance). */
  StrikeHit::Step basicHitCapsules(uint32_t classId, uint8_t comboStep, float rangeMax) const;
  /** A1: grava a posição de players e NPCs no histórico (worker, a cada ~50 ms). */
  void recordLagCompSnapshot();
  PositionHistory lagHistory_{1000};
  int64_t lastLagRecordMs_ = 0;
  /** skills.hit_shapes_json do básico, já lido (classId -> etapas). Montado no loadBasicAttacks. */
  std::unordered_map<uint32_t, std::vector<StrikeHit::Step>> basicHitShapesByClass_;
  FeelTuning feelTuning_;  // sob feelMu_
  std::mutex feelMu_;
  void loadFeelTuning();
  FeelTuning currentFeelTuning();
  /** Tremor/hit-stop efetivos de uma skill (coluna vazia = automático pelo tipo). */
  ImpactFeel impactFeelForSkill(const Combat::SkillData& skill, bool npcSource) const;
  void processPlayerDash(uint32_t playerId, float yawDeg);
  // ---- A2/A3 (PLANO_COMBATE_ACTION_UE561): estamina, corrida e guarda ----
  ActionVitals::Tuning actionTuning_;  // sob actionMu_
  std::unordered_map<uint32_t, ActionVitals::State> actionStates_;  // playerId -> estado (sob actionMu_)
  mutable std::mutex actionMu_;
  int64_t lastActionTickMs_ = 0;
  void loadActionVitalsTuning();
  // ---- A8 (PLANO_MIGRACAO_ACTION_UE561): defesa expandida ----
  std::unordered_map<uint32_t, ActionVitals::SkillGuard> skillGuards_;  // playerId -> guarda da skill (sob actionMu_)
  struct CounterCrit {
    int64_t untilMs = 0;
    int32_t pct = 0;
  };
  std::unordered_map<uint32_t, CounterCrit> counterCrits_;      // playerId -> crítico da esquiva perfeita (sob actionMu_)
  std::unordered_map<uint32_t, int64_t> dashStartMs_;          // playerId -> início do último dash (sob dashMu_)
  std::unordered_map<uint32_t, int64_t> perfectDodgeDashMs_;   // playerId -> dash que já rendeu esquiva perfeita (sob dashMu_)
  struct SkillIframes {
    int64_t startMs = 0;
    int64_t endMs = 0;
  };
  std::unordered_map<uint32_t, SkillIframes> skillIframes_;    // playerId -> i-frames da skill (sob dashMu_)
  /** Início do cast de um player: liga a guarda frontal e os i-frames da skill (A8), se ela tiver. */
  void startSkillDefense(uint32_t playerId, const Combat::SkillData& skill);
  /**
   * O golpe caiu nos i-frames (dash ou skill) do player. Nos primeiros ms do dash = esquiva perfeita:
   * devolve estamina, arma o crítico do próximo golpe e avisa a AOI (166 evento 8). Uma vez por dash.
   */
  void notePerfectDodge(uint32_t playerId, uint8_t sourceType, uint32_t sourceId);
  /** Crítico extra (%) do próximo golpe do player, gasto aqui (esquiva perfeita). 0 = nada. */
  int16_t consumeCounterCrit(uint32_t playerId);
  // ---- A6 (PLANO_MIGRACAO_ACTION_UE561): costas e flancos ----
  std::unordered_map<uint32_t, PositionBonus::ClassBonus> positionBonusByClass_;  // sob positionMu_
  PositionBonus::Arcs positionArcs_;                                               // sob positionMu_
  mutable std::mutex positionMu_;
  /** classes.back_* / flank_* e os cones de combat_formula_settings (reload_combat_formulas e reload_skills). */
  void loadPositionBonus();
  /**
   * Posição do atacante (player) em relação à frente do alvo, e o bônus da classe dele.
   * targetXY: posição recuada do alvo (compensação de latência do golpe action); nullptr = atual.
   * Alvo NPC com perfil "costas protegidas" (ou fonte NPC) = frente.
   */
  PositionBonus::HitPosition resolveHitPosition(uint32_t sourcePlayerId, uint32_t classId, uint8_t targetType,
                                                uint32_t targetId, const float* targetXY,
                                                PositionBonus::ClassBonus& outBonus) const;
  ActionVitals::Tuning currentActionTuning() const;
  ActionVitalsConfigPayload actionConfigPayload(const ActionVitals::Tuning& t) const;
  void processActionInput(uint32_t playerId, uint8_t kind, bool active);
  /** No worker a cada ~50 ms: gasta/regenera, avisa o fim da corrida/guarda e manda o 165. */
  void tickActionVitals();
  /**
   * Monta o 165 (estado) se mudou; force = mesmo sem mudança. Chamar com actionMu_ travado e mandar
   * depois de soltar (nunca chamar a MovementServer com actionMu_ travado).
   */
  bool buildActionVitalsUnlocked(ActionVitals::State& s, int64_t now, bool force, std::vector<uint8_t>& out);
  void broadcastGuardEvent(uint32_t playerId, GuardEventKind event, uint8_t sourceType, uint32_t sourceId,
                           uint16_t durationMs = 0);
  /** Ataque, skill ou dash baixam a guarda erguida (com aviso à AOI). */
  void lowerGuardForAction(uint32_t playerId);
  // ---- A10 (PLANO_MIGRACAO_ACTION_UE561): golpe carregado e fúria ----
  std::unordered_map<uint32_t, ActionVitals::FuryTuning> furyByClass_;  // classId -> fúria (sob actionMu_)
  std::unordered_map<uint32_t, ActionVitals::ClassGuardTuning> classGuardByClass_;  // classId -> guarda (sob actionMu_)
  /** Config da estamina/guarda (opcode do config) com a guarda da classe do player por cima. */
  std::vector<uint8_t> actionConfigMsgForPlayerUnlocked(const ActionVitals::State& s) const;
  /** Reenvia o config para todos na zone (cada um com a guarda da sua classe). */
  void resendActionConfigToAll();
  /** classes.fury_* (reload_skills e reload_combat_formulas, junto com o posicionamento). Reaplica em quem está na zone. */
  void loadClassFury();
  /** Copia o tuning de fúria da classe do player para o estado dele (entrada na zone e reload). */
  void applyFuryTuningForPlayer(uint32_t playerId);
  /** 164 kind 2: começa (active) ou desiste da carga. Valida o básico da classe e o estado do player. */
  void processChargeInput(uint32_t playerId, bool active);
  /** Guarda, skill, dash ou CC cancelam a carga em curso (166 evento 10). true se havia carga. */
  bool cancelChargeForAction(uint32_t playerId);

  // ---- A10: feixe canalizado (skills.aim_mode 9, opcode 169) ----
  struct ActiveChannel {
    uint32_t playerId = 0;
    uint32_t skillId = 0;
    uint8_t rank = 1;
    SkillCastPayload payload{};
    float yawDeg = 0.f;         // direção autoritativa (gira no máximo channelTurnDps)
    float desiredYawDeg = 0.f;  // última mira do cliente
    float sentYawDeg = 0.f;     // última direção enviada no 169 kind 3
    int64_t lastTurnMs = 0;
    int64_t lastUpdateSentMs = 0;
    int64_t endsAtMs = 0;
    int64_t nextTickMs = 0;
    uint32_t tickMs = 250;
    uint32_t layer = 0;
  };
  std::mutex channelsMu_;
  std::unordered_map<uint32_t, ActiveChannel> channels_;
  void startChannel(uint32_t playerId, const SkillCastPayload& payload, const Combat::SkillData& skill,
                    uint8_t rank);
  /** Encerra e avisa os clientes (169 kind 4). false = não canalizava. */
  bool endChannel(uint32_t playerId, ChannelEndReason reason);
  void processChannelInput(uint32_t playerId, const ChannelBeamClientPayload& payload);
  void tickChannels(int64_t nowMs);
  void applyChannelTick(const ActiveChannel& ch, int64_t nowMs);
  /** Dano extra (pontos de %) da fúria atual do player; 0 = sem fúria. */
  int32_t furyDamageBonusPct(uint32_t playerId) const;
  /** Fúria ganha fora do bloqueio (golpe recebido). */
  void gainFuryOnHitTaken(uint32_t playerId);
  /**
   * Golpe direto recebido por um player (básico/skill de player ou NPC; DoT não passa aqui).
   * Guarda erguida e golpe frontal: parry (dano 0, atordoa a origem), bloqueio (reduz e gasta guarda) ou
   * quebra (atordoa o defensor). Retorna o dano que sobra (positivo).
   */
  int32_t applyGuardToIncoming(uint32_t targetPlayerId, uint8_t sourceType, uint32_t sourceId, int32_t damage,
                               uint8_t guardFlags = 0);
  // ---- A7 (PLANO_MIGRACAO_ACTION_UE561): equilíbrio, cambaleio e derrubada ----
  struct PoiseClassDef {
    int32_t max = 100;
    int32_t basicDamage = 10;
  };
  struct PoiseEntry {
    Poise::State state;
    uint8_t sentBits = 0;  // bits 5–7 do último 118 mandado
  };
  Poise::Config poiseConfig_;                                  // sob poiseMu_
  int32_t poiseSkillDefault_ = 20;                             // sob poiseMu_
  std::unordered_map<uint32_t, PoiseClassDef> poiseByClass_;   // sob poiseMu_
  std::unordered_map<uint64_t, PoiseEntry> poiseStates_;       // (tipo 118 << 32 | id) sob poiseMu_
  std::unordered_map<uint32_t, int64_t> superArmorUntil_;      // playerId -> fim (sob poiseMu_)
  mutable std::mutex poiseMu_;
  /** classes.poise_* e combat_formula_settings.poise_* (reload_combat_formulas e reload_skills). */
  void loadPoiseTuning();
  /**
   * Golpe direto acertou (dano aplicado, sem guarda no meio). targetType/sourceType em CombatTargetType.
   * poiseDamage <= 0 = nada. Quebrou: cambaleio (atordoa curto) ou derrubada (no chão + i-frames).
   */
  void applyPoiseHit(uint8_t targetType, uint32_t targetId, uint8_t sourceType, uint32_t sourceId,
                     int32_t poiseDamage);
  /** CC KNOCKDOWN aplicado: estado no chão (durationMs, 0 = padrão) + i-frames ao levantar; manda o 118. */
  void startKnockdownState(bool targetIsNpc, uint32_t targetId, uint32_t durationMs);
  /** Tempo no chão padrão (Fórmulas → Derrubada; coluna poise_knockdown_ms) para KNOCKDOWN sem duration_ms. */
  uint32_t knockdownDefaultMs() const;
  /** No chão = dano × downedDamagePct; levantando (i-frames) = 0. damage positivo. */
  int32_t adjustPoiseIncomingDamage(uint8_t targetType, uint32_t targetId, int32_t damage);
  /** Bits 5–7 do 118 (cambaleando / no chão / i-frames). type118: 0 player, 1 NPC. */
  uint8_t poiseCcBits(uint8_t type118, uint32_t targetId) const;
  /** A cada ~50 ms: manda o 118 quando os bits mudam (fim da derrubada, fim dos i-frames). */
  void tickPoise();
  /** Skill com super armor: o player não cambaleia nem cai até o contato. */
  void notePlayerSuperArmor(uint32_t playerId, uint32_t durationMs);
  int32_t basicPoiseDamageForClass(uint32_t classId) const;
  int32_t skillPoiseDamage(const Combat::SkillData& skill) const;
  /** Atordoamento sem skill (quebra de guarda, parry): mesmo caminho do STUN de skill (buff + 118/sync). */
  void applyActionStun(bool targetIsNpc, uint32_t targetId, uint32_t sourceId, uint32_t durationMs,
                       uint32_t skillId, const char* label);
  void sendPlayerDashResult(uint32_t playerId, PlayerDashStatus status, uint32_t remainingMs);
  /**
   * Conjuntos: rola os efeitos do dono para o gatilho e aplica os que passarem (chance + cooldown).
   * other = alvo do golpe (OnHit/OnCrit) ou quem bateu (OnHitTaken/OnCcTaken); 0 = sem outro.
   * Um efeito de conjunto nunca ativa outro.
   */
  void fireSetProcs(SetTrigger trigger, uint32_t ownerId, uint8_t otherType, uint32_t otherId);
  void executeSetProc(const SetBonus& bonus, SetTrigger trigger, uint32_t ownerId, uint8_t otherType,
                      uint32_t otherId);
  /** Golpe do jogador acertou: OnHit (e OnCrit) uma vez por golpe/skill. */
  void onSetOwnerDealtHit(uint32_t ownerId, uint8_t targetType, uint32_t targetId, bool crit);
  struct SkillDamageOutcome {
    bool missed = false;         // errou (hit roll) — efeitos no alvo não aplicam
    bool reactionDodge = false;  // reação do alvo anulou o golpe
    bool crit = false;           // ao menos um hit crítico
    int32_t damage = 0;          // dano total aplicado (positivo)
  };
  /**
   * Resolve todos os efeitos DAMAGE da skill num alvo (1 hit por efeito DAMAGE).
   * rankFactor escala o value_percent dos DAMAGE pelo power_coef efetivo do rank.
   */
  SkillDamageOutcome resolveSkillDamageOnTarget(uint32_t sourcePlayerId, uint8_t targetType,
                                                uint32_t targetId, const Combat::SkillData& skill,
                                                float rankFactor,
                                                const Combat::CharacterState& source,
                                                bool reportMiss);
  /** Cura escalada pelo healer: + MAG_ATK x power_coef e x (100 + healing_bonus)%. */
  int32_t scaleHealAmount(int32_t baseAmount, const Combat::SkillData& skill,
                          const Combat::CharacterState& healer, bool haveHealer) const;
  /** Devolve lifesteal_percent do dano causado como HP ao caster (player). */
  void applyLifesteal(uint32_t sourcePlayerId, const Combat::CharacterState& source, int32_t damage);

  std::function<std::vector<uint32_t>(uint32_t)> resolvePartyMembers_;

  /**
   * Aliados do caster para buff/cura de grupo e para excluir das áreas hostis: o time da arena
   * na partida; fora dela, o grupo do banco (cache de kFriendlyGroupCacheMs, evita SELECT por cast).
   */
  std::vector<uint32_t> resolveFriendlyGroup(uint32_t sourcePlayerId) const;
  struct FriendlyGroupCacheEntry {
    int64_t atMs = 0;
    std::vector<uint32_t> members;
  };
  static constexpr int64_t kFriendlyGroupCacheMs = 2000;
  mutable std::mutex friendlyGroupCacheMu_;
  mutable std::unordered_map<uint32_t, FriendlyGroupCacheEntry> friendlyGroupCache_;

  uint32_t zoneId_ = 1;
  std::shared_ptr<Database::MySQLConnector> db_;
  MovementServer* movementServer_ = nullptr;
  std::unique_ptr<Combat::SkillService> skillService_;
  std::unique_ptr<NpcManager> npcManager_;
  std::unique_ptr<NpcAiSystem> npcAi_;
  // Navmesh por camada para o deslocamento forçado (clampDisplacementToNav); cache refeito no máximo 1x/s.
  std::mutex displaceNavMu_;
  NpcAiSystem::NavContextResolver displaceNavResolver_;
  std::unordered_map<uint32_t, Nav::NavContext> displaceNavContexts_;
  int64_t displaceNavAtMs_ = 0;
  std::unique_ptr<ItemSetService> itemSets_;  // antes do loader: ele guarda o ponteiro
  std::unique_ptr<CharacterStateLoader> stateLoader_;
  std::unique_ptr<ReactionEngine> reactionEngine_;
  std::unique_ptr<QuestProgressService> questProgressService_;
  LootService* lootService_ = nullptr;
  std::unordered_map<uint32_t, Zone::BasicAttackDef> basicAttacksByClass_;
  /** Etapa D2: alcance/cooldown da básica por classe, para leitura fora do worker. */
  mutable std::mutex basicInfoMu_;
  std::unordered_map<uint32_t, std::pair<uint16_t, uint32_t>> basicInfoByClass_;
  std::mutex castObserverMu_;
  std::function<void(const SkillCastBroadcastPayload&)> castObserver_;
  std::function<void(const BasicAttackBroadcastPayload&)> basicObserver_;  // sob castObserverMu_
  std::mutex basicCdMu_;
  std::unordered_map<uint32_t, std::chrono::steady_clock::time_point> basicAttackReadyAt_;
  /** F3 (PLANO_FLUIDEZ_COMBATE_UE561): etapa do combo do básico por player (sob basicCdMu_). */
  struct BasicComboState {
    uint8_t step = 0;
    int64_t lastMs = 0;
  };
  std::unordered_map<uint32_t, BasicComboState> basicCombo_;
  /** Avança o combo (volta ao 0 depois de resetMs sem básico) e devolve a etapa deste golpe. */
  uint8_t advanceBasicCombo(uint32_t playerId, size_t comboLen, uint32_t resetMs);
  /** A10 (Martial): até untilMs, o próximo básico vai direto para a última etapa do combo (sob basicCdMu_). */
  std::unordered_map<uint32_t, int64_t> comboSkipUntil_;
  void armComboSkip(uint32_t playerId, int64_t untilMs);
  /** A10 (Assassin): emboscada — playerId -> fim da janela (sob actionMu_). */
  std::unordered_map<uint32_t, int64_t> ambushUntil_;
  /** Guarda/parry/emboscada da classe do player (cópia, sob actionMu_). */
  ActionVitals::ClassGuardTuning classGuardFor(uint32_t playerId) const;
  /** Quebrou a furtividade atacando: arma a emboscada se a classe tiver. */
  void armAmbush(uint32_t playerId);
  /** Golpe do player dentro da emboscada: ajusta dano de posição e crítico. */
  void applyAmbushToHit(uint32_t playerId, bool fromBack, int16_t& positionDamagePct, int16_t& extraCritPct);
  float respawnTickAccum_ = 0.f;
  float regenTickAccum_ = 0.f;

  /** Hit adiado: castTimeMs > 0 agenda apply; novo cast do mesmo player cancela (animation cancel). */
  struct PendingSkillHit {
    uint32_t sourcePlayerId = 0;
    SkillCastPayload payload{};
    int64_t startedAtMs = 0;
    int64_t executeAtMs = 0;
    /** Mana cobrada no início: devolvida só no cancelamento por movimento. */
    int32_t manaCharged = 0;
    bool canMoveWhileCasting = false;
    /** Posição de referência, tirada após kCastMoveGraceMs. */
    bool hasBaseline = false;
    float baseX = 0.f;
    float baseY = 0.f;
    /** Salto com cast time: decola em leapTakeoffAtMs e voa até executeAtMs (dano no pouso). */
    int64_t leapTakeoffAtMs = 0;
    bool leapLaunched = false;
  };
  std::mutex pendingSkillHitsMu_;
  std::vector<PendingSkillHit> pendingSkillHits_;

  /** Cast de NPC com cast_time_ms > 0: o NPC fica parado até executeAtMs (ou interrupt). */
  struct PendingNpcCast {
    uint32_t npcInstanceId = 0;
    uint32_t targetPlayerId = 0;
    uint32_t npcSkillId = 0;
    uint8_t rank = 1;
    int64_t executeAtMs = 0;
    /** Skill shot: forma travada no início (o player pode sair do telegraph). */
    NpcAimLock aim{};
    /** A5: direção travada no início (skill de alvo corpo a corpo testa o arco no fim). */
    float lockedYawDeg = 0.f;
  };
  mutable std::mutex pendingNpcCastsMu_;
  std::vector<PendingNpcCast> pendingNpcCasts_;

  /** Fase B: andar mais que isto (uu, 2D) após a folga cancela o cast sem move cast. */
  static constexpr float kCastMoveCancelUu = 60.f;
  static constexpr int64_t kCastMoveGraceMs = 250;
  /** Chance do INTERRUPT implícito do checkbox legado is_interrupt. */
  static constexpr uint8_t kLegacyInterruptChance = 50;

  /** R4: remove o STEALTH do player (atacou ou usou skill hostil). True se havia. */
  bool breakPlayerStealth(uint32_t playerId);

  /** R3: retorno decrescente de CC por alvo e categoria (stun / silence / root+slow). */
  struct CcDrState {
    uint8_t count = 0;
    int64_t windowEndMs = 0;
    int64_t immuneUntilMs = 0;
  };
  std::mutex ccDrMu_;
  std::unordered_map<uint64_t, CcDrState> ccDr_;
  static constexpr int64_t kCcDrWindowMs = 15000;
  static constexpr int64_t kCcDrImmuneMs = 15000;
  /** Registra o CC e devolve a % da duração (100 ou 50) ou 0 = imune. */
  int32_t consumeCcDiminishing(bool targetIsNpc, uint32_t targetId, Combat::EffectType type);
  bool isNpcCcImmune(uint32_t npcInstanceId) const;
  /** Texto "Imune" no alvo (opcode 92 / 103 com reason 7). */
  void broadcastCcImmune(bool targetIsNpc, uint32_t targetId, uint32_t sourceId);

  void checkCastMovementCancels(int64_t nowMs);
  void tickPendingNpcCasts();
  void broadcastSkillCastInterrupted(uint8_t sourceType, uint32_t sourceId, uint32_t skillId,
                                     SkillCastInterruptReason reason);
  /** Opcode 147: repulsao/puxao (KNOCKBACK) para os clientes perto do alvo. */
  void broadcastActorDisplaced(const ActorDisplacedPayload& p, uint32_t npcLayer);
  /**
   * Para o deslocamento forçado na parede/pilar pela navmesh da camada (GUIA_NAVMESH_UE561.md §12).
   * Ajusta to* (z acompanha o chão). Sem malha na camada ou partida fora dela: não mexe e devolve false.
   */
  bool clampDisplacementToNav(uint32_t layer, float fromX, float fromY, float fromZ, float& toX, float& toY,
                              float& toZ);
  /**
   * Bot (jogador virtual): ninguém varre o caminho no cliente, então o servidor para na parede.
   * Jogador real: não mexe (o cliente varre a cápsula, opcode 123 mode 1).
   */
  /** Worker: decolagem do salto (147 Leap com o voo até o fim do cast); grava o ponto de pouso no hit. */
  void launchPlayerLeap(uint32_t sourcePlayerId, uint32_t skillId, uint32_t airMs);
  void clampPlayerDisplacement(uint32_t playerId, float fromX, float fromY, float fromZ, float& toX, float& toY,
                               float& toZ);
  static void appendLegacyInterruptEffect(Combat::SkillData& skill);

  struct SkillAnimPaths {
    std::string anim;
    std::string vfx;
    std::string sfx;
    std::string hitVfx;
  };
  std::mutex skillAnimCacheMu_;
  std::unordered_map<uint32_t, SkillAnimPaths> skillAnimCache_;

  std::mutex npcDotsMu_;
  std::vector<NpcDotInstance> npcDots_;

  std::mutex playerDotsMu_;
  std::vector<PlayerDotInstance> playerDots_;
  std::atomic<uint32_t> playerDotIdSeq_{1};

  std::mutex playerBuffsMu_;
  std::vector<PlayerBuffInstance> playerBuffs_;

  /**
   * Último % de velocidade mandado a cada player no 118. O validador de movimento usa o maior entre
   * ele e o cache de stats: cliente e zone concordam por construção (antes, cache ausente = 100% e
   * buffs + acessórios de velocidade viravam "speed too high"). Na queda (fim de buff, item retirado),
   * o valor anterior vale por kMoveSpeedDropGraceMs: os moves feitos na velocidade antiga ainda chegam.
   */
  struct SentMoveSpeed {
    int pct = 100;
    int prevPct = 100;
    int64_t changedMs = 0;
  };
  std::mutex sentMoveSpeedMu_;
  std::unordered_map<uint32_t, SentMoveSpeed> sentMoveSpeed_;
  static constexpr int64_t kMoveSpeedDropGraceMs = 1000;
  /** Arena: quem ainda tem a proteção do renascimento (sob playerBuffsMu_). */
  std::unordered_set<uint32_t> arenaSpawnProtected_;
  std::atomic<uint32_t> playerBuffIdSeq_{1};

  std::mutex npcBuffsMu_;
  std::vector<NpcBuffInstance> npcBuffs_;
  std::atomic<uint32_t> npcBuffIdSeq_{1};
  std::atomic<uint32_t> npcDotIdSeq_{1};
  struct ActiveSummon {
    uint32_t instanceId = 0;
    uint32_t ownerPlayerId = 0;
    uint32_t skillId = 0;
    std::chrono::steady_clock::time_point expiresAt{};
  };
  std::mutex summonsMu_;
  std::vector<ActiveSummon> activeSummons_;

  /** Evita reentrância ReactionEngine::mu_ quando dano vem de contra-ataque/reação. */
  bool inReactionDispatch_ = false;

  enum class CombatJobKind : uint8_t {
    SkillCast = 0,
    BasicAttack = 1,
    /** Hit adiado (castTimeMs): só aplica dano/efeitos, sem re-cobrar mana/CD/anim. */
    SkillCastHitOnly = 2,
    /** Opcode 88: rebroadcast de vitals do alvo lidos do DB (nunca do payload do cliente). */
    ForeignVitals = 3,
    /** Consumível validado pelo ConsumableService (127 / elemental). */
    ConsumableEffect = 4,
    /** Etapa 4: mudança estrutural na lista de NPCs (clones de instância) serializada no worker. */
    WorldOp = 5
  };
  struct CombatJob {
    CombatJobKind kind = CombatJobKind::SkillCast;
    uint32_t sourcePlayerId = 0;
    SkillCastPayload skill{};
    BasicAttackPayload basic{};
    PlayerVitalsPayload vitals{};
    ConsumableEffectJob consumable{};
    std::function<void()> worldOp;
  };
  /** Roda no combat worker: valida o sender, lê HP/MP do alvo no DB e faz o broadcast. */
  void processForeignVitals(uint32_t senderPlayerId, const PlayerVitalsPayload& payload);
  void combatWorkerLoop();
  void enqueueJob(CombatJob job);
  /** Enfileira hit adiado no combat worker (nunca processa no tick do zone). */
  void enqueueSkillCastHitOnly(uint32_t sourcePlayerId, const SkillCastPayload& payload);
  static uint64_t skillCastKey(uint32_t playerId, uint32_t skillId) {
    return (static_cast<uint64_t>(playerId) << 32) | static_cast<uint64_t>(skillId);
  }

  static constexpr size_t kCombatQueueCap = 512;
  std::mutex combatQueueMu_;
  std::condition_variable combatQueueCv_;
  std::deque<CombatJob> combatQueue_;
  /** Skills em processamento (fora da fila) — evita spam re-enfileirar sem carimbar CD cedo. */
  std::unordered_set<uint64_t> skillCastInFlight_;
  std::thread combatWorker_;
  std::function<void(uint32_t, uint32_t, uint8_t, uint32_t)> instanceNpcKilledHook_;
  class BossController* bossController_ = nullptr;
  class DuelService* duelService_ = nullptr;
  class ArenaService* arenaService_ = nullptr;
  void processArenaReset(const std::vector<uint32_t>& playerIds, bool resetCooldowns);
  std::atomic<bool> workerRunning_{false};

  // ---- Escrita assíncrona (write-behind) ----
  // Tira os UPDATE/INSERT do hotpath de combate: o worker enfileira SQL (com valores
  // numéricos já embutidos, injection-safe) e uma thread dedicada grava no MySQL remoto.
  // O cache em memória é atualizado de forma síncrona, então cliente/cálculo veem o valor
  // correto imediatamente; o DB apenas persiste com pequeno atraso.
  void enqueueDbWrite(std::string sql);
  // Igual ao enqueueDbWrite, mas insere na FRENTE da fila. Usado na morte: o
  // is_dead precisa persistir antes do backlog de updates de HP para o respawn/
  // relog não ler estado defasado, sem bloquear o combat worker com write síncrono.
  void enqueueDbWriteFront(std::string sql);
  void dbWriterLoop();
  /**
   * Acima disso a fila só AVISA (no máx. a cada 10 s): escrita nunca é descartada (E09 em
   * docs_main/PLANO_CANAIS_WORLD.md). Antes descartava a mais antiga e sumia loot/ouro/EXP.
   */
  static constexpr size_t kDbWriteQueueCap = 4096;
  int64_t lastDbQueueWarnMs_ = 0;  // sob dbWriteMu_
  std::mutex dbWriteMu_;
  std::condition_variable dbWriteCv_;
  /** sql vazio + onDone = marcador de barreira (enqueuePlayerBarrier). */
  struct DbWriteItem {
    std::string sql;
    std::function<void()> onDone;
  };
  std::deque<DbWriteItem> dbWriteQueue_;

  // Marca de combate por jogador (epoch ms). Escrita no combat worker, lida pela troca de canal.
  void markPlayerInCombat(uint32_t playerId);
  mutable std::mutex combatTagMu_;
  std::unordered_map<uint32_t, int64_t> combatUntilMs_;
  std::thread dbWriter_;
  std::atomic<bool> dbWriterRunning_{false};

  // ---- Cache de rank de skill (evita 1 SELECT por cast) ----
  // Rank raramente muda; TTL curto o suficiente para refletir rank up sem ir ao DB por cast.
  std::mutex rankCacheMu_;
  struct CachedRank {
    uint8_t rank = 1;
    std::chrono::steady_clock::time_point expiresAt{};
  };
  std::unordered_map<uint64_t, CachedRank> rankCache_;
  static constexpr int kRankCacheTtlMs = 30000;
  static constexpr int kRankCacheNegativeTtlMs = 3000;  // rodada 10: "não aprendida"
};

}  // namespace Zone
}  // namespace Umbra
