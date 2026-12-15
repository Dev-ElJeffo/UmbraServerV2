using System.Text.Json;
using System.Text.Json.Nodes;
using UmbraManager.Models;

namespace UmbraManager.Services;

public sealed class AdminChannelHub : IDisposable
{
  private readonly Dictionary<string, AdminClient> _clients = new();
  private readonly Dictionary<string, ServiceDefinition> _defs = new();
  private readonly Dictionary<string, DateTime> _nextRetry = new();
  private readonly Dictionary<string, int> _retryCount = new();
  private readonly string _secret;
  private static readonly TimeSpan MinRetryInterval = TimeSpan.FromSeconds(3);
  private static readonly TimeSpan MaxRetryInterval = TimeSpan.FromSeconds(30);

  public event Action<string, string, JsonElement>? ResponseReceived;
  public event Action<string, string>? ClientError;
  public event Action<string>? ClientConnected;
  public event Action<string>? ClientDisconnected;

  public AdminChannelHub(string secret) => _secret = secret;

  public async Task ConnectAllAsync(IEnumerable<ServiceDefinition> services, CancellationToken ct = default)
  {
    foreach (var def in services)
    {
      _defs[def.Id] = def;
      var client = GetOrCreateClient(def.Id);
      var timeout = def.IsZone ? 5000 : 2000;
      var ok = await TryConnectAsync(client, def, timeout, ct);
      if (!ok)
      {
        _retryCount[def.Id] = 1;
        _nextRetry[def.Id] = DateTime.UtcNow + MinRetryInterval;
      }
    }
  }

  /// <summary>
  /// Tenta reconectar clientes admin sem autenticação.
  /// Não depende de detecção de processo: a porta admin é a fonte de verdade.
  /// </summary>
  public async Task ReconnectMissingAsync(CancellationToken ct = default)
  {
    var now = DateTime.UtcNow;
    foreach (var (id, def) in _defs)
    {
      if (!_clients.TryGetValue(id, out var client) || !client.IsAuthenticated)
      {
        if (_nextRetry.TryGetValue(id, out var nextAt) && now < nextAt) continue;
        if (client?.IsConnecting == true) continue;

        var c = GetOrCreateClient(id);
        var timeout = def.IsZone ? 5000 : 2000;
        var ok = await TryConnectAsync(c, def, timeout, ct);

        if (ok)
        {
          _retryCount[id] = 0;
          _nextRetry.Remove(id);
        }
        else
        {
          var count = _retryCount.TryGetValue(id, out var n) ? n + 1 : 1;
          _retryCount[id] = count;
          var delay = TimeSpan.FromSeconds(Math.Min(
              MinRetryInterval.TotalSeconds * Math.Pow(2, count - 1),
              MaxRetryInterval.TotalSeconds));
          _nextRetry[id] = now + delay;
        }
      }
      else
      {
        _retryCount[id] = 0;
        _nextRetry.Remove(id);
      }
    }
  }

  /// <summary>Reconexão imediata (após Start/Restart), sem backoff.</summary>
  public async Task<bool> ForceReconnectAsync(string serviceId, int handshakeTimeoutMs = 5000, CancellationToken ct = default)
  {
    if (!_defs.TryGetValue(serviceId, out var def)) return false;

    _retryCount.Remove(serviceId);
    _nextRetry.Remove(serviceId);

    var client = GetOrCreateClient(serviceId);
    client.Disconnect();
    var ok = await TryConnectAsync(client, def, handshakeTimeoutMs, ct);
    if (ok)
    {
      _retryCount.Remove(serviceId);
      _nextRetry.Remove(serviceId);
    }
    return ok;
  }

  private AdminClient GetOrCreateClient(string serviceId)
  {
    if (_clients.TryGetValue(serviceId, out var existing)) return existing;
    var client = new AdminClient(serviceId, _secret);
    client.ResponseReceived += (cmd, json) => ResponseReceived?.Invoke(serviceId, cmd, json);
    client.ErrorOccurred += err => ClientError?.Invoke(serviceId, err);
    client.Authenticated += () => ClientConnected?.Invoke(serviceId);
    client.Disconnected += () => ClientDisconnected?.Invoke(serviceId);
    _clients[serviceId] = client;
    return client;
  }

  private async Task<bool> TryConnectAsync(AdminClient client, ServiceDefinition def, int handshakeTimeoutMs, CancellationToken ct)
  {
    if (client.IsAuthenticated) return true;
    try
    {
      return await client.ConnectAsync("127.0.0.1", def.AdminPort, handshakeTimeoutMs, ct);
    }
    catch (Exception ex)
    {
      ClientError?.Invoke(def.Id, ex.Message);
      return false;
    }
  }

