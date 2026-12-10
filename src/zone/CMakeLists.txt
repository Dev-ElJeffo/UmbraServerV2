add_library(umbra_zone STATIC
  ZoneServer.cpp
  ZoneCombatService.cpp
  PlayerManager.cpp
  EntitySystem.cpp
  ZoneOrchestrator.cpp
  NpcManager.cpp
  NpcAiSystem.cpp
  CombatCoreEngine.cpp
  CombatEffectRuntime.cpp
  CharacterStateLoader.cpp
  ReactionEngine.cpp
  ExperienceService.cpp
  ExpZoneManager.cpp
  QuestProgressService.cpp
  LootService.cpp
  CompanionService.cpp
  ConsumableService.cpp
  GuildMissionService.cpp
  InstanceManager.cpp
  DungeonService.cpp
  BossController.cpp
  DuelService.cpp
  ChannelDirectory.cpp
  ChannelTransferService.cpp
  MovementServer.hpp
  MovementProtocol.hpp
  SpatialGrid.hpp
  ZoneOrchestrator.hpp
  ZoneCombatService.hpp
  NpcManager.hpp
  NpcAiSystem.hpp
  CombatCoreEngine.hpp
  CombatEffectRuntime.hpp
  CharacterStateLoader.hpp
  ReactionEngine.hpp
  QuestProgressService.hpp
  LootService.hpp
  CompanionService.hpp
  ConsumableService.hpp
  GuildMissionService.hpp
  InstanceManager.hpp
  DungeonService.hpp
  BossController.hpp
  DuelService.hpp
  ExperienceService.hpp
  ExpZoneManager.hpp
  ChannelDirectory.hpp
  ChannelTransferService.hpp
)

# Canais: ticket de troca (RAND_bytes) e hash SHA-256.
find_package(OpenSSL REQUIRED)

target_link_libraries(umbra_zone
  umbra_core
  umbra_network
  umbra_database
  umbra_services
  umbra_auth
  OpenSSL::Crypto
  Threads::Threads
)

target_include_directories(umbra_zone PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
