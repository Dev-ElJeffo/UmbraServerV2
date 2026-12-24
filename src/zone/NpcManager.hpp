#pragma once

#include "zone/MobBrainRules.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/nav/NpcNavigator.hpp"
#include "database/MySQLConnector.hpp"
#include <algorithm>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace Umbra {
namespace Zone {

enum class NpcAiState : uint8_t {
  Idle = 0,
  Wander = 1,
  Combat = 2,
  Chase = 3,
  Return = 4,
  Dying = 5
};

struct NpcRuntimeInstance {
  uint32_t npcInstanceId = 0;
  uint32_t templateId = 0;
  uint32_t zoneId = 0;
  /** Etapa 4: camada (0 = mundo aberto; >0 = id da instância). Clones não gravam no DB nem respawnam. */
  uint32_t instanceId = 0;
  /** npc_instances.portal_instance_template_id: NPC portal que leva à instância (0 = não é portal). */
  uint32_t portalInstanceTemplateId = 0;
  /** Arena (etapa C): npc_instances.is_arena_master — clicar abre a fila da arena (só no mundo aberto). */
  bool isArenaMaster = false;
  /** Etapa 5: npc_instances.dungeon_role (0 = comum, 1 = trash, 2 = chefe, 3 = chefe final, 4 = add). */
  uint8_t dungeonRole = 0;

  // ---- Chefe com fases (etapa 5b; BossController; estado só em memória) ----
  /** O BossController já guardou as skills base (template tem npc_boss_configs). */
  bool bossInitialized = false;
  /** Índice da fase atual (0 = fase 1). */
  uint8_t bossPhase = 0;
  bool bossInCombat = false;
  bool bossEnraged = false;
  std::chrono::steady_clock::time_point bossCombatStartedAt{};
  /** Dano recebido é ignorado até aqui (imunidade da transição de fase). */
  std::chrono::steady_clock::time_point invulnerableUntil{};
  /** E6a: investida/salto do próprio mob em andamento; não anda nem ataca até aqui (o cliente desliza). */
  std::chrono::steady_clock::time_point displacedUntil{};
  /** E6b: mecânica de chefe com a flag "chefe para" em andamento: não anda nem ataca até aqui. */
  std::chrono::steady_clock::time_point bossMechanicUntil{};
  /** Multiplicadores da fase (e do enrage, em damageMult). */
  float bossDamageMult = 1.f;
  float bossSpeedMult = 1.f;
  float bossAttackCooldownMult = 1.f;
  /** Add chamado por um chefe (despawn no reset do dono). */
  uint32_t bossOwnerNpcId = 0;
  float x = 0.f;
  float y = 0.f;
  float z = 0.f;
  float yaw = 0.f;
  float homeX = 0.f;
  float homeY = 0.f;
  float homeZ = 0.f;
  int32_t currentHealth = 0;
  int32_t maxHealth = 0;
  int32_t currentMana = 0;
  int32_t maxMana = 0;
  uint32_t level = 1;
  int32_t physicalAttack = 0;
  int32_t magicAttack = 0;
  /** 0=PHYSICAL, 1=MAGIC — school do auto-attack. */
  uint8_t damageType = 0;
  uint16_t basicPowerCoef = 100;
  int32_t physicalDefense = 0;
  int32_t magicDefense = 0;
  int32_t accuracy = 0;
  int32_t dodge = 0;
  int32_t critical = 0;
  int32_t criticalResistance = 0;
  int32_t doubleAttackRate = 0;
  int32_t doubleAttackResistance = 0;
  int32_t stunResist = 0;
  int32_t silenceResist = 0;
  int32_t rootResist = 0;
  int32_t slowResist = 0;
  /** npc_templates.knockdown_resist: resistência à derrubada (KNOCKDOWN), 0-100. */
  int32_t knockdownResist = 0;
  /** npc_templates.knockback/pull/taunt/interrupt_resist (add_cc_resist_all.sql), 0-100. */
  int32_t knockbackResist = 0;
  int32_t pullResist = 0;
  int32_t tauntResist = 0;
  int32_t interruptResist = 0;
  /** R3: npc_templates.cc_immune — chefe ignora STUN/SILENCE/ROOT/SLOW (texto "Imune"). */
  bool ccImmune = false;
  std::string npcName;
  std::string skeletalMeshPath;
  std::string animBlueprintPath;
  std::vector<std::string> attackAnimPaths;
  std::vector<std::string> attackVfxPaths;
  std::vector<std::string> hitAnimPaths;
  std::string deathAnimPath;
  std::string skillAnimPath;
  std::string idleAnimPath;
  std::string walkAnimPath;
  std::string walkFwdPath;
  std::string walkBwdPath;
  std::string walkLeftPath;
  std::string walkRightPath;
  std::string runFwdPath;
  std::string runBwdPath;
  std::string runLeftPath;
  std::string runRightPath;
  std::vector<std::string> castAnimPaths;
  std::vector<std::string> buffAnimPaths;
  /** Kit quadrúpede: velocidade (cm/s) em que o clipe de andar/correr não escorrega (0 = sem ajuste de ritmo). */
  float walkRefSpeed = 0.f;
  float runRefSpeed = 0.f;
  /** Kit quadrúpede: one-shot tocado quando o NPC surge (adds de chefe). */
  std::string spawnAnimPath;
  /** Chaves de reação do anim_states_json (derrubada, levantar, cambaleio...), enviadas no NpcSpawnNotify. */
  std::string reactionAnimsJson;
  std::string basicVfxPath;
  std::string basicHitVfxPath;
  uint16_t deathDurationMs = 0;
  bool pendingDeathDespawn = false;
  std::chrono::steady_clock::time_point deathDespawnAt{};
  std::string rightHandMeshPath;
  std::string leftHandMeshPath;
  NpcHandAttachOffset rightHandOffset;
  NpcHandAttachOffset leftHandOffset;
  float meshScale = 1.f;
  bool isAttackable = true;
  bool isHostile = true;
  float interactionRadius = 300.f;
  float collisionRadius = 45.f;
  float nameplateRadius = 2000.f;

