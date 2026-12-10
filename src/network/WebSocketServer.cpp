#include "WebSocketServer.hpp"
#include "core/Logger.hpp"
#include "core/Utils.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <mutex>
#include <sstream>
#include <thread>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #define CLOSE_SOCKET closesocket
  // Non-blocking via FIONBIO em configureClientSocket.
  #define WS_SEND_FLAGS 0
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <netinet/tcp.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <errno.h>
  #define SOCKET int
  #define INVALID_SOCKET -1
  #define SOCKET_ERROR -1
  #define CLOSE_SOCKET close
  #ifndef MSG_NOSIGNAL
    #define MSG_NOSIGNAL 0
  #endif
  // MSG_DONTWAIT só no send: recv do handleClient continua bloqueante.
  #define WS_SEND_FLAGS (MSG_NOSIGNAL | MSG_DONTWAIT)
#endif

namespace Umbra {
namespace Network {

namespace {
inline int64_t steadyNowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

std::string toLowerAscii(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return s;
}

std::string trimAscii(const std::string& s) {
  size_t b = 0;
  size_t e = s.size();
  while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}

/** Aceita só caracteres de IPv4/IPv6 (o valor vem de cabeçalho HTTP). */
bool looksLikeIp(const std::string& s) {
  if (s.empty() || s.size() > 45) return false;
  for (unsigned char c : s) {
    if (!(std::isxdigit(c) || c == '.' || c == ':')) return false;
  }
  return true;
}

void sendHttpError(int clientSocket, const char* statusLine) {
  std::string resp = std::string("HTTP/1.1 ") + statusLine +
                     "\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
  send(clientSocket, resp.c_str(), static_cast<int>(resp.size()), 0);
}
}  // namespace

void WebSocketServer::setLimits(const Limits& limits) {
  if (running_) {
    Core::Logger::getInstance().warn("WebSocketServer::setLimits ignorado: servidor já iniciado");
    return;
  }
  limits_ = limits;
}

std::string WebSocketServer::getClientAddress(uint32_t clientId) const {
  std::lock_guard<std::mutex> lock(clientsMutex_);
  auto it = clients_.find(clientId);
  return it != clients_.end() ? it->second.address : std::string();
}

bool WebSocketServer::tryReserveConnection(const std::string& ip, bool countGlobal) {
  std::lock_guard<std::mutex> lock(connCountMu_);
  if (countGlobal && limits_.maxConnections > 0 && connCountTotal_ >= limits_.maxConnections) {
    return false;
  }
  if (!ip.empty() && limits_.maxConnectionsPerIp > 0) {
    auto it = connCountByIp_.find(ip);
    if (it != connCountByIp_.end() && it->second >= limits_.maxConnectionsPerIp) {
      return false;
    }
  }
  if (countGlobal) ++connCountTotal_;
  if (!ip.empty()) ++connCountByIp_[ip];
  return true;
}

void WebSocketServer::releaseConnection(const std::string& ip, bool countGlobal) {
  std::lock_guard<std::mutex> lock(connCountMu_);
  if (countGlobal && connCountTotal_ > 0) --connCountTotal_;
  if (!ip.empty()) {
    auto it = connCountByIp_.find(ip);
    if (it != connCountByIp_.end()) {
      if (it->second <= 1) {
        connCountByIp_.erase(it);
      } else {
        --it->second;
      }
    }
  }
}

bool WebSocketServer::isTrustedProxy(const std::string& ip) const {
  return std::find(limits_.trustedProxies.begin(), limits_.trustedProxies.end(), ip) !=
         limits_.trustedProxies.end();
}

void WebSocketServer::setRecvTimeout(int socket, uint32_t ms) {
#ifdef _WIN32
  DWORD timeoutMs = ms;
  setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO,
             reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
#else
  timeval tv{};
  tv.tv_sec = static_cast<time_t>(ms / 1000);
  tv.tv_usec = static_cast<suseconds_t>((ms % 1000) * 1000);
  setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}

WebSocketServer::WebSocketServer(uint16_t port)
    : port_(port),
      serverSocket_(INVALID_SOCKET),
      running_(false),
      nextClientId_(1) {
#ifdef _WIN32
  WSADATA wsaData;
  WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
}

WebSocketServer::~WebSocketServer() {
  stop();
#ifdef _WIN32
  WSACleanup();
#endif
}

bool WebSocketServer::start() {
  if (running_) {
    Core::Logger::getInstance().warn("WebSocketServer already running");
    return false;
  }
  
  if (!initializeSocket()) {
    return false;
  }
  
  running_ = true;
  acceptThread_ = std::make_unique<std::thread>(&WebSocketServer::acceptLoop, this);
  writerThread_ = std::make_unique<std::thread>(&WebSocketServer::writerLoop, this);
  
  Core::Logger::getInstance().info("WebSocketServer started on port {}", port_);
  return true;
}

void WebSocketServer::stop() {
  if (!running_) {
    return;
  }
  
  running_ = false;
  signalWriter();

  // 1) Fechar o socket de escuta antes do join: accept() bloqueado só retorna assim.
  if (serverSocket_ != INVALID_SOCKET) {
#ifdef _WIN32
    shutdown(static_cast<SOCKET>(serverSocket_), SD_BOTH);
#else
    shutdown(serverSocket_, SHUT_RDWR);
#endif
    closeSocket(serverSocket_);
    serverSocket_ = INVALID_SOCKET;
  }
  if (acceptThread_ && acceptThread_->joinable()) {
    acceptThread_->join();
  }

  if (writerThread_ && writerThread_->joinable()) {
    writerThread_->join();
  }
  writerThread_.reset();

  // 2) Acordar o recv() de cada cliente; a thread dele faz disconnect + close.
  std::vector<std::shared_ptr<OutQueue>> queues;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    for (auto& [id, client] : clients_) {
      if (client.outQ) queues.push_back(client.outQ);
    }
  }
  for (auto& q : queues) {
    std::lock_guard<std::mutex> lk(q->mu);
    q->closed = true;
    wakeClientSocketLocked(*q);
  }

