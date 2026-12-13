#pragma once

#include "PlayerManager.hpp"
#include "EntitySystem.hpp"
#include <array>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include "zone/MovementServer.hpp"
#include "zone/ZoneCombatService.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "zone/ExperienceService.hpp"
#include "zone/ExpZoneManager.hpp"
#include "zone/LootService.hpp"
#include "zone/CompanionService.hpp"
#include "zone/ConsumableService.hpp"
#include "zone/GuildMissionService.hpp"
#include "zone/InstanceManager.hpp"
#include "zone/DungeonService.hpp"
#include "zone/BossController.hpp"
#include "zone/DuelService.hpp"
#include "zone/ChannelDirectory.hpp"
#include "zone/ChannelTransferService.hpp"

namespace Umbra {
namespace Auth { class JWTManager; }
namespace Database { class MySQLConnector; }
namespace Zone {

class ZoneServer {
 public:
  struct Config {
    uint32_t zoneId;  // = map_id (current_zone, NPCs, loot)
    std::string zoneName;
    uint16_t port = 8082;
    uint32_t maxPlayers = 1000;
    float tickRate = 60.0f;
    std::shared_ptr<Umbra::Database::MySQLConnector> dbConnector;
    // Canais (Fase 1, docs_main/PLANO_CANAIS_WORLD.md): um processo por mapa × canal.
    uint16_t channelNo = 1;
    uint16_t adminPort = 0;
  };
  
  explicit ZoneServer(const Config& config);
  ~ZoneServer();
  
  bool start();
  void stop();
  bool isRunning() const;
  void update(float deltaTime);
  // Trabalho leve e sensível a latência, chamado em alta frequência (~3ms) pelo
  // loop principal: drena o inbound (casts entram na fila de combate quase na
  // hora) e dispara os hits adiados por castTimeMs sem esperar o tick pesado.
  void pumpInbound();
  
  PlayerManager& getPlayerManager();
  EntitySystem& getEntitySystem();
  MovementServer* getMovementServer();
  CombatCoreEngine* getCombatCoreEngine();
  ExperienceService* getExperienceService() { return experienceService_.get(); }
  LootService* getLootService() { return lootService_.get(); }
  ExpZoneManager* getExpZoneManager() { return expZoneManager_.get(); }
  CompanionService* getCompanionService() { return companionService_.get(); }
  ConsumableService* getConsumableService() { return consumableService_.get(); }
  GuildMissionService* getGuildMissionService() { return guildMissionService_.get(); }
  InstanceManager* getInstanceManager() { return instanceManager_.get(); }
  BossController* getBossController() { return bossController_.get(); }
  DuelService* getDuelService() { return duelService_.get(); }
  ChannelDirectory* getChannelDirectory() { return channelDirectory_.get(); }
  const Config& getConfig() const;
  void forceSavePositions();
  void reloadGameRates();

 private:
  Config config_;
  std::unique_ptr<PlayerManager> playerManager_;
  std::unique_ptr<EntitySystem> entitySystem_;
  std::unique_ptr<MovementServer> movementServer_;
  // Antes do combate: o worker de quests (dentro do combate) usa este serviço e morre primeiro.
  std::unique_ptr<GuildMissionService> guildMissionService_;
  std::unique_ptr<ZoneCombatService> combatService_;
  std::unique_ptr<CombatCoreEngine> combatCoreEngine_;
  std::unique_ptr<ExperienceService> experienceService_;
  std::unique_ptr<ExpZoneManager> expZoneManager_;
  // Antes do lootService_: a thread do pet (no LootService) morre antes do CompanionService.
  std::unique_ptr<CompanionService> companionService_;
  std::unique_ptr<LootService> lootService_;
  // Último: o worker dele usa combate, movimento e companheiros (morre primeiro).
  std::unique_ptr<ConsumableService> consumableService_;
  // Etapa 4: usa movimento e combate (sem thread própria; roda no tick e no inbound).
  std::unique_ptr<InstanceManager> instanceManager_;
  // Etapa 5: thread própria (recompensas de dungeon); usa movimento, loot e quests (morre primeiro).
  std::unique_ptr<DungeonService> dungeonService_;
  // Etapa 5b: sem thread própria (usa o combat worker); o combate para no stop() antes de destruir.
  std::unique_ptr<BossController> bossController_;
  std::unique_ptr<DuelService> duelService_;
  std::unique_ptr<Umbra::Auth::JWTManager> jwtManager_;
  float expZoneTickAccumulator_ = 0.0f;
  float duelTickAccumulator_ = 0.0f;  // etapa 6: DuelService::tick a cada 250 ms
  float snapshotAccumulator_ = 0.0f;
  float wsKeepaliveAccumulator_ = 0.0f;
  float dotTickAccumulator_ = 0.0f;
  float buffTickAccumulator_ = 0.0f;
  float autoSaveAccumulator_ = 0.0f;
  float autoSaveInterval_ = 30.0f;
  // Última posição gravada por player: o autosave só grava quem andou (A12, rodada 4).
  std::mutex autoSaveMu_;
  std::unordered_map<uint32_t, std::array<float, 3>> lastSavedPos_;
  bool running_;
  // Canais: por último na declaração = destruídos primeiro (o stop() já parou tudo antes).
  std::unique_ptr<ChannelDirectory> channelDirectory_;
  std::unique_ptr<ChannelTransferService> channelTransfer_;
  bool channelsReleased_ = false;

  void autoSavePlayerPositions(bool onlyMoved = true);
};

}  // namespace Zone
}  // namespace Umbra