  float bodyMinDist() const {
    const float cr = collisionRadius > 1.f ? collisionRadius : 45.f;
    const float sc = meshScale > 0.01f ? meshScale : 1.f;
    return cr * sc + 42.f;
  }
  float aggroRadius = 0.f;
  float leashRadius = 0.f;
  float attackRange = 150.f;
  /** Distância para parar o chase e atacar; 0 no load → usa attackRange. */
  float combatStopRange = 0.f;
  uint32_t attackCooldownMs = 1500;
  /** A5: golpe em preparação (steady ms): o mob fica parado até o impacto. */
  int64_t strikeLockUntilMs = 0;
  float moveSpeed = 200.f;
  /** Multiplicador de moveSpeed no Chase (clamp 0.5–5 no AI). */
  float chaseSpeedMult = 1.5f;
  /** Multiplicador de moveSpeed no recuo/kite (clamp 0.25–5; default 1.0 = roam). */
  float kiteSpeedMult = 1.f;
  float roamRadius = 0.f;
  bool hasVendor = false;
  bool hasQuestDialog = false;
  uint32_t vendorId = 0;
  bool isDead = false;
  uint32_t respawnSeconds = 30;
  std::chrono::system_clock::time_point respawnAt{};

  // AI runtime (não persistido a cada tick)
  NpcAiState aiState = NpcAiState::Idle;
  uint32_t targetPlayerId = 0;
  float wanderDestX = 0.f;
  float wanderDestY = 0.f;
  float wanderDestZ = 0.f;
  bool hasWanderDest = false;
  std::chrono::steady_clock::time_point nextWanderAt{};
  std::chrono::steady_clock::time_point lastAttackAt{};
  /** N2: caminho atual na navmesh (zera em resetAiState e ao ser movido pelo admin/teleporte). */
  Nav::NpcNavState nav;
  /**
   * N2: altura do pivô acima do chão da navmesh (homeZ - chão no home, cerca de 60 no Tutorial).
   * Com malha, z = chão + isto; calculada na 1ª vez que o mob anda pela malha.
   */
  float navPivotZ = 0.f;
  bool navPivotKnown = false;
  /** Último dano recebido (applyDamage com delta < 0). Ranged não recua enquanto toma dano. */
  std::chrono::steady_clock::time_point lastDamagedAt{};
  // ---- E5: cérebro dos mobs (GUIA_IA_MOBS_UE561.md; só com aiBrain = 1) ----
  /** npc_templates.ai_brain: 0 = IA antiga; 1 = ameaça, LOS no aggro, pack, skill por situação. */
  uint8_t aiBrain = 0;
  /** npc_templates.ai_profile_id (0 = padrão pelo papel) e o perfil resolvido (npc_ai_profiles). */
  uint32_t aiProfileId = 0;
  MobBrain::MobAiProfile aiProfile;
  /** Relógio próprio da skill (intervalo do perfil), separado do básico (lastAttackAt). */
  std::chrono::steady_clock::time_point nextSkillAt{};
  /** Rajada de recuo (MobBrain::updateKiteBurst), em ms do steady clock. */
  bool kiteActive = false;
  int64_t kiteBurstStartMs = 0;
  int64_t kiteCooldownUntilMs = 0;
  /** npc_instances.pack_group: mobs do mesmo grupo (e camada) entram juntos na luta. Vazio = sem pack. */
  std::string packGroup;
  /** Tabela de ameaça (zera no reset/Return). */
  std::vector<MobBrain::ThreatEntry> threat;
  /** Já chamou o pack nesta luta. */
  bool packAlerted = false;
  /** Próxima varredura de aggro de proximidade (LOS custa um raycast por candidato). */
  std::chrono::steady_clock::time_point nextAggroScanAt{};
  /** Próxima reavaliação de alvo pela ameaça. */
  std::chrono::steady_clock::time_point nextTargetEvalAt{};
  /** LOS até o alvo atual (cache, refeito a cada ~250 ms). */
  bool losToTarget = true;
  std::chrono::steady_clock::time_point nextLosCheckAt{};