  // 3) Join dos workers (stop() chamado de dentro de um callback não dá join em si mesmo).
  const auto selfId = std::this_thread::get_id();
  for (auto& worker : workerThreads_) {
    if (!worker.thread || !worker.thread->joinable()) continue;
    if (worker.thread->get_id() == selfId) {
      worker.thread->detach();
    } else {
      worker.thread->join();
    }
  }
  workerThreads_.clear();

  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    for (auto& [id, client] : clients_) {
      if (client.outQ) {
        std::lock_guard<std::mutex> lk(client.outQ->mu);
        closeClientSocketLocked(*client.outQ);
      } else {
        closeSocket(client.socket);
      }
    }
    clients_.clear();
  }

  Core::Logger::getInstance().info("WebSocketServer stopped");
}

bool WebSocketServer::isRunning() const {
  return running_;
}

void WebSocketServer::setMessageCallback(MessageCallback callback) {
  messageCallback_ = callback;
}

void WebSocketServer::setBinaryCallback(BinaryCallback callback) {
  binaryCallback_ = callback;
}

void WebSocketServer::setConnectionCallback(ConnectionCallback callback) {
  connectionCallback_ = callback;
}

bool WebSocketServer::sendText(uint32_t clientId, const std::string& message) {
  WebSocketFrame frame;
  frame.opcode = WebSocketFrame::OpCode::TEXT;
  frame.fin = true;
  frame.payload.assign(message.begin(), message.end());
  return sendFrameToClient(clientId, frame);
}

bool WebSocketServer::sendBinary(uint32_t clientId, const std::vector<uint8_t>& data) {
  WebSocketFrame frame;
  frame.opcode = WebSocketFrame::OpCode::BINARY;
  frame.fin = true;
  frame.payload = data;
  return sendFrameToClient(clientId, frame);
}

bool WebSocketServer::sendFrameToClient(uint32_t clientId, const WebSocketFrame& frame) {
  // Envio assíncrono: codifica o frame e enfileira. A writer thread coalesce e
  // envia via send() não-bloqueante. Nunca bloqueia o chamador (combat/tick/recv).
  std::vector<uint8_t> bytes;
  encodeFrame(frame, bytes);
  return enqueueEncodedFrame(clientId, std::move(bytes));
}

void WebSocketServer::encodeFrame(const WebSocketFrame& frame, std::vector<uint8_t>& out) {
  out.clear();
  uint8_t header = (frame.fin ? 0x80 : 0x00) | static_cast<uint8_t>(frame.opcode);
  out.push_back(header);

  const size_t payloadLen = frame.payload.size();
  if (payloadLen < 126) {
    out.push_back(static_cast<uint8_t>(payloadLen));
  } else if (payloadLen < 65536) {
    out.push_back(126);
    out.push_back(static_cast<uint8_t>((payloadLen >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(payloadLen & 0xFF));
  } else {
    out.push_back(127);
    for (int i = 7; i >= 0; --i) {
      out.push_back(static_cast<uint8_t>((payloadLen >> (i * 8)) & 0xFF));
    }
  }
  out.insert(out.end(), frame.payload.begin(), frame.payload.end());
}

bool WebSocketServer::enqueueEncodedFrame(uint32_t clientId, std::vector<uint8_t>&& bytes) {
  if (bytes.empty()) return true;
  std::shared_ptr<OutQueue> q;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    auto it = clients_.find(clientId);
    if (it == clients_.end() || !it->second.handshakeComplete || !it->second.outQ) {
      return false;
    }
    q = it->second.outQ;
  }

  bool overflow = false;
  {
    std::lock_guard<std::mutex> lk(q->mu);
    if (q->closed) return false;
    if (q->bytes + bytes.size() > kMaxOutboundBytes) {
      overflow = true;  // cliente lento: fila estourou
    } else {
      q->bytes += bytes.size();
      q->frames.push_back(std::move(bytes));
    }
  }

  if (overflow) {
    Core::Logger::getInstance().warn(
        "WebSocket client {} outbound queue overflow (>{}B) — disconnecting slow client",
        clientId, kMaxOutboundBytes);
    disconnect(clientId);
    return false;
  }

  signalWriter();
  return true;
}

bool WebSocketServer::sendBinaryBatch(
    uint32_t clientId, const std::vector<const std::vector<uint8_t>*>& messages) {
  if (messages.empty()) return true;

  // Codifica todos os frames fora dos locks.
  std::vector<std::vector<uint8_t>> encoded;
  encoded.reserve(messages.size());
  size_t addBytes = 0;
  for (const auto* m : messages) {
    if (m == nullptr || m->empty()) continue;
    WebSocketFrame frame;
    frame.opcode = WebSocketFrame::OpCode::BINARY;
    frame.fin = true;
    frame.payload = *m;
    std::vector<uint8_t> b;
    encodeFrame(frame, b);
    addBytes += b.size();
    encoded.push_back(std::move(b));
  }
  if (encoded.empty()) return true;

  std::shared_ptr<OutQueue> q;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    auto it = clients_.find(clientId);
    if (it == clients_.end() || !it->second.handshakeComplete || !it->second.outQ) {
      return false;
    }
    q = it->second.outQ;
  }

  bool overflow = false;
  {
    std::lock_guard<std::mutex> lk(q->mu);
    if (q->closed) return false;
    if (q->bytes + addBytes > kMaxOutboundBytes) {
      overflow = true;
    } else {
      for (auto& b : encoded) {
        q->bytes += b.size();
        q->frames.push_back(std::move(b));
      }
    }
  }

  if (overflow) {
    Core::Logger::getInstance().warn(
        "WebSocket client {} outbound queue overflow (batch) — disconnecting slow client",
        clientId);
    disconnect(clientId);
    return false;
  }

  signalWriter();
  return true;
}

