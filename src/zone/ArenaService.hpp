#pragma once
// ArenaService.hpp — partidas da arena no servidor de arena (etapa B, opcodes 153/154).
// Plano: docs_main/PLANO_ARENA_BOTS_UE561.md §3/§4. Guia: docs_main/GUIA_ARENA_UE561.md.
//
// Cada partida é uma cópia de um molde de arena (InstanceManager::createArenaCopy). O serviço:
//  - coloca os jogadores esperados no spawn do time quando estão no servidor (Waiting);
//  - conduz as fases Prep → Countdown → Fight (→ RoundEnd → Countdown ...) → Result;
//  - decide a relação de combate (CombatCoreEngine::canAffectPlayer) e conta K/D/A;
//  - revive/restaura pelo combat worker (CombatCoreEngine::enqueueArenaReset);
//  - grava arena_matches/arena_match_players pela fila de gravação do combate;
//  - no fim fecha a cópia e devolve cada um ao mundo de origem (gancho de retorno da etapa A).
// Regra da zone: nada de MySQL no tick. Só createMatch/reload/recover (admin e start) tocam o banco direto.

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "zone/ArenaRules.hpp"

namespace Umbra {
namespace Database {
class MySQLConnector;
}
namespace Zone {

class MovementServer;
class CombatCoreEngine;
class InstanceManager;

class ArenaService {
 public:
  ArenaService(std::shared_ptr<Database::MySQLConnector> db, uint32_t zoneId, MovementServer* movement,
               CombatCoreEngine* combat, InstanceManager* instances);

  /** arena_settings (reload_arena). false = tabela ausente (usa os padrões por modo). */
  bool reload();
  ArenaModeSettings settingsFor(uint8_t mode) const;

  /** Este processo é o servidor de arena? (ChannelDirectory::isArenaHost). Sem gancho = não. */
  void setArenaHostCheck(std::function<bool()> cb) { isArenaHost_ = std::move(cb); }
  /** game_servers.id deste processo (gravado em arena_matches.server_id). */
  void setServerIdProvider(std::function<uint32_t()> cb) { serverId_ = std::move(cb); }
  /** Fim da partida: devolve o jogador ao mundo de origem (ChannelTransferService, etapa A). */
  void setReturnHook(std::function<void(uint32_t)> cb) { returnHook_ = std::move(cb); }
  /** Etapa D: quem é bot (BotService) e devolução dos bots ao pool quando a partida fecha. */
  void setBotHooks(std::function<bool(uint32_t)> isBot, std::function<void(const std::vector<uint32_t>&)> release) {
    isBot_ = std::move(isBot);
    releaseBots_ = std::move(release);
  }

  struct CreateResult {
    bool ok = false;
    uint32_t matchId = 0;
    std::string message;
  };
  /**
   * Cria a partida (admin arena_test_match agora; matchmaker na etapa C). Grava arena_matches e
   * arena_match_players (MySQL direto: chamar fora do tick). templateId 0 = primeiro molde do modo.
   * Os jogadores entram na cópia no próximo tick em que estiverem online neste servidor.
   */
  CreateResult createMatch(uint8_t mode, uint32_t templateId, const std::vector<uint32_t>& teamA,
                           const std::vector<uint32_t>& teamB, bool isTest);

  /** Rating e honra do dia de um jogador da fila (lidos pelo matchmaker, etapa C). */
  struct RankInfo {
    int32_t rating = 1500;
    uint32_t honorToday = 0;
  };
  /**
   * Etapa C: todos aceitaram o ready check. Usa a linha de arena_matches que o matchmaker criou
   * (status ready_check → waiting; arena_match_players já existe), abre a cópia e espera os jogadores.
   * isRanked = mexe no rating da temporada seasonId. MySQL direto: chamar do worker da fila.
   * rulesOverride (salas personalizadas): regras da partida no lugar das do modo; nulo = as do modo.
   * templateId (fase F3): mapa escolhido; 0 ou inválido = sorteio entre os mapas do rodízio.
   */
  CreateResult startQueuedMatch(uint32_t matchId, uint8_t mode, const std::vector<uint32_t>& teamA,
                                const std::vector<uint32_t>& teamB,
                                const std::unordered_map<uint32_t, RankInfo>& rank, bool isRanked,
                                uint32_t seasonId, const ArenaModeSettings* rulesOverride = nullptr,
                                uint32_t templateId = 0);

  /**
   * Etapa E: aposta por jogador e preço do ingresso da partida (chamado logo depois do startQueuedMatch).
   * honorOnly = a partida dá honra (x wager_honor_mult_pct) sem mexer no rating (aposta).
   */
  void setMatchEconomy(uint32_t matchId, uint64_t wagerPerPlayer, uint64_t ticketPrice, bool honorOnly);

