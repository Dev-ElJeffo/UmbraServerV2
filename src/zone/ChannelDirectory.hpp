#pragma once

// ChannelDirectory.hpp — diretório de canais (Fase 1, docs_main/PLANO_CANAIS_WORLD.md §2-§4).
// Cada processo zone_server é um canal (mapa × canal) com uma linha em game_servers.
// Esta classe registra o canal, faz o heartbeat a cada 5 s (ccu, estado) e guarda em cache
// a lista de canais do mesmo mapa, que a troca de canal (ChannelTransferService) usa.

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace Umbra {
namespace Database { class MySQLConnector; }
namespace Zone {

struct ChannelInfo {
  uint32_t serverId = 0;
  uint32_t mapId = 0;
  uint16_t channelNo = 0;
  std::string publicUrl;
  std::string state;  // starting / online / draining / offline
  uint32_t ccu = 0;
  uint32_t softCap = 60;
  uint32_t hardCap = 80;
  std::string buildVersion;
  bool enabled = true;
  bool alive = false;  // online/draining e heartbeat nos últimos 15 s
  // ---- Viagem entre mapas (arena, etapa A; add_game_servers_arena.sql) ----
  /** Level que o cliente abre ao chegar de outro mapa (/Game/...). Vazio = sem viagem entre mapas. */
  std::string levelPath;
  /** Ponto de chegada de quem vem de outro mapa (0,0,0 = posição gravada). */
  float arrivalX = 0.f, arrivalY = 0.f, arrivalZ = 0.f, arrivalYaw = 0.f;
  /** Servidor de arena: só entra com ticket e não grava posição. */
  bool isArenaHost = false;
};

class ChannelDirectory {
 public:
  struct Config {
    uint32_t mapId = 0;
    uint16_t channelNo = 1;
    std::string publicUrl;          // já com {server_id} resolvido depois do registro
    std::string publicUrlTemplate;  // ex.: wss://jogo.exemplo.com/z/{server_id}
    std::string internalHost = "127.0.0.1";
    uint16_t wsPort = 0;
    uint16_t adminPort = 0;
    std::string buildVersion = "dev";
    /** Fora de produção, a zone cria a própria linha se o Manager ainda não cadastrou. */
    bool allowAutoRegister = true;
  };

  static constexpr int kHeartbeatSeconds = 5;
  static constexpr int kAliveWindowSeconds = 15;

  ChannelDirectory(std::shared_ptr<Database::MySQLConnector> db, Config cfg);
  ~ChannelDirectory();

  /**
   * Acha (ou cria, se permitido) a linha (map_id, channel_no), grava porta/URL/build e
   * state=starting. false = sem banco, canal desativado (enabled=0) ou sem cadastro em produção.
   */
  bool registerSelf();
  /** registerSelf falhou porque outro processo já roda este mapa/canal (a zone não deve subir). */
  bool alreadyRunning() const { return alreadyRunning_; }

  /** Heartbeat em thread própria. ccuProvider roda nessa thread (deve ser barato e thread-safe). */
  void start(std::function<uint32_t()> ccuProvider);
  /** state=offline e para o heartbeat. */
  void stop();

  uint32_t serverId() const { return serverId_.load(); }
  uint32_t mapId() const { return cfg_.mapId; }
  uint16_t channelNo() const { return cfg_.channelNo; }
  const std::string& buildVersion() const { return cfg_.buildVersion; }

  /** Canais do mesmo mapa (cache do último heartbeat, inclui este). */
  std::vector<ChannelInfo> channels() const;
  std::optional<ChannelInfo> findChannel(uint32_t serverId) const;
  /** Limites deste canal (o Manager pode mudar; atualizados no heartbeat). */
  uint32_t softCap() const { return softCap_.load(); }
  uint32_t hardCap() const { return hardCap_.load(); }
  /** state=draining no banco (o Manager pediu para esvaziar): não aceita entrada nova. */
  bool isDraining() const { return draining_.load(); }

  // ---- Viagem entre mapas (arena, etapa A) ----
  /** game_servers tem level_path, arrival_x..yaw e is_arena_host (migration aplicada). */
  bool hasTravelColumns() const { return hasTravelCols_; }
  /** Este processo é o servidor de arena (is_arena_host da própria linha; atualizado no heartbeat). */
  bool isArenaHost() const { return arenaHost_.load(); }
  /** Linha deste canal no último heartbeat (level_path e ponto de chegada). */
  std::optional<ChannelInfo> selfInfo() const { return findChannel(serverId_.load()); }
  /** Lê do banco agora um servidor de qualquer mapa (worker; nunca no recv). */
  std::optional<ChannelInfo> fetchServer(uint32_t serverId) const;
  /** Servidor de arena vivo, online, ligado e do mesmo build (o de menor CCU). */
  std::optional<ChannelInfo> pickArenaHost() const;
  /** Canal vivo, online e ligado do mapa (o de menor CCU abaixo do limite rígido). */
  std::optional<ChannelInfo> pickChannelOfMap(uint32_t mapId) const;

  static uint8_t loadBand(uint32_t ccu, uint32_t softCap, uint32_t hardCap);

  /** Força um heartbeat agora (ex.: logo depois de subir o WebSocket). */
  void heartbeatNow();

 private:
  void heartbeatLoop();
  void doHeartbeat();
  void refreshChannels();

  std::shared_ptr<Database::MySQLConnector> db_;
  Config cfg_;
  std::atomic<uint32_t> serverId_{0};
  std::atomic<uint32_t> softCap_{60};
  std::atomic<uint32_t> hardCap_{80};
  std::atomic<bool> draining_{false};
  std::atomic<bool> arenaHost_{false};
  bool hasTravelCols_ = false;
  bool alreadyRunning_ = false;
  /** SELECT das colunas de ChannelInfo (com ou sem as da viagem), alias g. */
  std::string infoColumnsSql() const;
  std::vector<ChannelInfo> queryInfos(const std::string& whereAndOrder, const std::vector<std::string>& params) const;
  std::function<uint32_t()> ccuProvider_;

  mutable std::mutex mu_;
  std::vector<ChannelInfo> channels_;

  std::mutex loopMu_;
  std::condition_variable loopCv_;
  std::atomic<bool> running_{false};
  bool wakeNow_ = false;
  std::thread thread_;
};

}  // namespace Zone
}  // namespace Umbra
