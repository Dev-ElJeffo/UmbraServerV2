#include <gtest/gtest.h>
#include "zone/ZoneServer.hpp"
#include "zone/PlayerManager.hpp"
#include "zone/EntitySystem.hpp"
#include "database/Models.hpp"
#include "zone/MovementProtocol.hpp"

using namespace Umbra::Zone;

class ZoneServerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    ZoneServer::Config config;
    config.zoneId = 1;
    config.zoneName = "TestZone";
    config.maxPlayers = 100;
    
    zoneServer = new ZoneServer(config);
  }
  
  void TearDown() override {
    zoneServer->stop();
    delete zoneServer;
  }
  
  ZoneServer* zoneServer;
};

TEST_F(ZoneServerTest, StartStop) {
  EXPECT_TRUE(zoneServer->start());
  EXPECT_TRUE(zoneServer->isRunning());
  
  zoneServer->stop();
  EXPECT_FALSE(zoneServer->isRunning());
}

TEST_F(ZoneServerTest, Update) {
  zoneServer->start();
  
  EXPECT_NO_THROW(zoneServer->update(0.016f));  // ~60 FPS
}

class PlayerManagerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    playerManager = new PlayerManager(10);
  }
  
  void TearDown() override {
    delete playerManager;
  }
  
  PlayerManager* playerManager;
};

TEST_F(PlayerManagerTest, AddPlayer) {
  Umbra::Database::Player player;
  player.id = 1;
  player.characterName = "TestChar";
  player.posX = 0;
  player.posY = 0;
  player.posZ = 100;
  
  EXPECT_TRUE(playerManager->addPlayer(player));
  EXPECT_EQ(playerManager->getPlayerCount(), 1);
}

TEST_F(PlayerManagerTest, RemovePlayer) {
  Umbra::Database::Player player;
  player.id = 1;
  player.characterName = "TestChar";
  
  playerManager->addPlayer(player);
  EXPECT_EQ(playerManager->getPlayerCount(), 1);
  
  EXPECT_TRUE(playerManager->removePlayer(1));
  EXPECT_EQ(playerManager->getPlayerCount(), 0);
}

TEST_F(PlayerManagerTest, UpdatePosition) {
  Umbra::Database::Player player;
  player.id = 1;
  player.characterName = "TestChar";
  
  playerManager->addPlayer(player);
  
  EXPECT_TRUE(playerManager->updatePosition(1, 10.0f, 20.0f, 30.0f));
}

class EntitySystemTest : public ::testing::Test {
 protected:
  void SetUp() override {
    entitySystem = new EntitySystem();
  }
  
  void TearDown() override {
    delete entitySystem;
  }
  
  EntitySystem* entitySystem;
};

TEST_F(EntitySystemTest, SpawnEntity) {
  Entity entity;
  entity.type = "mob";
  entity.posX = 0;
  entity.posY = 0;
  entity.posZ = 0;
  entity.health = 100;
  
  uint64_t entityId = entitySystem->spawnEntity(entity);
  EXPECT_GT(entityId, 0);
  EXPECT_EQ(entitySystem->getEntityCount(), 1);
}

TEST_F(EntitySystemTest, DespawnEntity) {
  Entity entity;
  entity.type = "mob";
  
  uint64_t entityId = entitySystem->spawnEntity(entity);
  EXPECT_TRUE(entitySystem->despawnEntity(entityId));
  EXPECT_EQ(entitySystem->getEntityCount(), 0);
}

// Opcode 119 (CombatStanceState): ida/volta e frame curto sem flags.
TEST(CombatStanceProtocolTest, RoundTrip) {
  Umbra::Zone::CombatStancePayload in;
  in.playerId = 0x01020304;
  in.stance = 1;
  in.flags = Umbra::Zone::kCombatStanceFlagAuto;
  const auto bytes = Umbra::Zone::encodeCombatStanceState(in);
  ASSERT_EQ(bytes.size(), 7u);
  EXPECT_EQ(bytes[0], 119);
  Umbra::Zone::CombatStancePayload out;
  ASSERT_TRUE(Umbra::Zone::decodeCombatStanceState(bytes, out));
  EXPECT_EQ(out.playerId, in.playerId);
  EXPECT_EQ(out.stance, 1);
  EXPECT_EQ(out.flags, Umbra::Zone::kCombatStanceFlagAuto);
}