std::vector<std::shared_ptr<WebSocketServer::OutQueue>> WebSocketServer::snapshotOutQueues() {
  std::vector<std::shared_ptr<OutQueue>> out;
  std::lock_guard<std::mutex> lock(clientsMutex_);
  out.reserve(clients_.size());
  for (const auto& [id, client] : clients_) {
    if (client.handshakeComplete && client.outQ) {
      out.push_back(client.outQ);
    }
  }
  return out;
}

void WebSocketServer::signalWriter() {
  {
    std::lock_guard<std::mutex> lk(writerMu_);
    writerWake_ = true;
  }
  writerCv_.notify_one();
}

void WebSocketServer::flushOutQueue(OutQueue& q, bool& disconnectOut) {
  std::lock_guard<std::mutex> lk(q.mu);
  if (q.closed || q.socket == INVALID_SOCKET) {
    return;
  }
  if (q.frames.empty()) {
    q.stalledSinceMs = 0;
    return;
  }

  // Coalesce todos os frames pendentes (até o cap) em um único buffer, honrando
  // o offset do frame parcialmente enviado na frente.
  thread_local std::vector<uint8_t> buf;
  buf.clear();
  for (size_t i = 0; i < q.frames.size(); ++i) {
    const auto& f = q.frames[i];
    const size_t start = (i == 0) ? q.headOffset : 0;
    if (start >= f.size()) continue;
    buf.insert(buf.end(), f.begin() + start, f.end());
    if (buf.size() >= kWriterCoalesceCap) break;
  }
  if (buf.empty()) {
    q.stalledSinceMs = 0;
    return;
  }

  const int n = ::send(q.socket, reinterpret_cast<const char*>(buf.data()),
                       static_cast<int>(buf.size()), WS_SEND_FLAGS);
  if (n > 0) {
    // Avança a fila consumindo `n` bytes a partir do headOffset atual.
    size_t adv = static_cast<size_t>(n);
    while (adv > 0 && !q.frames.empty()) {
      auto& front = q.frames.front();
      const size_t rem = front.size() - q.headOffset;
      if (adv >= rem) {
        adv -= rem;
        q.bytes -= rem;
        q.frames.pop_front();
        q.headOffset = 0;
      } else {
        q.headOffset += adv;
        q.bytes -= adv;
        adv = 0;
      }
    }
    q.stalledSinceMs = 0;  // houve progresso
    return;
  }

  // n <= 0: WouldBlock (buffer cheio) ou erro duro.
#ifdef _WIN32
  const int err = WSAGetLastError();
  const bool wouldBlock = (err == WSAEWOULDBLOCK);
  const bool intr = (err == WSAEINTR);
#else
  const int err = errno;
  const bool wouldBlock = (err == EAGAIN || err == EWOULDBLOCK);
  const bool intr = (err == EINTR);
#endif
  if (intr) {
    return;  // tenta de novo no próximo ciclo
  }
  if (wouldBlock) {
    const int64_t now = steadyNowMs();
    if (q.stalledSinceMs == 0) {
      q.stalledSinceMs = now;
    } else if (now - q.stalledSinceMs > kSendStallDisconnectMs) {
      Core::Logger::getInstance().warn(
          "WebSocket client {} send stalled {}ms ({}B queued) — disconnecting",
          q.clientId, now - q.stalledSinceMs, q.bytes);
      disconnectOut = true;
    }
    return;
  }
  // Erro duro (EPIPE/ECONNRESET/EBADF...): socket morto.
  Core::Logger::getInstance().debug("WebSocket client {} send error {} — disconnecting",
                                    q.clientId, err);
  disconnectOut = true;
}

