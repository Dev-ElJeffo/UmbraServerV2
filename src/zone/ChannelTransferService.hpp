#pragma once

// ChannelTransferService.hpp — presença do personagem e troca de canal (Fase 1,
// docs_main/PLANO_CANAIS_WORLD.md §6-§9).
//
// Fonte de verdade da presença: players.current_server_id (+ presence_epoch e transfer_state).
// - Entrada (claim): o personagem só entra se não estiver carregado em outro canal vivo (C02/C03).
// - Saída (release): barreira de gravação -> player_runtime_state -> só então libera (C01/C07).
// - Troca (143 -> 144): regras do §7, barreira, ticket de uso único (só o hash no banco, C04/C05).
// - Destino (109 + ticket): consumo atômico + presença numa transação (C04/C18).
// - A cada 3 s confere em lote o session_version das contas conectadas (login em outro lugar).
//
// O recv do WebSocket nunca chama nada daqui: claim/consumeTicket rodam no tick (onde já roda
// a auth do 109) e o resto vai para o worker próprio.

#include "zone/MovementServer.hpp"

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

namespace Umbra {
namespace Database { class MySQLConnector; }
namespace Zone {

class ChannelDirectory;
struct ChannelInfo;
class CombatCoreEngine;
class DuelService;

class ChannelTransferService {
 public:
  struct Deps {
    std::shared_ptr<Database::MySQLConnector> db;
    ChannelDirectory* directory = nullptr;
    MovementServer* movement = nullptr;
    CombatCoreEngine* combat = nullptr;  // pode ser nulo (zone sem combate)
    DuelService* duel = nullptr;
    std::string zoneName;  // players.current_zone (igual ao autosave)
    int leaveCountdownSec = 10;  // zone.leave_countdown_sec: contagem para voltar à lista / logout (145)
  };

  // Regras do §7.
  static constexpr int kSwitchCooldownSeconds = 60;
  static constexpr int kSwitchesPerHour = 10;
  static constexpr int kHourlyPenaltySeconds = 600;
  static constexpr int kTicketTtlSeconds = 30;
  static constexpr int kSessionPollSeconds = 3;
  static constexpr int kBarrierTimeoutMs = 15000;

  explicit ChannelTransferService(Deps deps);
  ~ChannelTransferService();

  /** Limpa presenças órfãs deste servidor (crash anterior), instala os ganchos e sobe o worker. */
  void start();
  /** Para o worker. Jobs de liberação pendentes ficam para releaseAllOnShutdown(). */
  void stopWorker();
  /**
   * Desligamento: depois do combat->shutdown() (fila de gravação já drenada), grava o runtime
   * state e libera a presença de todos que ainda estão no mundo ou aguardando liberação.
   */
  void releaseAllOnShutdown();

  // ---- Chamadas síncronas (tick da zone, mesmo lugar da auth do 109) ----
  uint32_t consumeTicket(uint32_t cid, uint32_t accountId, uint32_t sessionVersion, const std::string& ticket,
                         const std::string& ip);
  PresenceClaim claim(uint32_t playerId, uint32_t accountId, bool viaTicket);

  /**
   * Arena, etapa A: viagem entre mapas. toArena = leva o jogador deste canal ao servidor de arena;
   * false = (no servidor de arena) devolve ao canal de origem (arena_travel) ou a outro canal vivo
   * do mesmo mapa. Só enfileira (thread do admin). Devolve "" se agendou, ou o motivo da recusa.
   */
  std::string requestArenaTravel(uint32_t playerId, bool toArena);

  /**
   * Arena, etapa C (entrar na fila): as mesmas condições da viagem (combate, morte, instância, duelo,
   * loja, conjuração, CC, troca). Pode ir ao banco (troca ativa): chamar só de worker.
   */
  ChannelSwitchStatus checkArenaQueueConditions(uint32_t playerId);
  /** Serviço ativo (presença e viagens funcionando). */
  bool isRunning() const { return running_.load(); }