TEST(CombatStanceProtocolTest, ShortFrameDefaultsFlags) {
  std::vector<uint8_t> bytes = {119, 7, 0, 0, 0, 0};
  Umbra::Zone::CombatStancePayload out;
  ASSERT_TRUE(Umbra::Zone::decodeCombatStanceState(bytes, out));
  EXPECT_EQ(out.playerId, 7u);
  EXPECT_EQ(out.stance, 0);
  EXPECT_EQ(out.flags, 0);
  std::vector<uint8_t> tooShort = {119, 7, 0, 0};
  EXPECT_FALSE(Umbra::Zone::decodeCombatStanceState(tooShort, out));
}

// Opcode 117: trailing3 hide_body_slots (ida/volta e frame antigo sem o campo).
TEST(EquipmentVisualProtocolTest, HideBodySlotsRoundTrip) {
  std::vector<Umbra::Zone::EquippedVisualWireEntry> in(2);
  in[0].equipSlot = 2;
  in[0].meshPath = "/Game/A.A";
  in[0].flags = 1;
  in[0].refinementLevel = 7;
  in[0].hideBodySlots = "Hands,Feet";
  in[1].equipSlot = 4;
  in[1].meshPath = "/Game/B.B";
  const auto bytes = Umbra::Zone::encodePlayerEquipmentVisualUpdate(42, in);
  uint32_t playerId = 0;
  std::vector<Umbra::Zone::EquippedVisualWireEntry> out;
  ASSERT_TRUE(Umbra::Zone::decodePlayerEquipmentVisualUpdate(bytes, playerId, out));
  EXPECT_EQ(playerId, 42u);
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0].meshPath, "/Game/A.A");
  EXPECT_EQ(out[0].flags, 1);
  EXPECT_EQ(out[0].refinementLevel, 7);
  EXPECT_EQ(out[0].hideBodySlots, "Hands,Feet");
  EXPECT_TRUE(out[1].hideBodySlots.empty());
}

TEST(EquipmentVisualProtocolTest, LegacyFrameWithoutHideBodySlots) {
  std::vector<Umbra::Zone::EquippedVisualWireEntry> in(1);
  in[0].equipSlot = 1;
  in[0].meshPath = "/Game/C.C";
  in[0].refinementLevel = 3;
  auto bytes = Umbra::Zone::encodePlayerEquipmentVisualUpdate(5, in);
  bytes.resize(bytes.size() - 4);  // remove trailing3 e trailing4 (len=0) -> frame do cliente antigo
  uint32_t playerId = 0;
  std::vector<Umbra::Zone::EquippedVisualWireEntry> out;
  ASSERT_TRUE(Umbra::Zone::decodePlayerEquipmentVisualUpdate(bytes, playerId, out));
  ASSERT_EQ(out.size(), 1u);
  EXPECT_EQ(out[0].refinementLevel, 3);
  EXPECT_TRUE(out[0].hideBodySlots.empty());
}

// Opcode 117: trailing4 material_path (ida/volta, frame sem o campo e path acima do limite).
TEST(EquipmentVisualProtocolTest, MaterialPathRoundTrip) {
  std::vector<Umbra::Zone::EquippedVisualWireEntry> in(3);
  in[0].meshPath = "/Game/A.A";
  in[0].hideBodySlots = "Hands";
  in[0].materialPath = "/Game/M/MI_A_Red.MI_A_Red";
  in[1].meshPath = "/Game/B.B";
  in[2].meshPath = "/Game/C.C";
  in[2].materialPath = std::string(Umbra::Zone::kEquipMaterialPathMaxBytes + 1, 'x');
  const auto bytes = Umbra::Zone::encodePlayerEquipmentVisualUpdate(42, in);
  uint32_t playerId = 0;
  std::vector<Umbra::Zone::EquippedVisualWireEntry> out;
  ASSERT_TRUE(Umbra::Zone::decodePlayerEquipmentVisualUpdate(bytes, playerId, out));
  ASSERT_EQ(out.size(), 3u);
  EXPECT_EQ(out[0].hideBodySlots, "Hands");
  EXPECT_EQ(out[0].materialPath, "/Game/M/MI_A_Red.MI_A_Red");
  EXPECT_TRUE(out[1].materialPath.empty());
  EXPECT_TRUE(out[2].materialPath.empty());
}

