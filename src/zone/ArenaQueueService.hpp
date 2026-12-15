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
//  - Etapa E1, aposta (add_arena_wagers.sql): Join com wager > 0 entra numa fila separada por valor exato;
//    desafio direto (151 ações 5/6; arena_challenges) põe as duas entradas na fila pareadas pelo
//    challenge_id. Quando todos aceitam o ready check, o servidor de arena debita o ouro de cada humano
//    numa transação (escrow em arena_wagers) antes de abrir a partida; o acerto (vitória, empate ou
//    cancelamento) roda uma única vez por partida (hostSettle, arena_matches.settled).
//  - Etapa E2, bilheteria (add_arena_spectators.sql): lista ao vivo (151 ação 15, 158), ingresso
//    (ação 16; débito + arena_tickets numa transação, depois a viagem) e saída (ação 17, no servidor de
//    arena). O servidor de arena registra quem pagou no ArenaService (arquibancada) e lê a bilheteria.
//  - Fases F1-F3 (add_arena_spectate_maps.sql): partidas normais aceitam espectadores (grátis ou com
//    ingresso, por modo); a sala guarda mapa, aposta, ingresso e "permite espectadores" (o dono edita
//    tudo antes de iniciar, ação 18); o treino escolhe tipo, meta e mapa; o desafio escolhe o mapa;
//    a ação 19 devolve o catálogo de mapas (159). Mapa 0 = sorteio entre os mapas do rodízio.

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
    uint32_t lastMatchId = 0;  // ready check anterior (motivo do cancelamento)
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
  // Etapa E1: desafio direto.
  void handleChallenge(uint32_t playerId, const ArenaQueueRequestPayload& req);
  void handleChallengeReply(uint32_t playerId, const ArenaQueueRequestPayload& req);
  /** Entrega o 152 ChallengeIn aos desafiados deste canal, avisa quem desafiou e expira os pendentes. */
  void pollChallenges();
  /** Grupo do jogador (ele incluso). "" = ok; senão o motivo (não é líder, grupo grande demais). */
  std::string groupOf(uint32_t playerId, uint8_t mode, std::vector<uint32_t>& members);
  /**
   * Confere os membros (online, nível, fora de fila/partida/sala/penalidade, ouro para a aposta) e devolve
   * o canal e o rating de cada um. "" = ok.
   */
  std::string checkMembers(const std::vector<uint32_t>& members, uint8_t mode, const ArenaModeSettings& rules,
                           uint64_t wager, std::unordered_map<uint32_t, uint32_t>& originOf,
                           std::unordered_map<uint32_t, int32_t>& ratingOf, int32_t& avg);
  /** INSERT da entrada (arena_queue + arena_queue_players). 0 = falhou. */
  uint64_t insertQueueEntry(uint8_t mode, uint32_t leaderId, const std::vector<uint32_t>& members,
                            const std::unordered_map<uint32_t, uint32_t>& originOf,
                            const std::unordered_map<uint32_t, int32_t>& ratingOf, int32_t avg, uint64_t wager,
                            uint32_t challengeId, bool training, uint8_t botGroup);
  // Etapa E2: bilheteria e espectadores.
  void handleLiveList(uint32_t playerId, const ArenaQueueRequestPayload& req);
  void handleSpectate(uint32_t playerId, const ArenaQueueRequestPayload& req);
  void handleSpectateLeave(uint32_t playerId);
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
  // Fases F1-F3.
  void handleRoomEdit(uint32_t playerId, const ArenaQueueRequestPayload& req);
  void handleMapList(uint32_t playerId);
  /** Mapa pedido para o modo: "" = ok (mapId 0 = aleatório); senão o motivo. name = nome de exibição. */
  std::string checkMapFor(uint8_t mode, uint32_t mapId, std::string& name);
  /** Aposta: nível mínimo e ouro do jogador. "" = ok; senão o motivo. */
  std::string checkWagerAbility(uint32_t playerId, uint64_t wager, const ArenaModeSettings& rules);
  /** Escolhas do dono da sala (criar ou editar). */
  struct RoomChoice {
    ArenaRoomRules rules;
    bool botsFill = false;
    bool eliteBots = false;
    uint32_t mapId = 0;
    std::string mapName;
    uint64_t wager = 0;
    uint64_t ticketPrice = 0;
    bool spectate = true;
  };
  /** Valida e limita o pedido da sala. "" = ok; senão o motivo. */
  std::string parseRoomChoice(uint32_t playerId, uint8_t mode, const ArenaQueueRequestPayload& req,
                              const ArenaModeSettings& rules, RoomChoice& out);
  /** Grava o IP de quem entrou na sala (anticonluio da aposta; só o canal dele conhece o IP). */
  void recordRoomIp(uint32_t playerId);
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
  /** Etapa E1: partidas de desafio (as duas entradas do mesmo challenge_id). */
  void hostMatchChallenges();
  /** Etapa E1: fila com aposta (passada por valor exato; anticonluio entre os times). */
  void hostMatchWagers(uint8_t mode, const ArenaModeSettings& rules);
  /**
   * Etapa E1: debita a aposta de todos os humanos (transação). "" = ok (ou partida sem aposta);
   * senão o motivo e failedPlayer = quem não tinha o ouro.
   */
  std::string hostEscrow(uint32_t matchId, uint64_t wager, uint32_t& failedPlayer);
  /** Etapa E1/E2: acerta aposta e bilheteria das partidas encerradas (uma vez por partida). */
  void hostSettle();
  /** Etapa E2: registra os espectadores que pagaram e atualiza a bilheteria das partidas. */
  void hostPollSpectators();
  /**
   * Abre um ready check com as entradas dadas (time A x time B): grava arena_matches (com aposta, desafio
   * e ingresso) e arena_match_players. 0 = alguém saiu da fila agora (tudo desfeito).
   */
  uint32_t openReadyCheck(uint8_t mode, const ArenaModeSettings& rules, const std::vector<uint64_t>& teamA,
                          const std::vector<uint64_t>& teamB, uint64_t wager, uint32_t challengeId,
                          uint64_t ticketPrice, uint32_t templateId = 0);
  /** Anticonluio: algum par de jogadores de times opostos tem a mesma conta ou o mesmo IP? (nome) */
  std::string colludingPair(const std::vector<uint64_t>& queueA, const std::vector<uint64_t>& queueB, bool blockIp,
                            bool& ipPending);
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
                    const ArenaRules::BotFillPlan& plan, bool training, uint64_t wager = 0);

  bool isHost() const;
  uint32_t serverId() const;
  Season activeSeason();
  int32_t loadRating(uint32_t playerId, uint8_t mode, const Season& season, int32_t initial);
  void send(uint32_t playerId, const ArenaQueueStatePayload& p);
  void sendState(uint32_t playerId, ArenaQueueStateKind state, uint8_t mode, const std::string& text);
  /** 152 ConfirmWager: o cliente confirma o valor alto e reenvia o pedido com value = 1. */
  void sendConfirmWager(uint32_t playerId, const ArenaQueueRequestPayload& req, const std::string& text);
  static int64_t nowMs();

  Deps deps_;
  std::atomic<bool> tablesOk_{false};
  /** arena_queue.is_training (add_arena_queue_is_training.sql). */
  std::atomic<bool> hasTrainingColumn_{false};
  /** arena_queue.bot_group (add_arena_bot_groups.sql): treino com bots normais ou elite. */
  std::atomic<bool> hasBotGroupColumn_{false};
  /** arena_rooms / arena_room_players (create_arena_rooms.sql). */
  std::atomic<bool> hasRoomTables_{false};
  /** arena_wagers / arena_challenges / arena_queue.challenge_id (add_arena_wagers.sql). */
  std::atomic<bool> hasWagerTables_{false};
  /** arena_tickets / arena_challenges.ticket_price (add_arena_spectators.sql). */
  std::atomic<bool> hasSpectatorTables_{false};
  /** Fases F1-F3: colunas de mapa, regras do treino, sala e espectador (add_arena_spectate_maps.sql). */
  std::atomic<bool> hasMapColumns_{false};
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
  int64_t lastSettleWarnMs_ = 0;
};

}  // namespace Zone
}  // namespace Umbra