  /** Round-robin de attacks[] / casts[]. */
  uint32_t nextAttackAnimIndex = 0;
  uint32_t nextCastAnimIndex = 0;
  struct NpcBoundSkill {
    uint32_t npcSkillId = 0;
    uint8_t rank = 1;
    int32_t weight = 100;
    uint32_t cooldownMs = 4000;
    uint16_t rangeMax = 200;
    std::chrono::steady_clock::time_point lastUsedAt{};
  };
  std::vector<NpcBoundSkill> boundSkills;
  /** Etapa 5b: skills do template (as fases trocam boundSkills e voltam para estas no reset). */
  std::vector<NpcBoundSkill> baseBoundSkills;
  std::chrono::steady_clock::time_point lastBroadcastAt{};
  float lastBroadcastX = 0.f;
  float lastBroadcastY = 0.f;
  float lastBroadcastYaw = 0.f;
  /** M5: aiState do último 102 (mudou = manda na hora). */
  uint8_t lastBroadcastAiState = 255;
  /** M5: posição no tick anterior da IA e se estava andando (parou = 102 de parada na hora). */
  float prevTickX = 0.f;
  float prevTickY = 0.f;
  bool wasMovingLastTick = false;

  float effectiveLeashRadius() const {
    if (leashRadius > 0.f) return leashRadius;
    if (aggroRadius > 0.f) return aggroRadius * 2.f;
    // Aggro só por dano: leash curto para não arrastar o mob para longe do spawn.
    if (roamRadius > 0.f) return std::max(roamRadius * 2.f, 1200.f);
    return 1200.f;
  }

  /** Distância 2D além da qual o mob desiste do alvo e volta ao home. */
  float effectiveDeaggroRadius() const {
    // Deve cobrir o leash — senão o mob “roama” de novo a poucos metros do player.
    const float leash = effectiveLeashRadius();
    if (aggroRadius > 0.f) return std::max(aggroRadius * 2.5f, leash);
    return std::max(std::max(attackRange * 3.f, 600.f), leash);
  }

  /** Alcance 2D efetivo do basic (mesma fórmula de processNpcBasicAttack). */
  float effectiveNpcMeleeReach2D() const {
    return std::max(50.f, std::max(attackRange, bodyMinDist())) * 1.15f;
  }

  float effectiveCombatStopRange() const {
    const float stop = combatStopRange > 0.f ? combatStopRange : attackRange;
    const float computed = std::max(std::max(40.f, stop), bodyMinDist());
    // Nunca parar além do hit — senão Combat parado com basic rejeitado por range.
    return std::min(computed, effectiveNpcMeleeReach2D());
  }

  float effectiveChaseSpeedMult() const {
    if (chaseSpeedMult <= 0.f) return 1.f;
    return std::clamp(chaseSpeedMult, 0.5f, 5.f);
  }

  float effectiveKiteSpeedMult() const {
    if (kiteSpeedMult <= 0.f) return 1.f;
    return std::clamp(kiteSpeedMult, 0.25f, 5.f);
  }
};

class NpcManager {
public:
  static constexpr uint32_t kDefaultRespawnSeconds = 30;

  explicit NpcManager(std::shared_ptr<Database::MySQLConnector> db, uint32_t zoneId);

