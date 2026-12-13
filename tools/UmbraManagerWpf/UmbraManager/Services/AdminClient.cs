using System.Buffers.Binary;
using System.Net.Sockets;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;

namespace UmbraManager.Services;

public sealed class AdminClient : IDisposable
{
  private readonly string _serviceId;
  private readonly string _secret;
  private TcpClient? _client;
  private NetworkStream? _stream;
  private CancellationTokenSource? _readCts;
  private readonly List<byte> _buffer = [];
  private bool _authenticated;
  private TaskCompletionSource<bool>? _handshakeTcs;
  private readonly SemaphoreSlim _connectLock = new(1, 1);
  private readonly SemaphoreSlim _writeLock = new(1, 1);
  private int _sessionId;
  private int _requestId;
  private Task? _readLoopTask;
  private bool _connecting;
  // Fase 3: handshake com desafio do servidor (hello -> challenge). Servidor antigo recusa o hello
  // ("handshake required"): marca legado e reconecta uma vez no formato antigo.
  private bool _useLegacyHandshake;
  private bool _helloRejected;

  public string ServiceId => _serviceId;
  public bool IsConnected => _client?.Connected == true;
  public bool IsAuthenticated => _authenticated;
  public string? LastError { get; private set; }

  public event Action<string, JsonElement>? ResponseReceived;
  public event Action<string>? ErrorOccurred;
  public event Action? Authenticated;
  public event Action? Disconnected;

  public AdminClient(string serviceId, string secret)
  {
    _serviceId = serviceId;
    _secret = secret;
  }

  public async Task<bool> ConnectAsync(string host, ushort port, int handshakeTimeoutMs = 3000, CancellationToken ct = default)
  {
    // Lock previne reconexões concorrentes (poll + manual)
    if (!await _connectLock.WaitAsync(handshakeTimeoutMs, ct))
    {
      return _authenticated;
    }
    try
    {
      _connecting = true;
      Disconnect();
      LastError = null;

      try
      {
        if (string.IsNullOrEmpty(_secret))
        {
          LastError = "admin secret vazio";
          ErrorOccurred?.Invoke(LastError);
          return false;
        }

        for (var attempt = 0; attempt < 2; attempt++)
        {
          _helloRejected = false;
          _client = new TcpClient();
          var connectTask = _client.ConnectAsync(host, port).WaitAsync(TimeSpan.FromMilliseconds(handshakeTimeoutMs), ct);
          await connectTask;
          _stream = _client.GetStream();
          _readCts = CancellationTokenSource.CreateLinkedTokenSource(ct);
          // Referência local: Disconnect()/ReadLoop pode zerar o campo _handshakeTcs durante a espera.
          var handshakeTcs = new TaskCompletionSource<bool>(TaskCreationOptions.RunContinuationsAsynchronously);
          _handshakeTcs = handshakeTcs;
          var session = Volatile.Read(ref _sessionId);
          _readLoopTask = Task.Run(() => ReadLoopAsync(session, _readCts.Token), _readCts.Token);

          if (_useLegacyHandshake)
            await PerformHandshakeAsync(null);
          else
            await SendFrameAsync(new JsonObject { ["type"] = "hello" });

          var done = await Task.WhenAny(handshakeTcs.Task, Task.Delay(handshakeTimeoutMs, ct));
          if (done != handshakeTcs.Task)
          {
            LastError = "handshake timeout";
            ErrorOccurred?.Invoke(LastError);
            Disconnect();
            return false;
          }
          var ok = await handshakeTcs.Task;
          if (ok)
            return true;
          if (_helloRejected && !_useLegacyHandshake)
          {
            // Servidor sem suporte ao desafio: tenta de novo no formato antigo.
            _useLegacyHandshake = true;
            Disconnect();
            LastError = null;
            continue;
          }
          LastError ??= "handshake recusado";
          ErrorOccurred?.Invoke(LastError);
          Disconnect();
          return false;
        }
        return false;
      }
      catch (TimeoutException)
      {
        LastError = "timeout";
        ErrorOccurred?.Invoke(LastError);
        Disconnect();
        return false;
      }
      catch (SocketException ex)
      {
        LastError = ShortSocketError(ex.SocketErrorCode);
        ErrorOccurred?.Invoke(LastError);
        Disconnect();
        return false;
      }
      catch (Exception ex)
      {
        LastError = ShortenMessage(ex.Message);
        ErrorOccurred?.Invoke(LastError);
        Disconnect();
        return false;
      }
    }
    finally
    {
      _connecting = false;
      _connectLock.Release();
    }
  }

