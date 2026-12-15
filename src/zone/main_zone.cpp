#include "ZoneServer.hpp"
#include "core/Timer.hpp"
#include "admin/AdminBootstrap.hpp"
#include "admin/ServiceAdminRegister.hpp"
#include "core/Logger.hpp"
#include "core/ConfigManager.hpp"
#include "database/MySQLConnector.hpp"
#include <csignal>
#include <cstdlib>
#include <atomic>
#include <thread>
#include <chrono>
#include <iostream>
#include <string>

#ifdef _WIN32
// Resolução do timer do Windows (padrão ~15,6 ms): sem isto o sleep_until de 3 ms do laço e a espera
// de 2 ms da thread de escrita do WS viram ~15,6 ms cada, somando até ~30 ms em toda ida e volta
// (medido no M0 da movimentação, docs_main/GUIA_MOVIMENTACAO_REDE_UE561.md). Declarado aqui para
// não puxar <windows.h> (macros min/max) para a zone.
extern "C" __declspec(dllimport) unsigned int __stdcall timeBeginPeriod(unsigned int uPeriod);
extern "C" __declspec(dllimport) unsigned int __stdcall timeEndPeriod(unsigned int uPeriod);
#pragma comment(lib, "winmm.lib")

namespace {
/** timeBeginPeriod(1) enquanto a zone roda; desfeito ao sair. */
struct UmbraTimerResolutionScope {
  UmbraTimerResolutionScope() { ok = timeBeginPeriod(1) == 0; }
  ~UmbraTimerResolutionScope() {
    if (ok) timeEndPeriod(1);
  }
  bool ok = false;
};
}  // namespace
#endif

std::atomic<bool> running(true);

void signalHandler(int signal) {
  if (signal == SIGINT || signal == SIGTERM) {
    running = false;
  }
}

