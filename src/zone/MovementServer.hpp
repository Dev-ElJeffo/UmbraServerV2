#pragma once

#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <chrono>
#include <functional>
#include <deque>
#include <condition_variable>
#include <thread>
#include <cctype>
#include <atomic>
#include <algorithm>
#include <memory>
#include <cstdint>
#include <climits>
#include <cmath>
#include "network/WebSocketServer.hpp"
#include "zone/MovementProtocol.hpp"
#include "zone/CombatImpactFeel.hpp"
#include "zone/SpatialGrid.hpp"
#include "zone/CombatCoreEngine.hpp"
#include "core/Logger.hpp"
#include "zone/MovementSessionAuth.hpp"
#include "auth/JWTManager.hpp"
#include "database/MySQLConnector.hpp"
#include "core/Timer.hpp"
#include <nlohmann/json.hpp>

namespace Umbra {
namespace Zone {

struct PlayerStateNet {
  uint32_t playerId;
  float x, y, z;
  float yaw;
  uint32_t tsMs;
  // Dados de animação
  float speed = 0.0f;
  float velocityZ = 0.0f;
  bool isInAir = false;
  bool isDead = false;
  // Dados do personagem
  std::string characterName;
  std::string characterTitle;
  std::string guildName;
  uint32_t classId = 0;
  uint32_t hair = 0;
  uint32_t head = 0;
  /** Opcode 4 (trailing): cor do cabelo e tom de pele 0x01RRGGBB; 0 = padrão do modelo. */
  uint32_t hairColor = 0;
  uint32_t skinTone = 0;
  std::vector<EquippedVisualWireEntry> equippedVisual;
  /** Opcode 119: 0 = relaxado (arma nas costas), 1 = combate. Comeca relaxado ao logar. */
  uint8_t combatStance = 0;
  /** Opcode 125: companheiros invocados (um por slot: pet/elemental). Vai no snapshot de quem entra. */
  std::vector<CompanionStatePayload> companions;
  /** Etapa 4: camada (0 = mundo aberto; >0 = instância). */
  uint32_t instanceId = 0;
  /** Dentro da instância: ponto de entrada da cópia (respawn) e de saída (mundo aberto, autosave). */
  float instEntryX = 0.f, instEntryY = 0.f, instEntryZ = 0.f, instEntryYaw = 0.f;
  float instExitX = 0.f, instExitY = 0.f, instExitZ = 0.f;
};

/** Etapa 6 (duelo): resumo do player sem copiar o mapa inteiro. */
struct PlayerBrief {
  float x = 0.f, y = 0.f, z = 0.f;
  uint32_t layer = 0;
  bool isDead = false;
  std::string name;
  /** Arena (etapa B): classe para o roster do 153. */
  uint32_t classId = 0;
};

// ---- Canais (Fase 1, docs_main/PLANO_CANAIS_WORLD.md §6) ----

/** Posição de saída do mundo (desconexão ou troca de canal). Em instância, o ponto de saída. */
struct PlayerExitSnapshot {
  bool valid = false;
  float x = 0.f, y = 0.f, z = 0.f, yaw = 0.f;
};

/** Resultado da trava de presença (players.current_server_id) na entrada do personagem. */
struct PresenceClaim {
  enum class Result : uint8_t { Ok, Busy, Full, Error };
  Result result = Result::Error;
  /** Posição gravada no banco: o 1º MoveUpdate é ancorado nela (anti teleporte na entrada, C12/C13). */
  bool hasAnchor = false;
  float anchorX = 0.f, anchorY = 0.f, anchorZ = 0.f;
};

/** Ganchos do ChannelTransferService. Sem eles a zone se comporta como antes (canal único). */
struct PresenceHooks {
  /** 109 com ticket: consome de forma atômica. Devolve o playerId do ticket (0 = inválido). */
  std::function<uint32_t(uint32_t cid, uint32_t accountId, uint32_t sessionVersion, const std::string& ticket,
                         const std::string& ip)>
      consumeTicket;
  /** Vínculo do personagem: trava de presença + restauração do runtime state. */
  std::function<PresenceClaim(uint32_t playerId, uint32_t accountId, bool viaTicket)> claim;
  /** Saída normal: barreira de gravação, runtime state e só então libera a presença. */
  std::function<void(uint32_t playerId, const PlayerExitSnapshot& exit)> release;
  /** 141 / 143 (só enfileiram; o trabalho roda no worker do serviço). */
  std::function<void(uint32_t playerId, uint32_t cid)> channelList;
  /** 145: checagem de saída (lista de personagens / logout); responde 146 no worker. */
  std::function<void(uint32_t playerId, uint32_t cid, uint8_t phase)> leaveCheck;
  std::function<void(uint32_t playerId, uint32_t cid, uint32_t accountId, uint32_t sessionVersion,
                     uint32_t targetServerId, uint8_t reason)>
      channelSwitch;
};

class MovementServer {
public:
  using Outbox = std::vector<std::pair<uint32_t, std::vector<uint8_t>>>;

  explicit MovementServer(uint16_t port)
    : ws_(port) {}

  /** Limites anti-abuso do WebSocket (zone.ws.*). Chamar antes de start(). */
  void setWsLimits(const Umbra::Network::WebSocketServer::Limits& limits) { ws_.setLimits(limits); }

  void setChatLimits(size_t maxMessageLength, uint32_t rateLimitPerMinute) {
    std::lock_guard<std::mutex> lock(mu_);
    chatMaxMessageLength_ = maxMessageLength;
    chatRateLimitPerMinute_ = rateLimitPerMinute;
  }

  /** Callback chamado quando um jogador desconecta. Usado para remover do grupo no servidor. Retorna party_id se estava em grupo, 0 caso contrário. */
  /** Opcode 124: roda no inbound worker (pode ir ao DB), nunca no recv. */
  void setCompanionRequestHandler(std::function<void(uint32_t playerId, const CompanionRequestPayload&)> cb) {
    companionRequestHandler_ = std::move(cb);
  }

  /** Opcodes 127/129: roda no inbound worker; o serviço só enfileira na thread dele. */
  void setConsumableUseHandler(std::function<void(uint32_t playerId, const ConsumableUseRequestPayload&)> cb) {
    consumableUseHandler_ = std::move(cb);
  }
  void setElementalRulesHandler(std::function<void(uint32_t playerId, const ElementalRulesSetPayload&)> cb) {
    elementalRulesHandler_ = std::move(cb);
  }

  /** Opcodes 131/132 (Quests v2): roda no inbound worker; o serviço só enfileira. */
  void setQuestStateChangedHandler(std::function<void(uint32_t playerId, uint32_t questId)> cb) {
    questStateChangedHandler_ = std::move(cb);
  }
  void setQuestInteractHandler(std::function<void(uint32_t playerId, uint32_t questId, uint32_t itemTemplateId)> cb) {
    questInteractHandler_ = std::move(cb);
  }

  /** Opcodes 134/136 (instâncias): rodam no inbound worker (tick da zone). */
  void setInstanceEnterHandler(std::function<void(uint32_t playerId, uint32_t portalNpcInstanceId, uint8_t action, uint8_t value)> cb) {
    instanceEnterHandler_ = std::move(cb);
  }
  void setInstanceLeaveHandler(std::function<void(uint32_t playerId)> cb) { instanceLeaveHandler_ = std::move(cb); }

  /** Opcodes 50/52 (duelo, etapa 6): rodam no inbound worker (tick da zone). */
  void setDuelHandlers(std::function<void(uint32_t fromPlayerId, uint32_t targetPlayerId)> onRequest,
                       std::function<void(uint32_t playerId, uint8_t action, uint32_t otherPlayerId)> onResponse) {
    duelRequestHandler_ = std::move(onRequest);
    duelResponseHandler_ = std::move(onResponse);
  }

  /** Player saiu de vez da zone (sem reconexão): limpa caches de serviços (companheiros). */
  void setPlayerGoneHook(std::function<void(uint32_t playerId)> cb) { playerGoneHook_ = std::move(cb); }

  void setOnPlayerDisconnectCallback(std::function<uint32_t(uint32_t playerId)> cb) {
    onPlayerDisconnect_ = std::move(cb);
  }

  /** Resolve membros do grupo de um jogador (incluindo o próprio). */
  void setResolvePartyMembersCallback(std::function<std::vector<uint32_t>(uint32_t playerId)> cb) {
    resolvePartyMembers_ = std::move(cb);
  }

  /** Resolve membros da guilda de um jogador (incluindo o próprio; vazio = sem guilda). Chat de guilda (120/121). */
  void setResolveGuildMembersCallback(std::function<std::vector<uint32_t>(uint32_t playerId)> cb) {
    resolveGuildMembers_ = std::move(cb);
  }

  /** (playerId, zoneId, spawnKey, memorySaysDead, outPayload) */
  void setRespawnHandler(
      std::function<bool(uint32_t, uint32_t, const std::string&, bool, PlayerRespawnPayload&)> cb) {
    respawnHandler_ = std::move(cb);
  }

  void setZoneId(uint32_t zoneId) { zoneId_ = zoneId; }

  void setCombatCoreEngine(CombatCoreEngine* engine) { combatCoreEngine_ = engine; }
  void setLootService(LootService* loot) { lootService_ = loot; }
  void setSessionAuth(Umbra::Auth::JWTManager* jwt, std::shared_ptr<Umbra::Database::MySQLConnector> db) {
    sessionAuth_.setJwtManager(jwt);
    sessionAuth_.setDatabase(std::move(db));
    sessionAuthEnabled_ = (jwt != nullptr);
  }

  void tickSessionAuth() {
    tickLingeringBodies();
    if (!sessionAuthEnabled_) return;
    sessionAuth_.tickAuthTimeouts([this](uint32_t cid, SessionRevokeReason reason, const std::string& msg) {
      revokeAndDisconnectClient(cid, reason, msg);
    });
    tickPendingPresence();
  }

  // ---- Canais (Fase 1) ----
  void setPresenceHooks(PresenceHooks hooks) { presenceHooks_ = std::move(hooks); }
  /** Arena, etapa C: 151 (fila / ready check). Só enfileira no ArenaQueueService (worker próprio). */
  void setArenaQueueHook(std::function<void(uint32_t playerId, const ArenaQueueRequestPayload& req)> hook) {
    arenaQueueHook_ = std::move(hook);
  }

  /** Fecha a conexão sem aviso de revogação (fim normal depois do 144 ok). */
  void closeClient(uint32_t cid) { ws_.disconnect(cid); }

  std::string clientAddress(uint32_t cid) const { return ws_.getClientAddress(cid); }

  /** Revoga a sessão e fecha a conexão (usado pela checagem em lote de session_version). */
  void kickClient(uint32_t cid, SessionRevokeReason reason, const std::string& message) {
    revokeAndDisconnectClient(cid, reason, message);
  }

  std::vector<AuthenticatedSession> getAuthenticatedSessions() const {
    return sessionAuth_.snapshotAuthenticated();
  }

  /** Personagens no mundo com conexão (CCU do heartbeat). */
  uint32_t onlinePlayerCount() {
    std::lock_guard<std::mutex> lock(mu_);
    // Bots (etapa D) não contam como jogador online.
    return static_cast<uint32_t>(playerIdToClientId_.size() - virtualCidByPlayer_.size());
  }

  bool tryGetPlayerState(uint32_t playerId, PlayerStateNet& out) {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = players_.find(playerId);
    if (it == players_.end()) return false;
    out = it->second;
    return true;
  }

  bool hasPersonalShopOpen(uint32_t playerId) {
    std::lock_guard<std::mutex> lock(mu_);
    return personalShopOpenByPlayerId_.count(playerId) > 0;
  }

  /**
   * Troca de canal: tira o personagem do mundo SEM fechar a conexão (o 144 ainda vai por ela)
   * e congela o client (toda mensagem dele passa a ser descartada). Não sai do grupo nem
   * marca offline: o personagem só muda de canal. false = cid não é dono desse personagem.
   */
  bool detachPlayerForTransfer(uint32_t cid, uint32_t playerId, PlayerExitSnapshot& outExit) {
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto cidIt = clientIdToPlayerId_.find(cid);
      if (cidIt == clientIdToPlayerId_.end() || cidIt->second != playerId) return false;
      if (transferFrozenCids_.count(cid) > 0) return false;
      auto playerIt = players_.find(playerId);
      if (playerIt == players_.end()) return false;
      outExit = exitSnapshotOf(playerIt->second);
      transferFrozenCids_.insert(cid);
      aoiGrid_.removePlayer(cid);
      players_.erase(playerIt);
      positionGuards_.erase(playerId);
      teleportRejectStreak_.erase(playerId);
      moveBudget_.erase(playerId);
      personalShopOpenByPlayerId_.erase(playerId);
      chatMessageHistoryByPlayer_.erase(playerId);
      remoteBuffKeysByPlayer_.erase(playerId);
      spawnAnchors_.erase(playerId);
      eraseClientMapUnlocked(cid);
    }
    if (playerGoneHook_) {
      try {
        playerGoneHook_(playerId);
      } catch (const std::exception& e) {
        Umbra::Core::Logger::getInstance().error("Exception in playerGoneHook (troca de canal) player {}: {}",
                                                 playerId, e.what());
      }
    }
    ws_.broadcastBinary(encodePlayerDisconnected(playerId));
    return true;
  }


  /** Envia pacote binário a um client WS (snapshot NPC, etc.). */
  void sendBinaryToClient(uint32_t clientId, const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(mu_);
    ws_.sendBinary(clientId, data);
  }

  /** Resolve clientId WS a partir do playerId (0 se offline). */
  uint32_t getClientIdForPlayer(uint32_t playerId) {
    std::lock_guard<std::mutex> lock(mu_);
    return findClientIdForPlayerUnlocked(playerId);
  }

