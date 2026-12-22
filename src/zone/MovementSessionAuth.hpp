#pragma once

#include "auth/JWTManager.hpp"
#include "database/MySQLConnector.hpp"
#include "zone/MovementProtocol.hpp"
#include "core/Logger.hpp"

#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace Umbra {
namespace Zone {

enum class ClientAuthState : uint8_t { Pending = 0, Authenticated = 1, Rejected = 2 };

/** Sessão autenticada (checagem em lote de session_version, Fase 1 dos canais §6.3). */
struct AuthenticatedSession {
  uint32_t clientId = 0;
  uint32_t accountId = 0;
  uint32_t sessionVersion = 0;
};

/** Autenticação WS por JWT + session_version (sessão única por conta). */
class MovementSessionAuth {
 public:
  void setJwtManager(Umbra::Auth::JWTManager* jwt) { jwt_ = jwt; }
  void setDatabase(std::shared_ptr<Umbra::Database::MySQLConnector> db) { db_ = std::move(db); }

  void onClientConnected(uint32_t clientId) {
    std::lock_guard<std::mutex> lock(mu_);
    clientAuthState_[clientId] = ClientAuthState::Pending;
    authDeadlineByClient_[clientId] =
        std::chrono::steady_clock::now() + std::chrono::seconds(kAuthTimeoutSeconds);
  }

  void onClientDisconnected(uint32_t clientId) {
    std::lock_guard<std::mutex> lock(mu_);
    auto accIt = clientIdToAccountId_.find(clientId);
    if (accIt != clientIdToAccountId_.end()) {
      auto mapIt = accountIdToClientId_.find(accIt->second);
      if (mapIt != accountIdToClientId_.end() && mapIt->second == clientId) {
        accountIdToClientId_.erase(mapIt);
      }
    }
    clientAuthState_.erase(clientId);
    clientIdToAccountId_.erase(clientId);
    authDeadlineByClient_.erase(clientId);
    clientSessionVersion_.erase(clientId);
  }

  ClientAuthState getAuthState(uint32_t clientId) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = clientAuthState_.find(clientId);
    return it != clientAuthState_.end() ? it->second : ClientAuthState::Rejected;
  }

  bool isAuthenticated(uint32_t clientId) const {
    return getAuthState(clientId) == ClientAuthState::Authenticated;
  }