TEST(EquipmentVisualProtocolTest, FrameWithoutMaterialPath) {
  std::vector<Umbra::Zone::EquippedVisualWireEntry> in(1);
  in[0].meshPath = "/Game/C.C";
  in[0].hideBodySlots = "Feet";
  auto bytes = Umbra::Zone::encodePlayerEquipmentVisualUpdate(5, in);
  bytes.resize(bytes.size() - 2);  // cliente que só conhece o trailing3
  uint32_t playerId = 0;
  std::vector<Umbra::Zone::EquippedVisualWireEntry> out;
  ASSERT_TRUE(Umbra::Zone::decodePlayerEquipmentVisualUpdate(bytes, playerId, out));
  ASSERT_EQ(out.size(), 1u);
  EXPECT_EQ(out[0].hideBodySlots, "Feet");
  EXPECT_TRUE(out[0].materialPath.empty());
}

TEST(NetTimeSyncProtocolTest, RequestAndReplyRoundTrip) {
  using namespace Umbra::Zone;
  NetTimeSyncPayload req;
  req.seq = 0xA1B2C3D4u;
  req.clientMs = 123456789u;
  const auto reqBytes = encodeNetTimeSyncRequest(req);
  ASSERT_EQ(reqBytes.size(), kNetTimeSyncRequestSize);
  EXPECT_EQ(reqBytes[0], 160);

  NetTimeSyncPayload got;
  ASSERT_TRUE(decodeNetTimeSyncRequest(reqBytes, got));
  EXPECT_EQ(got.seq, req.seq);
  EXPECT_EQ(got.clientMs, req.clientMs);

  got.serverMs = 0xFFFFFFF0u;
  const auto replyBytes = encodeNetTimeSyncReply(got);
  ASSERT_EQ(replyBytes.size(), kNetTimeSyncReplySize);
  NetTimeSyncPayload back;
  ASSERT_TRUE(decodeNetTimeSyncReply(replyBytes, back));
  EXPECT_EQ(back.seq, req.seq);
  EXPECT_EQ(back.clientMs, req.clientMs);
  EXPECT_EQ(back.serverMs, 0xFFFFFFF0u);
}

TEST(NpcStateProtocolTest, TrailingServerMsAndOldFrames) {
  using namespace Umbra::Zone;
  NpcStatePayload p;
  p.npcId = 77;
  p.currentHealth = 500;
  p.maxHealth = 900;
  p.x = 100.5f;
  p.y = -200.25f;
  p.z = 30.f;
  p.yaw = 90.f;
  p.aiState = 2;
  p.serverMs = 0xDEADBEEFu;
  p.flags = kNpcStateFlagMoving;
  const auto bytes = encodeNpcStateUpdate(p);
  ASSERT_EQ(bytes.size(), 35u);
  EXPECT_EQ(bytes[0], 102);

  NpcStatePayload got;
  ASSERT_TRUE(decodeNpcStateUpdate(bytes, got));
  EXPECT_EQ(got.npcId, 77u);
  EXPECT_FLOAT_EQ(got.y, -200.25f);
  EXPECT_EQ(got.aiState, 2);
  EXPECT_TRUE(got.hasServerMs);
  EXPECT_EQ(got.serverMs, 0xDEADBEEFu);
  EXPECT_TRUE(got.hasFlags);
  EXPECT_EQ(got.flags, kNpcStateFlagMoving);

  // Frame antigo (30 B, com aiState) e mais antigo (29 B): sem timestamp.
  std::vector<uint8_t> old30(bytes.begin(), bytes.begin() + 30);
  NpcStatePayload g30;
  ASSERT_TRUE(decodeNpcStateUpdate(old30, g30));
  EXPECT_EQ(g30.aiState, 2);
  EXPECT_FALSE(g30.hasServerMs);
  EXPECT_FALSE(g30.hasFlags);
  std::vector<uint8_t> old29(bytes.begin(), bytes.begin() + 29);
  NpcStatePayload g29;
  ASSERT_TRUE(decodeNpcStateUpdate(old29, g29));
  EXPECT_EQ(g29.aiState, 0);
  EXPECT_FALSE(g29.hasServerMs);
}