void WebSocketServer::writerLoop() {
  while (running_) {
    {
      std::unique_lock<std::mutex> lk(writerMu_);
      writerCv_.wait_for(lk, std::chrono::milliseconds(kWriterTickMs),
                         [this] { return !running_ || writerWake_; });
      writerWake_ = false;
    }
    if (!running_) break;

    auto queues = snapshotOutQueues();
    std::vector<uint32_t> toDisconnect;
    for (auto& q : queues) {
      bool disc = false;
      flushOutQueue(*q, disc);
      if (disc) toDisconnect.push_back(q->clientId);
    }
    // disconnect() adquire clientsMutex_; chamado fora de qualquer q->mu.
    for (uint32_t id : toDisconnect) {
      disconnect(id);
    }
  }
}

void WebSocketServer::broadcastText(const std::string& message) {
  WebSocketFrame frame;
  frame.opcode = WebSocketFrame::OpCode::TEXT;
  frame.fin = true;
  frame.payload.assign(message.begin(), message.end());
  std::vector<uint8_t> bytes;
  encodeFrame(frame, bytes);

  std::vector<uint32_t> ids;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    ids.reserve(clients_.size());
    for (const auto& [id, client] : clients_) {
      if (client.handshakeComplete) ids.push_back(id);
    }
  }
  for (uint32_t id : ids) {
    enqueueEncodedFrame(id, std::vector<uint8_t>(bytes));
  }
}

void WebSocketServer::broadcastBinary(const std::vector<uint8_t>& data) {
  WebSocketFrame frame;
  frame.opcode = WebSocketFrame::OpCode::BINARY;
  frame.fin = true;
  frame.payload = data;
  std::vector<uint8_t> bytes;
  encodeFrame(frame, bytes);

  std::vector<uint32_t> ids;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    ids.reserve(clients_.size());
    for (const auto& [id, client] : clients_) {
      if (client.handshakeComplete) ids.push_back(id);
    }
  }
  for (uint32_t id : ids) {
    enqueueEncodedFrame(id, std::vector<uint8_t>(bytes));
  }
}

void WebSocketServer::broadcastPing() {
  // PING RFC + BINARY app-level: mantém o receive do cliente vivo.
  // Agora só enfileira: a writer thread envia e detecta socket morto (stall/erro).
  WebSocketFrame pingFrame;
  pingFrame.opcode = WebSocketFrame::OpCode::PING;
  pingFrame.fin = true;
  pingFrame.payload.clear();

  WebSocketFrame binaryFrame;
  binaryFrame.opcode = WebSocketFrame::OpCode::BINARY;
  binaryFrame.fin = true;
  binaryFrame.payload = {static_cast<uint8_t>(250)};  // MovementMsgType::WsKeepalive

  std::vector<uint8_t> pingBytes, binBytes;
  encodeFrame(pingFrame, pingBytes);
  encodeFrame(binaryFrame, binBytes);

  std::vector<uint32_t> ids;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    ids.reserve(clients_.size());
    for (const auto& [id, client] : clients_) {
      if (client.handshakeComplete) ids.push_back(id);
    }
  }
  for (uint32_t id : ids) {
    enqueueEncodedFrame(id, std::vector<uint8_t>(pingBytes));
    enqueueEncodedFrame(id, std::vector<uint8_t>(binBytes));
  }
}

void WebSocketServer::disconnect(uint32_t clientId) {
  bool shouldNotify = false;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    auto it = clients_.find(clientId);
    if (it != clients_.end()) {
      // Sincroniza com a writer thread: marca closed sob outQ->mu. Se a writer
      // estiver no meio de um send(), esperamos ela terminar; depois disso ela vê
      // closed e não toca mais no socket. O recv() da thread do cliente é acordado
      // e ELA fecha o fd (no Linux close() aqui deixaria o recv preso e o número do
      // fd poderia ser reaproveitado por outra conexão).
      if (it->second.outQ) {
        std::lock_guard<std::mutex> lk(it->second.outQ->mu);
        it->second.outQ->closed = true;
        wakeClientSocketLocked(*it->second.outQ);
      } else {
        closeSocket(it->second.socket);
      }
      clients_.erase(it);
      shouldNotify = (connectionCallback_ != nullptr);
    }
  }
  // IMPORTANTE: Chamar callback FORA do lock - o callback pode chamar broadcastBinary
  // que precisa adquirir clientsMutex_. Manter o lock causaria deadlock.
  if (shouldNotify && connectionCallback_) {
    connectionCallback_(clientId, false);
  }
}

size_t WebSocketServer::getClientCount() const {
  std::lock_guard<std::mutex> lock(clientsMutex_);
  return clients_.size();
}

