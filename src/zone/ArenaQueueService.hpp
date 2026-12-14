#pragma once
// ArenaQueueService.hpp — fila global da arena (etapa C, opcodes 151/152).
// Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §3. Guia: docs_main/GUIA_ARENA_FILA_UE561.md.
//
// Roda em toda zone com banco, num worker próprio (regra da zone: nada de MySQL no recv nem no tick).
// Papéis:
//  - Origem (todo canal do mundo): 151 Join/Leave/Accept/Decline vindos do cliente; valida (Mestre da
//    Arena perto, nível, grupo, condições de saída) e grava arena_queue / arena_queue_players. A cada 1 s
//    lê os seus jogadores na fila e manda o 152 quando o estado muda; quando a partida está pronta,
//    pede a viagem ao servidor de arena (ChannelTransferService::requestArenaTravel).
//  - Servidor de arena (único matchmaker): a cada 2 s forma partidas por modo (janela de rating que abre
//    com o tempo; ArenaRules::formMatch) e abre o ready check; a cada 1 s resolve os ready checks
//    (todos aceitaram = ArenaService::startQueuedMatch; recusa/tempo = penalidade e o resto volta à fila
//    com a prioridade de antes) e limpa entradas de canais que caíram.
//  - Etapa D4: o matchmaker completa com bots quem esperou bots_fill_after_seconds (time A = humanos +
//    bots, time B = bots) e abre na hora o treino (151 ação 7; entrada com arena_queue.is_training = 1).
//    Os bots são reservados no BotService ao abrir o ready check (já aceitos) e soltos se ele cancelar.

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "zone/ArenaRules.hpp"
#include "zone/MovementProtocol.hpp"

namespace Umbra {
namespace Database {
class MySQLConnector;
}
namespace Zone {

class MovementServer;
class CombatCoreEngine;
class ArenaService;
class ChannelTransferService;
class ChannelDirectory;
class BotService;

class ArenaQueueService {
 public:
  struct Deps {
    std::shared_ptr<Database::MySQLConnector> db;
    MovementServer* movement = nullptr;
    CombatCoreEngine* combat = nullptr;
    ArenaService* arena = nullptr;
    ChannelTransferService* transfer = nullptr;
    ChannelDirectory* directory = nullptr;
    /** Só no servidor de arena (etapa D4). */
    BotService* bots = nullptr;
  };

  explicit ArenaQueueService(Deps deps);
  ~ArenaQueueService();

  /** Confere as tabelas (create_arena_queue.sql) e sobe o worker. Sem tabelas: o 151 recusa com aviso. */
  void start();
  void stop();

  /** 151 (thread do WS): só enfileira. */
  void onRequest(uint32_t playerId, const ArenaQueueRequestPayload& req);
  /** Desconectou ou saiu do canal: sai da fila (grupo inteiro) ou recusa o ready check. Só enfileira. */
  void onPlayerGone(uint32_t playerId);

  /** Releitura das tabelas (reload_arena). */
  void recheckTables();

 private:
  struct Job {
    uint32_t playerId = 0;
    bool gone = false;
    ArenaQueueRequestPayload req;
  };
  /** O que o cliente viu por último (só a thread do worker mexe). */
  struct Sent {
    uint8_t state = 0;
    uint8_t mode = 0;
    uint32_t matchId = 0;
    uint8_t accepted = 0;
    uint8_t total = 0;
    uint8_t youAccepted = 0;
    int64_t sentMs = 0;
  };
  struct Season {
    uint32_t id = 0;
    uint32_t softResetPercent = 50;
  };

  void loop();
  void runJob(const Job& job);
  void handleJoin(uint32_t playerId, const ArenaQueueRequestPayload& req, bool training);
  void handleLeave(uint32_t playerId, bool gone);
  void handleReady(uint32_t playerId, bool accept);

  // Origem.
  void pollOrigin();
  // Servidor de arena.
  void hostMatchmake();
  void hostResolveReadyChecks();
  void hostCleanup();
  void cancelReadyCheck(uint32_t matchId, uint8_t mode, bool penalize);
  /**
   * Etapa D4: abre um ready check com as entradas humanas no time A e bots no resto (bots já aceitos;
   * no treino, o líder também). False = nada mudou (sem bots livres ou a entrada saiu agora).
   */
  bool openBotMatch(uint8_t mode, const ArenaModeSettings& rules, const std::vector<ArenaRules::QueueGroup>& groups,
                    const ArenaRules::BotFillPlan& plan, bool training);

  bool isHost() const;
  uint32_t serverId() const;
  Season activeSeason();
  int32_t loadRating(uint32_t playerId, uint8_t mode, const Season& season, int32_t initial);
  void send(uint32_t playerId, const ArenaQueueStatePayload& p);
  void sendState(uint32_t playerId, ArenaQueueStateKind state, uint8_t mode, const std::string& text);
  static int64_t nowMs();

  Deps deps_;
  std::atomic<bool> tablesOk_{false};
  /** arena_queue.is_training (add_arena_queue_is_training.sql). */
  std::atomic<bool> hasTrainingColumn_{false};
  std::atomic<bool> running_{false};
  std::thread worker_;
  std::mutex mu_;
  std::condition_variable cv_;
  std::deque<Job> jobs_;

  // Só a thread do worker.
  std::unordered_map<uint32_t, Sent> sent_;
  Season season_;
  int64_t seasonLoadedMs_ = 0;
  int64_t lastOriginPollMs_ = 0;
  int64_t lastMatchmakeMs_ = 0;
  int64_t lastResolveMs_ = 0;
  int64_t lastCleanupMs_ = 0;
  std::unordered_map<uint8_t, int64_t> noTemplateWarnMs_;
  std::unordered_map<uint8_t, int64_t> noBotsWarnMs_;
};

}  // namespace Zone
}  // namespace Umbra