  // ---- Etapa E2: espectadores (só no servidor de arena) ----
  /**
   * O espectador pagou e está viajando (ou já chegou): entra na arquibancada no próximo tick em que
   * estiver neste servidor, no mundo aberto. false = a partida não existe mais aqui (mandar de volta).
   */
  bool expectSpectator(uint32_t matchId, uint32_t playerId);
  /** Bilheteria vendida (lida do banco pelo worker da fila): vai no 153 e na parte de cada combatente. */
  void setTicketPot(uint32_t matchId, uint64_t pot);
  bool isSpectator(uint32_t playerId) const;
  /** 151 ação 17: sai da arquibancada e volta ao canal de origem (sem reembolso). */
  bool leaveSpectator(uint32_t playerId);
  /** Devolve ao canal de origem quem está no servidor de arena sem partida (ingresso de partida que acabou). */
  void sendHome(uint32_t playerId);

  /** Etapa C: existe molde de arena ativo que aceita o modo? (o matchmaker não abre ready check sem mapa) */
  bool hasTemplateFor(uint8_t mode) const;

  /** Partidas que ficaram abertas num crash deste servidor viram aborted (chamar no start). */
  void recoverStaleMatches();

  // ---- Combate (combat worker) ----
  ArenaRelation relation(uint32_t a, uint32_t b) const;
  bool isInMatch(uint32_t playerId) const;
  /**
   * Time do jogador na partida (ele incluso; sem quem saiu). Vazio = fora de partida.
   * Buffs/curas de grupo usam isto no lugar do grupo do banco (o grupo da arena é só do cliente).
   */
  std::vector<uint32_t> teammatesOf(uint32_t playerId) const;
  void onPlayerDamaged(uint32_t sourceId, uint32_t targetId, int32_t amount);
  void onPlayerHealed(uint32_t sourceId, uint32_t targetId, int32_t amount);
  /** Morte de um jogador (source = autor do golpe; pode ser a própria vítima, um NPC ou 0). */
  void onPlayerKilled(uint32_t victimId, uint32_t sourceId);

  /** Etapa D2: o que o cérebro dos bots vê de uma partida com bot. */
  struct BotMatchView {
    uint32_t matchId = 0;
    uint32_t instanceId = 0;
    ArenaPhase phase = ArenaPhase::Waiting;
    struct Member {
      uint32_t playerId = 0;
      uint8_t team = 0;
      bool isBot = false;
      bool alive = false;  // na cópia, vivo e não saiu
    };
    std::vector<Member> members;
    /** Golpes recentes (autor, alvo) dentro da janela de assistência: política "threat". */
    std::vector<std::pair<uint32_t, uint32_t>> recentHits;
  };
  std::vector<BotMatchView> snapshotBotMatches() const;

  /** Desconectou (playerGoneHook): sai da partida (time inteiro fora = derrota). */
  void onPlayerGone(uint32_t playerId);

  /** Tick da zone (~4x/s): chegada, fases, guia de spawn, respawn, fim e retorno. */
  void tick();

  /** Admin: list_arena_matches / end_arena_match. */
  nlohmann::json listJson() const;
  bool endMatch(uint32_t matchId, const std::string& reason);
  /** stop() da zone: partidas abertas viram aborted no banco (antes de parar o combate). */
  void abortAllOnShutdown();

 private:
  using Clock = std::chrono::steady_clock;
  using Action = std::function<void()>;

  struct MatchPlayer {
    uint32_t playerId = 0;
    uint8_t team = 0;  // 1 = A, 2 = B
    size_t slot = 0;   // vaga dentro do time (spawn)
    std::string name;
    uint8_t classId = 0;
    bool isBot = false;
    bool placed = false;
    bool left = false;
    bool alive = true;
    uint32_t kills = 0;
    uint32_t deaths = 0;
    uint32_t assists = 0;
    uint64_t damageDone = 0;
    uint64_t healingDone = 0;
    float spawnX = 0.f, spawnY = 0.f, spawnZ = 0.f, spawnYaw = 0.f;
    int64_t respawnAtMs = 0;
    int64_t lastLeashMs = 0;
    // Etapa C (só partida ranqueada).
    int32_t ratingBefore = 0;
    uint32_t honorToday = 0;
  };

  /** Etapa E2: espectador na arquibancada. */
  struct Spectator {
    uint32_t playerId = 0;
    bool placed = false;
    int64_t lastLeashMs = 0;
    int64_t expectedAtMs = 0;
  };