bool WebSocketServer::initializeSocket() {
  serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
  
  if (serverSocket_ == INVALID_SOCKET) {
    Core::Logger::getInstance().error("Failed to create WebSocket server socket");
    return false;
  }
  
  int opt = 1;
  setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, 
             reinterpret_cast<const char*>(&opt), sizeof(opt));
  
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(port_);
  const std::string& bindAddr = limits_.bindAddress;
  if (!bindAddr.empty() && bindAddr != "0.0.0.0" &&
      inet_pton(AF_INET, bindAddr.c_str(), &address.sin_addr) != 1) {
    Core::Logger::getInstance().error("zone.bind_address inválido: '{}'", bindAddr);
    closeSocket(serverSocket_);
    return false;
  }

  if (bind(serverSocket_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
    Core::Logger::getInstance().error("Failed to bind WebSocket server to {}:{}",
                                      bindAddr.empty() ? "0.0.0.0" : bindAddr, port_);
    closeSocket(serverSocket_);
    return false;
  }
  
  if (listen(serverSocket_, SOMAXCONN) == SOCKET_ERROR) {
    Core::Logger::getInstance().error("Failed to listen on WebSocket server");
    closeSocket(serverSocket_);
    return false;
  }
  
  return true;
}

void WebSocketServer::configureClientSocket(int clientSocket) {
  if (clientSocket == INVALID_SOCKET) return;

  // SNDTIMEO curto + keepalive. O_NONBLOCK só APÓS handshake (senão HTTP falha).
#ifdef _WIN32
  DWORD sndTimeoutMs = 50;
  setsockopt(clientSocket, SOL_SOCKET, SO_SNDTIMEO,
             reinterpret_cast<const char*>(&sndTimeoutMs), sizeof(sndTimeoutMs));
  // Buffer de envio maior: absorve rajadas de combate (evita EWOULDBLOCK precoce).
  int sndBuf = 1024 * 1024;
  setsockopt(clientSocket, SOL_SOCKET, SO_SNDBUF,
             reinterpret_cast<const char*>(&sndBuf), sizeof(sndBuf));
  BOOL keepAlive = TRUE;
  setsockopt(clientSocket, SOL_SOCKET, SO_KEEPALIVE,
             reinterpret_cast<const char*>(&keepAlive), sizeof(keepAlive));
  // Desliga Nagle: frames de combate são pequenos (26-30B) e latência importa
  // mais que agrupar. Sem isso, casts/vitals em sequência sofrem ~40ms de delay.
  BOOL noDelay = TRUE;
  setsockopt(clientSocket, IPPROTO_TCP, TCP_NODELAY,
             reinterpret_cast<const char*>(&noDelay), sizeof(noDelay));
#else
  timeval sndTv{};
  sndTv.tv_sec = 0;
  sndTv.tv_usec = 50000;  // 50ms
  setsockopt(clientSocket, SOL_SOCKET, SO_SNDTIMEO, &sndTv, sizeof(sndTv));

  // Buffer de envio maior: absorve rajadas de combate (evita EWOULDBLOCK precoce).
  int sndBuf = 1024 * 1024;
  setsockopt(clientSocket, SOL_SOCKET, SO_SNDBUF, &sndBuf, sizeof(sndBuf));

  int yes = 1;
  setsockopt(clientSocket, SOL_SOCKET, SO_KEEPALIVE, &yes, sizeof(yes));
  int idle = 10;
  int intvl = 3;
  int cnt = 3;
  setsockopt(clientSocket, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle));
  setsockopt(clientSocket, IPPROTO_TCP, TCP_KEEPINTVL, &intvl, sizeof(intvl));
  setsockopt(clientSocket, IPPROTO_TCP, TCP_KEEPCNT, &cnt, sizeof(cnt));
  // Desliga Nagle: frames de combate são pequenos (26-30B) e latência importa
  // mais que agrupar. Sem isso, casts/vitals em sequência sofrem ~40ms de delay.
  int noDelay = 1;
  setsockopt(clientSocket, IPPROTO_TCP, TCP_NODELAY, &noDelay, sizeof(noDelay));
#endif
}

void WebSocketServer::wakeClientSocketLocked(OutQueue& q) {
  if (q.fdClosed || q.socket == INVALID_SOCKET) return;
#ifdef _WIN32
  // Windows: shutdown() não acorda recv() bloqueado em outra thread; closesocket() sim.
  shutdown(static_cast<SOCKET>(q.socket), SD_BOTH);
  closeSocket(q.socket);
  q.fdClosed = true;
#else
  shutdown(q.socket, SHUT_RDWR);
#endif
}

void WebSocketServer::closeClientSocketLocked(OutQueue& q) {
  if (q.fdClosed || q.socket == INVALID_SOCKET) return;
  closeSocket(q.socket);
  q.fdClosed = true;
}

void WebSocketServer::reapFinishedWorkers() {
  auto it = workerThreads_.begin();
  while (it != workerThreads_.end()) {
    if (it->done && it->done->load(std::memory_order_acquire)) {
      if (it->thread && it->thread->joinable()) {
        it->thread->join();  // já saiu de handleClient: retorno imediato
      }
      it = workerThreads_.erase(it);
    } else {
      ++it;
    }
  }
}

