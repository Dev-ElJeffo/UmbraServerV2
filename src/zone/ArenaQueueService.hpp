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
//  - Salas personalizadas (151 ações 8-14, 156/157; create_arena_rooms.sql): a sala fica no banco (vale
//    para todos os canais). A origem trata criar/entrar/sair/time/expulsar/iniciar e manda o 157 aos
//    membros que estão no canal quando arena_rooms.revision muda. O servidor de arena monta a partida
//    das salas em 'starting' (times fixos, bots nas vagas se o dono pediu, todos já aceitos, sem rating
//    e sem honra) e devolve a sala para 'open' quando a partida acaba.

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

  // Salas personalizadas (origem).
  void handleRoomCreate(uint32_t playerId, const ArenaQueueRequestPayload& req);
  void handleRoomJoin(uint32_t playerId, const ArenaQueueRequestPayload& req);
  void handleRoomLeave(uint32_t playerId, bool gone);
  void handleRoomStart(uint32_t playerId);
  void handleRoomList(uint32_t playerId);
  void handleRoomTeam(uint32_t playerId, uint8_t team);
  void handleRoomKick(uint32_t playerId, uint32_t targetId);
  /** Manda o 157 aos membros conectados neste canal quando a sala mudou (revision). */
  void pollRooms();
  /** Sala em que o jogador está: roomId (0 = nenhuma), dono, estado e modo. */
  struct RoomRef {
    uint32_t roomId = 0;
    uint32_t ownerId = 0;
    std::string state;
    uint8_t mode = 0;
    bool botsFill = false;
  };
  RoomRef roomOf(uint32_t playerId);
  /** Sobe a revisão (os membros recebem o 157 de novo) com um aviso opcional. */
  void bumpRoom(uint32_t roomId, const std::string& message);
  bool buildRoomState(uint32_t roomId, ArenaRoomStatePayload& out);
  void sendRoomLeft(uint32_t playerId, const std::string& text);
  /** "" = pode; senão o motivo (perto do Mestre da Arena, mundo aberto, condições de saída). */
  std::string checkAtArenaMaster(uint32_t playerId, uint32_t npcInstanceId);
  /** "" = livre (online, nível, fora da fila/partida/sala); senão o motivo. */
  std::string checkFreeForArena(uint32_t playerId, uint32_t minLevel);

  // Origem.
  void pollOrigin();
  // Servidor de arena.
  void hostMatchmake();
  void hostResolveReadyChecks();
  void hostCleanup();
  void cancelReadyCheck(uint32_t matchId, uint8_t mode, bool penalize, const std::string& roomMessage = "");
  /** Salas em 'starting': monta a partida (ready check já aceito por todos). */
  void hostStartRooms();
  /** Partida da sala acabou: a sala volta a 'open'. */
  void hostReopenRooms();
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
  /** arena_queue.bot_group (add_arena_bot_groups.sql): treino com bots normais ou elite. */
  std::atomic<bool> hasBotGroupColumn_{false};
  /** arena_rooms / arena_room_players (create_arena_rooms.sql). */
  std::atomic<bool> hasRoomTables_{false};
  std::atomic<bool> running_{false};
  std::thread worker_;
  std::mutex mu_;
  std::condition_variable cv_;
  std::deque<Job> jobs_;

  // Só a thread do worker.
  std::unordered_map<uint32_t, Sent> sent_;
  /** Último 157 por jogador: "sala:revisão:cliente" (só a thread do worker). */
  std::unordered_map<uint32_t, std::string> roomSent_;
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
