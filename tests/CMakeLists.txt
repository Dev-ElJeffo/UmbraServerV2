include_directories(${CMAKE_SOURCE_DIR}/src)

# Test executables
add_executable(test_auth
  test_auth.cpp
)

target_link_libraries(test_auth
  umbra_core
  umbra_auth
  umbra_database
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_db
  test_db.cpp
)

target_link_libraries(test_db
  umbra_core
  umbra_database
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_zone
  test_zone.cpp
)

target_link_libraries(test_zone
  umbra_core
  umbra_zone
  umbra_database
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_network
  test_network.cpp
)

target_link_libraries(test_network
  umbra_core
  umbra_network
  gtest
  gtest_main
  Threads::Threads
)

# Teste das implementações da Fase 1
add_executable(test_quest_events
  test_quest_events.cpp
)
target_link_libraries(test_quest_events
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_boss_phases
  test_boss_phases.cpp
)
target_link_libraries(test_boss_phases
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_combat_formulas
  test_combat_formulas.cpp
)
target_link_libraries(test_combat_formulas
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_duel_rules
  test_duel_rules.cpp
)
target_link_libraries(test_duel_rules
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_arena_rules
  test_arena_rules.cpp
)
target_link_libraries(test_arena_rules
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_arena_bots
  test_arena_bots.cpp
)
target_link_libraries(test_arena_bots
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_boss_mechanics
  test_boss_mechanics.cpp
)
target_link_libraries(test_boss_mechanics
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_mob_brain
  test_mob_brain.cpp
)
target_link_libraries(test_mob_brain
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_navmesh
  test_navmesh.cpp
)
target_link_libraries(test_navmesh
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_channels
  test_channels.cpp
)
target_link_libraries(test_channels
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_dungeons
  test_dungeons.cpp
)
target_link_libraries(test_dungeons
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_instances
  test_instances.cpp
)
target_link_libraries(test_instances
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_consumable_rules
  test_consumable_rules.cpp
)
target_link_libraries(test_consumable_rules
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_companion_loot
  test_companion_loot.cpp
)
target_link_libraries(test_companion_loot
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

find_package(OpenSSL REQUIRED)
add_executable(test_fase1 ../scripts_main/test_fase1_implementations.cpp)
target_include_directories(test_fase1 PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(test_fase1
  umbra_core
  umbra_auth
  umbra_database
  OpenSSL::Crypto
  Threads::Threads
)

# Teste das implementações da Fase 2 - PlayerDAO Parsing
add_executable(test_playerdao ../scripts_main/test_playerdao_parsing.cpp)
target_link_libraries(test_playerdao
  umbra_core
  umbra_database
  Threads::Threads
)

# Teste de Integração AuthServer + PlayerDAO - Fase 2
add_executable(test_auth_playerdao ../scripts_main/test_auth_playerdao_integration.cpp)
target_link_libraries(test_auth_playerdao
  umbra_core
  umbra_auth
  umbra_database
  OpenSSL::Crypto
  Threads::Threads
)

add_executable(test_stat_mapping
  test_stat_mapping.cpp
)
target_link_libraries(test_stat_mapping
  umbra_core
  Threads::Threads
)

add_executable(test_combat_effects
  test_combat_effects.cpp
)
target_link_libraries(test_combat_effects
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

# Conjuntos de equipamento: peças, gatilhos, skill sintética, opcode 161 e dano PvP/PvE
add_executable(test_item_sets
  test_item_sets.cpp
)
target_link_libraries(test_item_sets
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

# Skill shot: geometria das formas + encode/decode dos opcodes 96/97/148
add_executable(test_skill_shape
  test_skill_shape.cpp
)
target_link_libraries(test_skill_shape
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

# Combate action A1: cápsulas do golpe, histórico de posições, trailing do 98/99
add_executable(test_lag_compensation
  test_lag_compensation.cpp
)
target_link_libraries(test_lag_compensation
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

# Combate action A2/A3: estamina, corrida, guarda, parry e opcodes 164-166
add_executable(test_action_vitals
  test_action_vitals.cpp
)
target_link_libraries(test_action_vitals
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

# A5 (NPCs legíveis): preparação, arco no impacto, imbloqueável e opcode 167
add_executable(test_npc_strike
  test_npc_strike.cpp
)
target_link_libraries(test_npc_strike
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

# A6 (costas e flancos): classificação, bônus por classe, condições e fim do 92/103
add_executable(test_poise
  test_poise.cpp
)
target_link_libraries(test_poise
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

add_executable(test_position_bonus
  test_position_bonus.cpp
)
target_link_libraries(test_position_bonus
  umbra_zone
  gtest
  gtest_main
  Threads::Threads
)

find_package(OpenSSL REQUIRED)
add_executable(test_admin_crypto
  test_admin_crypto.cpp
  ${CMAKE_SOURCE_DIR}/src/admin/AdminCrypto.cpp
)
target_include_directories(test_admin_crypto PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_admin_crypto
  umbra_core
  OpenSSL::Crypto
  Threads::Threads
)

# Add tests to CTest
add_test(NAME AuthTests COMMAND test_auth)
add_test(NAME DatabaseTests COMMAND test_db)
add_test(NAME ZoneTests COMMAND test_zone)
add_test(NAME NetworkTests COMMAND test_network)
add_test(NAME Fase1Tests COMMAND test_fase1)
add_test(NAME PlayerDAOTests COMMAND test_playerdao)
add_test(NAME AuthPlayerDAOIntegrationTests COMMAND test_auth_playerdao)
add_test(NAME StatMappingTests COMMAND test_stat_mapping)
add_test(NAME CombatEffectTests COMMAND test_combat_effects)
add_test(NAME CompanionLootTests COMMAND test_companion_loot)
add_test(NAME ConsumableRulesTests COMMAND test_consumable_rules)
add_test(NAME QuestEventTests COMMAND test_quest_events)
add_test(NAME InstanceTests COMMAND test_instances)
add_test(NAME NavMeshTests COMMAND test_navmesh)
add_test(NAME DungeonTests COMMAND test_dungeons)
add_test(NAME BossPhaseTests COMMAND test_boss_phases)
add_test(NAME DuelRulesTests COMMAND test_duel_rules)
add_test(NAME ChannelTests COMMAND test_channels)
add_test(NAME ArenaRulesTests COMMAND test_arena_rules)
add_test(NAME ArenaBotsTests COMMAND test_arena_bots)
add_test(NAME MobBrainTests COMMAND test_mob_brain)
add_test(NAME BossMechanicTests COMMAND test_boss_mechanics)
add_test(NAME CombatFormulaTests COMMAND test_combat_formulas)
add_test(NAME AdminCryptoTests COMMAND test_admin_crypto)
add_test(NAME SkillShapeTests COMMAND test_skill_shape)
add_test(NAME LagCompensationTests COMMAND test_lag_compensation)
add_test(NAME ActionVitalsTests COMMAND test_action_vitals)
add_test(NAME NpcStrikeTests COMMAND test_npc_strike)
add_test(NAME PositionBonusTests COMMAND test_position_bonus)
add_test(NAME PoiseTests COMMAND test_poise)
add_test(NAME ItemSetTests COMMAND test_item_sets)