void WebSocketServer::acceptLoop() {
  while (running_) {
    sockaddr_in clientAddr{};
    socklen_t clientLen = sizeof(clientAddr);
    
    int clientSocket = accept(serverSocket_, 
                               reinterpret_cast<sockaddr*>(&clientAddr), 
                               &clientLen);
    
    if (clientSocket == INVALID_SOCKET) {
      if (running_) {
        Core::Logger::getInstance().warn("WebSocket accept failed");
      }
      continue;
    }
    
    char addrBuf[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &clientAddr.sin_addr, addrBuf, sizeof(addrBuf));
    std::string clientAddress = addrBuf;
    uint16_t clientPort = ntohs(clientAddr.sin_port);

    // Libera threads de conexões já encerradas (antes acumulavam até o stop()).
    reapFinishedWorkers();

    // Limite global sempre; por IP já aqui, exceto se o peer é proxy confiável (aí o IP
    // real só é conhecido no handshake). Recusa antes de criar thread.
    const std::string peerReservedIp = isTrustedProxy(clientAddress) ? std::string() : clientAddress;
    if (!tryReserveConnection(peerReservedIp, true)) {
      Core::Logger::getInstance().warn("WebSocket: conexão de {}:{} recusada (limite de conexões)",
                                       clientAddress, clientPort);
      closeSocket(clientSocket);
      continue;
    }

    Core::Logger::getInstance().info("New WebSocket connection from {}:{}",
                                     clientAddress, clientPort);

    Worker worker;
    worker.done = std::make_shared<std::atomic<bool>>(false);
    worker.thread = std::make_unique<std::thread>(
      &WebSocketServer::handleClient, this, clientSocket, clientAddress, clientPort,
      peerReservedIp, worker.done);
    workerThreads_.push_back(std::move(worker));
  }
}

void WebSocketServer::handleClient(int clientSocket,
                                   const std::string& address,
                                   uint16_t port,
                                   std::string peerReservedIp,
                                   std::shared_ptr<std::atomic<bool>> done) {
  // Marca done em qualquer saída (inclusive handshake falho) para o reap.
  struct DoneGuard {
    std::shared_ptr<std::atomic<bool>> flag;
    ~DoneGuard() { flag->store(true, std::memory_order_release); }
  } doneGuard{std::move(done)};
  // Devolve as vagas reservadas (accept + IP real atrás de proxy) em qualquer saída.
  struct SlotGuard {
    WebSocketServer* self;
    std::string peerIp;
    std::string proxiedIp;
    ~SlotGuard() {
      if (!proxiedIp.empty()) self->releaseConnection(proxiedIp, false);
      self->releaseConnection(peerIp, true);
    }
  } slotGuard{this, std::move(peerReservedIp), std::string()};

  configureClientSocket(clientSocket);
  std::string clientAddress = address;
  if (!performHandshake(clientSocket, address, clientAddress)) {
    closeSocket(clientSocket);
    return;
  }
  if (slotGuard.peerIp.empty()) {
    // Peer é proxy confiável: aplica o limite por IP ao IP real do cabeçalho.
    if (!tryReserveConnection(clientAddress, false)) {
      Core::Logger::getInstance().warn("WebSocket: {} (via proxy {}) recusado (limite por IP)",
                                       clientAddress, address);
      closeSocket(clientSocket);
      return;
    }
    slotGuard.proxiedIp = clientAddress;
  }
  // Sem tráfego (nem PONG do keepalive) por idleTimeoutSec => recv falha e a conexão cai.
  setRecvTimeout(clientSocket, limits_.idleTimeoutSec * 1000u);
  // Socket permanece blocking no recv; sends usam MSG_DONTWAIT (Linux) + try_lock.

  uint32_t clientId = nextClientId_++;

  auto outQ = std::make_shared<OutQueue>();
  outQ->socket = clientSocket;
  outQ->clientId = clientId;
  size_t clientsAfter = 0;
  {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    ClientState state;
    state.id = clientId;
    state.socket = clientSocket;
    state.handshakeComplete = true;
    state.address = clientAddress;
    state.port = port;
    state.outQ = outQ;
    clients_[clientId] = std::move(state);
    clientsAfter = clients_.size();
  }
  Core::Logger::getInstance().debug("WebSocket client {} added ({}:{}), clients={}",
                                    clientId, address, port, clientsAfter);

  if (connectionCallback_) {
    connectionCallback_(clientId, true);
  }
  
  const char* exitReason = "running_false";
  // Balde de fichas por conexão: média maxMsgsPerSec, rajada 2x (flood => desconecta).
  const double msgRate = static_cast<double>(limits_.maxMsgsPerSec);
  const double msgBurst = msgRate * 2.0;
  double msgTokens = msgBurst;
  auto lastRefill = std::chrono::steady_clock::now();
  while (running_) {
    try {
      WebSocketFrame frame = receiveFrame(clientSocket);

      if (frame.opcode == WebSocketFrame::OpCode::CLOSE) {
        exitReason = frame.payload.empty() ? "recv_eof_error_or_invalid" : "peer_close_frame";
        break;
      }

      if (msgRate > 0.0 && frame.opcode != WebSocketFrame::OpCode::PONG) {
        const auto now = std::chrono::steady_clock::now();
        const double elapsed = std::chrono::duration<double>(now - lastRefill).count();
        lastRefill = now;
        msgTokens = (std::min)(msgBurst, msgTokens + elapsed * msgRate);
        if (msgTokens < 1.0) {
          Core::Logger::getInstance().warn("WebSocket client {} ({}) excedeu {} msg/s; desconectando",
                                           clientId, clientAddress, limits_.maxMsgsPerSec);
          exitReason = "rate_limited";
          break;
        }
        msgTokens -= 1.0;
      }

      if (frame.opcode == WebSocketFrame::OpCode::TEXT && messageCallback_) {
        std::string message(frame.payload.begin(), frame.payload.end());
        messageCallback_(clientId, message);
      } else if (frame.opcode == WebSocketFrame::OpCode::BINARY && binaryCallback_) {
        binaryCallback_(clientId, frame.payload);
      } else if (frame.opcode == WebSocketFrame::OpCode::PING) {
        WebSocketFrame pong;
        pong.opcode = WebSocketFrame::OpCode::PONG;
        pong.fin = true;
        pong.payload = frame.payload;
        sendFrameToClient(clientId, pong);
      }
      // PONG do cliente (resposta ao nosso keepalive): já contou em touchClientRecv
    } catch (const std::exception& e) {
      Core::Logger::getInstance().error("Exception in WebSocket client handler for client {}: {}", clientId, e.what());
      exitReason = "exception";
      break;
    } catch (...) {
      Core::Logger::getInstance().error("Unknown exception in WebSocket client handler for client {}", clientId);
      exitReason = "exception_unknown";
      break;
    }
  }
  
  disconnect(clientId);
  {
    // Esta thread é a dona do fd: fecha só aqui (ou já fechado no Windows/stop).
    std::lock_guard<std::mutex> lk(outQ->mu);
    outQ->closed = true;
    closeClientSocketLocked(*outQ);
  }
  Core::Logger::getInstance().info("WebSocket client {} disconnected ({})", clientId, exitReason);
}

