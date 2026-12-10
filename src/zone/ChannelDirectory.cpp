// ChannelDirectory.cpp — registro e heartbeat do canal em game_servers (Fase 1 dos canais).

#include "ChannelDirectory.hpp"

#include "core/Logger.hpp"
#include "database/MySQLConnector.hpp"

#include <chrono>

namespace Umbra {
namespace Zone {

namespace {

uint32_t toU32(const std::string& s, uint32_t def = 0) {
  try {
    return s.empty() ? def : static_cast<uint32_t>(std::stoul(s));
  } catch (...) {
    return def;
  }
}

std::string replaceAll(std::string text, const std::string& from, const std::string& to) {
  size_t pos = 0;
  while ((pos = text.find(from, pos)) != std::string::npos) {
    text.replace(pos, from.size(), to);
    pos += to.size();
  }
  return text;
}

}  // namespace

ChannelDirectory::ChannelDirectory(std::shared_ptr<Database::MySQLConnector> db, Config cfg)
    : db_(std::move(db)), cfg_(std::move(cfg)) {}

ChannelDirectory::~ChannelDirectory() { stop(); }

uint8_t ChannelDirectory::loadBand(uint32_t ccu, uint32_t softCap, uint32_t hardCap) {
  if (hardCap > 0 && ccu >= hardCap) return 3;  // lotado
  if (softCap > 0 && ccu >= softCap) return 2;  // cheio (só com motivo)
  if (ccu == 0) return 0;
  return 1;
}

bool ChannelDirectory::registerSelf() {
  auto& log = Core::Logger::getInstance();
  if (!db_ || !db_->isConnected()) return false;
  if (db_->executeQuery("SHOW TABLES LIKE 'game_servers'").empty()) {
    log.error("[ChannelDirectory] tabela game_servers ausente: rode www/umbra_api/scripts/create_game_servers.sql");
    return false;
  }

  const std::string mapStr = std::to_string(cfg_.mapId);
  const std::string chStr = std::to_string(cfg_.channelNo);
  auto rows = db_->executePreparedQuery(
      "SELECT server_id, enabled, soft_cap, hard_cap, "
      "(state <> 'offline' AND last_heartbeat IS NOT NULL AND last_heartbeat > NOW(3) - INTERVAL 15 SECOND) AS alive "
      "FROM game_servers WHERE map_id = ? AND channel_no = ? LIMIT 1",
      {mapStr, chStr});
  if (rows.empty()) {
    if (!cfg_.allowAutoRegister) {
      log.critical("[ChannelDirectory] mapa {} canal {} não cadastrado em game_servers (INSERT do GUIA_CANAIS_UE561.md §1)",
                   cfg_.mapId, cfg_.channelNo);
      return false;
    }
    uint64_t newId = 0;
    if (!db_->executePreparedInsert(
            "INSERT INTO game_servers (map_id, channel_no, state) VALUES (?, ?, 'starting')", {mapStr, chStr},
            newId) ||
        newId == 0) {
      log.error("[ChannelDirectory] falha ao cadastrar mapa {} canal {}", cfg_.mapId, cfg_.channelNo);
      return false;
    }
    serverId_ = static_cast<uint32_t>(newId);
    log.warn("[ChannelDirectory] mapa {} canal {} cadastrado automaticamente (server_id={}, fora de produção)",
             cfg_.mapId, cfg_.channelNo, newId);
  } else {
    const auto& r = rows[0];
    if (r.size() < 5) return false;
    if (toU32(r[1], 1) == 0) {
      log.critical("[ChannelDirectory] mapa {} canal {} está desativado (enabled=0)", cfg_.mapId, cfg_.channelNo);
      return false;
    }
    // Outro processo já é este canal (heartbeat recente). Subir de novo no mesmo server_id apagaria a
    // presença dos jogadores dele (limpeza de órfãos) e abriria o mesmo personagem em dois canais.
    if (toU32(r[4]) != 0) {
      alreadyRunning_ = true;
      log.critical("[ChannelDirectory] mapa {} canal {} já está rodando (server_id={}, heartbeat recente). "
                   "Pare o outro processo ou aguarde 15 s após uma queda.",
                   cfg_.mapId, cfg_.channelNo, r[0]);
      return false;
    }
    serverId_ = toU32(r[0]);
    softCap_ = toU32(r[2], 60);
    hardCap_ = toU32(r[3], 80);
  }

  const std::string idStr = std::to_string(serverId_.load());
  cfg_.publicUrl = replaceAll(cfg_.publicUrlTemplate, "{server_id}", idStr);
  cfg_.publicUrl = replaceAll(cfg_.publicUrl, "{port}", std::to_string(cfg_.wsPort));
  if (cfg_.publicUrl.size() > 256) cfg_.publicUrl.resize(256);

  if (!db_->executePreparedInsert(
          "UPDATE game_servers SET public_url = ?, internal_host = ?, ws_port = ?, admin_port = ?, "
          "build_version = ?, state = 'starting', ccu = 0, last_heartbeat = NOW(3) WHERE server_id = ?",
          {cfg_.publicUrl, cfg_.internalHost, std::to_string(cfg_.wsPort), std::to_string(cfg_.adminPort),
           cfg_.buildVersion, idStr})) {
    log.error("[ChannelDirectory] falha ao gravar dados do canal server_id={}", idStr);
    return false;
  }
  log.info("[ChannelDirectory] canal registrado: server_id={} mapa={} canal={} url={} build={}", idStr, cfg_.mapId,
           cfg_.channelNo, cfg_.publicUrl, cfg_.buildVersion);
  refreshChannels();
  return true;
}

void ChannelDirectory::start(std::function<uint32_t()> ccuProvider) {
  if (serverId_ == 0 || running_.exchange(true)) return;
  ccuProvider_ = std::move(ccuProvider);
  thread_ = std::thread([this] { heartbeatLoop(); });
}

void ChannelDirectory::stop() {
  if (!running_.exchange(false)) return;
  loopCv_.notify_all();
  if (thread_.joinable()) thread_.join();
  if (db_ && db_->isConnected() && serverId_ != 0) {
    db_->executePreparedInsert("UPDATE game_servers SET state = 'offline', ccu = 0 WHERE server_id = ?",
                               {std::to_string(serverId_.load())});
  }
  Core::Logger::getInstance().info("[ChannelDirectory] canal server_id={} offline", serverId_.load());
}

void ChannelDirectory::heartbeatNow() {
  {
    std::lock_guard<std::mutex> lock(loopMu_);
    wakeNow_ = true;
  }
  loopCv_.notify_all();
}

void ChannelDirectory::heartbeatLoop() {
  while (running_) {
    doHeartbeat();
    std::unique_lock<std::mutex> lock(loopMu_);
    loopCv_.wait_for(lock, std::chrono::seconds(kHeartbeatSeconds), [this] { return !running_ || wakeNow_; });
    wakeNow_ = false;
  }
}

void ChannelDirectory::doHeartbeat() {
  if (!db_ || !db_->isConnected() || serverId_ == 0) return;
  const uint32_t ccu = ccuProvider_ ? ccuProvider_() : 0;
  // starting -> online no primeiro heartbeat. draining (Manager) é mantido; offline só no stop().
  db_->executePreparedInsert(
      "UPDATE game_servers SET ccu = ?, last_heartbeat = NOW(3), "
      "state = IF(state IN ('starting', 'offline'), 'online', state) WHERE server_id = ?",
      {std::to_string(ccu), std::to_string(serverId_.load())});
  refreshChannels();
}

void ChannelDirectory::refreshChannels() {
  if (!db_ || !db_->isConnected()) return;
  auto rows = db_->executePreparedQuery(
      "SELECT server_id, map_id, channel_no, public_url, state, ccu, soft_cap, hard_cap, build_version, enabled, "
      "(state IN ('online', 'draining') AND last_heartbeat IS NOT NULL "
      " AND last_heartbeat > NOW(3) - INTERVAL 15 SECOND) AS alive "
      "FROM game_servers WHERE map_id = ? ORDER BY channel_no",
      {std::to_string(cfg_.mapId)});
  std::vector<ChannelInfo> next;
  next.reserve(rows.size());
  for (const auto& r : rows) {
    if (r.size() < 11) continue;
    ChannelInfo c;
    c.serverId = toU32(r[0]);
    c.mapId = toU32(r[1]);
    c.channelNo = static_cast<uint16_t>(toU32(r[2]));
    c.publicUrl = r[3];
    c.state = r[4];
    c.ccu = toU32(r[5]);
    c.softCap = toU32(r[6], 60);
    c.hardCap = toU32(r[7], 80);
    c.buildVersion = r[8];
    c.enabled = toU32(r[9], 1) != 0;
    c.alive = toU32(r[10]) != 0;
    if (c.serverId == serverId_) {
      softCap_ = c.softCap;
      hardCap_ = c.hardCap;
      draining_ = (c.state == "draining");
    }
    next.push_back(std::move(c));
  }
  std::lock_guard<std::mutex> lock(mu_);
  channels_ = std::move(next);
}

std::vector<ChannelInfo> ChannelDirectory::channels() const {
  std::lock_guard<std::mutex> lock(mu_);
  return channels_;
}

std::optional<ChannelInfo> ChannelDirectory::findChannel(uint32_t serverId) const {
  std::lock_guard<std::mutex> lock(mu_);
  for (const auto& c : channels_) {
    if (c.serverId == serverId) return c;
  }
  return std::nullopt;
}

}  // namespace Zone
}  // namespace Umbra