  /// <summary>true enquanto uma operação de connect está em andamento.</summary>
  public bool IsConnecting => _connecting;

  private static string ShortSocketError(System.Net.Sockets.SocketError err) => err switch
  {
    System.Net.Sockets.SocketError.ConnectionRefused => "recusado",
    System.Net.Sockets.SocketError.ConnectionReset => "reset",
    System.Net.Sockets.SocketError.TimedOut => "timeout",
    System.Net.Sockets.SocketError.HostUnreachable => "host inalcançável",
    System.Net.Sockets.SocketError.NetworkUnreachable => "rede inalcançável",
    _ => err.ToString()
  };

  private static string ShortenMessage(string msg)
  {
    if (string.IsNullOrEmpty(msg)) return "erro";
    // IOException típico quando o zone_server cai no meio do handshake admin
    if (msg.Contains("Unable to read data", StringComparison.OrdinalIgnoreCase) ||
        msg.Contains("forcibly closed", StringComparison.OrdinalIgnoreCase) ||
        msg.Contains("connection was aborted", StringComparison.OrdinalIgnoreCase))
      return "conexão resetada (serviço caiu?)";
    var first = msg.Split(['.', ':', '\n'], 2)[0];
    return first.Length > 40 ? first[..40] + "…" : first;
  }

  public void Disconnect()
  {
    var session = Interlocked.Increment(ref _sessionId);
    var wasConnected = _client != null;
    _readCts?.Cancel();
    var loop = _readLoopTask;
    try { _stream?.Dispose(); } catch { }
    try { _client?.Dispose(); } catch { }
    _stream = null;
    _client = null;
    _authenticated = false;
    _buffer.Clear();
    _handshakeTcs?.TrySetResult(false);
    _handshakeTcs = null;
    try { loop?.Wait(500); } catch { }
    if (session == Volatile.Read(ref _sessionId) && wasConnected)
      Disconnected?.Invoke();
  }

  public async Task SendCommandAsync(string cmd, JsonObject? args = null, CancellationToken ct = default, int? requestId = null)
  {
    if (!_authenticated || _stream == null)
    {
      return;
    }

    var payload = new JsonObject
    {
      ["type"] = "command",
      ["cmd"] = cmd,
      ["request_id"] = requestId ?? Interlocked.Increment(ref _requestId),
      // Cópia: o mesmo JsonObject costuma ir para várias zones em loop (notify_mail, broadcast_zones);
      // sem clonar, a 2ª zone dava "The node already has a parent".
      ["args"] = args?.DeepClone() ?? new JsonObject()
    };
    try
    {
      await SendFrameAsync(payload, ct);
    }
    catch (Exception ex)
    {
      LastError = ShortenMessage(ex.Message);
      // Não emite ErrorOccurred (já vai disparar Disconnected)
      Disconnect();
    }
  }

  /// <summary>Envia comando admin e aguarda a resposta JSON (mesmo cmd) ou timeout.</summary>
  public async Task<(bool Ok, JsonElement? Response)> SendCommandAndWaitAsync(
      string cmd, JsonObject? args = null, int timeoutMs = 4000, CancellationToken ct = default)
  {
    if (!_authenticated || _stream == null)
      return (false, null);

    var tcs = new TaskCompletionSource<JsonElement>(TaskCreationOptions.RunContinuationsAsynchronously);
    var requestId = Interlocked.Increment(ref _requestId);
    void Handler(string responseCmd, JsonElement json)
    {
      if (!json.TryGetProperty("request_id", out var rid) || !rid.TryGetInt32(out var got) || got != requestId)
        return;
      tcs.TrySetResult(json);
    }
    ResponseReceived += Handler;
    try
    {
      await SendCommandAsync(cmd, args, ct, requestId);
      using var timeoutCts = CancellationTokenSource.CreateLinkedTokenSource(ct);
      timeoutCts.CancelAfter(timeoutMs);
      var completed = await Task.WhenAny(tcs.Task, Task.Delay(timeoutMs, timeoutCts.Token));
      if (completed != tcs.Task) return (false, null);
      return (true, await tcs.Task);
    }
    finally
    {
      ResponseReceived -= Handler;
    }
  }