  void broadcastVitalsAndCombat(uint32_t targetPlayerId, const PlayerVitalsPayload& vitals,
                              uint32_t sourcePlayerId, int32_t delta, bool triggerDeath,
                              bool isCrit = false, bool isDouble = false) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      handleVitalsBroadcastUnlocked(targetPlayerId, vitals, sourcePlayerId, delta, triggerDeath, isCrit,
                                     isDouble, outbox);
    }
    flushOutbox(outbox);
  }

  /** Opcode 88 validado pelo CombatCoreEngine (vitals vindos do DB). Calcula o delta pelo
   *  último HP conhecido; o hint do cliente só vale quando não há HP anterior em memória. */
  void broadcastForeignVitals(uint32_t targetPlayerId, const PlayerVitalsPayload& vitals,
                              uint32_t sourcePlayerId) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      int32_t delta = 0;
      auto prevIt = lastKnownHealth_.find(targetPlayerId);
      if (prevIt != lastKnownHealth_.end()) {
        delta = vitals.currentHealth - prevIt->second;
      } else {
        delta = vitals.deltaAppliedHealth;
      }
      lastKnownHealth_[targetPlayerId] = vitals.currentHealth;
      const bool triggerDeath = (vitals.currentHealth <= 0);
      handleVitalsBroadcastUnlocked(targetPlayerId, vitals, sourcePlayerId, delta, triggerDeath,
                                    false, false, outbox);
    }
    flushOutbox(outbox);
  }

  /** Entrada na zone já morto no DB: respawna automaticamente (evita 0 HP / sem controle). */
  bool autoRespawnOnJoin(uint32_t playerId) {
    if (!respawnHandler_ || playerId == 0) return false;
    PlayerRespawnPayload respawnPayload;
    if (!respawnHandler_(playerId, zoneId_, std::string(), /*memorySaysDead*/ true, respawnPayload)) {
      return false;
    }
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      applyRespawnSuccessUnlocked(playerId, respawnPayload, outbox);
    }
    flushOutbox(outbox);
    Umbra::Core::Logger::getInstance().info(
        "Player {} auto-respawned on join at ({:.0f},{:.0f},{:.0f}) hp={}", playerId,
        respawnPayload.x, respawnPayload.y, respawnPayload.z, respawnPayload.currentHealth);
    return true;
  }

  /**
   * Arena (etapa B): o servidor renasce/restaura o jogador sem o RespawnRequest do cliente.
   * Dentro de instância, vai para a entrada da cópia (o spawn do time na arena). Vivo também serve:
   * teleporta, enche HP/MP e manda o 91 (PlayerRespawned) para ele e para quem o vê.
   * Só rede e memória: quem chama grava o banco e o cache do combate.
   */
  bool serverRespawnPlayer(uint32_t playerId, int32_t currentHealth, int32_t maxHealth, int32_t currentMana,
                           int32_t maxMana) {
    if (playerId == 0) return false;
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto it = players_.find(playerId);
      if (it == players_.end() || it->second.instanceId == 0) return false;
      PlayerRespawnPayload payload;
      payload.playerId = playerId;
      payload.currentHealth = std::max(1, currentHealth);
      payload.maxHealth = std::max(1, maxHealth);
      payload.currentMana = std::max(0, currentMana);
      payload.maxMana = std::max(1, maxMana);
      applyRespawnSuccessUnlocked(playerId, payload, outbox);
      respawnCooldownUntil_.erase(playerId);
    }
    flushOutbox(outbox);
    return true;
  }

  /** Fallback: marca morto e notifica (só se auto-respawn falhar). */
  void forcePlayerDeadState(uint32_t playerId, int32_t currentHealth, int32_t maxHealth,
                            int32_t currentMana, int32_t maxMana) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto it = players_.find(playerId);
      if (it != players_.end() && it->second.isDead) {
        return;
      }
      if (it == players_.end()) {
        PlayerStateNet stub;
        stub.playerId = playerId;
        stub.isDead = false;
        players_[playerId] = stub;
      }
      lastKnownHealth_[playerId] = currentHealth;

      PlayerVitalsPayload vitals;
      vitals.playerId = playerId;
      vitals.currentHealth = std::max(0, currentHealth);
      vitals.maxHealth = std::max(1, maxHealth);
      vitals.currentMana = std::max(0, currentMana);
      vitals.maxMana = std::max(1, maxMana);
      vitals.sourcePlayerId = playerId;
      vitals.reason = 0;
      handleVitalsBroadcastUnlocked(playerId, vitals, playerId, 0, /*triggerDeath*/ true, false, false,
                                    outbox);
    }
    flushOutbox(outbox);
  }

  void broadcastDotTick(uint32_t targetPlayerId, const DotTickPayload& dot) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto dotPkt = encodeDotTickNotify(dot);
      std::unordered_set<uint32_t> recipients;
      collectVitalsRecipientsUnlocked(targetPlayerId, recipients);
      for (uint32_t rid : recipients) {
        enqueueToPlayerUnlocked(rid, dotPkt, outbox);
      }
    }
    flushOutbox(outbox);
  }

  void broadcastExpGain(uint32_t playerId, const ExpGainNotifyPayload& payload) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto pkt = encodeExpGainNotify(payload);
      std::unordered_set<uint32_t> recipients;
      collectVitalsRecipientsUnlocked(playerId, recipients);
      for (uint32_t rid : recipients) {
        enqueueToPlayerUnlocked(rid, pkt, outbox);
      }
    }
    flushOutbox(outbox);
  }

  void broadcastLevelUp(uint32_t playerId, const LevelUpNotifyPayload& payload) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto pkt = encodeLevelUpNotify(payload);
      std::unordered_set<uint32_t> recipients;
      collectVitalsRecipientsUnlocked(playerId, recipients);
      for (uint32_t rid : recipients) {
        enqueueToPlayerUnlocked(rid, pkt, outbox);
      }
    }
    flushOutbox(outbox);
  }

  /** Broadcast binário para todos os clientes conectados (Combat V2, etc.). */
  void broadcastToAll(const std::vector<uint8_t>& data) {
    // Coleta clientIds sob mu_ (rápido); envio DEPOIS de liberar mu_ para não travar
    // as threads de movimento nem o combat worker durante send() bloqueante.
    std::vector<uint32_t> recipients;
    {
      std::lock_guard<std::mutex> lock(mu_);
      recipients.reserve(clientIdToPlayerId_.size());
      for (const auto& [cid, pid] : clientIdToPlayerId_) {
        (void)pid;
        recipients.push_back(cid);
      }
    }
    for (uint32_t cid : recipients) {
      ws_.sendBinary(cid, data);
    }
  }

  /**
   * Broadcast de combate/VFX para jogadores a até `radius` do âncora (playerId).
   * Inclui o próprio âncora. Se o âncora não estiver online/com posição, cai para broadcastToAll.
   * Não é GCD: só reduz fan-out (escala com N players); combos no mesmo raio continuam.
   */
  void broadcastNearPlayer(uint32_t anchorPlayerId, const std::vector<uint8_t>& data,
                           float radius = 8000.f) {
    if (anchorPlayerId == 0) {
      broadcastToAll(data);
      return;
    }
    std::vector<uint32_t> recipients;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto pit = players_.find(anchorPlayerId);
      if (pit == players_.end()) {
        for (const auto& [cid, pid] : clientIdToPlayerId_) {
          (void)pid;
          recipients.push_back(cid);
        }
      } else {
        const float ax = pit->second.x;
        const float ay = pit->second.y;
        const float r2 = radius * radius;
        for (const auto& [cid, pid] : clientIdToPlayerId_) {
          auto oit = players_.find(pid);
          if (oit == players_.end()) continue;
          const float dx = oit->second.x - ax;
          const float dy = oit->second.y - ay;
          if (dx * dx + dy * dy <= r2) {
            recipients.push_back(cid);
          }
        }
      }
    }
    for (uint32_t cid : recipients) {
      ws_.sendBinary(cid, data);
    }
  }

  /**
   * Broadcast para clientes cujo player está a até `radius` de (x,y) no mundo (NPC/eventos).
   * `layer` (etapa 4): só jogadores da mesma camada; sem ninguém perto cai para a camada inteira.
   */
  void broadcastNearWorldXY(float x, float y, const std::vector<uint8_t>& data,
                            float radius = 8000.f, uint32_t layer = 0) {
    std::vector<uint32_t> recipients;
    {
      std::lock_guard<std::mutex> lock(mu_);
      const float r2 = radius * radius;
      for (const auto& [cid, pid] : clientIdToPlayerId_) {
        auto oit = players_.find(pid);
        if (oit == players_.end()) continue;
        if (oit->second.instanceId != layer) continue;
        const float dx = oit->second.x - x;
        const float dy = oit->second.y - y;
        if (dx * dx + dy * dy <= r2) {
          recipients.push_back(cid);
        }
      }
    }
    if (recipients.empty()) {
      broadcastToLayer(layer, data);
      return;
    }
    for (uint32_t cid : recipients) {
      ws_.sendBinary(cid, data);
    }
  }

  /**
   * Etapa 4: broadcast para todos os clientes da camada (0 = mundo aberto, inclui quem ainda
   * não mandou posição). Mesmo padrão do broadcastToAll: coleta sob mu_, envia fora.
   */
  void broadcastToLayer(uint32_t layer, const std::vector<uint8_t>& data) {
    std::vector<uint32_t> recipients;
    {
      std::lock_guard<std::mutex> lock(mu_);
      recipients.reserve(clientIdToPlayerId_.size());
      for (const auto& [cid, pid] : clientIdToPlayerId_) {
        if (layerOfPlayerUnlocked(pid) == layer) recipients.push_back(cid);
      }
    }
    for (uint32_t cid : recipients) {
      ws_.sendBinary(cid, data);
    }
  }

  /** Nome do personagem (vazio se offline/sem PlayerInfo). Sala da instância (137). */
  std::string getPlayerName(uint32_t playerId) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = players_.find(playerId);
    return it == players_.end() ? std::string() : it->second.characterName;
  }

  /** Camada do player (0 se offline ou mundo aberto). */
  uint32_t getPlayerLayer(uint32_t playerId) const {
    std::lock_guard<std::mutex> lock(mu_);
    return layerOfPlayerUnlocked(playerId);
  }

  /** Camada do player do client WS (0 se ainda sem player). */
  uint32_t getLayerForClient(uint32_t clientId) const {
    std::lock_guard<std::mutex> lock(mu_);
    return layerOfPlayerUnlocked(playerIdForClientUnlocked(clientId));
  }

  /** Jogadores (playerId) de uma camada. */
  std::vector<uint32_t> getPlayersInLayer(uint32_t layer) const {
    std::vector<uint32_t> out;
    std::lock_guard<std::mutex> lock(mu_);
    for (const auto& [pid, st] : players_) {
      if (st.instanceId == layer && playerIdToClientId_.count(pid) > 0) out.push_back(pid);
    }
    return out;
  }

  // ---- Arena, etapa D: bot como player virtual (sem conexão) ----

  /** cid virtual: faixa alta que o WebSocketServer nunca usa (os reais começam em 1). */
  static constexpr uint32_t kVirtualClientBase = 0xF0000000u;
  static bool isVirtualClientId(uint32_t cid) { return cid >= kVirtualClientBase; }

  /** Dados públicos do bot para o 4 (nome/título/classe/aparência) e o 117 (visual do kit). */
  struct VirtualPlayerSpec {
    uint32_t playerId = 0;
    std::string name;
    std::string title;  // "[BOT]" com show_bot_tag
    uint32_t classId = 0;
    uint32_t hair = 0;
    uint32_t head = 0;
    uint32_t hairColor = 0;
    uint32_t skinTone = 0;
    std::vector<EquippedVisualWireEntry> equippedVisual;
    float x = 0.f, y = 0.f, z = 0.f, yaw = 0.f;
  };

  /**
   * Põe o bot no mundo aberto (camada 0) como um player com cid virtual: entra no AOI, nos
   * mapas cid↔player (isPlayerConnected, movePlayerToLayer e sendToPlayer funcionam) e quem
   * está na camada recebe o 4, o 117 e a posição. Envio para o cid virtual é descartado.
   * Não passa por sessão, presença nem autosave. false se o playerId já está na zone.
   */
  bool addVirtualPlayer(const VirtualPlayerSpec& spec) {
    if (spec.playerId == 0) return false;
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      if (players_.count(spec.playerId) > 0 || playerIdToClientId_.count(spec.playerId) > 0) return false;
      uint32_t vcid = nextVirtualCid_++;
      if (vcid < kVirtualClientBase) vcid = nextVirtualCid_ = kVirtualClientBase + 1;
      PlayerStateNet st{};
      st.playerId = spec.playerId;
      st.x = spec.x;
      st.y = spec.y;
      st.z = spec.z;
      st.yaw = spec.yaw;
      st.tsMs = static_cast<uint32_t>(Umbra::Core::steadyNowMs());
      st.characterName = spec.name;
      st.characterTitle = spec.title;
      st.classId = spec.classId;
      st.hair = spec.hair;
      st.head = spec.head;
      st.hairColor = spec.hairColor;
      st.skinTone = spec.skinTone;
      st.equippedVisual = spec.equippedVisual;
      players_[spec.playerId] = st;
      setClientPlayerMapUnlocked(vcid, spec.playerId);
      virtualCidByPlayer_[spec.playerId] = vcid;
      aoiGrid_.addPlayer(vcid, spec.x, spec.y);

      const auto info = encodePlayerInfoUpdate(st.playerId, st.characterName, st.characterTitle, st.guildName,
                                               st.classId, st.hair, st.head, st.hairColor, st.skinTone);
      const auto visual = encodePlayerEquipmentVisualUpdate(st.playerId, st.equippedVisual);
      MovementFrame f{MovementMsgType::StateUpdate, st.playerId, st.x, st.y, st.z, st.yaw, st.tsMs};
      const auto state = encodeWithAnimation(f, 0.f, 0.f, false);
      for (const auto& [ocid, opid] : clientIdToPlayerId_) {
        if (isVirtualClientId(ocid) || layerOfPlayerUnlocked(opid) != 0) continue;
        outbox.emplace_back(ocid, info);
        if (!st.equippedVisual.empty()) outbox.emplace_back(ocid, visual);
        outbox.emplace_back(ocid, state);
      }
    }
    flushOutbox(outbox);
    Umbra::Core::Logger::getInstance().info("[Bots] bot {} ({}) entrou na zone ({:.0f},{:.0f},{:.0f})",
                                            spec.playerId, spec.name, spec.x, spec.y, spec.z);
    return true;
  }

  /**
   * Movimento do bot (etapa D2): mesma regra do MoveUpdate (morto ou sob CC não anda), sem a
   * validação anti-speedhack do cliente, porque quem decide a posição é o próprio servidor.
   */
  bool moveVirtualPlayer(uint32_t playerId, float x, float y, float z, float yaw, float speed) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || !std::isfinite(yaw)) return false;
    std::vector<uint32_t> recipients;
    std::vector<uint8_t> bytes;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto vit = virtualCidByPlayer_.find(playerId);
      auto it = players_.find(playerId);
      if (vit == virtualCidByPlayer_.end() || it == players_.end() || it->second.isDead) return false;
      PlayerStateNet& st = it->second;
      st.x = x;
      st.y = y;
      st.z = z;
      st.yaw = yaw;
      st.speed = std::isfinite(speed) ? speed : 0.f;
      st.velocityZ = 0.f;
      st.isInAir = false;
      st.tsMs = static_cast<uint32_t>(Umbra::Core::steadyNowMs());
      aoiGrid_.updatePlayer(vit->second, x, y);
      MovementFrame f{MovementMsgType::StateUpdate, playerId, x, y, z, yaw, st.tsMs};
      bytes = encodeWithAnimation(f, st.speed, 0.f, false);
      for (uint32_t rcid : nearbyClientsSameLayerUnlocked(vit->second)) {
        if (!isVirtualClientId(rcid)) recipients.push_back(rcid);
      }
    }
    for (uint32_t rcid : recipients) ws_.sendBinary(rcid, bytes);
    return true;
  }

  /** Tira o bot da zone: quem está na camada dele perde o ator (PlayerDisconnected). */
  bool removeVirtualPlayer(uint32_t playerId) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto vit = virtualCidByPlayer_.find(playerId);
      if (vit == virtualCidByPlayer_.end()) return false;
      const uint32_t vcid = vit->second;
      const uint32_t layer = layerOfPlayerUnlocked(playerId);
      virtualCidByPlayer_.erase(vit);
      aoiGrid_.removePlayer(vcid);
      removePlayerStateUnlocked(playerId);
      eraseClientMapUnlocked(vcid);
      const auto gone = encodePlayerDisconnected(playerId);
      for (const auto& [ocid, opid] : clientIdToPlayerId_) {
        if (isVirtualClientId(ocid) || layerOfPlayerUnlocked(opid) != layer) continue;
        outbox.emplace_back(ocid, gone);
      }
    }
    flushOutbox(outbox);
    Umbra::Core::Logger::getInstance().info("[Bots] bot {} saiu da zone", playerId);
    return true;
  }

  /**
   * Modo relaxado/combate do bot (119). O bot não tem cliente para avisar que sacou a arma, então a
   * zone manda por ele a quem está na mesma camada. autoFlag = true: o cliente aplica sem a animação.
   * Sem mudança não envia nada (pode ser chamada a cada tick).
   */
  bool setVirtualPlayerStance(uint32_t playerId, bool combat, bool autoFlag) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto it = players_.find(playerId);
      if (virtualCidByPlayer_.count(playerId) == 0 || it == players_.end()) return false;
      PlayerStateNet& st = it->second;
      const uint8_t stance = combat ? 1 : 0;
      if (st.combatStance == stance) return false;
      st.combatStance = stance;
      CombatStancePayload cs;
      cs.playerId = playerId;
      cs.stance = stance;
      cs.flags = autoFlag ? kCombatStanceFlagAuto : 0;
      const auto msg = encodeCombatStanceState(cs);
      for (const auto& [ocid, opid] : clientIdToPlayerId_) {
        if (isVirtualClientId(ocid) || layerOfPlayerUnlocked(opid) != st.instanceId) continue;
        outbox.emplace_back(ocid, msg);
      }
    }
    flushOutbox(outbox);
    return true;
  }

  bool isVirtualPlayer(uint32_t playerId) const {
    std::lock_guard<std::mutex> lock(mu_);
    return virtualCidByPlayer_.count(playerId) > 0;
  }

  /**
   * Etapa 4: muda o player de camada e teleporta.
   * - quem fica na camada antiga perde o ator dele (PlayerDisconnected) e ele perde os de lá;
   * - ele recebe o snapshot de jogadores da camada nova e os de lá recebem o dele;
   * - NPCs: quem chama manda o despawn/snapshot (CombatCoreEngine::sendNpcLayerSwitch).
   * entry/exit só valem com newLayer > 0 (respawn e autosave dentro da instância).
   */
  bool movePlayerToLayer(uint32_t playerId, uint32_t newLayer, float x, float y, float z, float yaw,
                         float entryX = 0.f, float entryY = 0.f, float entryZ = 0.f, float entryYaw = 0.f,
                         float exitX = 0.f, float exitY = 0.f, float exitZ = 0.f) {
    Outbox outbox;
    std::vector<uint8_t> moverState;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto it = players_.find(playerId);
      const uint32_t cid = findClientIdForPlayerUnlocked(playerId);
      if (it == players_.end() || cid == 0) return false;
      PlayerStateNet& st = it->second;
      const uint32_t oldLayer = st.instanceId;

      if (oldLayer != newLayer) {
        const auto goneMsg = encodePlayerDisconnected(playerId);
        for (const auto& [ocid, opid] : clientIdToPlayerId_) {
          if (opid == playerId) continue;
          if (layerOfPlayerUnlocked(opid) != oldLayer) continue;
          outbox.emplace_back(ocid, goneMsg);
          outbox.emplace_back(cid, encodePlayerDisconnected(opid));
        }
      }

      st.instanceId = newLayer;
      st.x = x;
      st.y = y;
      st.z = z;
      st.yaw = yaw;
      if (newLayer != 0) {
        st.instEntryX = entryX;
        st.instEntryY = entryY;
        st.instEntryZ = entryZ;
        st.instEntryYaw = entryYaw;
        st.instExitX = exitX;
        st.instExitY = exitY;
        st.instExitZ = exitZ;
      }
      // Entrando em instância: o cliente só chega à entrada quando o level aparece (pode levar vários
      // segundos). Trava longa: moves de antes disso são ignorados em vez de aceitos/recusados.
      armPositionGuardUnlocked(playerId, x, y, z, 0.f, newLayer != 0 ? kInstanceEntryGuardMs : kPositionGuardMs);
      teleportRejectStreak_.erase(playerId);
      aoiGrid_.updatePlayer(cid, x, y);
      sendToPlayerUnlocked(playerId, encodePlayerPositionCorrection(playerId, x, y, z, yaw, 0));

      if (oldLayer != newLayer) {
        size_t infoCount = 0;
        size_t stateCount = 0;
        collectInitialSnapshotUnlocked(cid, outbox, infoCount, stateCount);
        // Quem já está na camada nova passa a ver o player que chegou.
        for (const auto& [ocid, opid] : clientIdToPlayerId_) {
          if (opid == playerId || layerOfPlayerUnlocked(opid) != newLayer) continue;
          outbox.emplace_back(ocid, encodePlayerInfoUpdate(st.playerId, st.characterName, st.characterTitle,
                                                           st.guildName, st.classId, st.hair, st.head,
                                                           st.hairColor, st.skinTone));
          if (!st.equippedVisual.empty()) {
            outbox.emplace_back(ocid, encodePlayerEquipmentVisualUpdate(st.playerId, st.equippedVisual));
          }
          // O PlayerDisconnected da troca de camada apaga a postura no cliente: reenvia a arma na mão (119).
          if (st.combatStance != 0) {
            CombatStancePayload cs;
            cs.playerId = st.playerId;
            cs.stance = st.combatStance;
            cs.flags = kCombatStanceFlagAuto;
            outbox.emplace_back(ocid, encodeCombatStanceState(cs));
          }
          for (const auto& comp : st.companions) {
            outbox.emplace_back(ocid, encodeCompanionState(comp));
          }
        }
      }
      MovementFrame f{MovementMsgType::StateUpdate, playerId, x, y, z, yaw, st.tsMs};
      moverState = encodeWithAnimation(f, 0.f, 0.f, false);
      for (const auto& [ocid, opid] : clientIdToPlayerId_) {
        if (opid != playerId && layerOfPlayerUnlocked(opid) == newLayer) outbox.emplace_back(ocid, moverState);
      }
    }
    flushOutbox(outbox);
    return true;
  }

  /** Envia mensagem binária a um jogador online (ex.: opcode 105 SkillCastRejected). */
  void sendToPlayer(uint32_t playerId, const std::vector<uint8_t>& message) {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      enqueueToPlayerUnlocked(playerId, message, outbox);
    }
    flushOutbox(outbox);
  }

  bool start() {
    startCleanupWorker();
    ws_.setConnectionCallback([this](uint32_t cid, bool connected){
      if (connected) {
        Umbra::Core::Logger::getInstance().info("WS client {} connected", cid);
        if (sessionAuthEnabled_) {
          sessionAuth_.onClientConnected(cid);
        } else {
          sendPostAuthSnapshots(cid);
        }
      } else {
        Umbra::Core::Logger::getInstance().info("WS client {} disconnected", cid);
        // Remover player associado a este client quando desconectar.
        // Sob o mu_ fazemos SOMENTE as mutacoes de mapa (rapido); o trabalho pesado
        // (DB de party/sessions + broadcasts) roda DEPOIS de liberar o mu_ para nao
        // travar as threads dos outros clientes por segundos (efeito cascata de queda).
        // Fase 2 (DB + broadcasts) vai para a thread de limpeza: o kick de login duplicado
        // é disparado no tick e travava o loop ~250ms esperando o DELETE no MySQL.
        DisconnectCleanup cleanup;
        {
          std::lock_guard<std::mutex> lock(mu_);
          cleanup = handleClientDisconnect(cid);
        }
        enqueueDisconnectCleanup(cid, cleanup);
      }
    });

    ws_.setBinaryCallback([this](uint32_t cid, const std::vector<uint8_t>& data) {
      // CRÍTICO: não processar aqui — este callback roda no thread de recv.
      // MySQL/auth/PlayerInfo no recv trava o TCP e derruba o cliente (Proxmox).
      enqueueInboundBinary(cid, data);
    });

    return ws_.start();
  }

  void enqueueInboundBinary(uint32_t cid, const std::vector<uint8_t>& data) {
    if (data.empty()) return;
    if (static_cast<MovementMsgType>(data[0]) == MovementMsgType::MoveUpdate) {
      std::lock_guard<std::mutex> lock(inboundMu_);
      pendingMoveByCid_[cid] = data;  // coalesce: só a posição mais recente
      return;
    }
    std::lock_guard<std::mutex> lock(inboundMu_);
    inboundQueue_.push_back(InboundMsg{cid, data});
    constexpr size_t kMaxInbound = 4096;
    if (inboundQueue_.size() > kMaxInbound) {
      inboundQueue_.pop_front();
      // Anomalia real (tick não drena a tempo): alerta com limite de frequência.
      static Umbra::Core::LogThrottle dropThrottle(5000);
      if (dropThrottle.allow()) {
        Umbra::Core::Logger::getInstance().warn(
            "Zone inbound queue full ({}), dropping oldest message (+{} suppressed)",
            kMaxInbound, dropThrottle.takeSuppressed());
      }
    }
  }

  void drainInboundQueue() {
    std::deque<InboundMsg> local;
    std::unordered_map<uint32_t, std::vector<uint8_t>> moves;
    {
      std::lock_guard<std::mutex> lock(inboundMu_);
      local.swap(inboundQueue_);
      moves.swap(pendingMoveByCid_);
    }
    for (auto& msg : local) {
      handleInboundBinary(msg.cid, msg.data);
    }
    for (auto& [cid, data] : moves) {
      handleInboundBinary(cid, data);
    }
  }

  void handleInboundBinary(uint32_t cid, const std::vector<uint8_t>& data) {
      // Verificar tipo de mensagem primeiro
      if (data.empty()) return;
      MovementMsgType msgType = static_cast<MovementMsgType>(data[0]);

      if (sessionAuthEnabled_ && msgType == MovementMsgType::SessionAuthNotify) {
        // Rodada 13 (T1): o 109 vale uma vez por conexão (estado Pending). Antes dava para reenviar
        // numa conexão já autenticada: 3 consultas MySQL no tick por pacote (300/s = zone travada)
        // e troca da conta da conexão no meio da sessão (o personagem vinculado ficava).
        if (sessionAuth_.getAuthState(cid) != ClientAuthState::Pending) return;
        std::string token;
        std::string transferTicket;  // trailing da Fase 1 (vazio = login normal)
        if (!decodeSessionAuthNotify(data, token, transferTicket)) {
          revokeAndDisconnectClient(cid, SessionRevokeReason::InvalidToken, "Payload de auth invalido.");
          return;
        }
        uint32_t kickCid = 0;
        std::string kickMsg;
        if (!sessionAuth_.handleSessionAuth(cid, token, kickCid, kickMsg)) {
          revokeAndDisconnectClient(cid, SessionRevokeReason::InvalidToken, "Autenticacao falhou.");
          return;
        }
        if (kickCid > 0) {
          revokeAndDisconnectClient(kickCid, SessionRevokeReason::DuplicateLogin, kickMsg);
        }
        if (!transferTicket.empty() && presenceHooks_.consumeTicket) {
          // Troca de canal: o ticket já reivindica a presença (transação com o consumo).
          // Inválido/vencido/reusado = segue como login normal (a trava de presença decide).
          const uint32_t ticketPid = presenceHooks_.consumeTicket(
              cid, sessionAuth_.getAccountIdForClient(cid), sessionAuth_.getSessionVersionForClient(cid),
              transferTicket, ws_.getClientAddress(cid));
          if (ticketPid != 0) {
            std::lock_guard<std::mutex> lock(mu_);
            ticketPlayerByCid_[cid] = ticketPid;
          }
        }
        sendPostAuthSnapshots(cid);
        return;
      }
      if (msgType == MovementMsgType::WsKeepalive) {
        return;  // server->client only; ignore if echoed
      }
      if (sessionAuthEnabled_ && !sessionAuth_.isAuthenticated(cid)) {
        // Nao kickar: o cliente UE pode enviar PlayerInfoUpdate/MoveUpdate enquanto o 109
        // ainda esta em voo (latencia MySQL remoto). O timeout de auth (10s) ainda desconecta.
        Umbra::Core::Logger::getInstance().warn(
            "WS client {} msg tipo {} ignorada (aguardando SessionAuthNotify)",
            cid, static_cast<int>(msgType));
        return;
      }
      {
        // Troca de canal em andamento: o personagem já saiu do mundo; nada do client vale mais.
        std::lock_guard<std::mutex> lock(mu_);
        if (transferFrozenCids_.count(cid) > 0) return;
      }

      // ---- Saída com contagem (145): só enfileira no ChannelTransferService ----
      if (msgType == MovementMsgType::LeaveCheckRequest) {
        const uint32_t pid = verifiedPlayerForClient(cid);
        uint8_t phase = 0;
        if (pid == 0 || !decodeLeaveCheckRequest(data, phase)) return;
        {
          const int64_t nowMs = Umbra::Core::steadyNowMs();
          std::lock_guard<std::mutex> lock(mu_);
          auto& last = lastLeaveCheckReqMs_[cid];
          if (last != 0 && nowMs - last < kLeaveCheckMinIntervalMs) return;
          last = nowMs;
        }
        if (presenceHooks_.leaveCheck) {
          presenceHooks_.leaveCheck(pid, cid, phase);
        } else {
          // Sem canais (sem banco ou zone.channels_enabled=false): não há marca de combate para conferir.
          sendBinaryToClient(cid, encodeLeaveCheckResult(phase, ChannelSwitchStatus::Ok, phase == 0 ? 10 : 0));
        }
        return;
      }

      // ---- Arena, etapa C (151): só enfileira no ArenaQueueService ----
      if (msgType == MovementMsgType::ArenaQueueRequest) {
        const uint32_t pid = verifiedPlayerForClient(cid);
        ArenaQueueRequestPayload req;
        if (pid == 0 || !decodeArenaQueueRequest(data, req)) return;
        {
          const int64_t nowMs = Umbra::Core::steadyNowMs();
          std::lock_guard<std::mutex> lock(mu_);
          auto& last = lastArenaQueueReqMs_[cid];
          if (last != 0 && nowMs - last < kArenaQueueMinIntervalMs) return;
          last = nowMs;
        }
        if (arenaQueueHook_) arenaQueueHook_(pid, req);
        return;
      }

      // ---- Canais (141 / 143): só enfileiram no ChannelTransferService ----
      if (msgType == MovementMsgType::ChannelListRequest || msgType == MovementMsgType::ChannelSwitchRequest) {
        const uint32_t pid = verifiedPlayerForClient(cid);
        if (pid == 0) return;
        {
          // Limite no servidor (o do cliente não vale contra client modificado): cada pedido custa
          // queries no worker de canais. Excedente é descartado em silêncio.
          const int64_t nowMs = Umbra::Core::steadyNowMs();
          const bool isList = msgType == MovementMsgType::ChannelListRequest;
          std::lock_guard<std::mutex> lock(mu_);
          auto& last = isList ? lastChannelListReqMs_[cid] : lastChannelSwitchReqMs_[cid];
          if (last != 0 && nowMs - last < (isList ? kChannelListMinIntervalMs : kChannelSwitchMinIntervalMs)) return;
          last = nowMs;
        }
        if (msgType == MovementMsgType::ChannelListRequest) {
          if (presenceHooks_.channelList) presenceHooks_.channelList(pid, cid);
          return;
        }
        uint32_t target = 0;
        uint8_t reason = 0;
        if (!decodeChannelSwitchRequest(data, target, reason)) return;
        if (presenceHooks_.channelSwitch) {
          presenceHooks_.channelSwitch(pid, cid, sessionAuth_.getAccountIdForClient(cid),
                                       sessionAuth_.getSessionVersionForClient(cid), target, reason);
        } else {
          sendBinaryToClient(cid, encodeChannelSwitchResult(ChannelSwitchStatus::TargetOffline, 0, "", ""));
        }
        return;
      }
            // ========== PROCESSAR MENSAGENS SOCIAIS ==========
      
      // Party Invite
      if (msgType == MovementMsgType::PartyInvite) {
        uint32_t fromId, toId, partyId;
        if (decodePartyInvite(data, fromId, toId, partyId)) {
          std::lock_guard<std::mutex> lock(mu_);
          // Rodada 13 (S1): cada convite abre um popup no alvo; sem limite eram 300/s.
          if (!allowRateUnlocked(lastSocialReqMs_, cid, kSocialReqMinIntervalMs)) return;
          Umbra::Core::Logger::getInstance().info("Received PartyInvite from client {} (player {}): to={}, party={}",
                                                  cid, fromId, toId, partyId);
          std::string fromName;
          const uint32_t senderId = socialSenderUnlocked(cid, fromId, fromName);
          if (senderId == 0) return;
          sendToPlayerUnlocked(toId, encodePartyInviteReceived(senderId, toId, partyId, fromName));
        }
        return;
      }
      
      // Trade Request
      if (msgType == MovementMsgType::TradeRequest) {
        uint32_t fromId, toId;
        if (decodeTradeRequest(data, fromId, toId)) {
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastSocialReqMs_, cid, kSocialReqMinIntervalMs)) return;  // rodada 13 (S1)
          Umbra::Core::Logger::getInstance().info("Received TradeRequest from client {} (player {}): to={}",
                                                  cid, fromId, toId);
          std::string fromName;
          const uint32_t senderId = socialSenderUnlocked(cid, fromId, fromName);
          if (senderId == 0) return;
          sendToPlayerUnlocked(toId, encodeTradeRequestReceived(senderId, toId, fromName));
        }
        return;
      }
      
      // Trade Started Notify (cliente aceitou via HTTP, notifica para ambos verem WBP_Trade)
      if (msgType == MovementMsgType::TradeStartedNotify) {
        uint32_t tradeSessionId, player1Id, player2Id;
        if (decodeTradeStartedNotify(data, tradeSessionId, player1Id, player2Id)) {
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastSocialReqMs_, cid, kSocialReqMinIntervalMs)) return;  // rodada 13 (S1)
          Umbra::Core::Logger::getInstance().info("Received TradeStartedNotify from client {}: session={}, p1={}, p2={}",
                                                  cid, tradeSessionId, player1Id, player2Id);
          // Rodada 6 (Z2): só um dos dois da troca avisa (antes abria a janela de troca em quaisquer dois).
          const uint32_t senderPlayerId = playerIdForClientUnlocked(cid);
          if (sessionAuthEnabled_ && (senderPlayerId == 0 || (senderPlayerId != player1Id && senderPlayerId != player2Id))) {
            return;
          }
          auto msg = encodeTradeStarted(tradeSessionId, player1Id, player2Id);
          sendToPlayerUnlocked(player1Id, msg);
          sendToPlayerUnlocked(player2Id, msg);
        }
        return;
      }

      // Loja pessoal: cliente abriu loja via HTTP
      if (msgType == MovementMsgType::PersonalShopOpenNotify) {
        uint32_t sellerId, shopId;
        std::string shopName;
        if (decodePersonalShopOpenPayload(data, sellerId, shopId, shopName)) {
          std::lock_guard<std::mutex> lock(mu_);
          uint32_t mappedPid = 0;
          auto cidIt = clientIdToPlayerId_.find(cid);
          if (cidIt != clientIdToPlayerId_.end()) mappedPid = cidIt->second;
          if (mappedPid != 0 && mappedPid != sellerId) {
            Umbra::Core::Logger::getInstance().warn("PersonalShopOpenNotify: client {} player {} != payload seller {}",
                                                    cid, mappedPid, sellerId);
            return;
          }
          if (mappedPid == 0) {
            // Antes vinculava o client a qualquer sellerId (sem checar o dono). Com auth, só
            // abre loja quem já entrou no mundo pelo PlayerInfoUpdate (dono + presença).
            if (sessionAuthEnabled_) {
              Umbra::Core::Logger::getInstance().warn(
                  "PersonalShopOpenNotify: client {} sem personagem vinculado (seller {})", cid, sellerId);
              return;
            }
            setClientPlayerMapUnlocked(cid, sellerId);
          }
          if (!allowClientBroadcastUnlocked(cid)) return;  // rodada 6 (Z3): broadcast para todos
          // Rodada 14 (P1): o nome vinha sem limite (até 64 KB) e ia para a zone inteira, além de
          // ficar guardado e ser reenviado a cada um que entra: 4/s enchiam a fila de saída (1 MB)
          // dos outros e derrubavam as conexões deles. O PHP corta em 64 caracteres (≤ 256 bytes).
          shopName = trimMessage(sanitizeChatText(shopName));
          if (shopName.empty() || shopName.size() > kShopNameMaxBytes || !isLikelyValidUtf8(shopName)) return;
          personalShopOpenByPlayerId_[sellerId] = std::make_pair(shopId, shopName);
          auto opened = encodePersonalShopOpened(sellerId, shopId, shopName);
          ws_.broadcastBinary(opened);
          Umbra::Core::Logger::getInstance().info("PersonalShopOpened broadcast: seller={}, shop={}, name_len={}",
                                                  sellerId, shopId, shopName.size());
        }
        return;
      }

      if (msgType == MovementMsgType::PersonalShopCloseNotify) {
        uint32_t sellerId, shopId;
        if (decodePersonalShopClosePayload(data, sellerId, shopId)) {
          std::lock_guard<std::mutex> lock(mu_);
          uint32_t mappedPid = 0;
          auto cidIt = clientIdToPlayerId_.find(cid);
          if (cidIt != clientIdToPlayerId_.end()) mappedPid = cidIt->second;
          if (mappedPid != 0 && mappedPid != sellerId) {
            Umbra::Core::Logger::getInstance().warn("PersonalShopCloseNotify: client {} player {} != payload seller {}",
                                                    cid, mappedPid, sellerId);
            return;
          }
          // Rodada 6 (Z2): sem personagem vinculado fechava a loja de qualquer sellerId.
          if (mappedPid == 0 && sessionAuthEnabled_) return;
          if (!allowClientBroadcastUnlocked(cid)) return;  // rodada 6 (Z3): broadcast para todos
          personalShopOpenByPlayerId_.erase(sellerId);
          auto closed = encodePersonalShopClosed(sellerId, shopId);
          ws_.broadcastBinary(closed);
          Umbra::Core::Logger::getInstance().info("PersonalShopClosed broadcast: seller={}, shop={}", sellerId, shopId);
        }
        return;
      }

      if (msgType == MovementMsgType::PersonalShopListingSoldNotify) {
        uint32_t buyerId, sellerId, shopId, listingId;
        if (decodePersonalShopListingSoldNotify(data, buyerId, sellerId, shopId, listingId)) {
          std::lock_guard<std::mutex> lock(mu_);
          uint32_t mappedPid = 0;
          auto cidIt = clientIdToPlayerId_.find(cid);
          if (cidIt != clientIdToPlayerId_.end()) mappedPid = cidIt->second;
          if (mappedPid == 0 || mappedPid != buyerId) {
            Umbra::Core::Logger::getInstance().warn(
                "PersonalShopListingSoldNotify: client {} mapped player {} != buyer {}",
                cid, mappedPid, buyerId);
            return;
          }
          // Rodada 12 (Q2): vira broadcast (todo cliente com a loja aberta recarrega pelo PHP).
          if (!allowClientBroadcastUnlocked(cid)) return;
          auto changed = encodePersonalShopListingsChanged(sellerId, shopId, listingId);
          ws_.broadcastBinary(changed);
          Umbra::Core::Logger::getInstance().info(
              "PersonalShopListingsChanged broadcast: seller={}, shop={}, listing={}", sellerId, shopId, listingId);
        }
        return;
      }
      
      // Party Accept Notify (cliente aceitou grupo via HTTP, broadcast para todos refrescarem)
      if (msgType == MovementMsgType::PartyAcceptNotify) {
        uint32_t partyId;
        if (decodePartyAcceptNotify(data, partyId)) {
          uint32_t senderPlayerId = 0;
          {
            std::lock_guard<std::mutex> lock(mu_);
            senderPlayerId = playerIdForClientUnlocked(cid);
            // Rodada 12 (Q2): sem vínculo virava broadcast. Rodada 33 (Z1): 1 por segundo.
            if (senderPlayerId == 0 || !allowRateUnlocked(lastPartyNoticeMs_, cid, kPartyNoticeMinIntervalMs)) return;
          }
          // Rodada 33 (Z1): quem acabou de entrar ainda não está no cache e o aviso caía no
          // broadcast (cada cliente sem grupo recarregava pelo PHP: amplificação). Agora lê os
          // membros do banco fora do lock e nunca faz broadcast.
          const std::vector<uint32_t> members = partyMembersForNotice(senderPlayerId);
          std::lock_guard<std::mutex> lock(mu_);
          Umbra::Core::Logger::getInstance().info("Received PartyAcceptNotify from client {}: partyId={}", cid, partyId);
          auto msg = encodePartyMemberJoined(partyId);
          sendPartyNoticeUnlocked(members, senderPlayerId, msg, false);
        }
        return;
      }

      // Buff applied (poção) — rebroadcast para party + jogadores próximos (AOI)
      if (msgType == MovementMsgType::BuffAppliedNotify) {
        RemoteBuffPayload payload;
        if (decodeBuffAppliedNotify(data, payload)) {
          // Rodada 6 (Z2): só o personagem vinculado (antes: playerId do pacote, e leitura sem mu_).
          const uint32_t senderPlayerId = verifiedPlayerForClient(cid);
          if (senderPlayerId == 0) return;
          payload.playerId = senderPlayerId;
          // Rodada 13 (S3): o iconPath ia para LoadObject nos clientes da party e por perto (com o
          // caminho de um mapa, o pacote inteiro carregava neles) e o nome era texto livre. O cliente
          // legítimo manda os dois vazios (o ícone vem do item_template_id). Chave só [A-Za-z0-9_.:-].
          payload.iconPath.clear();
          payload.itemName.clear();
          if (!isSafeBuffKey(payload.buffKey)) return;
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastBuffNotifyMs_, cid, kBuffNotifyMinIntervalMs)) return;
          {
            // Chaves distintas ativas por jogador (cada uma vira uma entrada na UI de quem recebe).
            auto& keys = remoteBuffKeysByPlayer_[senderPlayerId];
            const int64_t nowMs = Umbra::Core::steadyNowMs();
            for (auto it = keys.begin(); it != keys.end();) {
              it = (it->second <= nowMs) ? keys.erase(it) : std::next(it);
            }
            if (payload.action == 1) {
              keys.erase(payload.buffKey);
            } else {
              const int64_t lifeMs = std::clamp<int64_t>(static_cast<int64_t>(payload.durationMs), 1000, 3600000);
              if (keys.find(payload.buffKey) == keys.end() && keys.size() >= kMaxRemoteBuffKeys) return;
              keys[payload.buffKey] = nowMs + lifeMs;
            }
          }
          auto outMsg = encodeRemoteBuffUpdate(MovementMsgType::RemoteBuffUpdate, payload);

          std::unordered_set<uint32_t> targetPlayerIds;
          if (resolvePartyMembers_) {
            for (uint32_t memberId : resolvePartyMembers_(senderPlayerId)) {
              if (memberId != senderPlayerId) {
                targetPlayerIds.insert(memberId);
              }
            }
          }

          float sx = 0.0f, sy = 0.0f;
          auto playerIt = players_.find(senderPlayerId);
          if (playerIt != players_.end()) {
            sx = playerIt->second.x;
            sy = playerIt->second.y;
          }
          auto nearbyClientIds = nearbyClientsSameLayerUnlocked(cid);
          for (uint32_t nearbyCid : nearbyClientIds) {
            auto pidIt = clientIdToPlayerId_.find(nearbyCid);
            if (pidIt != clientIdToPlayerId_.end() && pidIt->second != senderPlayerId) {
              targetPlayerIds.insert(pidIt->second);
            }
          }

          for (uint32_t targetId : targetPlayerIds) {
            sendToPlayerUnlocked(targetId, outMsg);
          }
          Umbra::Core::Logger::getInstance().debug(
              "RemoteBuffUpdate from player {} -> {} recipients (party+AOI)",
              senderPlayerId, targetPlayerIds.size());
        }
        return;
      }

      // Efeito de consumível (poção HP/MP/buff) — rebroadcast floating text para party + AOI
      if (msgType == MovementMsgType::ConsumableEffectNotify) {
        ConsumableEffectPayload payload;
        if (decodeConsumableEffectNotify(data, payload)) {
          // Rodada 6 (Z2): só o personagem vinculado (antes: sourcePlayerId do pacote, e leitura sem mu_).
          const uint32_t senderPlayerId = verifiedPlayerForClient(cid);
          if (senderPlayerId == 0) return;
          payload.sourcePlayerId = senderPlayerId;
          std::unordered_set<uint32_t> partyIds;
          if (resolvePartyMembers_) {
            for (uint32_t memberId : resolvePartyMembers_(senderPlayerId)) partyIds.insert(memberId);
          }
          // Rodada 8 (C2): alvo só o próprio ou alguém da party (antes, qualquer id do pacote).
          if (payload.targetPlayerId == 0 ||
              (payload.targetPlayerId != senderPlayerId && partyIds.count(payload.targetPlayerId) == 0)) {
            payload.targetPlayerId = senderPlayerId;
          }
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowClientBroadcastUnlocked(cid)) return;
          auto outMsg = encodeConsumableEffectUpdate(MovementMsgType::ConsumableEffectUpdate, payload);

          std::unordered_set<uint32_t> targetPlayerIds;
          for (uint32_t memberId : partyIds) {
            if (memberId != senderPlayerId) {
              targetPlayerIds.insert(memberId);
            }
          }

          auto nearbyClientIds = nearbyClientsSameLayerUnlocked(cid);
          for (uint32_t nearbyCid : nearbyClientIds) {
            auto pidIt = clientIdToPlayerId_.find(nearbyCid);
            if (pidIt != clientIdToPlayerId_.end() && pidIt->second != senderPlayerId) {
              targetPlayerIds.insert(pidIt->second);
            }
          }

          for (uint32_t targetId : targetPlayerIds) {
            sendToPlayerUnlocked(targetId, outMsg);
          }
          Umbra::Core::Logger::getInstance().info(
              "ConsumableEffectUpdate from player {} -> {} recipients (party+AOI)",
              senderPlayerId, targetPlayerIds.size());
        }
        return;
      }

      // HP/MP atualizados (poção, equip, etc.) — rebroadcast para party + AOI
      if (msgType == MovementMsgType::PlayerVitalsNotify) {
        PlayerVitalsPayload payload;
        if (decodePlayerVitalsNotify(data, payload)) {
          // Rodada 6 (Z1): só o personagem vinculado. Antes: playerId do pacote quando o client não
          // estava vinculado (mexia nos vitals de outro jogador) e leitura do mapa sem mu_.
          const uint32_t senderPlayerId = verifiedPlayerForClient(cid);
          if (senderPlayerId == 0) return;
          payload.playerId = senderPlayerId;
          bool reloadStats = false;
          {
            const int64_t nowMs = Umbra::Core::steadyNowMs();
            std::lock_guard<std::mutex> lock(mu_);
            auto& last = lastVitalsReloadMs_[cid];
            if (last == 0 || nowMs - last >= kVitalsReloadMinIntervalMs) {
              last = nowMs;
              reloadStats = true;
            }
          }
          // Equip/load: recarrega do banco os stats calculados pela zone (vida/mana atuais preservadas).
          // O maxHealth/maxMana do pacote NÃO entra mais no cache (rodada 6, Z1): o cliente mandava
          // maxHealth enorme e regen/poção/respawn enchiam até ele (god mode). Com throttle, porque o
          // reload vai ao MySQL e o 86 podia ser repetido centenas de vezes por segundo.
          if (combatCoreEngine_) {
            // Rodada 9: o reload (MySQL) vai para o combat worker, que manda o 87 com o máximo novo.
            if (reloadStats) combatCoreEngine_->enqueueStatsReload(senderPlayerId);
            if (auto* loader = combatCoreEngine_->getCharacterStateLoader()) {
              // Companheiros etapa 2: vida/mana ATUAIS não vêm mais do cliente. Dano, cura, poção,
              // regen e respawn são da zone; o 86 do cliente costuma trazer o valor do DB (write-behind
              // atrasado, ex.: ao abrir a ficha) e baixaria/subiria a vida errado. Diferente do cache →
              // ignora, repassa o valor da zone e reenvia o 87 real ao dono.
              Combat::CharacterState cached;
              bool resync = false;
              if (loader->tryGetCachedState(senderPlayerId, cached)) {
                const int32_t zoneHp = cached.buffedStats.currentHealth;
                const int32_t zoneMp = cached.buffedStats.currentMana;
                if (payload.currentHealth >= 0 && payload.currentHealth != zoneHp) resync = true;
                if (payload.currentMana >= 0 && payload.currentMana != zoneMp) resync = true;
                payload.currentHealth = zoneHp;
                payload.currentMana = zoneMp;
                // Rodada 6 (Z1): party/AOI recebem o máximo da zone, não o do pacote.
                payload.maxHealth = cached.buffedStats.maxHealth;
                payload.maxMana = cached.buffedStats.maxMana;
              } else {
                resync = true;  // sem cache: a zone carrega do DB e manda o 87
              }
              if (resync) {
                const int64_t nowLog = std::chrono::duration_cast<std::chrono::milliseconds>(
                                           std::chrono::steady_clock::now().time_since_epoch())
                                           .count();
                if (nowLog - lastVitalsIgnoreLogMs_ > 5000) {
                  lastVitalsIgnoreLogMs_ = nowLog;
                  Umbra::Core::Logger::getInstance().info(
                      "vitals 86 ignorado: HP/MP atuais do cliente diferem da zone (player {})", senderPlayerId);
                }
                // Rodada 9: o 87 de correção sai do worker junto com o reload (máx. 1/s); sem
                // reload neste pacote, o próximo corrige (antes o fallback ia ao MySQL no tick).
              }
            }
          }
          std::lock_guard<std::mutex> lock(mu_);
          auto outMsg = encodePlayerVitalsUpdate(MovementMsgType::PlayerVitalsUpdate, payload);

          std::unordered_set<uint32_t> targetPlayerIds;
          if (resolvePartyMembers_) {
            for (uint32_t memberId : resolvePartyMembers_(senderPlayerId)) {
              if (memberId != senderPlayerId) {
                targetPlayerIds.insert(memberId);
              }
            }
          }

          float sx = 0.0f, sy = 0.0f;
          auto playerIt = players_.find(senderPlayerId);
          if (playerIt != players_.end()) {
            sx = playerIt->second.x;
            sy = playerIt->second.y;
          }
          auto nearbyClientIds = nearbyClientsSameLayerUnlocked(cid);
          for (uint32_t nearbyCid : nearbyClientIds) {
            auto pidIt = clientIdToPlayerId_.find(nearbyCid);
            if (pidIt != clientIdToPlayerId_.end() && pidIt->second != senderPlayerId) {
              targetPlayerIds.insert(pidIt->second);
            }
          }

          for (uint32_t targetId : targetPlayerIds) {
            sendToPlayerUnlocked(targetId, outMsg);
          }
          Umbra::Core::Logger::getInstance().info(
              "PlayerVitalsUpdate from player {} -> {} recipients (party+AOI)",
              senderPlayerId, targetPlayerIds.size());
        }
        return;
      }

      // Combat V2: skill cast (96)
      if (msgType == MovementMsgType::SkillCastNotify) {
        SkillCastPayload payload;
        if (decodeSkillCastNotify(data, payload)) {
          // Resolver sourcePlayerId sob lock curto e LIBERAR mu_ antes de chamar
          // o CombatCoreEngine (mesmo motivo do BasicAttackNotify: evita deadlock
          // recursivo de mu_ quando o engine chama broadcastToAll/broadcastVitalsAndCombat).
          // Rodada 6 (Z1): sem personagem vinculado o sourcePlayerId do pacote valia (skill em
          // nome de outro jogador). Agora só o vinculado; sem vínculo a mensagem é descartada.
          payload.sourcePlayerId = verifiedPlayerForClient(cid);
          if (payload.sourcePlayerId == 0) return;
          // Rodada 6 (Z4): ponto alvo NaN/Inf passava no teste de alcance (comparação com NaN é falsa).
          if (!std::isfinite(payload.targetX) || !std::isfinite(payload.targetY) || !std::isfinite(payload.targetZ)) {
            return;
          }
          // Rodada 12 (Q1): a fila do combate é global (512) e descarta o job mais antigo quando
          // enche: rajada de um client derrubava skills/ataques dos outros. Limite por conexão.
          {
            std::lock_guard<std::mutex> lock(mu_);
            if (!allowRateUnlocked(lastSkillCastMs_, cid, kSkillCastMinIntervalMs)) return;
          }
          if (combatCoreEngine_) {
            combatCoreEngine_->enqueueSkillCast(payload.sourcePlayerId, payload);
          }
        }
        return;
      }

      // NetTimeSync (160): eco imediato para RTT/relógio (M0 da movimentação). Sem DB; no máx.
      // 1 a cada kTimeSyncReqMinIntervalMs por conexão. O tempo de espera até este tick entra no
      // RTT medido de propósito: é a mesma espera que um MoveUpdate sofre.
      if (msgType == MovementMsgType::NetTimeSync) {
        NetTimeSyncPayload sync;
        if (!decodeNetTimeSyncRequest(data, sync)) return;
        {
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastTimeSyncReqMs_, cid, kTimeSyncReqMinIntervalMs)) return;
        }
        sync.serverMs = static_cast<uint32_t>(Umbra::Core::steadyNowMs());
        ws_.sendBinary(cid, encodeNetTimeSyncReply(sync));
        return;
      }

      // Dash universal (149): só enfileira; cooldown/CC/posição são validados no combat worker.
      if (msgType == MovementMsgType::PlayerDashRequest) {
        PlayerDashRequestPayload payload;
        if (!decodePlayerDashRequest(data, payload)) return;
        const uint32_t playerId = verifiedPlayerForClient(cid);
        if (playerId == 0) return;
        {
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastDashReqMs_, cid, kDashReqMinIntervalMs)) return;
        }
        if (combatCoreEngine_) {
          combatCoreEngine_->enqueuePlayerDash(playerId, payload.yawDeg);
        }
        return;
      }

      // Feixe canalizado (169, A10): mira/parar do DarkMage. Só enfileira; o worker confere se canaliza.
      if (msgType == MovementMsgType::ChannelBeam) {
        ChannelBeamClientPayload payload;
        if (!decodeChannelBeamClient(data, payload)) return;
        const uint32_t playerId = verifiedPlayerForClient(cid);
        if (playerId == 0) return;
        if (payload.kind == static_cast<uint8_t>(ChannelBeamKind::Aim)) {
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastChannelAimMs_, cid, kChannelAimMinIntervalMs)) return;
        }
        if (combatCoreEngine_) combatCoreEngine_->enqueueChannelInput(playerId, payload);
        return;
      }

      // Corrida/guarda (164, A2/A3): só enfileira; estamina/guarda são validadas no combat worker.
      // Só o "liga" tem limite de taxa: um "desliga" perdido deixaria a guarda erguida.
      if (msgType == MovementMsgType::ActionInput) {
        ActionInputPayload payload;
        if (!decodeActionInput(data, payload)) return;
        const uint32_t playerId = verifiedPlayerForClient(cid);
        if (playerId == 0) return;
        if (payload.active) {
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastActionInputMs_, cid, kActionInputMinIntervalMs)) return;
        }
        if (combatCoreEngine_) {
          combatCoreEngine_->enqueueActionInput(playerId, payload.kind, payload.active);
        }
        return;
      }

      // NPC buff snapshot request (108) — rate-limit: cliente spamava dezenas/s e afogava o tick.
      if (msgType == MovementMsgType::NpcBuffSnapshotRequest) {
        uint32_t npcInstanceId = 0;
        if (decodeNpcBuffSnapshotRequest(data, npcInstanceId) && combatCoreEngine_) {
          const int64_t nowMs = Umbra::Core::steadyNowMs();
          bool allow = true;
          {
            std::lock_guard<std::mutex> lock(mu_);
            int64_t& last = lastNpcBuffSnapMsByClient_[cid];
            if (last > 0 && (nowMs - last) < 250) {
              allow = false;
            } else {
              last = nowMs;
            }
          }
          if (allow) {
            combatCoreEngine_->sendNpcBuffSnapshotForNpc(cid, npcInstanceId);
          }
        }
        return;
      }

      // Combat V2: basic attack (98)
      if (msgType == MovementMsgType::BasicAttackNotify) {
        BasicAttackPayload payload;
        if (decodeBasicAttackNotify(data, payload)) {
          // Resolver sourcePlayerId sob lock curto e LIBERAR mu_ antes de chamar
          // o CombatCoreEngine: ele chama de volta metodos publicos (broadcastToAll,
          // broadcastVitalsAndCombat) que travam mu_ -> manter o lock aqui causa
          // deadlock recursivo (EDEADLK) e derruba a conexao do cliente.
          // Rodada 6 (Z1): idem ao 96, só o personagem vinculado ataca.
          payload.sourcePlayerId = verifiedPlayerForClient(cid);
          if (payload.sourcePlayerId == 0) return;
          {
            std::lock_guard<std::mutex> lock(mu_);
            if (!allowRateUnlocked(lastBasicAttackMs_, cid, kBasicAttackMinIntervalMs)) return;
          }  // rodada 12 (Q1)
          if (combatCoreEngine_) {
            combatCoreEngine_->enqueueBasicAttack(payload.sourcePlayerId, payload);
          }
        }
        return;
      }

      // Loot take item (113)
      if (msgType == MovementMsgType::LootTakeItem) {
        LootTakeItemPayload payload;
        if (decodeLootTakeItem(data, payload) && lootService_) {
          uint32_t playerId = 0;
          {
            std::lock_guard<std::mutex> lock(mu_);
            auto cidIt = clientIdToPlayerId_.find(cid);
            if (cidIt != clientIdToPlayerId_.end()) playerId = cidIt->second;
            // Rodada 8 (L3): a coleta vai ao MySQL no tick; limita a rajada por conexão.
            if (playerId != 0 && !allowRateUnlocked(lastLootReqMs_, cid, kLootReqMinIntervalMs)) return;
          }
          if (playerId > 0) lootService_->handleLootTakeItem(playerId, payload);
        }
        return;
      }

      // Quests v2 (131/132). O dono vem do cid.
      if (msgType == MovementMsgType::QuestStateChanged || msgType == MovementMsgType::QuestInteract) {
        uint32_t playerId = 0;
        {
          std::lock_guard<std::mutex> lock(mu_);
          auto cidIt = clientIdToPlayerId_.find(cid);
          if (cidIt != clientIdToPlayerId_.end()) playerId = cidIt->second;
        }
        if (playerId == 0) return;
        {
          // Rodada 8 (Q1): sem limite, um client enchia a fila do worker de quest (4096, descarta
          // o excedente) e a progressão dos outros jogadores se perdia.
          std::lock_guard<std::mutex> lock(mu_);
          const int64_t nowMs = Umbra::Core::steadyNowMs();
          auto& last = lastQuestMsgMs_[cid];
          if (last != 0 && nowMs - last < kQuestMsgMinIntervalMs) return;
          last = nowMs;
        }
        uint32_t questId = 0;
        uint32_t itemTemplateId = 0;
        if (msgType == MovementMsgType::QuestStateChanged) {
          if (decodeQuestStateChanged(data, questId) && questStateChangedHandler_) {
            questStateChangedHandler_(playerId, questId);
          }
        } else if (decodeQuestInteract(data, questId, itemTemplateId) && questInteractHandler_) {
          questInteractHandler_(playerId, questId, itemTemplateId);
        }
        return;
      }

      // Instâncias (134/136, etapa 4). O dono vem do cid; o InstanceManager valida tudo.
      if (msgType == MovementMsgType::InstanceEnterRequest || msgType == MovementMsgType::InstanceLeaveRequest) {
        uint32_t playerId = 0;
        {
          std::lock_guard<std::mutex> lock(mu_);
          playerId = playerIdForClientUnlocked(cid);
          // Rodada 9 (I1): abrir sala consulta nível e lockout no MySQL, no tick; abrir/cancelar em laço travava a zone.
          if (playerId != 0 && !allowRateUnlocked(lastInstanceReqMs_, cid, kInstanceReqMinIntervalMs)) return;
        }
        if (playerId == 0) return;
        if (msgType == MovementMsgType::InstanceEnterRequest) {
          uint32_t portalNpcId = 0;
          uint8_t action = 0;
          uint8_t value = 0;
          if (decodeInstanceEnterRequest(data, portalNpcId, action, value) && instanceEnterHandler_) {
            instanceEnterHandler_(playerId, portalNpcId, action, value);
          }
        } else if (instanceLeaveHandler_) {
          instanceLeaveHandler_(playerId);
        }
        return;
      }

      // Duelo (50/52, etapa 6). O dono vem do cid; o DuelService valida tudo.
      if (msgType == MovementMsgType::DuelRequest || msgType == MovementMsgType::DuelRequestResponse) {
        uint32_t playerId = 0;
        {
          std::lock_guard<std::mutex> lock(mu_);
          playerId = playerIdForClientUnlocked(cid);
          // Rodada 9 (D2): desafio/cancelar em laço virava spam de popup no alvo.
          if (playerId != 0 && msgType == MovementMsgType::DuelRequest &&
              !allowRateUnlocked(lastDuelReqMs_, cid, kDuelReqMinIntervalMs)) {
            return;
          }
        }
        if (playerId == 0) return;
        if (msgType == MovementMsgType::DuelRequest) {
          uint32_t targetId = 0;
          if (decodeDuelRequest(data, targetId) && duelRequestHandler_) duelRequestHandler_(playerId, targetId);
        } else {
          uint8_t action = 0;
          uint32_t otherId = 0;
          if (decodeDuelRequestResponse(data, action, otherId) && duelResponseHandler_) {
            duelResponseHandler_(playerId, action, otherId);
          }
        }
        return;
      }

      // Consumível pela zone (127) e regras do elemental (129). O dono vem do cid.
      if (msgType == MovementMsgType::ConsumableUseRequest || msgType == MovementMsgType::ElementalRulesSet) {
        uint32_t playerId = 0;
        {
          std::lock_guard<std::mutex> lock(mu_);
          auto cidIt = clientIdToPlayerId_.find(cid);
          if (cidIt != clientIdToPlayerId_.end()) playerId = cidIt->second;
          // Rodada 8 (C3): a fila do ConsumableService é global (512); sem limite, um client
          // enchia a fila e as poções dos outros eram descartadas.
          if (playerId != 0 && !allowRateUnlocked(lastConsumableReqMs_, cid, kConsumableReqMinIntervalMs)) return;
        }
        if (playerId == 0) return;
        if (msgType == MovementMsgType::ConsumableUseRequest) {
          ConsumableUseRequestPayload payload;
          if (decodeConsumableUseRequest(data, payload) && consumableUseHandler_) {
            consumableUseHandler_(playerId, payload);
          }
        } else {
          ElementalRulesSetPayload payload;
          if (decodeElementalRulesSet(data, payload) && elementalRulesHandler_) {
            elementalRulesHandler_(playerId, payload);
          }
        }
        return;
      }

      // Companheiro: invocar/recolher/filtro (124). O dono vem do cid, nunca do payload.
      if (msgType == MovementMsgType::CompanionRequest) {
        CompanionRequestPayload payload;
        if (decodeCompanionRequest(data, payload) && companionRequestHandler_) {
          uint32_t playerId = 0;
          {
            std::lock_guard<std::mutex> lock(mu_);
            auto cidIt = clientIdToPlayerId_.find(cid);
            if (cidIt != clientIdToPlayerId_.end()) playerId = cidIt->second;
            // Rodada 8 (P1): invocar/recolher vai ao MySQL no tick; spam de 124 travava a zone.
            // O limite é por conexão E por companheiro: no login o cliente reinvoca o pet e o elemental no
            // mesmo frame, e um limite só por conexão descartava o segundo pedido.
            if (playerId != 0) {
              const uint64_t key = (static_cast<uint64_t>(cid) << 32) | payload.companionId;
              const int64_t nowMs = Umbra::Core::steadyNowMs();
              int64_t& last = lastCompanionReqMs_[key];
              if (last != 0 && nowMs - last < kCompanionReqMinIntervalMs) return;
              last = nowMs;
            }
          }
          if (playerId > 0) {
            companionRequestHandler_(playerId, payload);
          } else {
            Umbra::Core::Logger::getInstance().warn("CompanionRequest ignorado: client {} sem player", cid);
          }
        }
        return;
      }

      // Loot take all (114)
      if (msgType == MovementMsgType::LootTakeAll) {
        LootTakeAllPayload payload;
        if (decodeLootTakeAll(data, payload) && lootService_) {
          uint32_t playerId = 0;
          {
            std::lock_guard<std::mutex> lock(mu_);
            auto cidIt = clientIdToPlayerId_.find(cid);
            if (cidIt != clientIdToPlayerId_.end()) playerId = cidIt->second;
            // Rodada 8 (L3): a coleta vai ao MySQL no tick; limita a rajada por conexão.
            if (playerId != 0 && !allowRateUnlocked(lastLootReqMs_, cid, kLootReqMinIntervalMs)) return;
          }
          if (playerId > 0) lootService_->handleLootTakeAll(playerId, payload);
        }
        return;
      }

      // HP/MP de alvo (dano/cura via apply_vitals.php) — rebroadcast party+AOI do TARGET.
      // Segurança: HP/MP do payload NÃO são confiáveis. O sender vira o source e o combat
      // worker relê os vitals no DB antes do broadcast (sem DB no tick nem no recv).
      if (msgType == MovementMsgType::ForeignVitalsNotify) {
        PlayerVitalsPayload payload;
        if (decodeForeignVitalsNotify(data, payload)) {
          uint32_t senderPlayerId = 0;
          {
            std::lock_guard<std::mutex> lock(mu_);
            auto cidIt = clientIdToPlayerId_.find(cid);
            if (cidIt != clientIdToPlayerId_.end()) senderPlayerId = cidIt->second;
            // Rodada 12 (Q1): cada 88 vira job no combat worker (com leitura do banco).
            if (senderPlayerId != 0 && !allowRateUnlocked(lastForeignVitalsMs_, cid, kForeignVitalsMinIntervalMs)) return;
          }
          if (senderPlayerId == 0) {
            Umbra::Core::Logger::getInstance().warn(
                "ForeignVitalsNotify ignorado: client {} sem player associado", cid);
          } else if (combatCoreEngine_) {
            combatCoreEngine_->enqueueForeignVitals(senderPlayerId, payload);
          }
        }
        return;
      }

      // Respawn request (cliente morto solicita respawn)
      if (msgType == MovementMsgType::RespawnRequest) {
        uint32_t playerId = 0;
        uint32_t zoneId = zoneId_;
        std::string spawnKey;
        if (decodeRespawnRequest(data, playerId, zoneId, spawnKey)) {
          if (!respawnHandler_) {
            Umbra::Core::Logger::getInstance().warn("RespawnRequest: handler não configurado");
            return;
          }
          bool memorySaysDead = false;
          {
            std::lock_guard<std::mutex> lock(mu_);
            // Rodada 13 (S2): o cooldown de 5 s só era gravado no sucesso; pedido recusado (vivo)
            // ia ao MySQL no tick a cada pacote. Uma tentativa por segundo por conexão.
            if (!allowRateUnlocked(lastRespawnReqMs_, cid, kRespawnReqMinIntervalMs)) return;
            auto cidIt = clientIdToPlayerId_.find(cid);
            // Rodada 6 (Z2): sem vínculo valia o playerId do pacote (respawn de outro jogador).
            if (cidIt == clientIdToPlayerId_.end() || cidIt->second == 0) return;
            playerId = cidIt->second;
            const auto now = std::chrono::steady_clock::now();
            auto cdIt = respawnCooldownUntil_.find(playerId);
            if (cdIt != respawnCooldownUntil_.end() && now < cdIt->second) {
              Umbra::Core::Logger::getInstance().debug("RespawnRequest: cooldown player {}", playerId);
              return;
            }
            auto pit = players_.find(playerId);
            if (pit != players_.end() && pit->second.isDead) {
              memorySaysDead = true;
            }
            auto hpIt = lastKnownHealth_.find(playerId);
            if (hpIt != lastKnownHealth_.end() && hpIt->second <= 0) {
              memorySaysDead = true;
            }
          }
          // MySQL fora de mu_ (Proxmox: prepared/remoto não pode segurar o lock da zone).
          PlayerRespawnPayload respawnPayload;
          if (!respawnHandler_(playerId, zoneId, spawnKey, memorySaysDead, respawnPayload)) {
            Umbra::Core::Logger::getInstance().warn(
                "RespawnRequest: falhou player {} (memoryDead={})", playerId, memorySaysDead);
            return;
          }
          Outbox outbox;
          {
            std::lock_guard<std::mutex> lock(mu_);
            respawnCooldownUntil_[playerId] =
                std::chrono::steady_clock::now() + std::chrono::seconds(5);
            applyRespawnSuccessUnlocked(playerId, respawnPayload, outbox);
          }
          flushOutbox(outbox);
          Umbra::Core::Logger::getInstance().info("Player {} respawned at ({:.0f},{:.0f},{:.0f})",
                                                  playerId, respawnPayload.x, respawnPayload.y,
                                                  respawnPayload.z);
        }
        return;
      }

      // Party Stats Refresh (cliente equipou/desequipou item, broadcast HP/MP atualizado)
      if (msgType == MovementMsgType::PartyStatsRefresh) {
        uint32_t partyId;
        if (decodePartyStatsRefresh(data, partyId)) {
          // Rodada 6 (Z2): leitura do mapa com mu_ e reload de stats (MySQL) com o mesmo throttle do 86.
          const uint32_t senderPlayerId = verifiedPlayerForClient(cid);
          if (senderPlayerId == 0) return;
          bool reloadStats = false;
          {
            const int64_t nowMs = Umbra::Core::steadyNowMs();
            std::lock_guard<std::mutex> lock(mu_);
            auto& last = lastVitalsReloadMs_[cid];
            if (last == 0 || nowMs - last >= kVitalsReloadMinIntervalMs) {
              last = nowMs;
              reloadStats = true;
            }
          }
          if (!reloadStats) return;
          if (combatCoreEngine_) {
            combatCoreEngine_->enqueueStatsReload(senderPlayerId);  // rodada 9: fora do tick
          }
          Umbra::Core::Logger::getInstance().info(
              "Received PartyStatsRefresh from client {}: partyId={} player={}", cid, partyId,
              senderPlayerId);
          const std::vector<uint32_t> members = partyMembersForNotice(senderPlayerId);  // rodada 33 (Z1)
          std::lock_guard<std::mutex> lock(mu_);
          auto msg = encodePartyStatsRefresh(partyId);
          sendPartyNoticeUnlocked(members, senderPlayerId, msg, false);
        }
        return;
      }

      // Party Member Left Notify (cliente saiu do grupo via Leave Party, broadcast para todos refrescarem)
      if (msgType == MovementMsgType::PartyMemberLeftNotify) {
        uint32_t partyId;
        if (decodePartyMemberLeftNotify(data, partyId)) {
          uint32_t senderPlayerId = 0;
          {
            std::lock_guard<std::mutex> lock(mu_);
            senderPlayerId = playerIdForClientUnlocked(cid);
            if (senderPlayerId == 0 || !allowRateUnlocked(lastPartyNoticeMs_, cid, kPartyNoticeMinIntervalMs)) return;
          }
          // O cache de quem saiu ainda lista os membros de antes da saída (TTL ~1-2 s). Rodada 33
          // (Z1): sem cache, só quem saiu recebe (antes: broadcast para a zone inteira).
          const std::vector<uint32_t> members = getPartyMembersCached(senderPlayerId);
          std::lock_guard<std::mutex> lock(mu_);
          Umbra::Core::Logger::getInstance().info("Received PartyMemberLeftNotify from client {}: partyId={}", cid, partyId);
          auto msg = encodePartyMemberLeft(partyId);
          sendPartyNoticeUnlocked(members, senderPlayerId, msg, false);
        }
        return;
      }
      
      // Friend Request
      if (msgType == MovementMsgType::FriendRequest) {
        uint32_t fromId, toId;
        if (decodeFriendRequest(data, fromId, toId)) {
          std::lock_guard<std::mutex> lock(mu_);
          if (!allowRateUnlocked(lastSocialReqMs_, cid, kSocialReqMinIntervalMs)) return;  // rodada 13 (S1)
          Umbra::Core::Logger::getInstance().info("Received FriendRequest from client {} (player {}): to={}",
                                                  cid, fromId, toId);
          std::string fromName;
          const uint32_t senderId = socialSenderUnlocked(cid, fromId, fromName);
          if (senderId == 0) return;
          sendToPlayerUnlocked(toId, encodeFriendRequestReceived(senderId, toId, fromName));
        }
        return;
      }
      
      // Whisper Message
      if (msgType == MovementMsgType::WhisperMessage) {
        uint32_t fromId, toId;
        std::string message;
        if (decodeWhisper(data, fromId, toId, message)) {
          std::lock_guard<std::mutex> lock(mu_);
          // Usar o player ID associado à conexão (autoritativo), não o fromId do payload
          // Rodada 6 (Z2): sem vínculo valia o fromId do pacote (whisper com o nome de outro).
          auto cidIt = clientIdToPlayerId_.find(cid);
          if (cidIt == clientIdToPlayerId_.end() || cidIt->second == 0) return;
          const uint32_t senderPlayerId = cidIt->second;
          (void)fromId;
          // Rodada 10 (H2): whisper passa pelas mesmas regras do chat (antes: sem limite de tamanho,
          // UTF-8 nem de frequência) e não vai para si mesmo nem para quem não está online.
          if (toId == 0 || toId == senderPlayerId) return;
          std::string cleanMessage;
          if (!validateChatTextUnlocked(cid, senderPlayerId, message, cleanMessage)) return;
          message = std::move(cleanMessage);
          std::string fromName;
          auto it = players_.find(senderPlayerId);
          if (it != players_.end() && !it->second.characterName.empty()) {
            fromName = it->second.characterName;
          } else {
            fromName = "Player_" + std::to_string(senderPlayerId);
          }
          // Rodada 10 (H2): conteúdo privado fora do log (antes ia inteiro, em info).
          Umbra::Core::Logger::getInstance().debug("Whisper de client {} (player {}) para {} ({} bytes)", cid,
                                                   senderPlayerId, toId, message.size());
          sendToPlayerUnlocked(toId, encodeWhisperReceived(senderPlayerId, toId, fromName, message));
        }
        return;
      }

      // Chat local (proximidade)
      if (msgType == MovementMsgType::ChatLocalMessage) {
        uint32_t fromId = 0;
        std::string message;
        if (!decodeChatClientMessage(data, fromId, message)) {
          std::lock_guard<std::mutex> lock(mu_);
          sendChatErrorToClientUnlocked(cid, ChatErrorCode::InvalidPayload, "Payload de chat local invalido");
          return;
        }
        std::lock_guard<std::mutex> lock(mu_);
        handleChatMessageUnlocked(cid, msgType, fromId, message);
        return;
      }

      // Chat global
      if (msgType == MovementMsgType::ChatGlobalMessage) {
        uint32_t fromId = 0;
        std::string message;
        if (!decodeChatClientMessage(data, fromId, message)) {
          std::lock_guard<std::mutex> lock(mu_);
          sendChatErrorToClientUnlocked(cid, ChatErrorCode::InvalidPayload, "Payload de chat global invalido");
          return;
        }
        std::lock_guard<std::mutex> lock(mu_);
        handleChatMessageUnlocked(cid, msgType, fromId, message);
        return;
      }

      // Chat de grupo
      if (msgType == MovementMsgType::ChatGroupMessage) {
        uint32_t fromId = 0;
        std::string message;
        if (!decodeChatClientMessage(data, fromId, message)) {
          std::lock_guard<std::mutex> lock(mu_);
          sendChatErrorToClientUnlocked(cid, ChatErrorCode::InvalidPayload, "Payload de chat de grupo invalido");
          return;
        }
        std::lock_guard<std::mutex> lock(mu_);
        handleChatMessageUnlocked(cid, msgType, fromId, message);
        return;
      }

      // Chat de guilda (fase 7, K5)
      if (msgType == MovementMsgType::ChatGuildMessage) {
        uint32_t fromId = 0;
        std::string message;
        if (!decodeChatClientMessage(data, fromId, message)) {
          std::lock_guard<std::mutex> lock(mu_);
          sendChatErrorToClientUnlocked(cid, ChatErrorCode::InvalidPayload, "Payload de chat de guilda invalido");
          return;
        }
        // Rodada 30 (S2): cache de membros vencido = SELECT no MySQL. Antes rodava sob mu_ (a zone
        // inteira parava esperando o banco); agora o cache é reabastecido aqui, fora do lock.
        uint32_t guildSenderPid = 0;
        {
          std::lock_guard<std::mutex> lock(mu_);
          guildSenderPid = playerIdForClientUnlocked(cid);
          if (guildSenderPid != 0 && guildMembersCacheFreshUnlocked(guildSenderPid)) guildSenderPid = 0;
        }
        if (guildSenderPid != 0 && resolveGuildMembers_) {
          std::vector<uint32_t> members;
          try {
            members = resolveGuildMembers_(guildSenderPid);
          } catch (...) {
            members.clear();
          }
          std::lock_guard<std::mutex> lock(mu_);
          guildMembersCache_[guildSenderPid] = GuildMembersCacheEntry{members, std::chrono::steady_clock::now()};
        }
        std::lock_guard<std::mutex> lock(mu_);
        handleChatMessageUnlocked(cid, msgType, fromId, message);
        return;
      }

      // Party/Trade/Friend Response
      if (msgType == MovementMsgType::PartyInviteResponse || 
          msgType == MovementMsgType::TradeRequestResponse ||
          msgType == MovementMsgType::FriendRequestResponse) {
        uint32_t requestId;
        bool accepted;
        if (decodeSocialResponse(data, requestId, accepted)) {
          // Rodada 13 (S1): só log; em info era uma linha por pacote (300/s enchendo o disco).
          Umbra::Core::Logger::getInstance().debug("Received SocialResponse from client {}: requestId={}, accepted={}",
                                                   cid, requestId, accepted);
          // A resposta será processada pela API PHP, aqui apenas logamos
        }
        return;
      }
      
      // ========== PROCESSAR MENSAGENS DE MOVIMENTO ==========
      
      // Processar PlayerInfoUpdate
      if (msgType == MovementMsgType::PlayerInfoUpdate) {
        uint32_t playerId;
        std::string name, title, guildName;
        uint32_t classId = 0;
        uint32_t hair = 0;
        uint32_t head = 0;
        uint32_t hairColor = 0;
        uint32_t skinTone = 0;
        if (decodePlayerInfoUpdate(data, playerId, name, title, guildName, &classId, &hair, &head, &hairColor,
                                   &skinTone)) {
          // Validação de conta + trava de presença FORA do mu_ (MySQL). Personagem ainda
          // carregado em outro canal: o frame fica guardado e é reprocessado (até 12 s).
          if (!ensurePlayerBoundForClient(cid, playerId, &data)) {
            return;
          }
          {
            // Rodada 11 (N1): cada 4 vira broadcast para a zone inteira; 1 por segundo por conexão.
            std::lock_guard<std::mutex> lock(mu_);
            if (!allowRateUnlocked(lastPlayerInfoMs_, cid, kPlayerInfoMinIntervalMs)) return;
          }
          // Rodada 11 (N1): nome/título/guilda/classe/aparência vêm do banco, não do pacote (dava
          // para usar o nome de outro jogador ou de GM no chat, whisper e nameplate). Sem banco
          // (zone só de movimento), fica o do cliente.
          if (sessionAuthEnabled_) {
            std::string dbName, dbTitle, dbGuild;
            uint32_t dbClass = 0, dbHair = 0, dbHead = 0, dbHairColor = 0, dbSkinTone = 0;
            if (sessionAuth_.loadPublicIdentity(playerId, dbName, dbTitle, dbGuild, dbClass, dbHair, dbHead,
                                                dbHairColor, dbSkinTone)) {
              name = dbName;
              title = dbTitle;
              guildName = dbGuild;
              classId = dbClass;
              hair = dbHair;
              head = dbHead;
              hairColor = dbHairColor;
              skinTone = dbSkinTone;
            }
          }

          bool shouldReloadReactions = false;
          std::vector<uint8_t> broadcastMsg;
          {
            std::lock_guard<std::mutex> lock(mu_);

            Umbra::Core::Logger::getInstance().info("Received PlayerInfoUpdate from client {}: playerId={}, name={}, title={}, guild={}",
                                                    cid, playerId, name, title, guildName);

            setClientPlayerMapUnlocked(cid, playerId);

            const bool isNewPlayer = (players_.find(playerId) == players_.end());

            Umbra::Core::Logger::getInstance().info("📥 Received PlayerInfoUpdate from client {}: playerId={}, name={}, title={}, isNewPlayer={}, total_players={}",
                                                    cid, playerId, name, title, isNewPlayer, players_.size());

            if (players_.find(playerId) != players_.end()) {
              players_[playerId].characterName = name;
              players_[playerId].characterTitle = title;
              players_[playerId].guildName = guildName;
              if (classId > 0) {
                players_[playerId].classId = classId;
                players_[playerId].hair = hair;
                players_[playerId].head = head;
                players_[playerId].hairColor = hairColor;
                players_[playerId].skinTone = skinTone;
              }
              Umbra::Core::Logger::getInstance().info("✅ Updated existing PlayerStateNet for player {} (name={}, title={}, guild={})",
                                                      playerId, name, title, guildName);
            } else {
              PlayerStateNet newPlayer;
              newPlayer.playerId = playerId;
              newPlayer.characterName = name;
              newPlayer.characterTitle = title;
              newPlayer.guildName = guildName;
              newPlayer.classId = classId;
              newPlayer.hair = hair;
              newPlayer.head = head;
              newPlayer.hairColor = hairColor;
              newPlayer.skinTone = skinTone;
              newPlayer.x = 0.0f;
              newPlayer.y = 0.0f;
              newPlayer.z = 0.0f;
              newPlayer.yaw = 0.0f;
              newPlayer.tsMs = 0;
              players_[playerId] = newPlayer;

              Umbra::Core::Logger::getInstance().info("✅ Created new PlayerStateNet for player {} (name={}, title={}, guild={}) - posição será definida no primeiro MoveUpdate",
                                                      playerId, name, title, guildName);
              shouldReloadReactions = true;
            }

            broadcastMsg = encodePlayerInfoUpdate(playerId, name, title, guildName,
                                                  players_[playerId].classId,
                                                  players_[playerId].hair,
                                                  players_[playerId].head,
                                                  players_[playerId].hairColor,
                                                  players_[playerId].skinTone);
          }

          // MySQL em reloadArmedForPlayer: nunca sob mu_ (mesmo padrão de SkillCast/BasicAttack).
          if (combatCoreEngine_) {
            if (shouldReloadReactions) {
              combatCoreEngine_->onPlayerJoinedZone(playerId);
            } else {
              combatCoreEngine_->syncJoinDeathState(playerId);
            }
          }

          ws_.broadcastBinary(broadcastMsg);
          Umbra::Core::Logger::getInstance().info("📤 Broadcasted PlayerInfoUpdate for player {} (name={}, title={}, guild={}) to all clients",
                                                  playerId, name, title, guildName);
        }
        return;
      }

      if (msgType == MovementMsgType::PlayerEquipmentVisualUpdate) {
        uint32_t playerId = 0;
        std::vector<EquippedVisualWireEntry> entries;
        if (decodePlayerEquipmentVisualUpdate(data, playerId, entries)) {
          // Mesmo portão do PlayerInfoUpdate (dono + presença); fica guardado junto se aguardar.
          if (!ensurePlayerBoundForClient(cid, playerId, &data)) {
            return;
          }
          {
            std::lock_guard<std::mutex> lock(mu_);
            if (!allowRateUnlocked(lastEquipVisualMs_, cid, kEquipVisualMinIntervalMs)) return;
          }
          // Rodada 11 (N2): o meshPath vai para StaticLoadObject nos clientes por perto. Antes
          // qualquer caminho passava (equipamento que não tem, ou um asset pesado que trava quem
          // está perto). Agora só malhas dos itens equipados de verdade, refino até o equipado.
          if (sessionAuthEnabled_) {
            std::unordered_set<std::string> allowed;
            std::unordered_set<std::string> allowedMaterials;
            uint8_t maxRefine = 0;
            if (sessionAuth_.loadAllowedEquipmentVisuals(playerId, allowed, allowedMaterials, maxRefine)) {
              const size_t before = entries.size();
              entries.erase(std::remove_if(entries.begin(), entries.end(),
                                           [&](const EquippedVisualWireEntry& e) {
                                             return allowed.count(e.meshPath) == 0;
                                           }),
                            entries.end());
              for (auto& e : entries) {
                e.refinementLevel = std::min(e.refinementLevel, maxRefine);
                // Material fora dos itens equipados: a peça fica, com o material da malha.
                if (!e.materialPath.empty() && allowedMaterials.count(e.materialPath) == 0) e.materialPath.clear();
              }
              if (entries.size() != before) {
                Umbra::Core::Logger::getInstance().warn(
                    "PlayerEquipmentVisualUpdate: player {} mandou {} malha(s) fora do equipamento (descartadas)",
                    playerId, before - entries.size());
              }
            }
          }

          std::vector<uint8_t> broadcastMsg;
          {
            std::lock_guard<std::mutex> lock(mu_);
            setClientPlayerMapUnlocked(cid, playerId);
            if (players_.find(playerId) != players_.end()) {
              players_[playerId].equippedVisual = entries;
            } else {
              PlayerStateNet newPlayer;
              newPlayer.playerId = playerId;
              newPlayer.equippedVisual = entries;
              players_[playerId] = newPlayer;
            }
            broadcastMsg = encodePlayerEquipmentVisualUpdate(playerId, players_[playerId].equippedVisual);
          }
          ws_.broadcastBinary(broadcastMsg);
        }
        return;
      }

      // Opcode 119: modo relaxado/combate. So guarda o estado e retransmite (sem DB, sem combate).
      if (msgType == MovementMsgType::CombatStanceState) {
        CombatStancePayload payload;
        if (!decodeCombatStanceState(data, payload)) return;
        // O player vem do cid (mapeado no movimento/visual); o playerId do payload precisa bater.
        uint32_t senderPlayerId = 0;
        {
          std::lock_guard<std::mutex> lock(mu_);
          auto it = clientIdToPlayerId_.find(cid);
          if (it != clientIdToPlayerId_.end()) senderPlayerId = it->second;
        }
        if (senderPlayerId == 0 || senderPlayerId != payload.playerId) {
          Umbra::Core::Logger::getInstance().warn(
              "CombatStanceState ignorado: client {} sender {} payload player {}",
              cid, senderPlayerId, payload.playerId);
          return;
        }
        std::vector<uint8_t> broadcastMsg;
        {
          std::lock_guard<std::mutex> lock(mu_);
          auto pit = players_.find(senderPlayerId);
          if (pit == players_.end()) return;
          if (pit->second.combatStance == payload.stance) return;  // sem mudanca: nao retransmite
          // Rodada 12 (Q2): alternar a postura em laço = broadcast para a zone inteira por pacote.
          if (!allowRateUnlocked(lastStanceMs_, cid, kStanceMinIntervalMs)) return;
          pit->second.combatStance = payload.stance;
          CombatStancePayload out;
          out.playerId = senderPlayerId;
          out.stance = payload.stance;
          out.flags = payload.flags & kCombatStanceFlagAuto;
          broadcastMsg = encodeCombatStanceState(out);
        }
        ws_.broadcastBinary(broadcastMsg);
        return;
      }

      // Guild refresh/member notifications encaminhadas pelo cliente (após sucesso HTTP).
      // Rodada 33 (Z2): 80-83 são só servidor -> cliente; o UE e o Manager não os enviam. O repasse
      // antigo deixava um cliente forjar convite de guilda e fazer broadcast (todo cliente sem guilda
      // recarregava pelo PHP: amplificação). Vindo do cliente, é descartado.
      if (msgType == MovementMsgType::GuildInviteReceived || msgType == MovementMsgType::GuildStateRefresh ||
          msgType == MovementMsgType::GuildMemberUpdated || msgType == MovementMsgType::GuildMemberKicked) {
        Umbra::Core::Logger::getInstance().debug("Aviso de guilda {} vindo do client {} ignorado",
                                                 static_cast<int>(msgType), cid);
        return;
      }
      
      // Processar MoveUpdate (código existente)
      MovementFrame f{};
      float speed = 0.0f;
      float velocityZ = 0.0f;
      bool isInAir = false;
      
      // Tentar decodificar como frame com animação primeiro (34 bytes)
      bool hasAnimation = decodeWithAnimation(data, f, speed, velocityZ, isInAir);
      
      if (f.type != MovementMsgType::MoveUpdate) {
        Umbra::Core::Logger::getInstance().debug("Received non-MoveUpdate frame from client {} (type: {})", cid, static_cast<int>(f.type));
        return;
      }
      
      ++moveUpdateCount_;
      // Log a cada 300 updates (~10s a 30fps) para não poluir
      if (moveUpdateCount_ % 300 == 1) {
        Umbra::Core::Logger::getInstance().debug("MoveUpdate #{} client={} player={} pos=({:.0f},{:.0f},{:.0f}) spd={:.0f} anim={}",
                                                  moveUpdateCount_, cid, f.playerId, f.x, f.y, f.z, speed, hasAnimation);
      }
      
      // Dono do personagem: o MoveUpdate só vale para o personagem já vinculado a este client
      // (PlayerInfoUpdate com checagem de conta + presença). Antes qualquer playerId no frame
      // vinculava o client a ele (sequestro de personagem alheio na zone).
      if (sessionAuthEnabled_) {
        std::lock_guard<std::mutex> lock(mu_);
        auto okIt = belongsOkByCid_.find(cid);
        if (okIt == belongsOkByCid_.end() || okIt->second != f.playerId) {
          static Umbra::Core::LogThrottle unboundMoveThrottle(5000);
          if (unboundMoveThrottle.allow()) {
            Umbra::Core::Logger::getInstance().warn(
                "MoveUpdate descartado: client {} não é dono vinculado do player {} (+{} suprimidos)", cid,
                f.playerId, unboundMoveThrottle.takeSuppressed());
          }
          return;
        }
      }
      handleMoveUpdate(cid, f, hasAnimation, speed, velocityZ, isInAir);
  }

  void stop() {
    stopping_ = true;      // rodada 27: desligando, ninguém fica no mundo depois de cair
    ws_.stop();            // callbacks de disconnect ainda enfileiram a fase 2
    flushLingeringBodies();
    stopCleanupWorker();   // drena a fila (DB/broadcast) e encerra
  }

  ~MovementServer() { stopCleanupWorker(); }

  /** PING RFC6455 a todos os clientes (evita WinHTTP HttpActivityTimeout ~30s sem tráfego). */
  void sendKeepalivePings() { ws_.broadcastPing(); }

  /**
   * Snapshot periódico (10 Hz). Coleta sob mu_; envio FORA do lock (send bloqueante).
   * M2: é só reserva. Quem teve frame repassado (move ou snapshot) há menos de kSnapshotSkipMs fica de fora;
   * cobre quem não manda move (morto, loja, cliente antigo parado) e quem acabou de entrar na AOI.
   */
  void broadcastSnapshot() {
    Outbox outbox;
    {
      std::lock_guard<std::mutex> lock(mu_);
      const int64_t nowMs = Umbra::Core::steadyNowMs();
      std::unordered_map<uint32_t, uint32_t> cidByPid;
      cidByPid.reserve(clientIdToPlayerId_.size());
      for (const auto& [cid, mappedPid] : clientIdToPlayerId_) {
        cidByPid.emplace(mappedPid, cid);
      }
      for (const auto& [pid, st] : players_) {
        int64_t& lastFrameMs = lastPlayerFrameMs_[pid];
        if (lastFrameMs != 0 && nowMs - lastFrameMs < kSnapshotSkipMs) continue;

        MovementFrame f{MovementMsgType::StateUpdate, st.playerId, st.x, st.y, st.z, st.yaw, st.tsMs};
        auto bytes = encodeWithAnimation(f, st.speed, st.velocityZ, st.isInAir);

        const auto cidIt = cidByPid.find(pid);
        const uint32_t sourceClientId = cidIt != cidByPid.end() ? cidIt->second : 0;

        if (sourceClientId > 0) {
          lastFrameMs = nowMs;
          auto nearby = nearbyClientsSameLayerUnlocked(sourceClientId);
          for (uint32_t nearbyClientId : nearby) {
            outbox.emplace_back(nearbyClientId, bytes);
          }
        }
      }
      snapshotFramesSent_ += outbox.size();
    }
    flushOutbox(outbox);
  }

  /** Retorna cópia dos estados dos players (thread-safe, para auto-save). */
  std::unordered_map<uint32_t, PlayerStateNet> getPlayerStates() const {
    std::lock_guard<std::mutex> lock(mu_);
    return players_;
  }

  size_t getOnlinePlayerCount() const {
    std::lock_guard<std::mutex> lock(mu_);
    return players_.size();
  }

  /**
   * Envia para o grupo (cache) + jogadores na AOI do player; includeSelf inclui o próprio.
   * Mesmo alcance do 94/86 (efeitos de poção, buffs de item). Seguro fora de mu_.
   */
  void broadcastToPartyAndNearby(uint32_t playerId, const std::vector<uint8_t>& msg, bool includeSelf) {
    if (playerId == 0) return;
    const std::vector<uint32_t> party = getPartyMembersCached(playerId);
    std::lock_guard<std::mutex> lock(mu_);
    std::unordered_set<uint32_t> targets;
    for (uint32_t m : party) {
      if (m != playerId) targets.insert(m);
    }
    const uint32_t cid = findClientIdForPlayerUnlocked(playerId);
    if (cid != 0) {
      for (uint32_t nearbyCid : nearbyClientsSameLayerUnlocked(cid)) {
        auto pidIt = clientIdToPlayerId_.find(nearbyCid);
        if (pidIt != clientIdToPlayerId_.end() && pidIt->second != playerId) targets.insert(pidIt->second);
      }
    }
    if (includeSelf) targets.insert(playerId);
    for (uint32_t t : targets) sendToPlayerUnlocked(t, msg);
  }

  /** Etapa 6: posição, camada, morte e nome (false se offline/sem estado). */
  bool tryGetPlayerBrief(uint32_t playerId, PlayerBrief& out) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = players_.find(playerId);
    if (it == players_.end()) return false;
    out.x = it->second.x;
    out.y = it->second.y;
    out.z = it->second.z;
    out.layer = it->second.instanceId;
    out.isDead = it->second.isDead;
    out.name = it->second.characterName;
    out.classId = it->second.classId;
    return true;
  }

  /** Posição atual do player (false se offline/sem estado). Sem cópia do mapa inteiro. */
  bool tryGetPlayerPosition(uint32_t playerId, float& x, float& y, float& z) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = players_.find(playerId);
    if (it == players_.end()) return false;
    x = it->second.x;
    y = it->second.y;
    z = it->second.z;
    return true;
  }

  /** Posição e yaw (graus) atuais do player — bloqueio frontal da guarda (A3). */
  bool tryGetPlayerPose(uint32_t playerId, float& x, float& y, float& z, float& yaw) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = players_.find(playerId);
    if (it == players_.end()) return false;
    x = it->second.x;
    y = it->second.y;
    z = it->second.z;
    yaw = it->second.yaw;
    return true;
  }

  /**
   * Opcode 125: guarda o companheiro do slot no estado do player (snapshot de quem entra)
   * e retransmite a todos. active=0 remove o slot.
   */
  void setPlayerCompanionState(const CompanionStatePayload& state) {
    if (state.ownerId == 0) return;
    std::vector<uint8_t> msg = encodeCompanionState(state);
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto pit = players_.find(state.ownerId);
      if (pit == players_.end()) {
        PlayerStateNet np{};
        np.playerId = state.ownerId;
        pit = players_.emplace(state.ownerId, np).first;
      }
      auto& list = pit->second.companions;
      list.erase(std::remove_if(list.begin(), list.end(),
                                [&](const CompanionStatePayload& c) { return c.slot == state.slot; }),
                 list.end());
      if (state.active != 0) list.push_back(state);
    }
    broadcastToAll(msg);
  }

  /** True se o player tem sessão TCP mapeada (client↔player) nesta zone. */
  bool isPlayerConnected(uint32_t playerId) const {
    if (playerId == 0) return false;
    std::lock_guard<std::mutex> lock(mu_);
    for (const auto& [cid, pid] : clientIdToPlayerId_) {
      (void)cid;
      if (pid == playerId) return true;
    }
    return false;
  }

  /** Rodada 11 (B1): derruba a conexão da conta (ban pelo Manager), com aviso ao cliente. */
  bool kickAccount(uint32_t accountId, const std::string& message) {
    if (accountId == 0) return false;
    const uint32_t cid = sessionAuth_.getClientIdForAccount(accountId);
    if (cid == 0) return false;
    revokeAndDisconnectClient(cid, SessionRevokeReason::Generic, message);
    return true;
  }

  bool kickPlayer(uint32_t playerId) {
    uint32_t cid = 0;
    {
      std::lock_guard<std::mutex> lock(mu_);
      for (const auto& [c, p] : clientIdToPlayerId_) {
        if (p == playerId) {
          cid = c;
          break;
        }
      }
    }
    if (cid == 0) return false;
    // disconnect callback adquire mu_ de novo — nunca chamar sob lock.
    ws_.disconnect(cid);
    return true;
  }

  /**
   * sweepFromCurrent = true (blink/knockback): o cliente varre o caminho com a cápsula e
   * para antes de parede. A trava ignora os pontos do trajeto e só aceita o cliente perto do destino (kSweepArriveRadius).
   */
  bool teleportPlayer(uint32_t playerId, float x, float y, float z, bool sweepFromCurrent = false) {
    MovementFrame correction{};
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto it = players_.find(playerId);
      if (it == players_.end()) return false;
      float guardRadius = 0.f;
      const float fromX = it->second.x;
      const float fromY = it->second.y;
      if (sweepFromCurrent) {
        const float tdx = x - it->second.x;
        const float tdy = y - it->second.y;
        guardRadius = std::max(kPositionGuardRadius, std::sqrt(tdx * tdx + tdy * tdy) + 150.f);
      }
      it->second.x = x;
      it->second.y = y;
      it->second.z = z;
      // Antes: tsMs = relógio do SERVIDOR, mas a validação compara com o relógio do CLIENTE
      // (game time) → caía em "timestamp regrediu", pulava a checagem e um move antigo
      // desfazia o teleporte. Agora: trava de posição até o cliente confirmar o ponto.
      armPositionGuardUnlocked(playerId, x, y, z, guardRadius);
      if (sweepFromCurrent) {
        PositionGuard& g = positionGuards_[playerId];
        g.startX = fromX;
        g.startY = fromY;
      }
      uint32_t cid = 0;
      for (const auto& [c, p] : clientIdToPlayerId_) {
        if (p == playerId) {
          cid = c;
          break;
        }
      }
      if (cid > 0) {
        aoiGrid_.updatePlayer(cid, x, y);
      }
      correction = {MovementMsgType::StateUpdate, playerId, x, y, z, it->second.yaw,
                    it->second.tsMs};
      // O dono ignora StateUpdate do próprio id: sem este frame (opcode 123) o pawn local
      // nunca se movia e a trava de posição descartava os moves até expirar.
      ++moveStatsUnlocked(playerId).teleports;
      sendToPlayerUnlocked(playerId,
                           encodePlayerPositionCorrection(playerId, x, y, z, it->second.yaw,
                                                          sweepFromCurrent ? 1 : 0));
    }
    // Correção autoritativa usando o frame little-endian existente (25B).
    ws_.broadcastBinary(encode(correction));
    return true;
  }

  bool broadcastAdminMessage(const std::string& message) {
    std::lock_guard<std::mutex> lock(mu_);
    auto packet = encodeChatReceived(
        MovementMsgType::ChatGlobalReceived, 0, "GM", message);
    ws_.broadcastBinary(packet);
    // Toast dedicado (opcode 73) além do chat global (70)
    auto toast = encodeSystemBroadcast(1, 5000, "GM", message);
    ws_.broadcastBinary(toast);
    return true;
  }

  bool notifyMailToPlayer(uint32_t playerId, uint32_t mailId,
                          const std::string& fromName, const std::string& subject) {
    std::lock_guard<std::mutex> lock(mu_);
    const uint32_t cid = findClientIdForPlayerUnlocked(playerId);
    if (cid == 0) return false;
    auto packet = encodeMailNotify(mailId, fromName, subject);
    ws_.sendBinary(cid, packet);
    return true;
  }

  void setLimits(float maxSpeed, float maxTeleportDist, uint32_t maxDelayMs) {
    maxSpeed_ = maxSpeed; maxTeleportDist_ = maxTeleportDist; maxDelayMs_ = maxDelayMs;
  }