  bool reloadFromDatabase();
  /** Carrega instância do DB (viva ou morta aguardando respawn). */
  bool loadInstanceById(uint32_t npcInstanceId);
  /** Carrega instâncias do DB ausentes na memória. Retorna quantas foram adicionadas. */
  size_t reloadMissingInstancesFromDatabase();

  const std::vector<NpcRuntimeInstance>& getAllInstances() const { return instances_; }
  const NpcRuntimeInstance* findInstance(uint32_t npcInstanceId) const;

  /**
   * Mutação segura sob lock (AI tick).
   * @param lockWaitMs (opcional) recebe o tempo esperando o mu_ — telemetria de contenção.
   */
  void forEachAlive(const std::function<void(NpcRuntimeInstance&)>& fn,
                    int64_t* lockWaitMs = nullptr);
  bool mutateInstance(uint32_t npcInstanceId, const std::function<void(NpcRuntimeInstance&)>& fn);

  /** Aplica dano/cura; retorna delta aplicado. outNpcDied=true quando HP chegou a 0. */
  int32_t applyDamage(uint32_t npcInstanceId, int32_t delta, bool& outIsCrit, bool* outNpcDied = nullptr);

  /** Escrita assíncrona de SQL (write-behind). Se não definido, usa DB síncrono. */
  void setAsyncDbWrite(std::function<void(std::string)> fn) { asyncDbWrite_ = std::move(fn); }

  /** Processa respawns pendentes; retorna IDs que voltaram a ficar vivos. */
  std::vector<uint32_t> tickRespawns(float deltaSeconds);
  /** IDs mortos cujo delay de death anim expirou (cliente pode receber 101). */
  std::vector<uint32_t> tickPendingDeathDespawns();
  bool removeInstance(uint32_t npcInstanceId);
  /**
   * Atualiza transform em memória (e opcionalmente persiste no MySQL).
   * Se updateHome=true, redefine home_* (admin move / nova área de roam).
   */
  bool setInstanceTransform(uint32_t npcInstanceId, float x, float y, float z, float yaw,
                            bool persistToDb = false, bool updateHome = false);

  /**
   * Aggro por dano: fixa alvo e entra em combate se hostil.
   * E5 (aiBrain = 1): soma `threat` na tabela; só fixa o alvo se o mob não estava lutando (a troca de alvo
   * fica com o tick, pela ameaça). taunt = provocar: topo da tabela e alvo na hora.
   */
  bool setAggroTarget(uint32_t npcInstanceId, uint32_t playerId, float threat = 0.f, bool taunt = false);

  /**
   * E5: cura efetiva de `healerId` em `healedPlayerId` vira ameaça (0,5x, dividida) nos mobs com aiBrain que
   * têm o curado na tabela. Retorna quantos mobs receberam.
   */
  size_t addHealThreat(uint32_t healerId, uint32_t healedPlayerId, int32_t healed);

  /**
   * E5: relê npc_templates.ai_brain/ai_profile_id e npc_ai_profiles e aplica em todos os NPCs vivos, nos moldes
   * e nos protótipos dos adds (admin reload_npc_ai). Retorna quantos perfis existem.
   */
  size_t reloadAiProfiles();

  NpcSpawnPayload toSpawnPayload(const NpcRuntimeInstance& inst) const;
  NpcStatePayload toStatePayload(const NpcRuntimeInstance& inst) const;

  // ---- Instâncias (etapa 4) ----
  /** IDs de clone começam aqui (nunca colidem com npc_instances). */
  static constexpr uint32_t kCloneIdBase = 0x40000000u;

  /** Carrega os NPCs dos moldes (npc_instances.instance_template_id) com posição LOCAL do level. */
  size_t reloadInstanceMoldes();
  /** Quantos NPCs o molde tem (0 = molde sem NPCs ou coluna ausente). */
  size_t moldeNpcCount(uint32_t instanceTemplateId) const;
  /**
   * Clona os NPCs do molde na camada `instanceId`, somando a origem da cópia. Retorna os IDs novos.
   * hpMult/damageMult (etapa 5, dificuldade): vida máxima e ataques físico/mágico dos clones.
   */
  std::vector<uint32_t> spawnInstanceClones(uint32_t instanceTemplateId, uint32_t instanceId, float originX,
                                            float originY, float originZ, float hpMult = 1.f,
                                            float damageMult = 1.f);