 private:
  enum class JobKind : uint8_t { ChannelList, Switch, Release, SecurityEvent, CloseClient, LeaveCheck, ArenaTravel };
  struct Job {
    JobKind kind = JobKind::ChannelList;
    uint32_t playerId = 0;
    uint32_t cid = 0;
    uint32_t accountId = 0;
    uint32_t sessionVersion = 0;
    uint32_t targetServerId = 0;
    uint8_t reason = 0;
    PlayerExitSnapshot exit;
    std::string text1;  // SecurityEvent: kind
    std::string text2;  // SecurityEvent: detail
    std::string ip;
    int64_t dueMs = 0;  // steady ms; 0 = já
    int attempts = 0;
  };

  void enqueue(Job job);
  void workerLoop();
  void runJob(Job& job);
  void handleChannelList(const Job& job);
  void handleSwitch(const Job& job);
  /** ArenaTravel (reason 1 = ida, 0 = volta): escolhe o destino e segue pelo completeTransfer. */
  void handleArenaTravel(const Job& job);
  /**
   * Passos 1-5 da troca, comuns ao canal e à viagem entre mapas: saving, tira do mundo, barreira,
   * transação (runtime state + extraSteps + released + ticket) e 144 com url, ticket e levelPath.
   * job precisa de cid, accountId, sessionVersion e ip.
   */
  void completeTransfer(const Job& job, const ChannelInfo& target, uint8_t reason,
                        std::vector<Database::MySQLConnector::TxStep> extraSteps, const std::string& levelPath);
  /** 145: mesmas condições da troca (combate, morte, instância, duelo, loja, CC, conjuração, troca). */
  void handleLeaveCheck(const Job& job);
  /** Condições de saída do mundo (troca de canal e 145). Ok ou o motivo; seconds = espera do combate. */
  ChannelSwitchStatus checkLeaveConditions(uint32_t playerId, const PlayerStateNet& st, uint16_t& seconds);
  /** true = terminou (liberou ou não havia o que liberar); false = reenfileirado. */
  bool handleRelease(Job& job, bool shuttingDown);
  void pollSessionVersions();
  void periodicCleanup();

  bool waitBarrier(int timeoutMs);
  void sendSwitchResult(uint32_t cid, ChannelSwitchStatus status, uint16_t cooldownSeconds,
                        const std::string& url = std::string(), const std::string& ticket = std::string(),
                        const std::string& levelPath = std::string());
  /** Servidor de arena: posição e current_zone nunca são gravados (o banco guarda a origem). */
  bool isArenaHost() const;
  void securityEvent(uint32_t accountId, uint32_t playerId, const std::string& kind, const std::string& detail,
                     const std::string& ip = std::string());
  void writeSecurityEvent(const Job& job);
  bool validateSwitchReason(uint32_t playerId, uint32_t targetServerId, uint8_t reason);
  bool isInActiveTrade(uint32_t playerId);

  /** Passos do runtime state (upsert + posição) para entrar numa transação. */
  std::vector<Database::MySQLConnector::TxStep> runtimeStateSteps(uint32_t playerId, const PlayerExitSnapshot& exit);

  uint32_t epochOf(uint32_t playerId);
  void setEpoch(uint32_t playerId, uint32_t epoch);
  void clearEpoch(uint32_t playerId, uint32_t epoch);

  static std::string randomTicketHex();
  static std::string sha256Hex(const std::string& text);

  Deps deps_;
  uint32_t serverId_ = 0;
  /** Tabela arena_travel existe (add_game_servers_arena.sql). */
  bool hasArenaTravel_ = false;

  std::mutex epochMu_;
  std::unordered_map<uint32_t, uint32_t> epochByPlayer_;  // presence_epoch deste servidor

  std::mutex queueMu_;
  std::condition_variable queueCv_;
  std::deque<Job> queue_;
  std::thread worker_;
  std::atomic<bool> running_{false};
  int64_t lastSessionPollMs_ = 0;
  int64_t lastCleanupMs_ = 0;

  // Limite de gravação em security_events (flood de evento vira DoS no banco).
  std::mutex secMu_;
  int64_t secWindowStartMs_ = 0;
  uint32_t secWindowCount_ = 0;
};

}  // namespace Zone
}  // namespace Umbra