private:
  static bool isLikelyValidUtf8(const std::string& text) {
    int expected = 0;
    for (unsigned char c : text) {
      if (expected == 0) {
        if ((c >> 7) == 0b0) {
          continue;
        }
        if ((c >> 5) == 0b110) {
          expected = 1;
          continue;
        }
        if ((c >> 4) == 0b1110) {
          expected = 2;
          continue;
        }
        if ((c >> 3) == 0b11110) {
          expected = 3;
          continue;
        }
        return false;
      }
      if ((c >> 6) != 0b10) {
        return false;
      }
      --expected;
    }
    return expected == 0;
  }

  static std::string trimMessage(const std::string& value) {
    size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) ++start;
    size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) --end;
    return value.substr(start, end - start);
  }

  /**
   * Rodada 10 (H1): caracteres de controle viram espaço. Com quebra de linha dava para forjar uma
   * linha inteira no chat do outro ("...
[Global] GM: ..."). Bytes >= 0x80 (UTF-8) ficam.
   */
  static std::string sanitizeChatText(const std::string& value) {
    std::string out = value;
    for (char& c : out) {
      const unsigned char u = static_cast<unsigned char>(c);
      if (u < 0x20 || u == 0x7F) c = ' ';
    }
    return out;
  }

  /** Validação comum de chat e whisper (sob mu_). false = já respondeu o erro ao cliente. */
  bool validateChatTextUnlocked(uint32_t cid, uint32_t senderPlayerId, const std::string& raw, std::string& out) {
    out = trimMessage(sanitizeChatText(raw));
    if (out.empty()) {
      sendChatErrorToClientUnlocked(cid, ChatErrorCode::EmptyMessage, "Mensagem vazia");
      return false;
    }
    if (out.size() > chatMaxMessageLength_) {
      sendChatErrorToClientUnlocked(cid, ChatErrorCode::MessageTooLong, "Mensagem excede limite");
      return false;
    }
    if (!isLikelyValidUtf8(out)) {
      sendChatErrorToClientUnlocked(cid, ChatErrorCode::InvalidPayload, "Mensagem UTF-8 invalida");
      return false;
    }
    if (!checkAndConsumeChatRateLimitUnlocked(senderPlayerId, std::chrono::steady_clock::now())) {
      sendChatErrorToClientUnlocked(cid, ChatErrorCode::RateLimitExceeded, "Limite de mensagens por minuto excedido");
      return false;
    }
    return true;
  }

  void sendChatErrorToClientUnlocked(uint32_t clientId, ChatErrorCode errorCode, const std::string& message) {
    ws_.sendBinary(clientId, encodeChatServerError(errorCode, message));
  }

  bool checkAndConsumeChatRateLimitUnlocked(uint32_t playerId, std::chrono::steady_clock::time_point now) {
    auto& history = chatMessageHistoryByPlayer_[playerId];
    const auto windowStart = now - std::chrono::minutes(1);
    while (!history.empty() && history.front() < windowStart) {
      history.pop_front();
    }
    if (chatRateLimitPerMinute_ > 0 && history.size() >= chatRateLimitPerMinute_) {
      return false;
    }
    history.push_back(now);
    return true;
  }

  void handleChatMessageUnlocked(uint32_t cid, MovementMsgType msgType, uint32_t payloadFromId, const std::string& rawMessage) {
    auto cidIt = clientIdToPlayerId_.find(cid);
    if (cidIt == clientIdToPlayerId_.end() || cidIt->second == 0) {
      sendChatErrorToClientUnlocked(cid, ChatErrorCode::NotAuthenticated, "Jogador nao autenticado no zone");
      return;
    }

    uint32_t senderPlayerId = cidIt->second;
    if (payloadFromId != 0 && payloadFromId != senderPlayerId) {
      Umbra::Core::Logger::getInstance().warn(
          "Chat spoof attempt ignored: client {} mapped player {} payload from {}", cid, senderPlayerId, payloadFromId);
    }

    std::string message;
    if (!validateChatTextUnlocked(cid, senderPlayerId, rawMessage, message)) return;

    std::string fromName;
    auto pit = players_.find(senderPlayerId);
    if (pit != players_.end() && !pit->second.characterName.empty()) {
      fromName = pit->second.characterName;
    } else {
      fromName = "Player_" + std::to_string(senderPlayerId);
    }

    if (msgType == MovementMsgType::ChatLocalMessage) {
      auto packet = encodeChatReceived(MovementMsgType::ChatLocalReceived, senderPlayerId, fromName, message);
      broadcastToNearby(cid, packet);
      Umbra::Core::Logger::getInstance().info("Local chat from {} ({}) delivered", senderPlayerId, fromName);
      return;
    }

    if (msgType == MovementMsgType::ChatGlobalMessage) {
      auto packet = encodeChatReceived(MovementMsgType::ChatGlobalReceived, senderPlayerId, fromName, message);
      // Esta funcao ja roda sob mu_ (chamada de handleChatMessageUnlocked com lock).
      // Usar ws_.broadcastBinary direto: broadcastToAll re-trava mu_ -> deadlock recursivo.
      ws_.broadcastBinary(packet);
      Umbra::Core::Logger::getInstance().info("Global chat from {} ({}) delivered", senderPlayerId, fromName);
      return;
    }

    if (msgType == MovementMsgType::ChatGroupMessage) {
      if (!resolvePartyMembers_) {
        sendChatErrorToClientUnlocked(cid, ChatErrorCode::Unknown, "Resolucao de grupo indisponivel");
        return;
      }
      // Rodada 30 (S2): cache do grupo (mutex próprio, reabastecido fora do mu_ a cada ~1 s).
      // Antes era SELECT no MySQL sob mu_ a cada mensagem: a zone inteira parava no banco.
      const std::vector<uint32_t> members = getPartyMembersCached(senderPlayerId);
      if (members.size() <= 1) {
        sendChatErrorToClientUnlocked(cid, ChatErrorCode::InvalidPayload, "Voce nao esta em um grupo");
        return;
      }
      auto packet = encodeChatReceived(MovementMsgType::ChatGroupReceived, senderPlayerId, fromName, message);
      size_t sentCount = 0;
      for (uint32_t memberId : members) {
        sendToPlayerUnlocked(memberId, packet);
        ++sentCount;
      }
      Umbra::Core::Logger::getInstance().info("Group chat from {} ({}) delivered to {} members", senderPlayerId, fromName, sentCount);
      return;
    }

    if (msgType == MovementMsgType::ChatGuildMessage) {
      if (!resolveGuildMembers_) {
        sendChatErrorToClientUnlocked(cid, ChatErrorCode::Unknown, "Chat de guilda indisponivel");
        return;
      }
      const std::vector<uint32_t> members = getGuildMembersCachedUnlocked(senderPlayerId);
      if (members.empty()) {
        sendChatErrorToClientUnlocked(cid, ChatErrorCode::InvalidPayload, "Voce nao esta em uma guilda");
        return;
      }
      auto packet = encodeChatReceived(MovementMsgType::ChatGuildReceived, senderPlayerId, fromName, message);
      size_t sentCount = 0;
      for (uint32_t memberId : members) {
        // Só quem está conectado nesta zone recebe (sendToPlayerUnlocked ignora offline).
        sendToPlayerUnlocked(memberId, packet);
        ++sentCount;
      }
      Umbra::Core::Logger::getInstance().info("Guild chat from {} ({}) delivered to {} members", senderPlayerId, fromName, sentCount);
      return;
    }

    sendChatErrorToClientUnlocked(cid, ChatErrorCode::Unknown, "Tipo de chat desconhecido");
  }

  // Versão com lock - chamada do callback de conexão (sem lock prévio)

  void revokeAndDisconnectClient(uint32_t cid, SessionRevokeReason reason, const std::string& message) {
    Umbra::Core::Logger::getInstance().info("Revogando sessão do client {} (motivo={}): {}", cid,
                                            static_cast<int>(reason), message);
    auto pkt = encodeSessionRevokedNotify(reason, message);
    ws_.sendBinary(cid, pkt);
    ws_.disconnect(cid);
  }

  void sendPostAuthSnapshots(uint32_t cid) {
    Outbox outbox;
    size_t sentInfoCount = 0;
    size_t sentStateCount = 0;
    {
      std::lock_guard<std::mutex> lock(mu_);
      collectInitialSnapshotUnlocked(cid, outbox, sentInfoCount, sentStateCount);
    }
    flushOutbox(outbox);
    Umbra::Core::Logger::getInstance().info("Initial snapshot to client {}: {} info + {} states",
                                             cid, sentInfoCount, sentStateCount);
    if (combatCoreEngine_) {
      combatCoreEngine_->sendNpcSnapshotToClient(cid);
      combatCoreEngine_->sendNpcBuffSnapshotToClient(cid);
      combatCoreEngine_->sendPlayerBuffSnapshotToClient(cid);
    }
  }

  /** Monta o snapshot inicial no outbox (chamar sob mu_). Envio via flushOutbox fora do lock. */
  void collectInitialSnapshotUnlocked(uint32_t clientId, Outbox& outbox, size_t& sentInfoCount,
                                      size_t& sentStateCount) {
    sentInfoCount = 0;
    sentStateCount = 0;
    // Etapa 4: só jogadores da mesma camada (mundo aberto x cada instância).
    const uint32_t myLayer = layerOfPlayerUnlocked(playerIdForClientUnlocked(clientId));

    for (const auto& [pid, st] : players_) {
      if (st.instanceId != myLayer) continue;
      if (!st.characterName.empty() || !st.characterTitle.empty() || !st.guildName.empty()) {
        outbox.emplace_back(clientId,
                            encodePlayerInfoUpdate(st.playerId, st.characterName, st.characterTitle,
                                                   st.guildName, st.classId, st.hair, st.head, st.hairColor,
                                                   st.skinTone));
        ++sentInfoCount;
      }
    }

    for (const auto& [pid, st] : players_) {
      if (st.instanceId != myLayer) continue;
      if (!st.equippedVisual.empty()) {
        outbox.emplace_back(clientId, encodePlayerEquipmentVisualUpdate(st.playerId, st.equippedVisual));
      }
    }

    // Opcode 119: quem chega ve quem ja esta em combate (flag auto = sem anim de sacar).
    for (const auto& [pid, st] : players_) {
      if (st.instanceId != myLayer) continue;
      if (st.combatStance != 0) {
        CombatStancePayload cs;
        cs.playerId = st.playerId;
        cs.stance = st.combatStance;
        cs.flags = kCombatStanceFlagAuto;
        outbox.emplace_back(clientId, encodeCombatStanceState(cs));
      }
    }

    // Opcode 125: companheiros já invocados por quem está na zone.
    for (const auto& [pid, st] : players_) {
      if (st.instanceId != myLayer) continue;
      for (const auto& comp : st.companions) {
        outbox.emplace_back(clientId, encodeCompanionState(comp));
      }
    }

    for (const auto& [pid, st] : players_) {
      if (st.instanceId != myLayer) continue;
      const bool hasValidPosition = (st.x != 0.0f || st.y != 0.0f || st.z != 0.0f);
      if (!hasValidPosition) continue;

      MovementFrame f{MovementMsgType::StateUpdate, st.playerId, st.x, st.y, st.z, st.yaw, st.tsMs};
      outbox.emplace_back(clientId, encodeWithAnimation(f, st.speed, st.velocityZ, st.isInAir));
      ++sentStateCount;
    }

    for (const auto& [pid, info] : personalShopOpenByPlayerId_) {
      if (layerOfPlayerUnlocked(pid) != myLayer) continue;
      outbox.emplace_back(clientId, encodePersonalShopOpened(pid, info.first, info.second));
    }
  }

  void handleMoveUpdate(uint32_t cid, MovementFrame f, bool hasAnimation, float speed, float velocityZ, bool isInAir) {
    // loadPlayerState pode ir ao MySQL: ler fora de mu_ para não bloquear WS/combate.
    float moveSpeedPct = 100.f;
    bool canMove = true;
    if (combatCoreEngine_) {
      moveSpeedPct = combatCoreEngine_->getPlayerMovementSpeedPercent(f.playerId);
      canMove = combatCoreEngine_->canPlayerMove(f.playerId);
    }

    std::unique_lock<std::mutex> lock(mu_);

    // Atualizar mapeamento ClientID -> PlayerID
    setClientPlayerMapUnlocked(cid, f.playerId);

    if (personalShopOpenByPlayerId_.find(f.playerId) != personalShopOpenByPlayerId_.end()) {
      ++moveStatsUnlocked(f.playerId).rejBlocked;
      Umbra::Core::Logger::getInstance().debug("MoveUpdate rejected: player {} has personal shop open", f.playerId);
      return;
    }

    auto deadIt = players_.find(f.playerId);
    if (deadIt != players_.end() && deadIt->second.isDead) {
      ++moveStatsUnlocked(f.playerId).rejBlocked;
      Umbra::Core::Logger::getInstance().trace("MoveUpdate rejected: player {} is dead", f.playerId);
      return;
    }
    if (!canMove) {
      ++moveStatsUnlocked(f.playerId).rejBlocked;
      Umbra::Core::Logger::getInstance().debug(
          "MoveUpdate rejected: player {} under STUN/ROOT", f.playerId);
      return;
    }

    // Rodada 6 (Z4): NaN/Inf passavam em todas as comparações (dist2 NaN nunca é "maior") e iam
    // para o estado, AOI e banco. Coordenada fora do mundo também é descartada.
    if (!std::isfinite(f.x) || !std::isfinite(f.y) || !std::isfinite(f.z) || !std::isfinite(f.yaw) ||
        std::fabs(f.x) > kMaxWorldCoord || std::fabs(f.y) > kMaxWorldCoord || std::fabs(f.z) > kMaxWorldCoord) {
      ++moveStatsUnlocked(f.playerId).rejBadCoord;
      static Umbra::Core::LogThrottle badCoordThrottle(5000);
      if (badCoordThrottle.allow()) {
        Umbra::Core::Logger::getInstance().warn("MoveUpdate descartado: coordenada inválida do player {} (client {}) (+{} suprimidos)",
                                                f.playerId, cid, badCoordThrottle.takeSuppressed());
      }
      return;
    }
    if (!std::isfinite(speed)) speed = 0.f;
    if (!std::isfinite(velocityZ)) velocityZ = 0.f;

    // Trava de posição pós respawn/teleporte: MoveUpdates enviados ANTES do cliente aplicar
    // a posição autoritativa ainda estão em trânsito. Antes, o 1º deles (gap longo) era aceito
    // e sobrescrevia o spawn; em seguida o move real do spawn virava "speed too high" (~0,5s).
    bool acceptAuthoritativeSnap = false;
    auto guardIt = positionGuards_.find(f.playerId);
    if (guardIt != positionGuards_.end()) {
      const PositionGuard& g = guardIt->second;
      if (Umbra::Core::steadyNowMs() > g.untilMs) {
        positionGuards_.erase(guardIt);  // cliente nunca confirmou: volta à validação normal
      } else {
        const float gdx = f.x - g.x;
        const float gdy = f.y - g.y;
        const float gdz = f.z - g.z;
        // Trava de deslize (radius > 0: dash, investida, repulsão com varredura): só aceita perto do
        // destino. Antes valia o trajeto inteiro (+150): com lag, um move de ANTES do dash ainda em
        // trânsito caía no raio, era aceito como "chegou", a zone voltava o player e retransmitia
        // (rubber band nos outros clients e posição errada para o combate). Pontos do trajeto agora
        // são ignorados como obsoletos; o fim do deslize local (ease-out) já cai dentro do raio.
        const float guardRadius = g.radius > 0.f ? kSweepArriveRadius : kPositionGuardRadius;
        const bool nearTarget = gdx * gdx + gdy * gdy + gdz * gdz <= guardRadius * guardRadius;
        if (!nearTarget && !(g.radius > 0.f && isSweepStopPoint(g, f.x, f.y))) {
          Umbra::Core::Logger::getInstance().debug(
              "MoveUpdate obsoleto ignorado: player {} ainda longe da posição autoritativa", f.playerId);
          ++moveStatsUnlocked(f.playerId).rejGuard;
          return;
        }
        positionGuards_.erase(guardIt);
        acceptAuthoritativeSnap = true;  // cliente chegou ao ponto: aceita sem checar velocidade
      }
    }

    bool isNewPlayer = (players_.find(f.playerId) == players_.end());

    // ✅ CRÍTICO: Se for um novo player OU se o player existir mas tiver posição inválida (0,0,0),
    // não validar teleporte no primeiro movimento
    bool isFirstMovement = isNewPlayer || acceptAuthoritativeSnap;
    if (!isNewPlayer) {
      auto it = players_.find(f.playerId);
      if (it != players_.end()) {
        // Verificar se a posição é válida (não é 0,0,0 que indica "posição ainda não definida")
        bool hasValidPosition = (it->second.x != 0.0f || it->second.y != 0.0f || it->second.z != 0.0f);
        if (!hasValidPosition) {
          isFirstMovement = true;
          Umbra::Core::Logger::getInstance().info("First movement for player {} (position was not yet defined)", f.playerId);
        }
      }
    }
    
    // SEMPRE usar timestamp relativo do cliente (f.tsMs) para manter consistência
    // O cliente usa "Game Time" (relativo), então todos os timestamps devem ser relativos
    if (!isFirstMovement) {
      auto it = players_.find(f.playerId);
      if (it != players_.end()) {
        float dx = f.x - it->second.x;
        float dy = f.y - it->second.y;
        float dz = f.z - it->second.z;
        float dist2 = dx*dx + dy*dy + dz*dz;
        
        // Verificar teleporte primeiro
        if (dist2 > maxTeleportDist_ * maxTeleportDist_) {
          // Dessincronia: cliente longe da posição do servidor. Sem isto ficava preso para sempre
          // (todo move recusado). Depois de kDesyncMinRejects recusas em kDesyncMinMs (M2), o servidor manda o
          // cliente de volta à posição autoritativa (dentro de instância: à entrada se a posição
          // conhecida estiver muito abaixo dela, ex.: caiu no vazio enquanto o level carregava).
          uint32_t& rejects = teleportRejectStreak_[f.playerId];
          ++rejects;
          ++moveStatsUnlocked(f.playerId).rejTeleport;
          static Umbra::Core::LogThrottle desyncThrottle(2000);
          if (desyncThrottle.allow()) {
            Umbra::Core::Logger::getInstance().warn(
                "MoveUpdate from client {} rejected: teleport distance too high (dist={}, seguidas={}) (+{} suprimidos)",
                cid, std::sqrt(dist2), rejects, desyncThrottle.takeSuppressed());
          }
          if (shouldCorrectDesyncUnlocked(f.playerId, rejects, false)) {
            rejects = 0;
            PlayerStateNet& st = it->second;
            float tx = st.x, ty = st.y, tz = st.z;
            if (st.instanceId != 0 && st.z < st.instEntryZ - 1500.f) {
              tx = st.instEntryX;
              ty = st.instEntryY;
              tz = st.instEntryZ;
              st.x = tx;
              st.y = ty;
              st.z = tz;
              aoiGrid_.updatePlayer(cid, tx, ty);
            }
            armPositionGuardUnlocked(f.playerId, tx, ty, tz);
            Umbra::Core::Logger::getInstance().warn(
                "Player {} dessincronizado: correção autoritativa (123) para ({:.0f},{:.0f},{:.0f})", f.playerId, tx, ty,
                tz);
            ++moveStatsUnlocked(f.playerId).corrDesync;
            sendToPlayerUnlocked(f.playerId, encodePlayerPositionCorrection(f.playerId, tx, ty, tz, st.yaw, 0,
                                                                              kPositionCorrectionReasonDesync));
          }
          return;
        }
        teleportRejectStreak_.erase(f.playerId);

        // Rodada 6 (Z4): orçamento de distância horizontal pelo relógio do SERVIDOR. A checagem
        // abaixo usa o tsMs do cliente e é pulada quando ele salta > 500 ms ou volta: um cliente
        // adulterado mandava tsMs+501 a 30 Hz e andava maxTeleportDist por pacote (speed hack).
        {
          const float allowedSpeed = maxSpeed_ * moveSpeedPct / 100.f;
          const float cap = allowedSpeed * kMoveBudgetBurstSec;
          const int64_t nowMs = Umbra::Core::steadyNowMs();
          MoveBudget& mb = moveBudget_[f.playerId];
          if (mb.lastMs == 0) {
            mb.budget = cap;
          } else {
            const float elapsed = static_cast<float>(nowMs - mb.lastMs) / 1000.f;
            mb.budget = (std::min)(cap, mb.budget + allowedSpeed * kMoveBudgetSlack * elapsed);
          }
          mb.lastMs = nowMs;
          const float horiz = std::sqrt(dx * dx + dy * dy);
          if (horiz > mb.budget) {
            ++moveStatsUnlocked(f.playerId).rejBudget;
            static Umbra::Core::LogThrottle budgetThrottle(2000);
            if (budgetThrottle.allow()) {
              Umbra::Core::Logger::getInstance().warn(
                  "MoveUpdate from client {} rejected: acima da velocidade no relógio do servidor (dist={:.0f}, "
                  "orçamento={:.0f}, player {}) (+{} suprimidos)",
                  cid, horiz, mb.budget, f.playerId, budgetThrottle.takeSuppressed());
            }
            // Recusas seguidas: devolve o cliente à última posição aceita (senão ficaria preso
            // entre o orçamento e o limite de teleporte).
            if (shouldCorrectDesyncUnlocked(f.playerId, ++mb.rejects, true)) {
              mb.rejects = 0;
              const PlayerStateNet& st = it->second;
              armPositionGuardUnlocked(f.playerId, st.x, st.y, st.z);
              ++moveStatsUnlocked(f.playerId).corrBudget;
              sendToPlayerUnlocked(f.playerId, encodePlayerPositionCorrection(f.playerId, st.x, st.y, st.z, st.yaw, 0,
                                                                              kPositionCorrectionReasonDesync));
            }
            return;
          }
          mb.budget -= horiz;
          mb.rejects = 0;
        }

        // Calcular velocidade apenas se houver movimento significativo
        if (dist2 > 0.01f) {  // Ignorar movimentos muito pequenos (< 0.1 unidades)
          uint32_t prevTs = it->second.tsMs;
          float dt;
          bool skipSpeedCheck = false;
          
          // Se é o primeiro movimento após spawn ou timestamp anterior é 0, usar intervalo padrão
          if (prevTs == 0) {
            dt = 0.033f;  // ~30 FPS como padrão seguro
            Umbra::Core::Logger::getInstance().debug("First movement after spawn for player {}, using default dt=0.033s", f.playerId);
          } else if (f.tsMs > prevTs) {
            // Calcular dt baseado na diferença entre timestamps relativos do cliente
            uint32_t timeDiff = f.tsMs - prevTs;
            // Gap longo (lag/spike/host I/O / tab-out): NÃO usar dt=0.033 — isso infla a
            // velocidade (dist/0.033), rejeita o move e deixa prevTs travado → jogador
            // "não anda" até reconectar. Evidência: speed~4k–6k com prevTs fixo e currTs
            // avançando após spikes de sleepMs~2–3s no Proxmox.
            if (timeDiff > 500) {
              dt = timeDiff / 1000.0f;
              skipSpeedCheck = true;
              Umbra::Core::Logger::getInstance().debug(
                  "Large move gap for player {} ({}ms): reconcile without speed reject",
                  f.playerId, timeDiff);
            } else {
              dt = timeDiff / 1000.0f;
              // Garantir dt mínimo razoável (pelo menos 1 frame = ~16ms)
              if (dt < 0.001f) {
                dt = 0.033f;  // Se dt for muito pequeno, usar padrão
                Umbra::Core::Logger::getInstance().debug("Very small dt for player {} ({}s), using default dt=0.033s", f.playerId, dt);
              }
            }
          } else {
            if (dist2 > (maxTeleportDist_ * maxTeleportDist_)) {
              dt = 0.033f;
            } else {
              dt = 0.1f;
            }
            Umbra::Core::Logger::getInstance().debug("Timestamp regressed or equal for player {} (prev={}, curr={}), using dt={}s (dist={})", 
                                                      f.playerId, prevTs, f.tsMs, dt, std::sqrt(dist2));
            skipSpeedCheck = true;
          }
          
          if (!skipSpeedCheck) {
            float calculatedSpeed = std::sqrt(dist2) / dt;
            const float allowedMaxSpeed = maxSpeed_ * moveSpeedPct / 100.f;
            if (calculatedSpeed > allowedMaxSpeed) {
              ++moveStatsUnlocked(f.playerId).rejSpeed;
              Umbra::Core::Logger::getInstance().warn("MoveUpdate from client {} rejected: speed too high (speed={}, max={}, dist={}, dt={}, prevTs={}, currTs={})", 
                                                      cid, calculatedSpeed, allowedMaxSpeed, std::sqrt(dist2), dt, prevTs, f.tsMs);
              return;
            }
          }
        }
      }
    } else {
      // Primeiro movimento: sem validação de velocidade, mas ancorado na posição do banco
      // (gravada pela zone na saída/troca de canal). Antes o cliente escolhia onde nascer.
      bool anchored = false;
      auto anchorIt = spawnAnchors_.find(f.playerId);
      if (anchorIt != spawnAnchors_.end() && !acceptAuthoritativeSnap) {
        const SpawnAnchor a = anchorIt->second;
        spawnAnchors_.erase(anchorIt);
        const float adx = f.x - a.x;
        const float ady = f.y - a.y;
        const float adz = f.z - a.z;
        if (adx * adx + ady * ady + adz * adz > kSpawnAnchorTolerance * kSpawnAnchorTolerance) {
          Umbra::Core::Logger::getInstance().warn(
              "Primeiro MoveUpdate do player {} longe da posição salva ({:.0f} uu): ancorado em ({:.0f},{:.0f},{:.0f})",
              f.playerId, std::sqrt(adx * adx + ady * ady + adz * adz), a.x, a.y, a.z);
          f.x = a.x;
          f.y = a.y;
          f.z = a.z;
          anchored = true;
        }
      }
      if (anchored) {
        armPositionGuardUnlocked(f.playerId, f.x, f.y, f.z);
        ++moveStatsUnlocked(f.playerId).corrAnchor;
        sendToPlayerUnlocked(f.playerId, encodePlayerPositionCorrection(f.playerId, f.x, f.y, f.z, f.yaw, 0));
      }
      Umbra::Core::Logger::getInstance().info("First MoveUpdate from player {} (client {}): accepting with client timestamp {} (anchored={})",
                                             f.playerId, cid, f.tsMs, anchored);
    }
    
    // SEMPRE usar timestamp relativo do cliente para manter consistência
    // Isso permite cálculo correto de velocidade entre movimentos
    uint32_t finalTimestamp = f.tsMs;
    
    // ✅ CRÍTICO: Verificar se esta é a primeira vez que este player define sua posição
    // (posição anterior era 0,0,0 indicando "posição ainda não definida")
    // IMPORTANTE: Fazer isso ANTES de atualizar o map, para podermos verificar a posição anterior
    bool isFirstPositionUpdate = false;
    if (!isNewPlayer) {
      auto it = players_.find(f.playerId);
      if (it != players_.end()) {
        bool hadInvalidPosition = (it->second.x == 0.0f && it->second.y == 0.0f && it->second.z == 0.0f);
        if (hadInvalidPosition) {
          isFirstPositionUpdate = true;
          Umbra::Core::Logger::getInstance().debug("Player {} first position from client {} ({:.0f},{:.0f},{:.0f})",
                                                  f.playerId, cid, f.x, f.y, f.z);
        }
      }
    } else {
      // Se é um novo player, também é a primeira atualização de posição
      isFirstPositionUpdate = true;
      Umbra::Core::Logger::getInstance().info("New player {} (from client {}) - first position update: ({}, {}, {})", 
                                              f.playerId, cid, f.x, f.y, f.z);
    }
    
    // Atualizar grid espacial (AOI)
    if (isNewPlayer) {
      aoiGrid_.addPlayer(cid, f.x, f.y);
    } else {
      aoiGrid_.updatePlayer(cid, f.x, f.y);
    }

    // Atualiza só posição/animação no registro existente. Antes o registro era recriado a cada
    // MoveUpdate e perdia combatStance (119), equippedVisual (117), classId/hair/head: o "guardar"
    // chegava como "sem mudança" e não era retransmitido, e o snapshot de quem entrava vinha errado.
    noteMoveAcceptedUnlocked(f.playerId, hasAnimation ? speed : 0.f);
    PlayerStateNet& moveState = players_[f.playerId];
    moveState.playerId = f.playerId;
    moveState.x = f.x;
    moveState.y = f.y;
    moveState.z = f.z;
    moveState.yaw = f.yaw;
    moveState.tsMs = finalTimestamp;
    moveState.speed = speed;
    moveState.velocityZ = velocityZ;
    moveState.isInAir = isInAir;
    
    if (isFirstPositionUpdate) {
      MovementFrame firstOut{MovementMsgType::StateUpdate, f.playerId, f.x, f.y, f.z, f.yaw, finalTimestamp};
      std::vector<uint8_t> firstBroadcastBytes;
      if (hasAnimation) {
        firstBroadcastBytes = encodeWithAnimation(firstOut, speed, velocityZ, isInAir);
      } else {
        firstBroadcastBytes = encodeWithAnimation(firstOut, 0.0f, 0.0f, false);
      }

      // Etapa 4: só a camada do player (quem está em instância não vê o mundo aberto e vice-versa).
      const uint32_t moverLayer = moveState.instanceId;
      std::vector<uint32_t> allClients;
      allClients.reserve(clientIdToPlayerId_.size());
      for (const auto& [c, p] : clientIdToPlayerId_) {
        if (layerOfPlayerUnlocked(p) != moverLayer) continue;
        allClients.push_back(c);
      }

      Outbox newPlayerSnapshot;
      if (isNewPlayer) {
        for (const auto& [pid, st] : players_) {
          if (st.instanceId != moverLayer) continue;
          const bool hasValidPosition = (st.x != 0.0f || st.y != 0.0f || st.z != 0.0f);
          if (!hasValidPosition) continue;
          MovementFrame sf{MovementMsgType::StateUpdate, st.playerId, st.x, st.y, st.z, st.yaw, st.tsMs};
          auto snapBytes = encodeWithAnimation(sf, st.speed, st.velocityZ, st.isInAir);
          for (uint32_t rcid : allClients) {
            newPlayerSnapshot.emplace_back(rcid, snapBytes);
          }
        }
      }

      const size_t clientCount = allClients.size();
      lock.unlock();
      for (uint32_t rcid : allClients) {
        ws_.sendBinary(rcid, firstBroadcastBytes);
      }
      Umbra::Core::Logger::getInstance().info(
          "Player {} first position ({:.0f},{:.0f},{:.0f}) broadcast to {} clients", f.playerId, f.x,
          f.y, f.z, clientCount);
      if (!newPlayerSnapshot.empty()) {
        flushOutbox(newPlayerSnapshot);
      }
      return;
    }

    // broadcast imediato de state_update (além do snapshot periódico)
    // Usar finalTimestamp (timestamp do servidor para novos, relativo para existentes)
    MovementFrame out{MovementMsgType::StateUpdate, f.playerId, f.x, f.y, f.z, f.yaw, finalTimestamp};
    std::vector<uint8_t> broadcastBytes;
    
    // Se o frame original tinha animação, reenviar com animação também
    if (hasAnimation) {
      broadcastBytes = encodeWithAnimation(out, speed, velocityZ, isInAir);
      Umbra::Core::Logger::getInstance().trace("Broadcasting StateUpdate with animation: PlayerID={}, pos=({}, {}, {}), yaw={}, speed={}, velocityZ={}, isInAir={}, ts={}, frame_size={} bytes",
                                               out.playerId, out.x, out.y, out.z, out.yaw, speed, velocityZ, isInAir, finalTimestamp, broadcastBytes.size());
    } else {
      broadcastBytes = encodeWithAnimation(out, 0.0f, 0.0f, false); // Usar encodeWithAnimation mesmo sem animação para consistência
      Umbra::Core::Logger::getInstance().trace("Broadcasting StateUpdate (no animation): PlayerID={}, pos=({}, {}, {}), yaw={}, ts={}, frame_size={} bytes",
                                               out.playerId, out.x, out.y, out.z, out.yaw, finalTimestamp, broadcastBytes.size());
    }
    
    if (broadcastBytes.size() >= 5) {
      Umbra::Core::Logger::getInstance().trace("  Frame bytes [0-4]: {:02X} {:02X} {:02X} {:02X} {:02X}",
                                               broadcastBytes[0], broadcastBytes[1], broadcastBytes[2], broadcastBytes[3], broadcastBytes[4]);
    }
    
    if (!isFirstPositionUpdate) {
      // Resolver destinatários AOI sob mu_ (aoiGrid_ é mutável por outras threads),
      // depois LIBERAR mu_ e enviar: send() é bloqueante e não pode segurar mu_
      // (senão um cliente lento congela todas as threads e derruba conexões).
      // M2: sem eco para o próprio remetente (o cliente descartava o StateUpdate do próprio id).
      std::vector<uint32_t> moveRecipients = nearbyClientsSameLayerUnlocked(cid);
      relayFramesSent_ += moveRecipients.size();
      lastPlayerFrameMs_[f.playerId] = Umbra::Core::steadyNowMs();
      lock.unlock();
      for (uint32_t rcid : moveRecipients) {
        ws_.sendBinary(rcid, broadcastBytes);
      }
    }
  }

  // Trabalho de desconexao a ser executado FORA do mu_ (DB + broadcasts).
  struct DisconnectCleanup {
    bool hasPlayer = false;
    uint32_t playerId = 0;
    /** Canais: posição de saída (gravada antes de liberar a presença). */
    PlayerExitSnapshot exit;
    /** Ticket consumido (presença já deste servidor) mas o personagem nunca entrou: liberar. */
    uint32_t orphanTicketPlayerId = 0;
  };

  static PlayerExitSnapshot exitSnapshotOf(const PlayerStateNet& st) {
    PlayerExitSnapshot snap;
    const bool inInstance = st.instanceId != 0;
    snap.x = inInstance ? st.instExitX : st.x;
    snap.y = inInstance ? st.instExitY : st.y;
    snap.z = inInstance ? st.instExitZ : st.z;
    snap.yaw = st.yaw;
    snap.valid = (snap.x != 0.f || snap.y != 0.f || snap.z != 0.f);
    return snap;
  }

  // Fase 1 (sob mu_): apenas mutacoes em memoria. Rapido, nao bloqueia outros clientes.
  DisconnectCleanup handleClientDisconnect(uint32_t cid) {
    DisconnectCleanup cleanup;
    {
      std::lock_guard<std::mutex> lock(inboundMu_);
      pendingMoveByCid_.erase(cid);
    }
    belongsOkByCid_.erase(cid);
    pendingPresence_.erase(cid);
    lastChannelListReqMs_.erase(cid);
    lastChannelSwitchReqMs_.erase(cid);
    lastLeaveCheckReqMs_.erase(cid);
    lastArenaQueueReqMs_.erase(cid);
    lastVitalsReloadMs_.erase(cid);
    lastClientBroadcastMs_.erase(cid);
    lastPartyNoticeMs_.erase(cid);
    lastQuestMsgMs_.erase(cid);
    lastConsumableReqMs_.erase(cid);
    for (auto it = lastCompanionReqMs_.begin(); it != lastCompanionReqMs_.end();) {
      it = (it->first >> 32) == cid ? lastCompanionReqMs_.erase(it) : std::next(it);
    }
    lastLootReqMs_.erase(cid);
    lastDuelReqMs_.erase(cid);
    lastInstanceReqMs_.erase(cid);
    lastPlayerInfoMs_.erase(cid);
    lastEquipVisualMs_.erase(cid);
    lastSkillCastMs_.erase(cid);
    lastDashReqMs_.erase(cid);
    lastActionInputMs_.erase(cid);
    lastChannelAimMs_.erase(cid);
    lastTimeSyncReqMs_.erase(cid);
    lastSocialReqMs_.erase(cid);
    lastRespawnReqMs_.erase(cid);
    lastBuffNotifyMs_.erase(cid);
    lastBasicAttackMs_.erase(cid);
    lastForeignVitalsMs_.erase(cid);
    lastStanceMs_.erase(cid);
    transferFrozenCids_.erase(cid);
    uint32_t ticketPid = 0;
    if (auto tIt = ticketPlayerByCid_.find(cid); tIt != ticketPlayerByCid_.end()) {
      ticketPid = tIt->second;
      ticketPlayerByCid_.erase(tIt);
    }
    if (sessionAuthEnabled_) {
      sessionAuth_.onClientDisconnected(cid);
    }
    auto it = clientIdToPlayerId_.find(cid);
    if (it != clientIdToPlayerId_.end()) {
      uint32_t playerId = it->second;
      auto playerIt = players_.find(playerId);
      if (playerIt != players_.end() && shouldLingerUnlocked(cid, playerId, playerIt->second)) {
        // Rodada 27 (Z1): caiu em combate → o corpo fica no mundo (NPCs seguem atacando, pode
        // morrer) até o tag de combate vencer; a fase 2 (presença, grupo, aviso) fica adiada.
        DisconnectCleanup deferred;
        deferred.hasPlayer = true;
        deferred.playerId = playerId;
        deferred.exit = exitSnapshotOf(playerIt->second);
        aoiGrid_.removePlayer(cid);
        moveBudget_.erase(playerId);
        eraseClientMapUnlocked(cid);
        LingeringBody body;
        body.cid = cid;
        body.cleanup = deferred;
        body.hardDeadlineMs = Umbra::Core::epochNowMs() + kCombatLogoutMaxLingerMs;
        lingering_[playerId] = body;
        Umbra::Core::Logger::getInstance().info(
            "Player {} (client {}) caiu em combate: corpo fica no mundo até o combate acabar", playerId, cid);
        // O ticket deste personagem não é órfão: a presença sai junto com o corpo.
        if (ticketPid == playerId) ticketPid = 0;
      } else if (playerIt != players_.end()) {
        Umbra::Core::Logger::getInstance().info("Removing player {} (client {}) from players map", playerId, cid);
        cleanup.exit = exitSnapshotOf(playerIt->second);
        aoiGrid_.removePlayer(cid);
        removePlayerStateUnlocked(playerId);
        cleanup.hasPlayer = true;
        cleanup.playerId = playerId;
      }
      eraseClientMapUnlocked(cid);
    } else {
      Umbra::Core::Logger::getInstance().debug("Client {} disconnected but had no associated player", cid);
    }
    if (ticketPid != 0 && (!cleanup.hasPlayer || cleanup.playerId != ticketPid) &&
        findClientIdForPlayerUnlocked(ticketPid) == 0) {
      cleanup.orphanTicketPlayerId = ticketPid;
    }
    return cleanup;
  }

  // Fase 2 (SEM mu_): DB (sair de party / player_sessions) + broadcasts. Pode levar
  // centenas de ms / segundos no DB remoto sem travar as threads dos outros clientes.
  void finishClientDisconnect(uint32_t cid, const DisconnectCleanup& cleanup) {
    if (cleanup.orphanTicketPlayerId != 0 && presenceHooks_.release) {
      presenceHooks_.release(cleanup.orphanTicketPlayerId, PlayerExitSnapshot{});
    }
    if (cleanup.hasPlayer) {
      const uint32_t playerId = cleanup.playerId;

      // Roda na thread de limpeza: o mesmo personagem pode já ter voltado em outro client
      // (login duplicado / relog rápido). Nesse caso NÃO sair da party nem avisar
      // PlayerDisconnected — isso sumiria com o personagem recém-entrado para os outros.
      auto onlineAgain = [&]() {
        std::lock_guard<std::mutex> lock(mu_);
        return findClientIdForPlayerUnlocked(playerId) != 0;
      };
      if (onlineAgain()) {
        Umbra::Core::Logger::getInstance().info(
            "Player {} já reconectou em outro client: limpeza do client {} ignorada", playerId, cid);
        return;
      }

      if (playerGoneHook_) {
        try {
          playerGoneHook_(playerId);
        } catch (const std::exception& e) {
          Umbra::Core::Logger::getInstance().error("Exception in playerGoneHook for player {}: {}", playerId, e.what());
        }
      }

      // Canais: barreira de gravação + runtime state e só então libera current_server_id
      // (assíncrono, no worker do ChannelTransferService; em combate espera a marca vencer).
      if (presenceHooks_.release) {
        presenceHooks_.release(playerId, cleanup.exit);
      }

      // Membros do grupo lidos do cache ANTES de sair: o próximo refresh tira quem desconectou.
      const std::vector<uint32_t> partyMembersBefore = getPartyMembersCached(playerId);

      // Remover jogador do grupo no servidor (party_members no DB) e avisar os membros se estava em grupo
      uint32_t partyId = 0;
      if (onPlayerDisconnect_) {
        try {
          partyId = onPlayerDisconnect_(playerId);
        } catch (const std::exception& e) {
          Umbra::Core::Logger::getInstance().error("Exception in onPlayerDisconnect for player {}: {}", playerId, e.what());
        } catch (...) {
          Umbra::Core::Logger::getInstance().error("Unknown exception in onPlayerDisconnect for player {}", playerId);
        }
      }
      if (partyId > 0) {
        auto memberLeftMsg = encodePartyMemberLeft(partyId);
        {
          std::lock_guard<std::mutex> lock(mu_);
          sendPartyNoticeUnlocked(partyMembersBefore, 0, memberLeftMsg);
        }
        Umbra::Core::Logger::getInstance().info("Sent PartyMemberLeft for party {} (player {} disconnected, {} membros no cache)",
                                                partyId, playerId, partyMembersBefore.size());
      }

      // Reconectou enquanto o DB rodava: não anunciar desconexão de quem está online.
      if (onlineAgain()) {
        Umbra::Core::Logger::getInstance().info(
            "Player {} reconectou durante a limpeza do client {}: PlayerDisconnected suprimido",
            playerId, cid);
        return;
      }

      // Notificar todos os OUTROS clientes que este player desconectou
      // IMPORTANTE: Não fazer broadcast se não houver outros clients conectados
      // O WebSocketServer continua rodando mesmo sem clients
      try {
        auto disconnectMsg = encodePlayerDisconnected(playerId);
        // broadcastBinary é seguro mesmo sem clients (apenas não envia nada)
        ws_.broadcastBinary(disconnectMsg);
        Umbra::Core::Logger::getInstance().info("Broadcasted PlayerDisconnected message for player {} (if other clients exist)", playerId);
      } catch (const std::exception& e) {
        Umbra::Core::Logger::getInstance().error("Exception while broadcasting PlayerDisconnected for player {}: {}", playerId, e.what());
        // NÃO parar o servidor por causa de erro no broadcast
      } catch (...) {
        Umbra::Core::Logger::getInstance().error("Unknown exception while broadcasting PlayerDisconnected for player {}", playerId);
        // NÃO parar o servidor por causa de erro no broadcast
      }
    }

    // IMPORTANTE: O servidor WebSocket DEVE continuar rodando mesmo sem players
    Umbra::Core::Logger::getInstance().info("Client {} disconnected. Server continues running.", cid);
  }

  // Tipo do "outbox": pares (clientId, bytes) resolvidos sob mu_ para envio DEPOIS de liberar mu_.

  /** Resolve o clientId do playerId e enfileira no outbox (chamar sob mu_). Não envia nada. */
  // Mantém clientIdToPlayerId_ e o reverso playerIdToClientId_ em sincronia (1:1).
  void setClientPlayerMapUnlocked(uint32_t cid, uint32_t pid) {
    if (!lingering_.empty()) {
      auto lit = lingering_.find(pid);
      if (lit != lingering_.end()) {
        // Rodada 27: voltou antes do fim do combate. O estado vivo (HP, morte) está no
        // combate/DB; o registro antigo sai para a entrada seguir o caminho de player novo.
        Umbra::Core::Logger::getInstance().info(
            "Player {} reconectou (client {}): corpo deixado no client {} reassumido", pid, cid, lit->second.cid);
        removePlayerStateUnlocked(pid);
        lingering_.erase(lit);
      }
    }
    auto old = clientIdToPlayerId_.find(cid);
    if (old != clientIdToPlayerId_.end() && old->second != pid) {
      auto rev = playerIdToClientId_.find(old->second);
      if (rev != playerIdToClientId_.end() && rev->second == cid) {
        playerIdToClientId_.erase(rev);
      }
    }
    clientIdToPlayerId_[cid] = pid;
    playerIdToClientId_[pid] = cid;
  }

  void eraseClientMapUnlocked(uint32_t cid) {
    auto it = clientIdToPlayerId_.find(cid);
    if (it == clientIdToPlayerId_.end()) return;
    auto rev = playerIdToClientId_.find(it->second);
    if (rev != playerIdToClientId_.end() && rev->second == cid) {
      playerIdToClientId_.erase(rev);
    }
    clientIdToPlayerId_.erase(it);
  }

  uint32_t findClientIdForPlayerUnlocked(uint32_t playerId) const {
    auto it = playerIdToClientId_.find(playerId);
    return (it != playerIdToClientId_.end()) ? it->second : 0;
  }

  /** Etapa 4: camada do player (chamar sob mu_). */
  uint32_t layerOfPlayerUnlocked(uint32_t playerId) const {
    if (playerId == 0) return 0;
    auto it = players_.find(playerId);
    return it == players_.end() ? 0 : it->second.instanceId;
  }

  /**
   * Rodada 14 (X2): AOI só da mesma camada (mundo aberto x cópia de instância). O grid é só por
   * posição: sem o filtro, movimento, snapshot, chat local, buff, poção e vitals de uma camada
   * chegavam a quem estava na outra nas mesmas coordenadas. Sob mu_.
   */
  std::vector<uint32_t> nearbyClientsSameLayerUnlocked(uint32_t clientId) const {
    std::vector<uint32_t> out = aoiGrid_.getNearbyPlayers(clientId);
    const uint32_t myLayer = layerOfPlayerUnlocked(playerIdForClientUnlocked(clientId));
    out.erase(std::remove_if(out.begin(), out.end(),
                             [&](uint32_t c) { return layerOfPlayerUnlocked(playerIdForClientUnlocked(c)) != myLayer; }),
              out.end());
    return out;
  }

  /**
   * Rodada 6 (Z3): avisos do cliente que viram broadcast para a zone inteira (guilda, loja
   * pessoal) no máximo 1 a cada kClientBroadcastMinIntervalMs por conexão. Chamar com mu_ travado.
   */
  /** Limite genérico por conexão (rodada 8). Chamar com mu_ travado. */
  static bool allowRateUnlocked(std::unordered_map<uint32_t, int64_t>& lastByCid, uint32_t clientId,
                                int64_t minIntervalMs) {
    const int64_t nowMs = Umbra::Core::steadyNowMs();
    auto& last = lastByCid[clientId];
    if (last != 0 && nowMs - last < minIntervalMs) return false;
    last = nowMs;
    return true;
  }

  bool allowClientBroadcastUnlocked(uint32_t clientId) {
    const int64_t nowMs = Umbra::Core::steadyNowMs();
    auto& last = lastClientBroadcastMs_[clientId];
    if (last != 0 && nowMs - last < kClientBroadcastMinIntervalMs) return false;
    last = nowMs;
    return true;
  }

  uint32_t playerIdForClientUnlocked(uint32_t clientId) const {
    auto it = clientIdToPlayerId_.find(clientId);
    return (it != clientIdToPlayerId_.end()) ? it->second : 0;
  }

  // Remetente dos pedidos sociais (11/21/31): o player da conexão é autoritativo (o fromId do
  // payload só vale sem vínculo conexão->player, ex.: auth de sessão desligada). Preenche o nome
  // do personagem para o campo trailing; vazio se o servidor ainda não conhece o nome.
  // Chamar com mu_ travado.
  uint32_t socialSenderUnlocked(uint32_t clientId, uint32_t payloadFromId, std::string& outName) const {
    const uint32_t bound = playerIdForClientUnlocked(clientId);
    // Rodada 6 (Z2): com auth de sessão, sem vínculo não há remetente (antes valia o fromId do
    // pacote: convite/troca/amizade em nome de outro jogador). 0 = o chamador descarta.
    if (bound == 0 && sessionAuthEnabled_) {
      outName.clear();
      return 0;
    }
    const uint32_t senderId = bound != 0 ? bound : payloadFromId;
    if (bound != 0 && payloadFromId != bound) {
      Umbra::Core::Logger::getInstance().warn(
          "Pedido social com fromId {} diferente do player da conexao {} (client {}): usando o da conexao",
          payloadFromId, bound, clientId);
    }
    auto it = players_.find(senderId);
    outName = (it != players_.end()) ? it->second.characterName : std::string();
    return senderId;
  }

  // Aviso de party (opcodes 13/14/27) só para os membros do grupo (+ extraPlayerId).
  // Sem membros conhecidos (cache frio ou grupo recém-criado) cai no broadcast: o cliente
  // filtra pelo próprio CurrentPartyID. Chamar com mu_ travado (ordem mu_ -> partyCacheMu_).
  void sendPartyNoticeUnlocked(const std::vector<uint32_t>& members, uint32_t extraPlayerId,
                               const std::vector<uint8_t>& message, bool broadcastIfEmpty = true) {
    if (members.empty() && broadcastIfEmpty) {
      ws_.broadcastBinary(message);
      return;
    }
    std::unordered_set<uint32_t> sent;
    auto sendTo = [&](uint32_t playerId) {
      if (playerId == 0 || !sent.insert(playerId).second) return;
      const uint32_t targetClientId = findClientIdForPlayerUnlocked(playerId);
      if (targetClientId != 0) {
        ws_.sendBinary(targetClientId, message);
      }
    };
    for (uint32_t memberId : members) {
      sendTo(memberId);
    }
    sendTo(extraPlayerId);
  }

  void enqueueToPlayerUnlocked(uint32_t playerId, const std::vector<uint8_t>& message, Outbox& outbox) {
    const uint32_t cid = findClientIdForPlayerUnlocked(playerId);
    if (cid != 0) {
      outbox.emplace_back(cid, message);
      return;
    }
    Umbra::Core::Logger::getInstance().warn("Player {} not found online, cannot send message", playerId);
  }

  /** Enfileira tudo do outbox. Agrupa por cid para uma única aquisição de lock por
   *  cliente (a writer thread do WS coalesce os frames num único send()).
   *  Pode ser chamado fora do mu_ pois o envio é assíncrono. */
  void flushOutbox(const Outbox& outbox) {
    if (outbox.empty()) return;
    // Agrupa preservando a ordem de chegada por cliente.
    std::unordered_map<uint32_t, std::vector<const std::vector<uint8_t>*>> byCid;
    std::vector<uint32_t> order;
    order.reserve(outbox.size());
    for (const auto& entry : outbox) {
      if (isVirtualClientId(entry.first)) continue;  // bot (etapa D): sem conexão
      auto it = byCid.find(entry.first);
      if (it == byCid.end()) {
        order.push_back(entry.first);
        byCid[entry.first].push_back(&entry.second);
      } else {
        it->second.push_back(&entry.second);
      }
    }
    for (uint32_t cid : order) {
      ws_.sendBinaryBatch(cid, byCid[cid]);
    }
  }

  // Enviar mensagem para um jogador específico (por PlayerID) - versão sem lock (chamada com lock já adquirido)
  void applyRespawnSuccessUnlocked(uint32_t playerId, const PlayerRespawnPayload& payloadIn,
                                   Outbox& outbox) {
    // Etapa 4: morreu dentro da instância → renasce na entrada da cópia, não no spawn da zone.
    PlayerRespawnPayload payload = payloadIn;
    auto it = players_.find(playerId);
    if (it != players_.end() && it->second.instanceId != 0) {
      payload.x = it->second.instEntryX;
      payload.y = it->second.instEntryY;
      payload.z = it->second.instEntryZ;
      payload.yaw = it->second.instEntryYaw;
    }
    if (it != players_.end()) {
      it->second.isDead = false;
      it->second.x = payload.x;
      it->second.y = payload.y;
      it->second.z = payload.z;
      it->second.yaw = payload.yaw;
      armPositionGuardUnlocked(playerId, payload.x, payload.y, payload.z);
    } else {
      PlayerStateNet stub;
      stub.playerId = playerId;
      stub.isDead = false;
      stub.x = payload.x;
      stub.y = payload.y;
      stub.z = payload.z;
      stub.yaw = payload.yaw;
      players_[playerId] = stub;
      armPositionGuardUnlocked(playerId, payload.x, payload.y, payload.z);
    }
    lastKnownHealth_[playerId] = payload.currentHealth;

    PlayerVitalsPayload vitals;
    vitals.playerId = playerId;
    vitals.currentHealth = payload.currentHealth;
    vitals.maxHealth = std::max(1, payload.maxHealth);
    vitals.currentMana = payload.currentMana;
    vitals.maxMana = std::max(1, payload.maxMana);
    vitals.sourcePlayerId = playerId;
    vitals.reason = 0;
    handleVitalsBroadcastUnlocked(playerId, vitals, playerId, /*delta*/ 0, /*triggerDeath*/ false,
                                  false, false, outbox);

    auto respawnPkt = encodePlayerRespawnedNotify(payload);
    std::unordered_set<uint32_t> recipients;
    collectVitalsRecipientsUnlocked(playerId, recipients);
    for (uint32_t rid : recipients) {
      enqueueToPlayerUnlocked(rid, respawnPkt, outbox);
    }
  }

  void sendToPlayerUnlocked(uint32_t playerId, const std::vector<uint8_t>& message) {
    // Encontrar clientId associado ao playerId
    for (const auto& [cid, pid] : clientIdToPlayerId_) {
      if (pid == playerId) {
        if (isVirtualClientId(cid)) return;  // bot (etapa D): sem conexão
        ws_.sendBinary(cid, message);
        Umbra::Core::Logger::getInstance().debug("Sent message to player {} (client {})", playerId, cid);
        return;
      }
    }
    Umbra::Core::Logger::getInstance().warn("Player {} not found online, cannot send message", playerId);
  }

  /** Broadcast para jogadores próximos (AOI) em vez de todos. Usa SpatialGrid. */
  void broadcastToNearby(uint32_t sourceClientId, const std::vector<uint8_t>& data) {
    auto nearby = nearbyClientsSameLayerUnlocked(sourceClientId);
    for (uint32_t nearbyClientId : nearby) {
      ws_.sendBinary(nearbyClientId, data);
    }
    ws_.sendBinary(sourceClientId, data);
  }

  // Lê os membros de party do cache (sem MySQL). Retorna vazio se ainda não
  // aquecido; refreshPartyCache() popula fora do mu_.
  std::vector<uint32_t> getPartyMembersCached(uint32_t playerId) {
    std::lock_guard<std::mutex> lock(partyCacheMu_);
    auto it = partyCache_.find(playerId);
    if (it == partyCache_.end()) return {};
    return it->second.members;
  }

  /** Rodada 33 (Z1): cache e, se vazio, o banco. Chamar FORA do mu_ (pode ir ao MySQL). */
  std::vector<uint32_t> partyMembersForNotice(uint32_t playerId) {
    std::vector<uint32_t> members = getPartyMembersCached(playerId);
    if (members.empty() && resolvePartyMembers_) {
      try {
        members = resolvePartyMembers_(playerId);
      } catch (...) {
        members.clear();
      }
    }
    return members;
  }

 public:
  // Reabastece o cache de party dos jogadores online. Chamado pelo tick da zone
  // (throttle interno ~1s). Faz os SELECTs FORA do mu_ e sem segurar partyCacheMu_
  // durante o MySQL, então nunca bloqueia o hot path de vitals nem o combat worker.
  void refreshPartyCache() {
    if (!resolvePartyMembers_) return;
    const auto now = std::chrono::steady_clock::now();
    if (now < nextPartyRefresh_) return;
    nextPartyRefresh_ = now + std::chrono::milliseconds(kPartyCacheTtlMs);

    std::vector<uint32_t> onlinePids;
    {
      std::lock_guard<std::mutex> lock(mu_);
      onlinePids.reserve(clientIdToPlayerId_.size());
      for (const auto& [cid, pid] : clientIdToPlayerId_) {
        if (pid > 0) onlinePids.push_back(pid);
      }
    }

    // SELECTs sem nenhum lock desta classe.
    std::unordered_map<uint32_t, std::vector<uint32_t>> fresh;
    fresh.reserve(onlinePids.size());
    for (uint32_t pid : onlinePids) {
      fresh[pid] = resolvePartyMembers_(pid);
    }

    const auto expiresAt = std::chrono::steady_clock::now() +
                           std::chrono::milliseconds(kPartyCacheTtlMs * 2);
    std::lock_guard<std::mutex> lock(partyCacheMu_);
    partyCache_.clear();  // remove jogadores que saíram
    for (auto& [pid, members] : fresh) {
      partyCache_[pid] = PartyCacheEntry{std::move(members), expiresAt};
    }
  }

 private:
  void collectVitalsRecipientsUnlocked(uint32_t targetPlayerId,
                                         std::unordered_set<uint32_t>& recipients) {
    // Party via cache (mutex próprio), NUNCA MySQL aqui: esta função roda sob mu_
    // e todo dano/DOT/regen passa por ela. O cache é reabastecido por
    // refreshPartyCache() fora do mu_. Miss = party ainda entra pelo AOI se perto.
    for (uint32_t memberId : getPartyMembersCached(targetPlayerId)) {
      recipients.insert(memberId);
    }
    recipients.insert(targetPlayerId);

    const uint32_t targetClientId = findClientIdForPlayerUnlocked(targetPlayerId);
    if (targetClientId == 0 && lingering_.count(targetPlayerId) > 0) {
      // Rodada 27: corpo sem client (caiu em combate). Quem está perto vê o dano e a morte.
      auto tit = players_.find(targetPlayerId);
      if (tit != players_.end()) {
        constexpr float kR2 = 8000.f * 8000.f;
        for (const auto& [ocid, opid] : clientIdToPlayerId_) {
          (void)ocid;
          if (recipients.size() >= kMaxVitalsRecipients) break;
          auto oit = players_.find(opid);
          if (oit == players_.end() || oit->second.instanceId != tit->second.instanceId) continue;
          const float dx = oit->second.x - tit->second.x;
          const float dy = oit->second.y - tit->second.y;
          if (dx * dx + dy * dy <= kR2) recipients.insert(opid);
        }
      }
    }
    if (targetClientId > 0) {
      auto nearbyClientIds = nearbyClientsSameLayerUnlocked(targetClientId);
      // Cap de fan-out: em altíssima densidade (100+ na mesma célula), limitar quantos
      // vizinhos recebem vitals evita O(N^2) por evento. Party + próprio já entraram.
      for (uint32_t nearbyCid : nearbyClientIds) {
        if (recipients.size() >= kMaxVitalsRecipients) break;
        auto pidIt = clientIdToPlayerId_.find(nearbyCid);
        if (pidIt != clientIdToPlayerId_.end()) {
          recipients.insert(pidIt->second);
        }
      }
    }
  }

  // Preenche o outbox (sob mu_); os envios de rede acontecem depois via flushOutbox, FORA do mu_.
  // Assim um send() bloqueante para um cliente lento nunca congela as demais threads.
  void handleVitalsBroadcastUnlocked(uint32_t targetPlayerId, const PlayerVitalsPayload& payload,
                                     uint32_t sourcePlayerId, int32_t delta, bool triggerDeath,
                                     bool isCrit, bool isDouble, Outbox& outbox) {
    // Supressão de vitals redundantes: o caminho delta=0 (regen/sync de mana) era
    // 100% do tráfego de vitals e enchia o buffer do cliente (cascata). Só enviamos
    // opcode 87 com delta=0 quando (a) HP/MP mudaram desde o último broadcast E
    // (b) passou a janela de throttle (~15Hz). Dano/heal/morte/miss sempre passam.
    const bool isMiss = (payload.reason == 6);  // CombatReason::Miss
    bool sendVitals = true;
    if (delta == 0 && !triggerDeath && !isMiss) {
      auto& st = vitalsBcast_[targetPlayerId];
      const int64_t now = Umbra::Core::steadyNowMs();
      const bool changed =
          (st.hp != payload.currentHealth) || (st.mp != payload.currentMana);
      if (!changed || (now - st.lastMs < kVitalsThrottleMs)) {
        sendVitals = false;
      } else {
        st.hp = payload.currentHealth;
        st.mp = payload.currentMana;
        st.lastMs = now;
      }
      if (!sendVitals) {
        return;  // nada mudou / dentro do throttle: não gera tráfego nem log
      }
    } else {
      auto& st = vitalsBcast_[targetPlayerId];
      st.hp = payload.currentHealth;
      st.mp = payload.currentMana;
      st.lastMs = Umbra::Core::steadyNowMs();
    }

    auto outMsg = encodePlayerVitalsUpdate(MovementMsgType::PlayerVitalsUpdate, payload);
    std::unordered_set<uint32_t> recipients;
    collectVitalsRecipientsUnlocked(targetPlayerId, recipients);
    for (uint32_t rid : recipients) {
      enqueueToPlayerUnlocked(rid, outMsg, outbox);
    }

    if (delta != 0) {
      CombatEventPayload combat;
      combat.targetId = targetPlayerId;
      combat.sourceId = sourcePlayerId;
      combat.delta = delta;
      combat.reason = payload.reason;
      combat.isCrit = isCrit ? 1 : 0;
      combat.isDouble = isDouble ? 1 : 0;
      // F1: tremor/hit-stop do golpe em resolução (ImpactFeelScope no CombatCoreEngine); só em dano.
      if (delta < 0) {
        const ImpactFeel& feel = currentImpactFeel();
        combat.impactShakeTenths = feel.shakeTenths;
        combat.hitStopMs = feel.hitStopMs;
        combat.impactFlags = feel.flags;
        combat.positionFlag = feel.position;  // A6: costas/flanco
      }
      auto combatPkt = encodeCombatEventNotify(combat);
      for (uint32_t rid : recipients) {
        enqueueToPlayerUnlocked(rid, combatPkt, outbox);
      }
    }

    if (triggerDeath) {
      auto pit = players_.find(targetPlayerId);
      if (pit != players_.end() && !pit->second.isDead) {
        pit->second.isDead = true;
        PlayerDeathPayload death;
        death.playerId = targetPlayerId;
        death.killerId = sourcePlayerId;
        death.reason = payload.reason;
        auto deathPkt = encodePlayerDeathNotify(death);
        for (uint32_t rid : recipients) {
          enqueueToPlayerUnlocked(rid, deathPkt, outbox);
        }
        Umbra::Core::Logger::getInstance().info("Player {} died (killer={})", targetPlayerId, sourcePlayerId);
      }
    }

    Umbra::Core::Logger::getInstance().debug(
        "VitalsUpdate target={} delta={} -> {} recipients",
        targetPlayerId, delta, recipients.size());
  }

  Umbra::Network::WebSocketServer ws_;
  mutable std::mutex mu_;
  std::unordered_map<uint32_t, PlayerStateNet> players_;
  std::unordered_map<uint32_t, uint32_t> clientIdToPlayerId_;
  /** Mapa reverso playerId -> clientId (1:1). Evita varredura O(clientes) no hot path
   *  (enqueueToPlayerUnlocked / collectVitalsRecipientsUnlocked). Mantido em sincronia
   *  com clientIdToPlayerId_ via setClientPlayerMapUnlocked/eraseClientMapUnlocked. */
  std::unordered_map<uint32_t, uint32_t> playerIdToClientId_;
  /** Arena, etapa D: bots na zone (playerId -> cid virtual >= kVirtualClientBase). */
  std::unordered_map<uint32_t, uint32_t> virtualCidByPlayer_;
  uint32_t nextVirtualCid_ = kVirtualClientBase + 1;
  /** Rate-limit opcode 108 (NpcBuffSnapshotRequest) por client. */
  std::unordered_map<uint32_t, int64_t> lastNpcBuffSnapMsByClient_;
  std::unordered_map<uint32_t, std::deque<std::chrono::steady_clock::time_point>> chatMessageHistoryByPlayer_;
  std::function<uint32_t(uint32_t)> onPlayerDisconnect_;
  std::function<std::vector<uint32_t>(uint32_t)> resolvePartyMembers_;
  std::function<std::vector<uint32_t>(uint32_t)> resolveGuildMembers_;

  /** Cache de membros da guilda por jogador (chat 120): evita uma consulta ao banco por mensagem. Sob mu_. */
  struct GuildMembersCacheEntry {
    std::vector<uint32_t> members;
    std::chrono::steady_clock::time_point fetchedAt;
  };
  std::unordered_map<uint32_t, GuildMembersCacheEntry> guildMembersCache_;
  // Rodada 33: 30 s -> 10 s (o 81 do cliente não limpa mais o cache; o reabastecimento é fora do mu_).
  static constexpr std::chrono::seconds kGuildMembersCacheTtl{10};

  /** Membros da guilda do remetente (com cache de 30 s). Chamar com mu_ travado. */
  bool guildMembersCacheFreshUnlocked(uint32_t playerId) const {
    auto it = guildMembersCache_.find(playerId);
    return it != guildMembersCache_.end() &&
           std::chrono::steady_clock::now() - it->second.fetchedAt < kGuildMembersCacheTtl;
  }

  std::vector<uint32_t> getGuildMembersCachedUnlocked(uint32_t playerId) {
    const auto now = std::chrono::steady_clock::now();
    auto it = guildMembersCache_.find(playerId);
    if (it != guildMembersCache_.end() && now - it->second.fetchedAt < kGuildMembersCacheTtl) {
      return it->second.members;
    }
    std::vector<uint32_t> members;
    if (resolveGuildMembers_) {
      try {
        members = resolveGuildMembers_(playerId);
      } catch (...) {
        members.clear();
      }
    }
    guildMembersCache_[playerId] = GuildMembersCacheEntry{members, now};
    return members;
  }

  // Cache de membros de party (mutex próprio, fora do mu_). Evita 2 SELECTs sob
  // mu_ a cada broadcast de vitals/dano/DOT. Reabastecido por refreshPartyCache().
  struct PartyCacheEntry {
    std::vector<uint32_t> members;
    std::chrono::steady_clock::time_point expiresAt;
  };
  mutable std::mutex partyCacheMu_;
  std::unordered_map<uint32_t, PartyCacheEntry> partyCache_;
  std::chrono::steady_clock::time_point nextPartyRefresh_{};
  static constexpr int kPartyCacheTtlMs = 1000;
  std::function<bool(uint32_t, uint32_t, const std::string&, bool, PlayerRespawnPayload&)> respawnHandler_;
  std::unordered_map<uint32_t, int32_t> lastKnownHealth_;
  // Baseline do último broadcast de vitals por jogador: suprime opcode 87 redundante
  // (delta=0 sem mudança real) e aplica throttle a mudanças de regen/mana.
  struct VitalsBcastState {
    int32_t hp = INT32_MIN;
    int32_t mp = INT32_MIN;
    int64_t lastMs = 0;
  };
  std::unordered_map<uint32_t, VitalsBcastState> vitalsBcast_;
  static constexpr int64_t kVitalsThrottleMs = 66;  // ~15Hz para vitals sem dano
  // Cap de destinatários de vitals por evento (bound do fan-out em alta densidade).
  static constexpr size_t kMaxVitalsRecipients = 60;
  std::unordered_map<uint32_t, std::chrono::steady_clock::time_point> respawnCooldownUntil_;
  uint32_t zoneId_ = 1;
  SpatialGrid aoiGrid_{10000.0f};
  /** Jogadores com loja pessoal aberta: bloqueia MoveUpdate. Par = (shop_id, nome UTF-8). */
  std::unordered_map<uint32_t, std::pair<uint32_t, std::string>> personalShopOpenByPlayerId_;
  uint64_t moveUpdateCount_ = 0;

  /** Posição autoritativa (respawn/teleporte) aguardando confirmação do cliente (sob mu_). */
  struct PositionGuard {
    float x = 0.f, y = 0.f, z = 0.f;
    int64_t untilMs = 0;
    /** 0 = trava normal (kPositionGuardRadius). > 0 = deslize com varredura (aceita só a kSweepArriveRadius do destino). */
    float radius = 0.f;
    /** M3: início do deslize (posição da zone antes do teleporte) e hora em que a trava foi armada. */
    float startX = 0.f, startY = 0.f;
    int64_t armedMs = 0;
  };
  std::unordered_map<uint32_t, PositionGuard> positionGuards_;
  /** Raio (uu) para considerar que o cliente já aplicou a posição autoritativa. */
  static constexpr float kPositionGuardRadius = 500.0f;
  /** Trava de deslize: o cliente só "chegou" a menos disto do destino (uu). */
  static constexpr float kSweepArriveRadius = 120.0f;
  /**
   * M3: o cliente parou antes do destino (parede/vão que a zone não conhece). Ponto no corredor do deslize
   * (até kSweepArriveRadius da reta início→destino) é aceito depois disso: os moves de antes do deslize já
   * chegaram e o cliente não manda move no meio do deslize. Antes: recusa por 3 s e o player congelado
   * para os outros.
   */
  static constexpr int64_t kSweepStopMinAgeMs = 300;
  /** Janela máx. ignorando moves obsoletos (latência + cliente processar o 91/StateUpdate). */
  static constexpr int64_t kPositionGuardMs = 3000;
  /** Etapa 4: entrada em instância espera o level carregar (cliente tem timeout de 20 s). */
  static constexpr int64_t kInstanceEntryGuardMs = 30000;
  /**
   * M2: correção autoritativa (123) por dessincronia. Antes: 30 recusas seguidas (~1,5 s a 20/s), com o
   * player congelado para os outros e depois um salto. Agora: kDesyncMinRejects recusas na mesma sequência
   * e ao menos kDesyncMinMs desde a primeira (um frame ruim isolado não corrige), no máximo 1 correção a
   * cada kDesyncCorrectionIntervalMs (moves ainda em trânsito não disparam outra).
   */
  static constexpr uint32_t kDesyncMinRejects = 3;
  static constexpr int64_t kDesyncMinMs = 250;
  static constexpr int64_t kDesyncCorrectionIntervalMs = 500;
  struct DesyncState {
    int64_t teleportStreakStartMs = 0;
    int64_t budgetStreakStartMs = 0;
    int64_t lastCorrectionMs = 0;
  };
  std::unordered_map<uint32_t, DesyncState> desyncState_;

  /** streakCount = recusas seguidas daquele tipo (1 = começou agora). Chamar sob mu_. */
  bool shouldCorrectDesyncUnlocked(uint32_t playerId, uint32_t streakCount, bool budgetStreak) {
    const int64_t nowMs = Umbra::Core::steadyNowMs();
    DesyncState& ds = desyncState_[playerId];
    int64_t& startMs = budgetStreak ? ds.budgetStreakStartMs : ds.teleportStreakStartMs;
    if (streakCount <= 1 || startMs == 0) startMs = nowMs;
    if (streakCount < kDesyncMinRejects || nowMs - startMs < kDesyncMinMs) return false;
    if (ds.lastCorrectionMs != 0 && nowMs - ds.lastCorrectionMs < kDesyncCorrectionIntervalMs) return false;
    ds.lastCorrectionMs = nowMs;
    startMs = 0;
    return true;
  }
  /** playerId → recusas seguidas por "teleport distance too high" (sob mu_). */
  std::unordered_map<uint32_t, uint32_t> teleportRejectStreak_;
  /** Rodada 6 (Z4): orçamento de distância horizontal (uu) pelo relógio do servidor (sob mu_). */
  struct MoveBudget {
    float budget = 0.f;
    int64_t lastMs = 0;
    uint32_t rejects = 0;
  };
  std::unordered_map<uint32_t, MoveBudget> moveBudget_;
  /** Rajada máxima acumulada (s de corrida na velocidade permitida): cobre lag e pacotes em lote. */
  static constexpr float kMoveBudgetBurstSec = 1.5f;
  /** Folga na recarga do orçamento (jitter de rede e de timer). */
  static constexpr float kMoveBudgetSlack = 1.2f;
  /** |x|, |y|, |z| acima disso é lixo (o mundo tem 8 km = 800.000 uu). */
  static constexpr float kMaxWorldCoord = 2000000.f;

  /** Arma a trava de posição (chamar sob mu_). Não mexe em tsMs (relógio do cliente). */
  void armPositionGuardUnlocked(uint32_t playerId, float x, float y, float z, float radius = 0.f,
                                int64_t durationMs = kPositionGuardMs) {
    const int64_t nowMs = Umbra::Core::steadyNowMs();
    positionGuards_[playerId] = PositionGuard{x, y, z, nowMs + durationMs, radius, x, y, nowMs};
    moveBudget_.erase(playerId);  // posição dada pelo servidor: orçamento recomeça cheio
  }

  /** M3: ponto no trajeto do deslize (parou em parede/vão), depois que os moves em trânsito chegaram. */
  static bool isSweepStopPoint(const PositionGuard& g, float x, float y) {
    if (Umbra::Core::steadyNowMs() - g.armedMs < kSweepStopMinAgeMs) return false;
    const float sx = g.x - g.startX;
    const float sy = g.y - g.startY;
    const float len2 = sx * sx + sy * sy;
    if (len2 < 1.f) return false;
    const float px = x - g.startX;
    const float py = y - g.startY;
    const float t = (px * sx + py * sy) / len2;
    if (t * std::sqrt(len2) < -kSweepArriveRadius || t > 1.f) return false;
    const float cx = px - sx * t;
    const float cy = py - sy * t;
    return cx * cx + cy * cy <= kSweepArriveRadius * kSweepArriveRadius;
  }

  // ---- Limpeza de disconnect (fase 2) fora do loop/threads de rede ----
  struct PendingDisconnect {
    uint32_t cid = 0;
    DisconnectCleanup cleanup;
  };
  std::mutex cleanupMu_;
  std::condition_variable cleanupCv_;
  std::deque<PendingDisconnect> cleanupQueue_;
  bool cleanupStop_ = false;
  std::thread cleanupThread_;

  void startCleanupWorker() {
    if (cleanupThread_.joinable()) return;
    {
      std::lock_guard<std::mutex> lk(cleanupMu_);
      cleanupStop_ = false;
    }
    cleanupThread_ = std::thread([this] {
      while (true) {
        PendingDisconnect job;
        {
          std::unique_lock<std::mutex> lk(cleanupMu_);
          cleanupCv_.wait(lk, [this] { return cleanupStop_ || !cleanupQueue_.empty(); });
          if (cleanupQueue_.empty()) break;  // stop pedido e fila drenada
          job = std::move(cleanupQueue_.front());
          cleanupQueue_.pop_front();
        }
        finishClientDisconnect(job.cid, job.cleanup);
      }
    });
  }

  void stopCleanupWorker() {
    {
      std::lock_guard<std::mutex> lk(cleanupMu_);
      cleanupStop_ = true;
    }
    cleanupCv_.notify_all();
    if (cleanupThread_.joinable()) cleanupThread_.join();  // drena o que falta antes de sair
  }

  void enqueueDisconnectCleanup(uint32_t cid, const DisconnectCleanup& cleanup) {
    {
      std::lock_guard<std::mutex> lk(cleanupMu_);
      cleanupQueue_.push_back(PendingDisconnect{cid, cleanup});
    }
    cleanupCv_.notify_one();
  }

  float maxSpeed_ = 1200.0f;
  float maxTeleportDist_ = 3000.0f;
  uint32_t maxDelayMs_ = 300;
  size_t chatMaxMessageLength_ = 500;
  uint32_t chatRateLimitPerMinute_ = 30;
  CombatCoreEngine* combatCoreEngine_ = nullptr;
  LootService* lootService_ = nullptr;
  std::function<void(uint32_t, const CompanionRequestPayload&)> companionRequestHandler_;
  std::function<void(uint32_t)> playerGoneHook_;
  std::function<void(uint32_t, const ConsumableUseRequestPayload&)> consumableUseHandler_;
  std::function<void(uint32_t, const ElementalRulesSetPayload&)> elementalRulesHandler_;
  std::function<void(uint32_t, uint32_t)> questStateChangedHandler_;
  std::function<void(uint32_t, uint32_t, uint32_t)> questInteractHandler_;
  std::function<void(uint32_t, uint32_t, uint8_t, uint8_t)> instanceEnterHandler_;
  std::function<void(uint32_t)> instanceLeaveHandler_;
  std::function<void(uint32_t, uint32_t)> duelRequestHandler_;
  std::function<void(uint32_t, uint8_t, uint32_t)> duelResponseHandler_;
  int64_t lastVitalsIgnoreLogMs_ = 0;
  MovementSessionAuth sessionAuth_;
  bool sessionAuthEnabled_ = false;

  struct InboundMsg {
    uint32_t cid = 0;
    std::vector<uint8_t> data;
  };
  std::mutex inboundMu_;
  std::deque<InboundMsg> inboundQueue_;
  std::unordered_map<uint32_t, std::vector<uint8_t>> pendingMoveByCid_;
  /** cid -> playerId já validado (evita MySQL a cada PlayerInfoUpdate). */
  std::unordered_map<uint32_t, uint32_t> belongsOkByCid_;

  // ---- Canais (Fase 1) ----
  PresenceHooks presenceHooks_;
  /** Todos sob mu_. */
  std::unordered_map<uint32_t, uint32_t> ticketPlayerByCid_;  // cid -> player do ticket consumido no 109
  // Limite dos pedidos de canal por client (141 / 143), sob mu_.
  std::unordered_map<uint32_t, int64_t> lastChannelListReqMs_;
  std::unordered_map<uint32_t, int64_t> lastChannelSwitchReqMs_;
  static constexpr int64_t kChannelListMinIntervalMs = 1500;
  static constexpr int64_t kChannelSwitchMinIntervalMs = 1500;
  std::unordered_map<uint32_t, int64_t> lastLeaveCheckReqMs_;
  static constexpr int64_t kLeaveCheckMinIntervalMs = 1000;
  /** Arena, etapa C: 151 por client (sob mu_). */
  std::unordered_map<uint32_t, int64_t> lastArenaQueueReqMs_;
  static constexpr int64_t kArenaQueueMinIntervalMs = 300;
  std::function<void(uint32_t, const ArenaQueueRequestPayload&)> arenaQueueHook_;
  /** cid → último reload de stats pedido pelo 86 (rodada 6, Z1; sob mu_). */
  std::unordered_map<uint32_t, int64_t> lastVitalsReloadMs_;
  static constexpr int64_t kVitalsReloadMinIntervalMs = 1000;
  /** cid → último aviso do cliente repassado em broadcast (rodada 6, Z3; sob mu_). */
  std::unordered_map<uint32_t, int64_t> lastClientBroadcastMs_;
  static constexpr int64_t kClientBroadcastMinIntervalMs = 250;
  /** Rodada 33 (Z1): avisos de grupo vindos do cliente (13/14), 1 por segundo por conexão. */
  static constexpr int64_t kPartyNoticeMinIntervalMs = 1000;
  std::unordered_map<uint32_t, int64_t> lastPartyNoticeMs_;
  /** Rodada 8 (Q1): QuestStateChanged/QuestInteract (131/132) por conexão. Sob mu_. */
  std::unordered_map<uint32_t, int64_t> lastQuestMsgMs_;
  static constexpr int64_t kQuestMsgMinIntervalMs = 150;
  /** Rodada 8 (C3/P1): consumível/elemental (127/129) e companheiro (124) por conexão. Sob mu_. */
  std::unordered_map<uint32_t, int64_t> lastConsumableReqMs_;
  std::unordered_map<uint64_t, int64_t> lastCompanionReqMs_;  // chave: (cid << 32) | companionId
  static constexpr int64_t kConsumableReqMinIntervalMs = 100;
  static constexpr int64_t kCompanionReqMinIntervalMs = 500;
  std::unordered_map<uint32_t, int64_t> lastLootReqMs_;  // 113/114
  static constexpr int64_t kLootReqMinIntervalMs = 80;
  std::unordered_map<uint32_t, int64_t> lastDuelReqMs_;  // 141 (pedido de duelo)
  static constexpr int64_t kDuelReqMinIntervalMs = 2000;
  std::unordered_map<uint32_t, int64_t> lastInstanceReqMs_;  // 134/136
  static constexpr int64_t kInstanceReqMinIntervalMs = 250;
  std::unordered_map<uint32_t, int64_t> lastPlayerInfoMs_;  // 4 (PlayerInfoUpdate)
  static constexpr int64_t kPlayerInfoMinIntervalMs = 1000;
  std::unordered_map<uint32_t, int64_t> lastEquipVisualMs_;  // 117 (visual de equipamento)
  static constexpr int64_t kEquipVisualMinIntervalMs = 200;
  /** Rodada 12 (Q1/Q2): o que entra na fila global do combate e broadcasts de postura. Sob mu_. */
  std::unordered_map<uint32_t, int64_t> lastSkillCastMs_;
  std::unordered_map<uint32_t, int64_t> lastBasicAttackMs_;
  std::unordered_map<uint32_t, int64_t> lastForeignVitalsMs_;
  std::unordered_map<uint32_t, int64_t> lastStanceMs_;
  static constexpr int64_t kSkillCastMinIntervalMs = 60;
  /** Opcode 149: o cooldown real fica no CombatCoreEngine; aqui só corta rajada. */
  std::unordered_map<uint32_t, int64_t> lastDashReqMs_;
  std::unordered_map<uint32_t, int64_t> lastActionInputMs_;  // 164 "liga" (corrida/guarda)
  static constexpr int64_t kActionInputMinIntervalMs = 60;
  std::unordered_map<uint32_t, int64_t> lastChannelAimMs_;  // 169 mira do feixe (~10 Hz no cliente)
  static constexpr int64_t kChannelAimMinIntervalMs = 40;
  static constexpr int64_t kDashReqMinIntervalMs = 150;
  /** Opcode 160: o cliente manda ~1 Hz; o limite só corta abuso. */
  std::unordered_map<uint32_t, int64_t> lastTimeSyncReqMs_;
  static constexpr int64_t kTimeSyncReqMinIntervalMs = 200;

  /**
   * M0 da movimentação: contadores por player para o comando de admin move_stats (sob mu_).
   * Só contam; não mudam nenhuma decisão de validação.
   */
  struct MoveStats {
    uint64_t accepted = 0;
    uint64_t rejBlocked = 0;   // loja aberta, morto, STUN/ROOT
    uint64_t rejBadCoord = 0;  // NaN/Inf ou fora do mundo
    uint64_t rejGuard = 0;     // move obsoleto durante a trava pós teleporte/respawn
    uint64_t rejTeleport = 0;  // distância acima de maxTeleportDist_
    uint64_t rejBudget = 0;    // orçamento de distância pelo relógio do servidor
    uint64_t rejSpeed = 0;     // velocidade pelo tsMs do cliente
    uint64_t corrDesync = 0;   // 123 após recusas seguidas por teleporte
    uint64_t corrBudget = 0;   // 123 após recusas seguidas por orçamento
    uint64_t corrAnchor = 0;   // 123 do 1º move longe da posição salva
    uint64_t teleports = 0;    // 123 autoritativo (skill, respawn, repulsão)
    int64_t lastAcceptMs = 0;
    int64_t maxGapMs = 0;      // maior intervalo entre dois moves aceitos ANDANDO (relógio do servidor, < 2 s)
    uint64_t gapsOver250 = 0;  // intervalos andando entre 250 ms e 2 s (rajada/lag de chegada)
    bool lastMoving = false;   // último move aceito tinha velocidade (parado, o M1 manda heartbeat de ~2/s)
  };
  std::unordered_map<uint32_t, MoveStats> moveStats_;
  /** M2: último frame de movimento repassado de cada player (move ou snapshot), sob mu_. */
  std::unordered_map<uint32_t, int64_t> lastPlayerFrameMs_;
  static constexpr int64_t kSnapshotSkipMs = 450;
  uint64_t relayFramesSent_ = 0;
  uint64_t snapshotFramesSent_ = 0;
  int64_t moveStatsSinceMs_ = Umbra::Core::steadyNowMs();

  /** Teto de jogadores em move_stats: acima disso, quem já saiu é descartado. */
  static constexpr size_t kMoveStatsMaxPlayers = 512;

  MoveStats& moveStatsUnlocked(uint32_t playerId) {
    if (moveStats_.size() >= kMoveStatsMaxPlayers && moveStats_.find(playerId) == moveStats_.end()) {
      for (auto it = moveStats_.begin(); it != moveStats_.end();) {
        it = players_.count(it->first) == 0 ? moveStats_.erase(it) : std::next(it);
      }
    }
    return moveStats_[playerId];
  }

  void noteMoveAcceptedUnlocked(uint32_t playerId, float speed) {
    MoveStats& s = moveStatsUnlocked(playerId);
    ++s.accepted;
    const int64_t nowMs = Umbra::Core::steadyNowMs();
    const bool moving = speed > 1.f;
    // Só conta intervalo entre dois moves andando: o heartbeat parado (500 ms) não é atraso de rede.
    if (s.lastAcceptMs != 0 && moving && s.lastMoving) {
      const int64_t gap = nowMs - s.lastAcceptMs;
      // Acima de 2 s é parada (o cliente não manda move parado), não atraso de rede.
      if (gap < 2000) {
        if (gap > s.maxGapMs) s.maxGapMs = gap;
        if (gap > 250) ++s.gapsOver250;
      }
    }
    s.lastAcceptMs = nowMs;
    s.lastMoving = moving;
  }