  /** Etapa 5: quantos NPCs atacáveis, chefes e chefes finais o molde tem. */
  struct MoldeRoleCounts {
    uint32_t enemies = 0;
    uint32_t bosses = 0;       // chefe + chefe final
    uint32_t finalBosses = 0;
  };
  MoldeRoleCounts moldeRoleCounts(uint32_t instanceTemplateId) const;
  /** Remove todos os clones da camada. Retorna os IDs removidos (para o despawn no cliente). */
  std::vector<uint32_t> removeInstanceClones(uint32_t instanceId);
  /** Camada do NPC (0 se mundo aberto ou não encontrado). */
  uint32_t layerOf(uint32_t npcInstanceId) const;

  // ---- Etapa 5b (chefes com fases). Mudanças estruturais: chamar no combat worker. ----
  /**
   * Clona `count` NPCs do template em volta de (x, y, z) na camada (adds do chefe). Usa um protótipo do
   * template lido do DB (cache). Retorna os IDs novos (vazio se o template não existe).
   */
  std::vector<uint32_t> spawnTemplateClones(uint32_t npcTemplateId, uint32_t layer, float x, float y, float z,
                                            uint32_t count, float radius, uint32_t ownerNpcId, uint32_t aggroPlayerId);
  /** Remove os adds de um chefe. Retorna os IDs removidos. */
  std::vector<uint32_t> removeBossAdds(uint32_t ownerNpcId);

  struct PortalInfo {
    uint32_t instanceTemplateId = 0;
    uint32_t layer = 0;
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
    float interactionRadius = 300.f;
  };
  /** Dados do NPC portal (false se não existe ou não é portal). */
  bool getPortalInfo(uint32_t npcInstanceId, PortalInfo& out) const;
  /** Arena (etapa C): posição e raio do Mestre da Arena (false se não existe ou não é Mestre). */
  bool getArenaMasterInfo(uint32_t npcInstanceId, PortalInfo& out) const;

private:
  static const char* kInstanceSelectSql;
  std::string zoneWhereClause() const;
  /** Lê instance_template_id/portal_instance_template_id em query própria (não mexe no SELECT posicional). */
  void applyInstanceColumnsLocked();
  bool hasInstanceColumns() const;
  void loadInstanceFromRow(const std::vector<std::string>& row);
  /** Monta o NPC da linha do SELECT posicional sem tocar em instances_ (moldes de instância). */
  bool buildInstanceFromRow(const std::vector<std::string>& row, NpcRuntimeInstance& out);
  void loadBoundSkills(NpcRuntimeInstance& inst);
  /** E5: relê npc_templates.ai_brain/ai_profile_id e npc_ai_profiles (queries próprias; colunas opcionais). */
  void refreshAiBrainMap();
  uint8_t aiBrainForTemplate(uint32_t npcTemplateId) const;
  /** E5: aiBrain, aiProfileId e o perfil resolvido (padrão pelo papel quando não há perfil). */
  void applyAiProfile(NpcRuntimeInstance& inst) const;
  /** E5: pack_group das instâncias (query própria; coluna opcional). moldes = NPCs de molde de instância. */
  std::unordered_map<uint32_t, std::string> loadPackGroups(bool moldes);
  bool respawnInstance(NpcRuntimeInstance& inst);
  void resetAiState(NpcRuntimeInstance& inst);
  void parseAnimStatesJson(NpcRuntimeInstance& inst, const std::string& jsonStr);
  void persistNpcSql(const std::string& sql);

  std::shared_ptr<Database::MySQLConnector> db_;
  std::function<void(std::string)> asyncDbWrite_;
  uint32_t zoneId_;
  mutable std::mutex mu_;
  std::vector<NpcRuntimeInstance> instances_;
  std::unordered_map<uint32_t, size_t> indexById_;
  /** Etapa 5b: protótipo por template (adds), lido do DB sob demanda. */
  bool loadTemplatePrototypeLocked(uint32_t npcTemplateId, NpcRuntimeInstance& out);
  std::unordered_map<uint32_t, NpcRuntimeInstance> templatePrototypes_;

  /** instance_template_id -> NPCs do molde (posição local; nunca entram em instances_). */
  std::unordered_map<uint32_t, std::vector<NpcRuntimeInstance>> moldesByTemplate_;
  uint32_t nextCloneId_ = kCloneIdBase;

  /** E5: template -> ai_brain (só os != 0). Mutex próprio: os moldes são montados fora do mu_. */
  mutable std::mutex aiBrainMu_;
  std::unordered_map<uint32_t, uint8_t> aiBrainByTemplate_;
  std::unordered_map<uint32_t, uint32_t> aiProfileByTemplate_;
  std::unordered_map<uint32_t, MobBrain::MobAiProfile> aiProfiles_;
};

}  // namespace Zone
}  // namespace Umbra