bool WebSocketServer::performHandshake(int clientSocket, const std::string& peerAddress,
                                       std::string& outClientAddress) {
  outClientAddress = peerAddress;

  // Lê até o fim dos cabeçalhos com prazo total: conexão parada ou enviando a conta-gotas
  // (slowloris) não prende a thread.
  const uint32_t timeoutMs = limits_.handshakeTimeoutMs > 0 ? limits_.handshakeTimeoutMs : 5000;
  setRecvTimeout(clientSocket, timeoutMs);
  const int64_t deadlineMs = steadyNowMs() + static_cast<int64_t>(timeoutMs);
  std::string request;
  request.reserve(1024);
  char buffer[2048];
  while (request.find("\r\n\r\n") == std::string::npos) {
    if (request.size() > kMaxHandshakeBytes || steadyNowMs() > deadlineMs) {
      sendHttpError(clientSocket, "400 Bad Request");
      return false;
    }
    const int n = recv(clientSocket, buffer, static_cast<int>(sizeof(buffer)), 0);
    if (n <= 0) {
      return false;
    }
    request.append(buffer, static_cast<size_t>(n));
  }

  // Linha de pedido + cabeçalhos. Nomes sem diferenciar maiúsculas: proxies (cloudflared,
  // Caddy) reescrevem como "Sec-Websocket-Key".
  std::istringstream lines(request.substr(0, request.find("\r\n\r\n")));
  std::string requestLine;
  std::getline(lines, requestLine);
  if (requestLine.compare(0, 4, "GET ") != 0) {
    sendHttpError(clientSocket, "405 Method Not Allowed");
    return false;
  }
  std::map<std::string, std::string> headers;
  std::string line;
  while (std::getline(lines, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const size_t colon = line.find(':');
    if (colon == std::string::npos) continue;
    headers[toLowerAscii(trimAscii(line.substr(0, colon)))] = trimAscii(line.substr(colon + 1));
  }

  const std::string clientKey = headers["sec-websocket-key"];
  if (toLowerAscii(headers["upgrade"]).find("websocket") == std::string::npos || clientKey.empty() ||
      clientKey.size() > 64) {
    sendHttpError(clientSocket, "400 Bad Request");
    return false;
  }

  // IP real atrás de proxy confiável (o cabeçalho de um cliente direto é ignorado).
  if (!limits_.clientIpHeader.empty() && isTrustedProxy(peerAddress)) {
    std::string value = headers[toLowerAscii(limits_.clientIpHeader)];
    if (toLowerAscii(limits_.clientIpHeader) == "x-forwarded-for") {
      // Última entrada = a que o proxy mais próximo (confiável) acrescentou.
      const size_t comma = value.rfind(',');
      if (comma != std::string::npos) value = value.substr(comma + 1);
    }
    value = trimAscii(value);
    if (looksLikeIp(value)) {
      outClientAddress = value;
    } else {
      Core::Logger::getInstance().warn("WebSocket: proxy {} sem cabeçalho {} válido", peerAddress,
                                       limits_.clientIpHeader);
    }
  }

  std::string acceptKey = generateAcceptKey(clientKey);
  
  std::ostringstream response;
  response << "HTTP/1.1 101 Switching Protocols\r\n"
           << "Upgrade: websocket\r\n"
           << "Connection: Upgrade\r\n"
           << "Sec-WebSocket-Accept: " << acceptKey << "\r\n"
           << "\r\n";
  
  std::string responseStr = response.str();
  send(clientSocket, responseStr.c_str(), static_cast<int>(responseStr.size()), 0);
  
  return true;
}

bool WebSocketServer::recvExact(int clientSocket, uint8_t* buffer, size_t len) {
  if (clientSocket == INVALID_SOCKET || buffer == nullptr) {
    return len == 0;
  }
  size_t got = 0;
  while (got < len) {
    const int n = ::recv(clientSocket,
                         reinterpret_cast<char*>(buffer + got),
                         static_cast<int>(len - got),
                         0);
    if (n <= 0) {
      return false;  // EOF / erro real
    }
    got += static_cast<size_t>(n);
  }
  return true;
}

WebSocketFrame WebSocketServer::receiveFrame(int clientSocket) {
  WebSocketFrame frame;
  frame.opcode = WebSocketFrame::OpCode::CLOSE;

  // CRÍTICO: em Linux, recv() em socket blocking PODE devolver menos que o pedido.
  // Tratar partial como CLOSE derrubava o cliente UE (MoveUpdate contínuo) no Proxmox.
  uint8_t header[2];
  if (!recvExact(clientSocket, header, 2)) {
    return frame;
  }

  frame.fin = (header[0] & 0x80) != 0;
  frame.opcode = static_cast<WebSocketFrame::OpCode>(header[0] & 0x0F);

  bool masked = (header[1] & 0x80) != 0;
  uint64_t payloadLen = header[1] & 0x7F;

  // RFC 6455: frame do cliente sempre mascarado; RSV só com extensão negociada (nenhuma);
  // frame de controle (>= 0x8) com payload <= 125.
  const uint8_t rawOpcode = header[0] & 0x0F;
  if (!masked || (header[0] & 0x70) != 0 || (rawOpcode >= 0x8 && payloadLen > 125)) {
    Core::Logger::getInstance().warn("WebSocket: frame inválido (masked={}, rsv={}, opcode={})",
                                     masked, (header[0] & 0x70) >> 4, rawOpcode);
    frame.opcode = WebSocketFrame::OpCode::CLOSE;
    return frame;
  }

  if (payloadLen == 126) {
    uint8_t len[2];
    if (!recvExact(clientSocket, len, 2)) {
      frame.opcode = WebSocketFrame::OpCode::CLOSE;
      return frame;
    }
    payloadLen = (static_cast<uint64_t>(len[0]) << 8) | len[1];
  } else if (payloadLen == 127) {
    uint8_t len[8];
    if (!recvExact(clientSocket, len, 8)) {
      frame.opcode = WebSocketFrame::OpCode::CLOSE;
      return frame;
    }
    payloadLen = 0;
    for (int i = 0; i < 8; ++i) {
      payloadLen = (payloadLen << 8) | len[i];
    }
  }

  uint8_t maskKey[4] = {0};
  if (masked) {
    if (!recvExact(clientSocket, maskKey, 4)) {
      frame.opcode = WebSocketFrame::OpCode::CLOSE;
      return frame;
    }
  }

  if (payloadLen > limits_.maxPayloadBytes) {
    Core::Logger::getInstance().warn("WebSocket frame payload too large: {} bytes (max {})", payloadLen,
                                     limits_.maxPayloadBytes);
    frame.opcode = WebSocketFrame::OpCode::CLOSE;
    return frame;
  }

  frame.payload.resize(static_cast<size_t>(payloadLen));
  if (payloadLen > 0) {
    if (!recvExact(clientSocket, frame.payload.data(), static_cast<size_t>(payloadLen))) {
      frame.opcode = WebSocketFrame::OpCode::CLOSE;
      frame.payload.clear();
      return frame;
    }
    if (masked) {
      for (size_t i = 0; i < static_cast<size_t>(payloadLen); ++i) {
        frame.payload[i] ^= maskKey[i % 4];
      }
    }
  }

  return frame;
}

std::string WebSocketServer::generateAcceptKey(const std::string& clientKey) {
  static const std::string magic = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
  std::string combined = clientKey + magic;
  
  // WebSocket RFC 6455: SHA-1 hash followed by Base64 encoding
  std::string sha1Hash = Core::Utils::sha1(combined);
  if (sha1Hash.empty()) {
    Core::Logger::getInstance().error("Failed to generate SHA-1 hash for WebSocket handshake");
    return "";
  }
  
  return Core::Utils::base64Encode(sha1Hash);
}

void WebSocketServer::closeSocket(int socket) {
  if (socket != INVALID_SOCKET) {
    CLOSE_SOCKET(socket);
  }
}

}  // namespace Network
}  // namespace Umbra