TEST(PlayerPositionCorrectionProtocolTest, TrailingModeAndReason) {
  using namespace Umbra::Zone;
  const auto legacy = encodePlayerPositionCorrection(7u, 1.f, 2.f, 3.f, 90.f);
  ASSERT_EQ(legacy.size(), 23u);
  EXPECT_EQ(legacy[0], 123);
  EXPECT_EQ(legacy[21], 0);
  EXPECT_EQ(legacy[22], kPositionCorrectionReasonTeleport);
  const auto desync = encodePlayerPositionCorrection(7u, 1.f, 2.f, 3.f, 90.f, 0, kPositionCorrectionReasonDesync);
  EXPECT_EQ(desync[22], 1);
  const auto sweep = encodePlayerPositionCorrection(7u, 1.f, 2.f, 3.f, 90.f, 1);
  EXPECT_EQ(sweep[21], 1);
  EXPECT_EQ(sweep[22], 0);
}

TEST(NetTimeSyncProtocolTest, ShortFramesRejected) {
  using namespace Umbra::Zone;
  NetTimeSyncPayload p;
  std::vector<uint8_t> shortReq = {160, 1, 0, 0, 0, 2, 0, 0};
  EXPECT_FALSE(decodeNetTimeSyncRequest(shortReq, p));
  std::vector<uint8_t> shortReply = {160, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0};
  EXPECT_FALSE(decodeNetTimeSyncReply(shortReply, p));
  std::vector<uint8_t> wrongType = {2, 1, 0, 0, 0, 2, 0, 0, 0};
  EXPECT_FALSE(decodeNetTimeSyncRequest(wrongType, p));
}

TEST(ActorDisplacedProtocolTest, RoundTrip) {
  Umbra::Zone::ActorDisplacedPayload in;
  in.targetType = 2;
  in.targetId = 4321;
  in.kind = static_cast<uint8_t>(Umbra::Zone::ActorDisplaceKind::Pull);
  in.fromX = 10.5f;
  in.fromY = -20.f;
  in.fromZ = 90.f;
  in.toX = 160.5f;
  in.toY = -20.f;
  in.toZ = 91.f;
  in.durationMs = 450;
  const auto bytes = Umbra::Zone::encodeActorDisplaced(in);
  ASSERT_EQ(bytes.size(), 33u);
  EXPECT_EQ(bytes[0], 147);
  Umbra::Zone::ActorDisplacedPayload out;
  ASSERT_TRUE(Umbra::Zone::decodeActorDisplaced(bytes, out));
  EXPECT_EQ(out.targetType, 2);
  EXPECT_EQ(out.targetId, 4321u);
  EXPECT_EQ(out.kind, 1);
  EXPECT_FLOAT_EQ(out.fromX, 10.5f);
  EXPECT_FLOAT_EQ(out.toX, 160.5f);
  EXPECT_FLOAT_EQ(out.toZ, 91.f);
  EXPECT_EQ(out.durationMs, 450);
}

TEST(ActorDisplacedProtocolTest, ShortFrameRejected) {
  auto bytes = Umbra::Zone::encodeActorDisplaced(Umbra::Zone::ActorDisplacedPayload{});
  bytes.resize(20);
  Umbra::Zone::ActorDisplacedPayload out;
  EXPECT_FALSE(Umbra::Zone::decodeActorDisplaced(bytes, out));
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