int main(int argc, char* argv[]) {
  Umbra::Core::Logger::getInstance().initialize("logs/zone_server.log");
#ifdef _WIN32
  const UmbraTimerResolutionScope timerResolution;
  Umbra::Core::Logger::getInstance().info("[Zone] resolução do timer do Windows em 1 ms: {}",
                                          timerResolution.ok ? "ok" : "falhou");
#endif

  // Uso: zone_server <mapId>                               (legado = canal 1)
  //      zone_server --map <mapId> --channel <n> [--port <p>] [--admin-port <p>]
  // Canal = processo próprio (docs_main/PLANO_CANAIS_WORLD.md §4).
  int zoneId = 0;
  int channelNo = 1;
  int portOverride = 0;
  int adminPortOverride = 0;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    const bool hasValue = (i + 1 < argc);
    if (arg == "--map" && hasValue) {
      zoneId = std::atoi(argv[++i]);
    } else if (arg == "--channel" && hasValue) {
      channelNo = std::atoi(argv[++i]);
    } else if (arg == "--port" && hasValue) {
      portOverride = std::atoi(argv[++i]);
    } else if (arg == "--admin-port" && hasValue) {
      adminPortOverride = std::atoi(argv[++i]);
    } else if (i == 1 && !arg.empty() && arg[0] != '-') {
      zoneId = std::atoi(arg.c_str());
    }
  }
  if (zoneId < 0 || zoneId > 1000 || channelNo < 1 || channelNo > 99) {
    std::cerr << "[FAIL] --map 0..1000 e --channel 1..99\n";
    return 1;
  }
  // current_zone continua "Zone_<mapa>" (o canal não muda o mapa salvo do personagem).
  std::string zoneName = "Zone_" + std::to_string(zoneId);

  auto& configManager = Umbra::Core::ConfigManager::getInstance();
  // Produção: UMBRA_CONFIG aponta para um arquivo fora do repo (ex.: /etc/umbra/server.json).
  std::string configPath = "config/server.json";
  {
#ifdef _WIN32
    char* envBuf = nullptr;
    size_t envLen = 0;
    if (_dupenv_s(&envBuf, &envLen, "UMBRA_CONFIG") == 0 && envBuf != nullptr) {
      if (envBuf[0] != '\0') configPath = envBuf;
      free(envBuf);
    }
#else
    if (const char* envPath = std::getenv("UMBRA_CONFIG"); envPath && envPath[0] != '\0') {
      configPath = envPath;
    }
#endif
  }
  if (!configManager.loadConfig(configPath)) {
    std::cerr << "[FAIL] Config não carregada: " << configPath << "\n";
    return 1;
  }

  // Aplicar logging.level e logging.console_output do config (o initialize() acima
  // deixa o arquivo em DEBUG e o console em INFO). Logs por frame ficam em TRACE.
  Umbra::Core::Logger::getInstance().applyConfig(
      configManager.get<std::string>("logging.level", "INFO"),
      configManager.get<bool>("logging.console_output", true));

  // Porta padrão: base + mapa + (canal-1)*100 (canal 1 = igual ao legado). --port sobrepõe.
  const uint16_t zoneBase = configManager.get<uint16_t>("zone.base_port", 8082);
  uint16_t zonePort = static_cast<uint16_t>(portOverride > 0 ? portOverride
                                                              : zoneBase + zoneId + (channelNo - 1) * 100);

  std::cout << "===========================================\n";
  std::cout << "  UmbraEternum Zone Server                \n";
  std::cout << "  Zone: " << zoneName << " | Canal: " << channelNo << " | Port: " << zonePort << "\n";
  std::cout << "===========================================\n\n";

  Umbra::Core::Logger::getInstance().info("Starting Zone Server '{}' canal {} on port {}...", zoneName, channelNo,
                                          zonePort);

  std::shared_ptr<Umbra::Database::MySQLConnector> dbConnector;
  {
    Umbra::Database::MySQLConnector::Config dbConfig;
    dbConfig.host = configManager.get<std::string>("database.host", "localhost");
    dbConfig.port = static_cast<uint16_t>(configManager.get<uint32_t>("database.port", 3306));
    dbConfig.database = configManager.get<std::string>("database.name", "umbra_eternum");
    dbConfig.username = configManager.get<std::string>("database.user", "root");
    dbConfig.password = configManager.get<std::string>("database.password", "");
    dbConfig.poolSize = configManager.get<uint32_t>("database.pool_size", 5);

    dbConnector = std::make_shared<Umbra::Database::MySQLConnector>(dbConfig);
    if (!dbConnector->connect()) {
      Umbra::Core::Logger::getInstance().warn("Zone: Database connection failed");
      std::cout << "[WARN] Database connection failed\n";
      dbConnector.reset();
    } else {
      std::cout << "[OK] MySQL connected (pool: " << dbConfig.poolSize << " connections)\n";
    }
  }

  Umbra::Zone::ZoneServer::Config config;
  config.zoneId = static_cast<uint32_t>(zoneId);
  config.zoneName = zoneName;
  config.port = zonePort;
  config.maxPlayers = configManager.get<uint32_t>("zone.max_players_per_zone", 1000);
  config.dbConnector = dbConnector;
  config.channelNo = static_cast<uint16_t>(channelNo);

  // Admin: mesma regra da porta de jogo. Em produção, usar uma faixa própria
  // (admin.zone_base_port, ex.: 9300) longe das portas admin de auth/world/gateway.
  const uint16_t adminBase = configManager.get<uint16_t>("admin.zone_base_port", 9102);
  const uint16_t adminPort = static_cast<uint16_t>(
      adminPortOverride > 0 ? adminPortOverride : adminBase + zoneId + (channelNo - 1) * 100);
  config.adminPort = adminPort;

  Umbra::Zone::ZoneServer zoneServer(config);
  auto adminServer = Umbra::Admin::createFromConfig(
      zoneName, adminPort,
      [](int) { running = false; });
  if (adminServer) {
    Umbra::Admin::registerZoneCommands(adminServer->getRegistry(), zoneServer);
    adminServer->start();
  }

  if (!zoneServer.start()) {
    std::cerr << "[FAIL] Zone Server failed to start\n";
    return 1;
  }

  std::signal(SIGINT, signalHandler);
  std::signal(SIGTERM, signalHandler);

  std::cout << "[OK] Zone Server '" << zoneName << "' running on port " << zonePort << "\n";
  std::cout << "  Admin port: " << adminPort << "\n";
  std::cout << "\n  Press Ctrl+C to stop.\n\n";

  auto lastUpdate = std::chrono::steady_clock::now();
  auto nextFullUpdate = lastUpdate;
  // Pump leve a cada ~3ms (inbound + hits adiados); update pesado a ~16ms (~62Hz).
  // Antes o loop dormia 16ms fixos, então um cast que chegasse logo após o drain
  // esperava até ~16ms só para ser enfileirado, e cada skill em sequência
  // acumulava esse atraso. Agora o inbound é drenado quase na hora.
  constexpr auto kPumpPeriod = std::chrono::milliseconds(3);
  constexpr auto kFullUpdatePeriod = std::chrono::milliseconds(16);

  // Telemetria do loop (steady_clock, sem I/O no caminho normal): só loga anomalias
  // — gap entre pumps >= 200ms (pausa do host/VM) ou fase >= 50ms — com throttle.
  Umbra::Core::LogThrottle pumpGapThrottle(2000);
  Umbra::Core::LogThrottle loopPhaseThrottle(2000);
  int64_t lastPumpMs = Umbra::Core::steadyNowMs();
  auto nextPumpAt = std::chrono::steady_clock::now();
  while (running) {
    auto now = std::chrono::steady_clock::now();

    const int64_t loopT0 = Umbra::Core::steadyNowMs();
    const int64_t gap = loopT0 - lastPumpMs;
    if (gap >= 200 && pumpGapThrottle.allow()) {
      Umbra::Core::Logger::getInstance().warn(
          "[Zone] loop parado {}ms entre pumps (pausa do host/VM?) +{} omitidos",
          gap, pumpGapThrottle.takeSuppressed());
    }
    zoneServer.pumpInbound();
    const int64_t pumpMs = Umbra::Core::steadyNowMs() - loopT0;

    int64_t updateMs = 0;
    if (now >= nextFullUpdate) {
      float deltaTime = std::chrono::duration<float>(now - lastUpdate).count();
      lastUpdate = now;
      const int64_t u0 = Umbra::Core::steadyNowMs();
      zoneServer.update(deltaTime);
      updateMs = Umbra::Core::steadyNowMs() - u0;
      // Agenda o próximo update pesado a partir do alvo (não do fim do trabalho),
      // para não acumular drift quando um update pontual passar de 16ms.
      nextFullUpdate += kFullUpdatePeriod;
      if (nextFullUpdate < now) nextFullUpdate = now + kFullUpdatePeriod;
    }

    // Catch-up: evidência no Proxmox mostrou sleep_for(3ms) retornando em 2.6–3.0s
    // (sleepMs dominante; pump/update ~0) a cada ~30s — pause do host/VM.
    // Se já estamos atrasados, NÃO dormir de novo: bombeia hits pendentes na hora.
    // Não ler /proc nem fazer I/O aqui (amplificava o lag no Proxmox).
    int64_t sleepMs = 0;
    nextPumpAt += kPumpPeriod;
    now = std::chrono::steady_clock::now();
    if (nextPumpAt > now) {
      const int64_t sleepT0 = Umbra::Core::steadyNowMs();
      std::this_thread::sleep_until(nextPumpAt);
      sleepMs = Umbra::Core::steadyNowMs() - sleepT0;
    } else {
      // Reseta a agenda para não tentar “pagar” segundos de atraso do hypervisor.
      nextPumpAt = now;
    }
    if ((pumpMs >= 50 || updateMs >= 50 || sleepMs >= 50) && loopPhaseThrottle.allow()) {
      Umbra::Core::Logger::getInstance().warn(
          "[Zone] fase lenta no loop: pump={}ms update={}ms sleep={}ms +{} omitidos",
          pumpMs, updateMs, sleepMs, loopPhaseThrottle.takeSuppressed());
    }
    lastPumpMs = Umbra::Core::steadyNowMs();
  }

  std::cout << "\nShutting down Zone Server...\n";
  if (adminServer) adminServer->stop();
  zoneServer.stop();
  std::cout << "[OK] Zone Server '" << zoneName << "' stopped\n";

  return 0;
}
