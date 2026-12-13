#pragma once

#include "AdminServer.hpp"
#include "core/ConfigManager.hpp"
#include "core/Logger.hpp"
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace Umbra {
namespace Admin {

/** Helper para iniciar AdminServer a partir de config/server.json. */
inline std::unique_ptr<AdminServer> createFromConfig(
    const std::string& serviceName,
    uint16_t port,
    std::function<void(int)> onShutdown = nullptr) {
  auto& cm = Core::ConfigManager::getInstance();
  if (!cm.get<bool>("admin.enabled", true)) {
    return nullptr;
  }

  AdminServer::Config cfg;
  cfg.enabled = true;
  cfg.port = port;
  cfg.bindHost = cm.get<std::string>("admin.bind_host", "127.0.0.1");
  if (cfg.bindHost.empty()) {
    cfg.bindHost = "127.0.0.1";
  }
  // Rodada 31 (A1): o canal admin é TCP em texto puro (só o handshake é autenticado; os comandos
  // depois dele não). Fora do loopback, quem enxerga a rede sequestra a sessão. Só com opt-in.
  const bool loopback = cfg.bindHost == "127.0.0.1" || cfg.bindHost == "::1" || cfg.bindHost == "localhost";
  if (!loopback) {
    if (!cm.get<bool>("admin.allow_remote", false)) {
      Core::Logger::getInstance().critical(
          "Admin '{}': admin.bind_host={} fora do loopback sem admin.allow_remote=true; usando 127.0.0.1 "
          "(use túnel SSH/VPN para o Manager remoto)",
          serviceName, cfg.bindHost);
      cfg.bindHost = "127.0.0.1";
    } else {
      Core::Logger::getInstance().warn(
          "Admin '{}': escutando em {} (admin.allow_remote=true). Canal sem criptografia: "
          "restrinja a porta no firewall a uma rede privada",
          serviceName, cfg.bindHost);
    }
  }
  cfg.sharedSecret = cm.get<std::string>("admin.shared_secret", "");
  // Rodada 31 (A2): um handshake capturado permite testar senhas offline (HMAC do nonce).
  // Segredo curto em produção desliga o canal; nos outros ambientes, só avisa.
  constexpr size_t kMinAdminSecretLen = 32;
  if (!cfg.sharedSecret.empty() && cfg.sharedSecret.size() < kMinAdminSecretLen) {
    if (cm.get<std::string>("environment", "development") == "production") {
      Core::Logger::getInstance().critical(
          "Admin '{}': admin.shared_secret com menos de {} caracteres em produção; canal admin desligado",
          serviceName, kMinAdminSecretLen);
      return nullptr;
    }
    Core::Logger::getInstance().warn(
        "Admin '{}': admin.shared_secret com menos de {} caracteres (troque antes da produção)",
        serviceName, kMinAdminSecretLen);
  }
  cfg.serviceName = serviceName;
  cfg.configPath = "config/server.json";
  cfg.rateLimitPerMinute = cm.get<uint32_t>("admin.rate_limit_per_minute", 120);
  // Fase 3: em produção, só o handshake com desafio do servidor (hello -> challenge).
  cfg.allowLegacyHandshake = cm.get<bool>(
      "admin.allow_legacy_handshake",
      cm.get<std::string>("environment", "development") != "production");

  auto server = std::make_unique<AdminServer>(cfg);
  if (onShutdown) {
    server->getContext().requestShutdown = std::move(onShutdown);
  }
  return server;
}

}  // namespace Admin
}  // namespace Umbra