public:
  /** Admin move_stats: onlyPlayerId 0 = todos; reset zera depois de ler. */
  nlohmann::json moveStatsJson(uint32_t onlyPlayerId, bool reset) {
    std::lock_guard<std::mutex> lock(mu_);
    const int64_t nowMs = Umbra::Core::steadyNowMs();
    const double sinceSec = std::max(0.001, static_cast<double>(nowMs - moveStatsSinceMs_) / 1000.0);
    nlohmann::json d;
    d["since_s"] = sinceSec;
    d["relay_frames"] = relayFramesSent_;
    d["relay_frames_per_s"] = static_cast<double>(relayFramesSent_) / sinceSec;
    d["snapshot_frames"] = snapshotFramesSent_;
    d["snapshot_frames_per_s"] = static_cast<double>(snapshotFramesSent_) / sinceSec;
    d["players_online"] = players_.size();
    nlohmann::json list = nlohmann::json::array();
    for (const auto& [pid, s] : moveStats_) {
      if (onlyPlayerId != 0 && pid != onlyPlayerId) continue;
      const uint64_t rejected =
          s.rejBlocked + s.rejBadCoord + s.rejGuard + s.rejTeleport + s.rejBudget + s.rejSpeed;
      nlohmann::json e;
      e["player_id"] = pid;
      e["online"] = players_.count(pid) > 0;
      e["accepted"] = s.accepted;
      e["rejected"] = rejected;
      e["moves_per_s"] = static_cast<double>(s.accepted + rejected) / sinceSec;
      e["rej_blocked"] = s.rejBlocked;
      e["rej_bad_coord"] = s.rejBadCoord;
      e["rej_guard"] = s.rejGuard;
      e["rej_teleport"] = s.rejTeleport;
      e["rej_budget"] = s.rejBudget;
      e["rej_speed"] = s.rejSpeed;
      e["corr_desync"] = s.corrDesync;
      e["corr_budget"] = s.corrBudget;
      e["corr_anchor"] = s.corrAnchor;
      e["teleports"] = s.teleports;
      e["max_gap_ms"] = s.maxGapMs;
      e["gaps_over_250ms"] = s.gapsOver250;
      list.push_back(std::move(e));
    }
    d["players"] = std::move(list);
    if (reset) {
      moveStats_.clear();
      relayFramesSent_ = 0;
      snapshotFramesSent_ = 0;
      moveStatsSinceMs_ = nowMs;
    }
    return d;
  }

