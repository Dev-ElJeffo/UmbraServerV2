#pragma once

#include "zone/MovementProtocol.hpp"
#include "zone/ExperienceService.hpp"
#include "database/MySQLConnector.hpp"
#include "zone/CompanionService.hpp"
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace Umbra {
namespace Zone {

class MovementServer;
class QuestProgressService;

struct NpcLootEntryDef {
  uint8_t entryKind = 0;  // 0 item, 1 gold
  uint32_t itemTemplateId = 0;
  float dropChance = 0.f;
  uint32_t minQty = 1;
  uint32_t maxQty = 1;
  int sortOrder = 0;
};

struct NpcLootTableDef {
  int64_t killExp = 0;
  std::vector<NpcLootEntryDef> entries;
  /** C08 (canais): trava de loot por conta. 0 = sem trava (npc_templates.loot_lockout_hours). */
  uint32_t lockoutHours = 0;
  uint32_t lockoutMaxKills = 1;
};

struct LootCorpseSlot {
  uint8_t slotIndex = 0;
  uint8_t entryKind = 0;
  uint32_t itemTemplateId = 0;
  uint32_t quantity = 0;
  bool taken = false;
};

struct LootCorpseRuntime {
  uint64_t corpseId = 0;
  uint32_t zoneId = 0;
  uint32_t npcInstanceId = 0;
  uint32_t npcTemplateId = 0;
  uint32_t killerPlayerId = 0;
  float x = 0.f;
  float y = 0.f;
  float z = 0.f;
  int64_t expiresAtMs = 0;
  bool closed = false;
  std::vector<LootCorpseSlot> slots;
};

class LootService {
public:
  static constexpr int kMaxLootSlots = 10;
  static constexpr int64_t kCorpseTtlMs = 60000;

  LootService(uint32_t zoneId, std::shared_ptr<Database::MySQLConnector> db,
              MovementServer* movementServer, ExperienceService* experienceService);
  ~LootService();

  /** Pet de coleta: com o serviço ligado, kills de quem tem pet ativo passam pela coleta automática. */
  void setCompanionService(CompanionService* companions);

  /** Quests v2: ouro saqueado (janela ou pet) conta para earn_gold. */
  void setQuestProgressService(QuestProgressService* quests) { questService_ = quests; }

  void setResolvePartyMembers(std::function<std::vector<uint32_t>(uint32_t)> cb) {
    resolvePartyMembers_ = std::move(cb);
  }
  void setShareRadiusUu(float radiusUu) { shareRadiusUu_ = radiusUu; }

  void loadFromDatabase();
  void loadGameRates();
  double getDropMultiplier() const { return dropMultiplier_; }
  void tick(float deltaSeconds);

  /** Chamado no kill do NPC (killer autoritativo). Concede EXP (party share) e abre loot se houver drops. */
  void onNpcKilled(uint32_t killerPlayerId, uint32_t npcInstanceId, uint32_t npcTemplateId,
                    uint32_t zoneId, float x, float y, float z);

  // ---- Recompensas fora do loot de corpo (etapa 5, conclusão de dungeon). Chamar fora do tick. ----
  /** EXP com os mesmos avisos do kill (106/107). Retorna o EXP efetivamente concedido. */
  int64_t grantExperienceAndNotify(uint32_t playerId, int64_t amount, const std::string& source);
  /** Ouro na conta; retorna o total depois (-1 se falhar). */
  int64_t grantGold(uint32_t playerId, uint32_t amount) { return grantGoldToPlayer(playerId, amount); }
  /** Há pelo menos um slot livre na bolsa? */
  bool hasFreeInventorySlot(uint32_t playerId) { return findFreeInventorySlot(playerId) >= 0; }
  /** Item na bolsa (empilha); false se faltou espaço. */
  bool grantItem(uint32_t playerId, uint32_t itemTemplateId, uint32_t quantity) {
    return grantItemToPlayer(playerId, itemTemplateId, quantity);
  }

  /** Rodada 9 (L3): só enfileiram; a coleta (MySQL) roda no worker do loot, fora do tick. */
  void handleLootTakeItem(uint32_t playerId, const LootTakeItemPayload& payload);
  void handleLootTakeAll(uint32_t playerId, const LootTakeAllPayload& payload);

private:
  void broadcastExpForGrant(uint32_t playerId, const ExperienceGrantResult& grant);
  std::vector<LootCorpseSlot> rollSlots(uint32_t npcTemplateId);
  uint32_t rollQty(uint32_t minQty, uint32_t maxQty);
  bool grantItemToPlayer(uint32_t playerId, uint32_t itemTemplateId, uint32_t quantity);
  int findFreeInventorySlot(uint32_t playerId);
  /** Slots utilizáveis da bolsa (50/75/100) conforme players.inventory_extra_tabs. */
  int inventoryCapacity(uint32_t playerId);

  // Bolsa = slots 0..99 (4 abas de 25); armazém = 1000..1099 (inventory_slots_helper.php).
  static constexpr int kInventoryTabSize = 25;
  static constexpr int kInventoryBaseCapacity = 50;
  static constexpr int kInventoryMaxExtraTabs = 2;
  static constexpr int kInventorySlotEnd = 100;
  int64_t grantGoldToPlayer(uint32_t playerId, uint32_t amount);
  /** Rodada 8 (L1): reserva o slot no mapa vivo sob mu_ antes de entregar (anti-dupe pet × manual). */
  bool takeSlot(LootCorpseRuntime& corpse, uint8_t slotIndex, uint32_t playerId,
                bool& outInventoryChanged, int64_t& outPlayerGold);
  /** Recarrega o corpo vivo em out; fecha se vazio. closedNow = true só para quem fechou. */
  bool refreshCorpseState(uint64_t corpseId, LootCorpseRuntime& out, bool& closedNow);
  void sendWindowOpen(uint32_t playerId, const LootCorpseRuntime& corpse);
  void sendWindowUpdate(uint32_t playerId, const LootCorpseRuntime& corpse, int64_t playerGold,
                        bool inventoryChanged);
  void sendWindowClose(uint32_t playerId, uint64_t corpseId, LootCloseReason reason);
  void markCorpseClosed(uint64_t corpseId);
  void markSlotTakenDb(uint64_t corpseId, uint8_t slotIndex);
  /** C08: conta a morte no período e diz se a conta já passou do limite de loot deste chefe. */
  bool isLootLockedOut(uint32_t killerPlayerId, uint32_t npcTemplateId, uint32_t lockoutHours, uint32_t maxKills);
  std::vector<LootSlotPayload> remainingPayloadSlots(const LootCorpseRuntime& corpse) const;
  int64_t nowMs() const;

  // --- Pet de coleta (opcode 126) ---
  // Job do worker do loot: coleta do pet (com atraso) ou pedido do jogador (113/114, imediato).
  enum class LootJobKind : uint8_t { PetPickup = 0, TakeItem = 1, TakeAll = 2 };
  struct PendingPetPickup {
    uint64_t corpseId = 0;
    uint32_t ownerId = 0;
    int64_t dueAtMs = 0;
    LootJobKind kind = LootJobKind::PetPickup;
    uint8_t slotIndex = 0;
  };
  void processLootTakeItem(uint32_t playerId, const LootTakeItemPayload& payload);
  void processLootTakeAll(uint32_t playerId, const LootTakeAllPayload& payload);
  /** Rodada 9 (L4): jogador perto o bastante do corpo (raio de partilha, mín. 3000 uu). */
  bool playerNearCorpse(uint32_t playerId, const LootCorpseRuntime& corpse) const;
  void enqueuePetPickup(const PendingPetPickup& pickup);
  void petWorkerLoop();
  void processPetPickup(const PendingPetPickup& pickup);
  uint8_t itemRarityOf(uint32_t itemTemplateId);

  uint32_t zoneId_ = 0;
  std::shared_ptr<Database::MySQLConnector> db_;
  MovementServer* movementServer_ = nullptr;
  ExperienceService* experienceService_ = nullptr;
  std::function<std::vector<uint32_t>(uint32_t)> resolvePartyMembers_;
  float shareRadiusUu_ = 5000.f;
  double dropMultiplier_ = 1.0;

  std::mutex mu_;
  std::unordered_map<uint32_t, NpcLootTableDef> tablesByTemplate_;
  std::unordered_map<uint64_t, LootCorpseRuntime> corpses_;
  std::unordered_map<uint32_t, uint8_t> itemRarity_;  // item_templates.rarity (0..4), sob mu_
  std::mt19937 rng_;
  float expireAccum_ = 0.f;

  CompanionService* companionService_ = nullptr;
  QuestProgressService* questService_ = nullptr;
  // Coletas do pet rodam numa thread própria: concedem itens no DB sem travar o tick da zone.
  std::mutex petMu_;
  std::condition_variable petCv_;
  std::deque<PendingPetPickup> petQueue_;
  bool petStop_ = false;
  std::thread petWorker_;
};

}  // namespace Zone
}  // namespace Umbra