  private async Task PerformHandshakeAsync(string? serverNonce)
  {
    var nonce = Guid.NewGuid().ToString("N");
    var hmac = ComputeHmacHex(_secret, BuildHandshakeMessage(serverNonce, nonce));
    var payload = new JsonObject
    {
      ["type"] = "handshake",
      ["nonce"] = nonce,
      ["hmac"] = hmac
    };
    if (!string.IsNullOrEmpty(serverNonce))
      payload["server_nonce"] = serverNonce;
    await SendFrameAsync(payload);
  }

  /// <summary>O que o HMAC assina: "server_nonce:nonce" com desafio do servidor; só o nonce no legado.</summary>
  public static string BuildHandshakeMessage(string? serverNonce, string nonce) =>
    string.IsNullOrEmpty(serverNonce) ? nonce : serverNonce + ":" + nonce;

  public static string ComputeHmacHex(string key, string message)
  {
    using var hmac = new HMACSHA256(Encoding.UTF8.GetBytes(key));
    var hash = hmac.ComputeHash(Encoding.UTF8.GetBytes(message));
    return Convert.ToHexString(hash).ToLowerInvariant();
  }

  private async Task SendFrameAsync(JsonObject payload, CancellationToken ct = default)
  {
    if (_stream == null) return;
    await _writeLock.WaitAsync(ct);
    try
    {
      var body = Encoding.UTF8.GetBytes(payload.ToJsonString());
      var frame = new byte[4 + body.Length];
      BinaryPrimitives.WriteUInt32LittleEndian(frame.AsSpan(0, 4), (uint)body.Length);
      body.CopyTo(frame, 4);
      await _stream.WriteAsync(frame, ct);
    }
    finally
    {
      _writeLock.Release();
    }
  }

  private async Task ReadLoopAsync(int session, CancellationToken ct)
  {
    var chunk = new byte[4096];
    var lostConnection = false;
    try
    {
      while (!ct.IsCancellationRequested && _stream != null)
      {
        var read = await _stream.ReadAsync(chunk, ct);
        if (read <= 0)
        {
          lostConnection = true;
          break;
        }
        _buffer.AddRange(chunk.AsSpan(0, read).ToArray());
        ProcessBuffer();
      }
    }
    catch (OperationCanceledException) { /* Disconnect manual */ }
    catch (Exception ex)
    {
      LastError = ShortenMessage(ex.Message);
      lostConnection = true;
    }
    finally
    {
      if (session == Volatile.Read(ref _sessionId))
      {
        _handshakeTcs?.TrySetResult(false);
        if (lostConnection)
          Disconnect();
      }
    }
  }

  private void ProcessBuffer()
  {
    while (_buffer.Count >= 4)
    {
      var size = BinaryPrimitives.ReadUInt32LittleEndian(CollectionsMarshal.AsSpan(_buffer)[..4]);
      if (size == 0 || size > 1024 * 1024)
      {
        LastError = "Frame inválido";
        ErrorOccurred?.Invoke(LastError);
        Disconnect();
        return;
      }
      if (_buffer.Count < 4 + (int)size) return;

      var body = _buffer.Skip(4).Take((int)size).ToArray();
      _buffer.RemoveRange(0, 4 + (int)size);

      using var doc = JsonDocument.Parse(body);
      var root = doc.RootElement;
      var type = root.TryGetProperty("type", out var t) ? t.GetString() : null;
      var success = root.TryGetProperty("success", out var s) && s.GetBoolean();

      if (!_authenticated)
      {
        if (type == "challenge")
        {
          var serverNonce = root.TryGetProperty("nonce", out var n) ? n.GetString() : null;
          if (string.IsNullOrEmpty(serverNonce))
          {
            LastError = "desafio inválido do servidor";
            _handshakeTcs?.TrySetResult(false);
          }
          else
          {
            _ = PerformHandshakeAsync(serverNonce);
          }
          continue;
        }
        if (type == "handshake_ok" || (type == null && success))
        {
          _authenticated = true;
          _handshakeTcs?.TrySetResult(true);
          Authenticated?.Invoke();
        }
        else
        {
          LastError = root.TryGetProperty("error", out var e) ? e.GetString() : "handshake recusado";
          // Servidor antigo não conhece "hello" e responde "handshake required".
          if (!_useLegacyHandshake && LastError == "handshake required")
            _helloRejected = true;
          _handshakeTcs?.TrySetResult(false);
        }
        continue;
      }

      var cmd = root.TryGetProperty("cmd", out var c) ? c.GetString() ?? "" : "";
      ResponseReceived?.Invoke(cmd, root.Clone());
    }
  }

  public void Dispose() => Disconnect();
}