  public AdminClient? GetClient(string serviceId) =>
      _clients.TryGetValue(serviceId, out var c) ? c : null;

  public string? GetLastError(string serviceId) =>
      _clients.TryGetValue(serviceId, out var c) ? c.LastError : null;

  public async Task SendCommandAsync(string serviceId, string cmd, JsonObject? args = null, CancellationToken ct = default)
  {
    if (_clients.TryGetValue(serviceId, out var client) && client.IsAuthenticated)
      await client.SendCommandAsync(cmd, args, ct);
  }

  public async Task<(bool Ok, JsonElement? Response)> SendCommandAndWaitAsync(
      string serviceId, string cmd, JsonObject? args = null, int timeoutMs = 4000, CancellationToken ct = default)
  {
    if (!_clients.TryGetValue(serviceId, out var client) || !client.IsAuthenticated)
      return (false, null);
    return await client.SendCommandAndWaitAsync(cmd, args, timeoutMs, ct);
  }

  /// <summary>
  /// Envia o comando e espera a confirmação do serviço. Ok só quando a resposta chegou com
  /// success=true e o handler não devolveu data.ok=false nem data.error. Message explica a falha
  /// (canal desconectado, timeout, erro do servidor) ou traz data.message no sucesso.
  /// </summary>
  public async Task<(bool Ok, string Message)> SendConfirmedAsync(
      string serviceId, string cmd, JsonObject? args = null, int timeoutMs = 5000, CancellationToken ct = default)
  {
    if (!_clients.TryGetValue(serviceId, out var client) || !client.IsAuthenticated)
      return (false, "canal admin desconectado");
    var (got, resp) = await client.SendCommandAndWaitAsync(cmd, args, timeoutMs, ct);
    if (!got || resp == null)
      return (false, client.IsAuthenticated ? $"sem resposta em {timeoutMs} ms" : "canal admin caiu durante o envio");
    return InterpretResponse(resp.Value);
  }

  /// <summary>Envia com confirmação a todos os serviços autenticados. Resultado por serviço.</summary>
  public async Task<List<(string ServiceId, bool Ok, string Message)>> BroadcastConfirmedAsync(
      string cmd, JsonObject? args = null, int timeoutMs = 5000, CancellationToken ct = default)
  {
    var ids = _clients.Where(kv => kv.Value.IsAuthenticated).Select(kv => kv.Key).ToList();
    var tasks = ids.Select(id => SendConfirmedAsync(id, cmd, args, timeoutMs, ct)).ToList();
    var results = await Task.WhenAll(tasks);
    return ids.Select((id, i) => (id, results[i].Ok, results[i].Message)).ToList();
  }

  /// <summary>Lê a resposta do AdminServer: {success, error?, data: {ok?, error?, message?}}.</summary>
  public static (bool Ok, string Message) InterpretResponse(JsonElement root)
  {
    static string? Str(JsonElement o, string k) =>
        o.ValueKind == JsonValueKind.Object && o.TryGetProperty(k, out var v) && v.ValueKind == JsonValueKind.String ? v.GetString() : null;

    if (root.ValueKind != JsonValueKind.Object)
      return (false, "resposta inválida");
    var success = root.TryGetProperty("success", out var s) && s.ValueKind == JsonValueKind.True;
    if (!success)
      return (false, Str(root, "error") ?? Str(root, "message") ?? "recusado pelo servidor");
    if (root.TryGetProperty("data", out var data) && data.ValueKind == JsonValueKind.Object)
    {
      if (data.TryGetProperty("ok", out var okEl) && okEl.ValueKind == JsonValueKind.False)
        return (false, Str(data, "message") ?? Str(data, "error") ?? "o serviço não aplicou o comando");
      var err = Str(data, "error");
      if (!string.IsNullOrEmpty(err))
        return (false, err);
      return (true, Str(data, "message") ?? "");
    }
    return (true, "");
  }

  public async Task BroadcastCommandAsync(string cmd, JsonObject? args = null, CancellationToken ct = default)
  {
    foreach (var client in _clients.Values)
    {
      if (client.IsAuthenticated)
        await client.SendCommandAsync(cmd, args, ct);
    }
  }

  public void Dispose()
  {
    foreach (var c in _clients.Values) c.Dispose();
    _clients.Clear();
  }
}