  uint32_t getAccountIdForClient(uint32_t clientId) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = clientIdToAccountId_.find(clientId);
    return it != clientIdToAccountId_.end() ? it->second : 0;
  }

  /** Conexão autenticada da conta (0 = nenhuma). Rodada 11: kick_account do admin. */
  uint32_t getClientIdForAccount(uint32_t accountId) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = accountIdToClientId_.find(accountId);
    return it != accountIdToClientId_.end() ? it->second : 0;
  }

  uint32_t getSessionVersionForClient(uint32_t clientId) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = clientSessionVersion_.find(clientId);
    return it != clientSessionVersion_.end() ? it->second : 0;
  }

  std::vector<AuthenticatedSession> snapshotAuthenticated() const {
    std::lock_guard<std::mutex> lock(mu_);
    std::vector<AuthenticatedSession> out;
    out.reserve(clientIdToAccountId_.size());
    for (const auto& [cid, accountId] : clientIdToAccountId_) {
      auto stIt = clientAuthState_.find(cid);
      if (stIt == clientAuthState_.end() || stIt->second != ClientAuthState::Authenticated) continue;
      auto svIt = clientSessionVersion_.find(cid);
      out.push_back(AuthenticatedSession{cid, accountId, svIt != clientSessionVersion_.end() ? svIt->second : 0});
    }
    return out;
  }

  bool playerBelongsToAccount(uint32_t playerId, uint32_t accountId) const {
    if (!db_ || !db_->isConnected() || playerId == 0 || accountId == 0) return false;
    auto opt = db_->executePreparedScalar(
        "SELECT id FROM players WHERE id = ? AND account_id = ? LIMIT 1",
        {std::to_string(playerId), std::to_string(accountId)});
    if (opt.has_value() && !opt->empty()) return true;
    const auto rows = db_->executeQuery(
        "SELECT id FROM players WHERE id = " + std::to_string(playerId) +
        " AND account_id = " + std::to_string(accountId) + " LIMIT 1");
    return !rows.empty() && !rows[0].empty();
  }

  /**
   * Rodada 11 (N1): identidade pública do personagem lida do banco (nome, título, guilda, classe,
   * cabelo, cabeça, cor do cabelo, tom de pele). O PlayerInfoUpdate do cliente não é mais a fonte:
   * dava para virar "GM" no chat. hair_color/skin_tone só existem após add_players_hair_color_skin_tone.sql
   * (detectado uma vez; rodar a migration pede reiniciar a zone).
   */
  bool loadPublicIdentity(uint32_t playerId, std::string& name, std::string& title, std::string& guild,
                          uint32_t& classId, uint32_t& hair, uint32_t& head, uint32_t& hairColor,
                          uint32_t& skinTone) const {
    hairColor = 0;
    skinTone = 0;
    if (!db_ || !db_->isConnected() || playerId == 0) return false;
    static const bool hasColorCols = [this]() {
      const auto r = db_->executeQuery("SHOW COLUMNS FROM players LIKE 'skin_tone'");
      return !r.empty();
    }();
    const std::string colorCols = hasColorCols ? ", p.hair_color, p.skin_tone" : ", 0, 0";
    const auto rows = db_->executePreparedQuery(
        "SELECT p.character_name, COALESCE(t.title_name, ''), COALESCE(g.guild_name, ''), "
        "COALESCE(p.class_id, 0), COALESCE(p.hair, 0), COALESCE(p.head, 0)" + colorCols + " FROM players p "
        "LEFT JOIN titles t ON t.title_id = p.equipped_title_id "
        "LEFT JOIN guilds g ON g.guild_id = p.current_guild_id WHERE p.id = ? LIMIT 1",
        {std::to_string(playerId)});
    if (rows.empty() || rows[0].size() < 6) return false;
    auto toU32 = [](const std::string& v) -> uint32_t {
      try {
        return static_cast<uint32_t>(std::stoul(v));
      } catch (...) {
        return 0;
      }
    };
    name = rows[0][0];
    title = rows[0][1];
    guild = rows[0][2];
    classId = toU32(rows[0][3]);
    hair = toU32(rows[0][4]);
    head = toU32(rows[0][5]);
    if (rows[0].size() >= 8) {
      hairColor = toU32(rows[0][6]);
      skinTone = toU32(rows[0][7]);
    }
    return !name.empty();
  }

  /**
   * Rodada 11 (N2): malhas que o personagem pode exibir = caminhos ("path"/"skeletal_mesh_path")
   * do visual_meshes_json dos itens equipados; materials = "material" das peças desses itens;
   * maxRefine = maior refino equipado. false = sem banco.
   */
  bool loadAllowedEquipmentVisuals(uint32_t playerId, std::unordered_set<std::string>& paths,
                                   std::unordered_set<std::string>& materials, uint8_t& maxRefine) const {
    paths.clear();
    materials.clear();
    maxRefine = 0;
    if (!db_ || !db_->isConnected() || playerId == 0) return false;
    // Coluna legada (add_item_skeletal_mesh_path.sql) pode não existir: detecta uma vez.
    static int hasLegacySkm = -1;
    if (hasLegacySkm < 0) {
      hasLegacySkm = db_->executeQuery("SHOW COLUMNS FROM item_templates LIKE 'skeletal_mesh_path'").empty() ? 0 : 1;
    }
    const std::string legacyCol = hasLegacySkm ? "COALESCE(it.skeletal_mesh_path, '')" : "''";
    const auto rows = db_->executePreparedQuery(
        "SELECT COALESCE(it.visual_meshes_json, ''), COALESCE(pi.refinement_level, 0), " + legacyCol +
            " FROM player_inventory pi JOIN item_templates it ON it.item_id = pi.item_template_id "
            "WHERE pi.player_id = ? AND pi.is_equipped = 1",
        {std::to_string(playerId)});
    std::function<void(const nlohmann::json&)> collect = [&](const nlohmann::json& j) {
      if (j.is_object()) {
        for (auto it = j.begin(); it != j.end(); ++it) {
          if ((it.key() == "path" || it.key() == "skeletal_mesh_path") && it.value().is_string()) {
            paths.insert(it.value().get<std::string>());
          } else if (it.key() == "material" && it.value().is_string()) {
            materials.insert(it.value().get<std::string>());
          } else {
            collect(it.value());
          }
        }
      } else if (j.is_array()) {
        for (const auto& v : j) collect(v);
      }
    };
    for (const auto& r : rows) {
      if (r.size() < 2) continue;
      try {
        maxRefine = static_cast<uint8_t>(std::max<int>(maxRefine, std::clamp(std::stoi(r[1]), 0, 255)));
      } catch (...) {
      }
      if (r.size() >= 3 && !r[2].empty()) paths.insert(r[2]);
      if (r[0].empty()) continue;
      const auto j = nlohmann::json::parse(r[0], nullptr, false);
      if (!j.is_discarded()) collect(j);
    }
    return true;
  }

  /** Retorna clientId anterior da mesma conta (0 se nenhum) para kick com mensagem. */
  bool handleSessionAuth(uint32_t clientId, const std::string& token, uint32_t& outKickClientId,
                         std::string& outKickMessage) {
    outKickClientId = 0;
    outKickMessage.clear();
    if (!jwt_ || !db_ || !db_->isConnected()) {
      rejectClient(clientId, SessionRevokeReason::InvalidToken, "Servidor indisponivel.");
      return false;
    }

    auto payloadOpt = jwt_->validateToken(token);
    if (!payloadOpt) {
      rejectClient(clientId, SessionRevokeReason::InvalidToken, "Token invalido ou expirado.");
      return false;
    }

    const uint32_t accountId = static_cast<uint32_t>(payloadOpt->accountId);
    const uint32_t tokenSv = payloadOpt->sessionVersion;

    auto dbSvOpt = db_->executePreparedScalar(
        "SELECT session_version FROM accounts WHERE id = ? LIMIT 1", {std::to_string(accountId)});
    if (!dbSvOpt || dbSvOpt->empty()) {
      // Fallback: prepared scalar pode falhar em colunas INT remotas (MySQL 8.4).
      const auto rows = db_->executeQuery(
          "SELECT session_version FROM accounts WHERE id = " + std::to_string(accountId) + " LIMIT 1");
      if (!rows.empty() && !rows[0].empty()) {
        dbSvOpt = rows[0][0];
      }
    }
    if (!dbSvOpt || dbSvOpt->empty()) {
      rejectClient(clientId, SessionRevokeReason::InvalidToken, "Conta nao encontrada.");
      return false;
    }

    uint32_t dbSv = 0;
    try {
      dbSv = static_cast<uint32_t>(std::stoul(*dbSvOpt));
    } catch (...) {
      rejectClient(clientId, SessionRevokeReason::InvalidToken, "Sessao invalida.");
      return false;
    }

    if (tokenSv != dbSv) {
      rejectClient(clientId, SessionRevokeReason::InvalidToken,
                   "Sessao expirada. Faca login novamente.");
      return false;
    }

    // Rodada 11 (B1): conta banida não entra (antes valia o token até expirar).
    const auto bannedOpt = db_->executePreparedScalar(
        "SELECT COALESCE(banned, 0) FROM accounts WHERE id = ? LIMIT 1", {std::to_string(accountId)});
    if (bannedOpt && !bannedOpt->empty() && *bannedOpt != "0") {
      rejectClient(clientId, SessionRevokeReason::Generic, "Conta banida.");
      return false;
    }

    {
      std::lock_guard<std::mutex> lock(mu_);
      auto oldIt = accountIdToClientId_.find(accountId);
      if (oldIt != accountIdToClientId_.end() && oldIt->second != clientId) {
        outKickClientId = oldIt->second;
        outKickMessage = "Sua conta entrou em outro cliente.";
        accountIdToClientId_.erase(oldIt);
        clientAuthState_.erase(outKickClientId);
        clientIdToAccountId_.erase(outKickClientId);
        authDeadlineByClient_.erase(outKickClientId);
        clientSessionVersion_.erase(outKickClientId);
      }
      clientAuthState_[clientId] = ClientAuthState::Authenticated;
      clientIdToAccountId_[clientId] = accountId;
      accountIdToClientId_[accountId] = clientId;
      clientSessionVersion_[clientId] = tokenSv;
      authDeadlineByClient_.erase(clientId);
    }

    Core::Logger::getInstance().info("WS client {} autenticado account={} session_version={}",
                                    clientId, accountId, tokenSv);
    return true;
  }

  void tickAuthTimeouts(const std::function<void(uint32_t, SessionRevokeReason, const std::string&)>& onExpire) {
    const auto now = std::chrono::steady_clock::now();
    std::vector<uint32_t> expired;
    {
      std::lock_guard<std::mutex> lock(mu_);
      for (const auto& [cid, deadline] : authDeadlineByClient_) {
        auto stIt = clientAuthState_.find(cid);
        if (stIt != clientAuthState_.end() && stIt->second == ClientAuthState::Pending && now >= deadline) {
          expired.push_back(cid);
        }
      }
      for (uint32_t cid : expired) {
        clientAuthState_[cid] = ClientAuthState::Rejected;
        authDeadlineByClient_.erase(cid);
      }
    }
    for (uint32_t cid : expired) {
      onExpire(cid, SessionRevokeReason::AuthTimeout, "Tempo de autenticacao esgotado.");
    }
  }

 private:
  static constexpr int kAuthTimeoutSeconds = 30;

  void rejectClient(uint32_t clientId, SessionRevokeReason reason, const std::string& message) {
    std::lock_guard<std::mutex> lock(mu_);
    clientAuthState_[clientId] = ClientAuthState::Rejected;
    authDeadlineByClient_.erase(clientId);
    (void)reason;
    (void)message;
    Core::Logger::getInstance().warn("WS client {} auth rejeitada: {}", clientId, message);
  }

  Umbra::Auth::JWTManager* jwt_ = nullptr;
  std::shared_ptr<Umbra::Database::MySQLConnector> db_;
  mutable std::mutex mu_;
  std::unordered_map<uint32_t, ClientAuthState> clientAuthState_;
  std::unordered_map<uint32_t, uint32_t> clientIdToAccountId_;
  std::unordered_map<uint32_t, uint32_t> accountIdToClientId_;
  std::unordered_map<uint32_t, uint32_t> clientSessionVersion_;
  std::unordered_map<uint32_t, std::chrono::steady_clock::time_point> authDeadlineByClient_;
};

}  // namespace Zone
}  // namespace Umbra