private:
  static constexpr int64_t kBasicAttackMinIntervalMs = 100;
  static constexpr int64_t kForeignVitalsMinIntervalMs = 250;
  static constexpr int64_t kStanceMinIntervalMs = 100;
  /** Rodada 13 (S1-S3): pedidos sociais, respawn e buff remoto. Sob mu_. */
  std::unordered_map<uint32_t, int64_t> lastSocialReqMs_;
  std::unordered_map<uint32_t, int64_t> lastRespawnReqMs_;
  std::unordered_map<uint32_t, int64_t> lastBuffNotifyMs_;
  std::unordered_map<uint32_t, std::unordered_map<std::string, int64_t>> remoteBuffKeysByPlayer_;
  static constexpr int64_t kSocialReqMinIntervalMs = 500;
  static constexpr int64_t kRespawnReqMinIntervalMs = 1000;
  static constexpr int64_t kBuffNotifyMinIntervalMs = 100;
  static constexpr size_t kMaxRemoteBuffKeys = 16;
  /** Rodada 14 (P1): nome da loja pessoal (PHP: 64 caracteres UTF-8). */
  static constexpr size_t kShopNameMaxBytes = 256;

  static bool isSafeBuffKey(const std::string& key) {
    if (key.empty() || key.size() > 64) return false;
    for (unsigned char c : key) {
      if (!(std::isalnum(c) || c == '_' || c == '.' || c == ':' || c == '-')) return false;
    }
    return true;
  }
  std::unordered_set<uint32_t> transferFrozenCids_;           // troca em andamento: descarta tudo do client
  struct PendingPresence {
    uint32_t playerId = 0;
    std::vector<std::vector<uint8_t>> frames;  // PlayerInfoUpdate/visual para reprocessar
    int64_t deadlineMs = 0;
    int64_t nextTryMs = 0;
  };
  std::unordered_map<uint32_t, PendingPresence> pendingPresence_;
  struct SpawnAnchor {
    float x = 0.f, y = 0.f, z = 0.f;
  };
  std::unordered_map<uint32_t, SpawnAnchor> spawnAnchors_;  // player -> posição salva (1º MoveUpdate)
  /** Folga para o 1º MoveUpdate (o cliente nasce na posição da lista de personagens, igual à do banco). */
  static constexpr float kSpawnAnchorTolerance = 1500.0f;
  static constexpr int64_t kPresenceWaitMs = 12000;
  static constexpr int64_t kPresenceRetryMs = 500;

  /** Player vinculado e verificado deste client (0 = nenhum). */
  uint32_t verifiedPlayerForClient(uint32_t cid) {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = clientIdToPlayerId_.find(cid);
    if (it == clientIdToPlayerId_.end()) return 0;
    if (sessionAuthEnabled_) {
      auto okIt = belongsOkByCid_.find(cid);
      if (okIt == belongsOkByCid_.end() || okIt->second != it->second) return 0;
    }
    return it->second;
  }

  /**
   * Portão de entrada do personagem: dono da conta + trava de presença (C02/C03) + restauração do
   * runtime state. Roda FORA do mu_ (MySQL). false = não vincular agora (o motivo já foi tratado:
   * kick, ou frame guardado para tentar de novo enquanto o outro canal libera).
   */
  bool ensurePlayerBoundForClient(uint32_t cid, uint32_t playerId, const std::vector<uint8_t>* retryFrame) {
    if (!sessionAuthEnabled_) return true;
    uint32_t ticketPid = 0;
    {
      std::lock_guard<std::mutex> lock(mu_);
      auto cacheIt = belongsOkByCid_.find(cid);
      if (cacheIt != belongsOkByCid_.end() && cacheIt->second == playerId) return true;
      auto pendIt = pendingPresence_.find(cid);
      if (pendIt != pendingPresence_.end()) {
        // Já aguardando a liberação deste personagem: só guarda o frame (o tick reprocessa).
        if (pendIt->second.playerId == playerId && retryFrame && pendIt->second.frames.size() < 8) {
          pendIt->second.frames.push_back(*retryFrame);
        }
        return false;
      }
      auto tIt = ticketPlayerByCid_.find(cid);
      if (tIt != ticketPlayerByCid_.end()) ticketPid = tIt->second;
    }
    const uint32_t accountId = sessionAuth_.getAccountIdForClient(cid);
    if (accountId == 0 || !sessionAuth_.playerBelongsToAccount(playerId, accountId)) {
      Umbra::Core::Logger::getInstance().warn("Vínculo rejeitado: client {} player {} não pertence à account {}", cid,
                                              playerId, accountId);
      return false;
    }
    PresenceClaim claim;
    claim.result = PresenceClaim::Result::Ok;
    if (presenceHooks_.claim) {
      claim = presenceHooks_.claim(playerId, accountId, ticketPid == playerId);
    }
    switch (claim.result) {
      case PresenceClaim::Result::Ok: {
        std::lock_guard<std::mutex> lock(mu_);
        belongsOkByCid_[cid] = playerId;
        if (claim.hasAnchor && (claim.anchorX != 0.f || claim.anchorY != 0.f || claim.anchorZ != 0.f)) {
          spawnAnchors_[playerId] = SpawnAnchor{claim.anchorX, claim.anchorY, claim.anchorZ};
        }
        return true;
      }
      case PresenceClaim::Result::Busy: {
        const int64_t now = Umbra::Core::steadyNowMs();
        std::lock_guard<std::mutex> lock(mu_);
        PendingPresence& p = pendingPresence_[cid];
        if (p.playerId != playerId) {
          p = PendingPresence{};
          p.playerId = playerId;
          p.deadlineMs = now + kPresenceWaitMs;
        }
        p.nextTryMs = now + kPresenceRetryMs;
        if (retryFrame && p.frames.size() < 8) p.frames.push_back(*retryFrame);
        Umbra::Core::Logger::getInstance().info(
            "Player {} ainda carregado em outro canal: client {} aguardando a liberação", playerId, cid);
        return false;
      }
      case PresenceClaim::Result::Full:
        revokeAndDisconnectClient(cid, SessionRevokeReason::ServerFull, "Canal lotado. Escolha outro canal.");
        return false;
      default:
        revokeAndDisconnectClient(cid, SessionRevokeReason::Generic,
                                  "Servidor indisponível no momento. Tente de novo.");
        return false;
    }
  }

  // ---- Rodada 27 (Z1): corpo que fica no mundo ao cair em combate ----
  /** Teto do tempo no mundo depois de cair (NPC batendo renova o tag sem fim). */
  static constexpr int64_t kCombatLogoutMaxLingerMs = 60000;

  struct LingeringBody {
    uint32_t cid = 0;
    DisconnectCleanup cleanup;
    int64_t hardDeadlineMs = 0;
  };
  /** Por playerId, sob mu_. O registro em players_ segue vivo (NPC AI e combate o enxergam). */
  std::unordered_map<uint32_t, LingeringBody> lingering_;
  std::atomic<bool> stopping_{false};

  /** Sob mu_. Só quem está vivo, no mundo e com tag de combate ativo fica. */
  bool shouldLingerUnlocked(uint32_t cid, uint32_t playerId, const PlayerStateNet& st) const {
    if (stopping_ || !combatCoreEngine_ || st.isDead) return false;
    if (transferFrozenCids_.count(cid) > 0) return false;  // troca de canal já tirou do mundo
    // combatTagMu_ é folha (só guarda o mapa): seguro chamar sob mu_.
    return combatCoreEngine_->getPlayerCombatUntilMs(playerId) > Umbra::Core::epochNowMs();
  }

  /** Sob mu_. Apaga o estado do personagem no mundo (desconexão final ou reconexão). */
  void removePlayerStateUnlocked(uint32_t playerId) {
    spawnAnchors_.erase(playerId);
    players_.erase(playerId);
    positionGuards_.erase(playerId);
    teleportRejectStreak_.erase(playerId);
    moveBudget_.erase(playerId);
    desyncState_.erase(playerId);
    lastPlayerFrameMs_.erase(playerId);
    // moveStats_ fica (move_stats mostra quem saiu com online=false); o teto fica em moveStatsUnlocked.
    personalShopOpenByPlayerId_.erase(playerId);
    chatMessageHistoryByPlayer_.erase(playerId);
    remoteBuffKeysByPlayer_.erase(playerId);
  }

  /** Tick: tira do mundo o corpo cujo combate acabou, que morreu ou que passou do teto. */
  void tickLingeringBodies() {
    std::vector<PendingDisconnect> done;
    {
      std::lock_guard<std::mutex> lock(mu_);
      if (lingering_.empty()) return;
      const int64_t now = Umbra::Core::epochNowMs();
      for (auto it = lingering_.begin(); it != lingering_.end();) {
        const uint32_t pid = it->first;
        auto pit = players_.find(pid);
        const bool dead = (pit == players_.end()) || pit->second.isDead;
        const int64_t until = combatCoreEngine_ ? combatCoreEngine_->getPlayerCombatUntilMs(pid) : 0;
        if (!dead && now < until && now < it->second.hardDeadlineMs) {
          ++it;
          continue;
        }
        if (pit != players_.end()) it->second.cleanup.exit = exitSnapshotOf(pit->second);
        removePlayerStateUnlocked(pid);
        Umbra::Core::Logger::getInstance().info("Player {}: corpo sai do mundo ({})", pid,
                                                dead ? "morreu" : "fim do combate");
        done.push_back(PendingDisconnect{it->second.cid, it->second.cleanup});
        it = lingering_.erase(it);
      }
    }
    for (auto& job : done) enqueueDisconnectCleanup(job.cid, job.cleanup);
  }

  /** Desligando: libera todos os corpos agora (presença, grupo) antes de drenar a fila. */
  void flushLingeringBodies() {
    std::vector<PendingDisconnect> done;
    {
      std::lock_guard<std::mutex> lock(mu_);
      for (auto& [pid, body] : lingering_) {
        auto pit = players_.find(pid);
        if (pit != players_.end()) body.cleanup.exit = exitSnapshotOf(pit->second);
        removePlayerStateUnlocked(pid);
        done.push_back(PendingDisconnect{body.cid, body.cleanup});
      }
      lingering_.clear();
    }
    for (auto& job : done) enqueueDisconnectCleanup(job.cid, job.cleanup);
  }

  /** Tick: reprocessa quem aguarda a presença (a cada 500 ms, até 12 s). */
  void tickPendingPresence() {
    const int64_t now = Umbra::Core::steadyNowMs();
    std::vector<std::pair<uint32_t, PendingPresence>> due;
    std::vector<uint32_t> expired;
    {
      std::lock_guard<std::mutex> lock(mu_);
      for (auto it = pendingPresence_.begin(); it != pendingPresence_.end();) {
        if (now >= it->second.deadlineMs) {
          expired.push_back(it->first);
          it = pendingPresence_.erase(it);
        } else if (now >= it->second.nextTryMs) {
          due.emplace_back(it->first, std::move(it->second));
          it = pendingPresence_.erase(it);
        } else {
          ++it;
        }
      }
    }
    for (uint32_t cid : expired) {
      revokeAndDisconnectClient(cid, SessionRevokeReason::CharacterBusy,
                                "Seu personagem ainda está saindo de outro canal. Tente de novo em alguns segundos.");
    }
    for (auto& [cid, pend] : due) {
      if (pend.frames.empty()) continue;
      // Reprocessa o 1º frame (PlayerInfoUpdate) pelo caminho normal: se ainda estiver ocupado,
      // ensurePlayerBoundForClient recria a espera; o prazo original é mantido abaixo.
      handleInboundBinary(cid, pend.frames.front());
      bool stillWaiting = false;
      {
        std::lock_guard<std::mutex> lock(mu_);
        auto again = pendingPresence_.find(cid);
        if (again != pendingPresence_.end()) {
          stillWaiting = true;
          again->second.deadlineMs = pend.deadlineMs;
          for (size_t i = 1; i < pend.frames.size() && again->second.frames.size() < 8; ++i) {
            again->second.frames.push_back(pend.frames[i]);
          }
        }
      }
      // Vinculou: reprocessa os demais frames guardados (visual).
      if (!stillWaiting) {
        for (size_t i = 1; i < pend.frames.size(); ++i) handleInboundBinary(cid, pend.frames[i]);
      }
    }
  }
};

} // namespace Zone
} // namespace Umbra