  struct Match {
    uint32_t matchId = 0;
    uint8_t mode = 1;
    ArenaModeSettings rules;
    uint32_t templateId = 0;
    uint32_t instanceId = 0;
    float originX = 0.f, originY = 0.f, originZ = 0.f;
    float spawnRadius = 600.f;
    bool isTest = false;
    bool isRanked = false;  // etapa C: fila (rating e honra no fim)
    uint32_t seasonId = 0;
    ArenaPhase phase = ArenaPhase::Waiting;
    int64_t phaseEndMs = 0;
    int64_t createdMs = 0;
    uint8_t round = 0;
    uint32_t scoreA = 0;  // rodadas ganhas ou pontos
    uint32_t scoreB = 0;
    uint8_t winnerTeam = 0;
    ArenaEndReason endReason = ArenaEndReason::None;
    std::vector<MatchPlayer> players;
    std::vector<ArenaRules::DamageMark> marks;
    bool dirty = true;  // manda o 153 no próximo tick
    int64_t lastBroadcastMs = 0;
    bool closed = false;
    // Etapa E: aposta e bilheteria.
    uint64_t wagerPerPlayer = 0;
    uint64_t ticketPrice = 0;
    uint64_t ticketPot = 0;
    bool honorOnly = false;  // aposta: honra sem rating
    std::vector<Spectator> spectators;
    std::vector<ArenaRules::StandPoint> stands;  // absolutos (origem da cópia + ponto local)
    std::vector<float> standZ;
    std::vector<float> standYaw;
    float standRadius = 1200.f;
  };

  /** Estado de fora do lock (movimento e combate), coletado antes de avançar as partidas. */
  struct PlayerSnapshot {
    bool online = false;
    float x = 0.f, y = 0.f;
    uint32_t layer = 0;
    float hpPercent = 0.f;
  };

  static int64_t nowMs();
  CreateResult createMatchImpl(uint8_t mode, uint32_t templateId, const std::vector<uint32_t>& teamA,
                               const std::vector<uint32_t>& teamB, bool isTest, uint32_t existingMatchId,
                               const std::unordered_map<uint32_t, RankInfo>* rank, bool isRanked, uint32_t seasonId,
                               const ArenaModeSettings* rulesOverride = nullptr);
  struct RankedOutcome {
    int32_t ratingBefore = 0;
    int32_t ratingAfter = 0;
    uint32_t honor = 0;
  };
  /** Rating e honra no fim de uma partida ranqueada (campos do 154) e gravação pela fila do combate. */
  void applyRankedResultLocked(const Match& m, uint8_t winnerTeam,
                               std::unordered_map<uint32_t, RankedOutcome>& out);

  Match* matchOfLocked(uint32_t playerId);
  const Match* matchOfLocked(uint32_t playerId) const;
  MatchPlayer* playerInLocked(Match& m, uint32_t playerId);
  const MatchPlayer* playerInLocked(const Match& m, uint32_t playerId) const;

  /** Avança uma partida; as ações (rede, combate, banco) rodam depois, fora do lock. */
  void advanceLocked(Match& m, int64_t now, const std::unordered_map<uint32_t, PlayerSnapshot>& snaps,
                     std::vector<Action>& actions);
  void startPrepLocked(Match& m, int64_t now, std::vector<Action>& actions);
  void startFightLocked(Match& m, int64_t now);
  void endRoundLocked(Match& m, int64_t now, uint8_t roundWinner);
  void finishLocked(Match& m, int64_t now, uint8_t winnerTeam, ArenaEndReason reason, std::vector<Action>& actions);
  /** Revive e restaura (HP/MP cheios, efeitos limpos, cooldowns opcionais) no spawn de cada um. */
  void resetPlayersLocked(const Match& m, const std::vector<uint32_t>& ids, bool resetCooldowns,
                          std::vector<Action>& actions);
  void broadcastLocked(Match& m, int64_t now, std::vector<Action>& actions);
  std::vector<uint32_t> presentIdsLocked(const Match& m) const;
  uint32_t aliveCountLocked(const Match& m, uint8_t team) const;
  bool teamGoneLocked(const Match& m, uint8_t team) const;

  std::shared_ptr<Database::MySQLConnector> db_;
  uint32_t zoneId_ = 0;
  MovementServer* movement_ = nullptr;
  CombatCoreEngine* combat_ = nullptr;
  InstanceManager* instances_ = nullptr;
  std::function<bool()> isArenaHost_;
  std::function<uint32_t()> serverId_;
  std::function<void(uint32_t)> returnHook_;
  std::function<bool(uint32_t)> isBot_;
  std::function<void(const std::vector<uint32_t>&)> releaseBots_;

  mutable std::mutex mu_;
  std::unordered_map<uint8_t, ArenaModeSettings> settings_;
  std::unordered_map<uint32_t, Match> matches_;
  std::unordered_map<uint32_t, uint32_t> matchByPlayer_;
  /** Etapa E2: espectador -> partida. */
  std::unordered_map<uint32_t, uint32_t> matchBySpectator_;
};

}  // namespace Zone
}  // namespace Umbra
