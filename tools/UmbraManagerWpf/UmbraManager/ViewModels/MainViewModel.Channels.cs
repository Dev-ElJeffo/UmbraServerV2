using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Threading.Tasks;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Abas Canais e Segurança (Fase 1 de docs_main/PLANO_CANAIS_WORLD.md).
/// Canais: game_servers (estado, CCU, lotação, esvaziar, ligado). A zone lê as mudanças no heartbeat (≤ 5 s).
/// Segurança: security_events (troca negada, ticket inválido, presença em disputa, trava de chefe...).
/// </summary>
public partial class MainViewModel
{
    public ObservableCollection<GameServerRow> GameServers { get; } = new();
    [ObservableProperty] private GameServerRow? _selectedGameServer;
    [ObservableProperty] private string _channelsStatus = "";
    /// <summary>game_servers tem as colunas da viagem entre mapas (add_game_servers_arena.sql).</summary>
    [ObservableProperty] private bool _gameServersHaveTravel;

    public ObservableCollection<SecurityEventRow> SecurityEvents { get; } = new();
    public ObservableCollection<string> SecurityEventKinds { get; } = new();
    /// <summary>Vazio = todos os tipos.</summary>
    [ObservableProperty] private string _securityKindFilter = "";
    [ObservableProperty] private int _securityAccountFilter;
    [ObservableProperty] private int _securityHours = 24;
    [ObservableProperty] private string _securityStatus = "";

    [RelayCommand]
    private async Task RefreshGameServersAsync()
    {
        var (ok, err, data) = await Php.ListGameServersAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            ChannelsStatus = "Falha ao carregar: " + err;
            StatusText = ChannelsStatus;
            return;
        }
        var keepId = SelectedGameServer?.ServerId ?? 0;
        using (data)
        {
            GameServers.Clear();
            if (data.RootElement.TryGetProperty("servers", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var s in arr.EnumerateArray())
                {
                    var soft = TryGetIntProp(s, "soft_cap");
                    var hard = TryGetIntProp(s, "hard_cap");
                    GameServers.Add(new GameServerRow
                    {
                        ServerId = TryGetIntProp(s, "server_id"),
                        MapId = TryGetIntProp(s, "map_id"),
                        ChannelNo = TryGetIntProp(s, "channel_no"),
                        PublicUrl = TryGetStringProp(s, "public_url"),
                        InternalHost = TryGetStringProp(s, "internal_host"),
                        WsPort = TryGetIntProp(s, "ws_port"),
                        AdminPort = TryGetIntProp(s, "admin_port"),
                        State = TryGetStringProp(s, "state"),
                        Ccu = TryGetIntProp(s, "ccu"),
                        BuildVersion = TryGetStringProp(s, "build_version"),
                        LastHeartbeat = TryGetStringProp(s, "last_heartbeat"),
                        Alive = TryGetIntProp(s, "alive") != 0,
                        SoftCap = soft <= 0 ? 60 : soft,
                        HardCap = hard <= 0 ? 80 : hard,
                        Enabled = TryGetIntProp(s, "enabled") != 0,
                        LevelPath = TryGetStringProp(s, "level_path"),
                        ArrivalX = TryGetDoubleProp(s, "arrival_x"),
                        ArrivalY = TryGetDoubleProp(s, "arrival_y"),
                        ArrivalZ = TryGetDoubleProp(s, "arrival_z"),
                        ArrivalYaw = TryGetDoubleProp(s, "arrival_yaw"),
                        IsArenaHost = TryGetIntProp(s, "is_arena_host") != 0,
                    });
                }
            }
            GameServersHaveTravel = TryGetBoolProp(data.RootElement, "has_travel_columns");
            if (data.RootElement.TryGetProperty("message", out var msg) && GameServers.Count == 0)
            {
                ChannelsStatus = msg.GetString() ?? "";
            }
        }
        // Canais desta máquina viram serviços (card, log, admin): os reload_* do Manager chegam em todos.
        foreach (var row in GameServers.Where(IsLocalChannel))
            EnsureChannelService(row.MapId, row.ChannelNo);
        RefreshChannelProcessState();
        SelectedGameServer = GameServers.FirstOrDefault(g => g.ServerId == keepId) ?? GameServers.FirstOrDefault();
        var online = GameServers.Count(g => g.Alive);
        ChannelsStatus = $"{GameServers.Count} canal(is), {online} vivo(s), {GameServers.Where(g => g.Alive).Sum(g => g.Ccu)} jogador(es) — {DateTime.Now:HH:mm:ss}";
    }

    /// <summary>Salva lotação e "ligado" do canal selecionado.</summary>
    [RelayCommand]
    private async Task SaveGameServerAsync()
    {
        var row = SelectedGameServer;
        if (row == null) return;
        if (row.SoftCap <= 0 || row.HardCap <= 0 || row.SoftCap > row.HardCap)
        {
            MessageBox.Show("Use limites maiores que zero, com o suave menor ou igual ao rígido.", "Canais");
            return;
        }
        var fields = new Dictionary<string, object?>
        {
            ["soft_cap"] = row.SoftCap,
            ["hard_cap"] = row.HardCap,
            ["enabled"] = row.Enabled ? 1 : 0,
        };
        // Viagem entre mapas (arena): só com a migration aplicada; vale para todos os canais do mapa.
        if (GameServersHaveTravel)
        {
            var level = (row.LevelPath ?? "").Trim();
            if (level.Length > 0 && (!level.StartsWith("/Game/", StringComparison.Ordinal) || level.Length > 256))
            {
                MessageBox.Show("Level do mapa: use o caminho do asset, ex.: /Game/Maps/Arena/Lvl_Arena_Hub.Lvl_Arena_Hub",
                    "Canais");
                return;
            }
            if (row.IsArenaHost && level.Length == 0)
            {
                MessageBox.Show("O servidor de arena precisa do level do mapa (o cliente abre esse level ao chegar).",
                    "Canais");
                return;
            }
            fields["level_path"] = level;
            fields["arrival_x"] = row.ArrivalX;
            fields["arrival_y"] = row.ArrivalY;
            fields["arrival_z"] = row.ArrivalZ;
            fields["arrival_yaw"] = row.ArrivalYaw;
            fields["is_arena_host"] = row.IsArenaHost ? 1 : 0;
        }
        await UpdateGameServerAsync(row, fields, "save_game_server");
    }

    /// <summary>Esvaziar: some da lista e não aceita entradas novas; quem está dentro continua até sair.</summary>
    [RelayCommand]
    private async Task ToggleDrainGameServerAsync()
    {
        var row = SelectedGameServer;
        if (row == null) return;
        var drain = !row.IsDraining;
        if (drain && MessageBox.Show(
                $"Esvaziar {row.Label}? Ninguém novo entra; quem está dentro continua até trocar de canal ou sair.",
                "Canais", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
        {
            return;
        }
        await UpdateGameServerAsync(row, new Dictionary<string, object?> { ["draining"] = drain ? 1 : 0 },
            drain ? "drain_game_server" : "undrain_game_server");
    }

    private async Task UpdateGameServerAsync(GameServerRow row, IDictionary<string, object?> fields, string auditAction)
    {
        var (ok, err, data) = await Php.UpdateGameServerAsync(row.ServerId, fields);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar canal");
            ChannelsStatus = "Falha ao salvar: " + err;
            StatusText = ChannelsStatus;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, auditAction,
            $"server_id={row.ServerId};" + string.Join(";", fields.Select(kv => $"{kv.Key}={kv.Value}")));
        await RefreshGameServersAsync();
        StatusText = $"{row.Label} salvo (a zone aplica em até 5 s).";
    }

    // ---------- Subir / parar canais (processo zone_server nesta máquina) ----------

    /// <summary>Mapa do canal novo (0 = zone padrão do dev, porta 8082).</summary>
    [ObservableProperty] private int _newChannelMapId;
    /// <summary>Número do canal novo (1–99).</summary>
    [ObservableProperty] private int _newChannelNo = 2;

    /// <summary>Canal cuja zone roda nesta máquina (internal_host local ou ainda vazio).</summary>
    private static bool IsLocalChannel(GameServerRow row)
    {
        var host = (row.InternalHost ?? "").Trim();
        return host.Length == 0 || host == "127.0.0.1" || host.Equals("localhost", StringComparison.OrdinalIgnoreCase);
    }

    /// <summary>Serviço do Manager para o mapa/canal; cria (card, log, admin) se ainda não existir.</summary>
    private ServiceDefinition EnsureChannelService(int mapId, int channelNo)
    {
        var existing = Definitions.FirstOrDefault(d => d.IsZone && d.ZoneMapId == mapId && d.ZoneChannelNo == channelNo);
        if (existing != null) return existing;

        var def = AppConfig.Instance.BuildZoneChannelDefinition(mapId, channelNo);
        // Troca a lista inteira: o poll pode estar enumerando a atual.
        Definitions = Definitions.Append(def).ToList();
        RegisterServiceRow(def);
        _ = AdminHub.ConnectAllAsync(new[] { def });
        return def;
    }

    private ServiceDefinition? FindChannelService(GameServerRow row) =>
        Definitions.FirstOrDefault(d => d.IsZone && d.ZoneMapId == row.MapId && d.ZoneChannelNo == row.ChannelNo);

    private void RefreshChannelProcessState()
    {
        try { ProcessManager.RefreshExternalProcesses(Definitions.Where(d => d.IsZone)); }
        catch { /* detecção é opcional */ }
        foreach (var row in GameServers)
        {
            var def = IsLocalChannel(row) ? FindChannelService(row) : null;
            if (def == null)
            {
                row.IsProcessRunning = false;
                row.ProcessLabel = "—";
                continue;
            }
            var pid = ProcessManager.GetPid(def.Id);
            row.IsProcessRunning = pid > 0 || ProcessManager.IsRunning(def.Id);
            row.ProcessLabel = row.IsProcessRunning ? (pid > 0 ? $"rodando (PID {pid})" : "rodando") : "parado";
        }
    }

    /// <summary>Sobe a zone do mapa/canal do formulário "Subir canal".</summary>
    [RelayCommand]
    private async Task StartNewChannelAsync()
    {
        if (NewChannelMapId < 0 || NewChannelMapId > 1000 || NewChannelNo < 1 || NewChannelNo > 99)
        {
            MessageBox.Show("Use mapa entre 0 e 1000 e canal entre 1 e 99.", "Canais");
            return;
        }
        var existing = GameServers.FirstOrDefault(g => g.MapId == NewChannelMapId && g.ChannelNo == NewChannelNo);
        if (existing is { Enabled: false })
        {
            MessageBox.Show($"{existing.Label} está desligado. Marque \"Ligado\" e salve antes de subir.", "Canais");
            return;
        }
        await StartChannelProcessAsync(EnsureChannelService(NewChannelMapId, NewChannelNo));
    }

    /// <summary>Sobe a zone do canal selecionado na grade.</summary>
    [RelayCommand]
    private async Task StartSelectedChannelAsync()
    {
        var row = SelectedGameServer;
        if (row == null) return;
        if (!IsLocalChannel(row))
        {
            MessageBox.Show($"{row.Label} roda em {row.InternalHost}; o Manager só sobe canais desta máquina.", "Canais");
            return;
        }
        if (!row.Enabled)
        {
            MessageBox.Show($"{row.Label} está desligado. Marque \"Ligado\" e salve antes de subir.", "Canais");
            return;
        }
        await StartChannelProcessAsync(EnsureChannelService(row.MapId, row.ChannelNo));
    }

    private async Task StartChannelProcessAsync(ServiceDefinition def)
    {
        if (ProcessManager.IsRunning(def.Id) || ProcessManager.IsPortListening(def.AdminPort))
        {
            ChannelsStatus = $"{def.DisplayName} já está rodando (porta {def.GamePort}).";
            StatusText = ChannelsStatus;
            return;
        }
        if (!ProcessManager.StartService(def, out var error))
        {
            MessageBox.Show(error ?? "Falha ao iniciar.", "Subir canal");
            ChannelsStatus = "Falha ao subir: " + error;
            StatusText = ChannelsStatus;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "start_channel",
            $"map={def.ZoneMapId};channel={def.ZoneChannelNo};port={def.GamePort}");
        ChannelsStatus = $"{def.DisplayName} subindo na porta {def.GamePort} (admin {def.AdminPort})...";
        StatusText = ChannelsStatus;
        // A zone se cadastra e manda o 1º heartbeat em poucos segundos.
        await Task.Delay(3000);
        await RefreshGameServersAsync();
    }

    /// <summary>Para a zone do canal selecionado: shutdown pelo admin (salva e libera os jogadores), kill se não sair.</summary>
    [RelayCommand]
    private async Task StopSelectedChannelAsync()
    {
        var row = SelectedGameServer;
        if (row == null) return;
        var def = IsLocalChannel(row) ? FindChannelService(row) : null;
        if (def == null)
        {
            MessageBox.Show($"{row.Label} não roda nesta máquina.", "Canais");
            return;
        }
        var adminOk = AdminHub.GetClient(def.Id)?.IsAuthenticated == true;
        var question = row.Ccu > 0
            ? $"Parar {row.Label}? Há {row.Ccu} jogador(es) nele: eles caem e precisam entrar de novo."
            : $"Parar {row.Label}?";
        if (!adminOk)
            question += "\n\nSem canal admin: o processo será encerrado à força (sem salvar pela zone).";
        if (MessageBox.Show(question, "Canais", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;

        ChannelsStatus = $"Parando {row.Label}...";
        StatusText = ChannelsStatus;
        var exited = false;
        if (adminOk)
        {
            await AdminHub.SendCommandAsync(def.Id, "shutdown", new System.Text.Json.Nodes.JsonObject { ["grace_sec"] = 3 });
            for (var i = 0; i < 24 && !exited; i++)
            {
                await Task.Delay(500);
                try { ProcessManager.RefreshExternalProcesses(new[] { def }); } catch { /* ignore */ }
                exited = !ProcessManager.IsRunning(def.Id) && !ProcessManager.IsPortListening(def.AdminPort);
            }
        }
        // Limpa o estado (e mata, se ainda estiver vivo).
        ProcessManager.StopService(def.Id);
        Audit.Log(AppConfig.Instance.AdminUsername, "stop_channel",
            $"map={def.ZoneMapId};channel={def.ZoneChannelNo};graceful={exited}");
        ChannelsStatus = exited ? $"{row.Label} parado." : $"{row.Label} encerrado à força.";
        StatusText = ChannelsStatus;
        await Task.Delay(1000);
        await RefreshGameServersAsync();
    }

    [RelayCommand]
    private async Task RefreshSecurityEventsAsync()
    {
        var kind = (SecurityKindFilter ?? "").Trim();
        if (kind.Contains(' ')) kind = kind[..kind.IndexOf(' ')];  // "ticket_invalid (12)" -> "ticket_invalid"
        var hours = SecurityHours <= 0 ? 24 : Math.Min(2160, SecurityHours);
        var (ok, err, data) = await Php.ListSecurityEventsAsync(kind, Math.Max(0, SecurityAccountFilter), hours, 500);
        if (!ok || data == null)
        {
            data?.Dispose();
            SecurityStatus = "Falha ao carregar: " + err;
            StatusText = SecurityStatus;
            return;
        }
        using (data)
        {
            SecurityEvents.Clear();
            if (data.RootElement.TryGetProperty("events", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var e in arr.EnumerateArray())
                {
                    SecurityEvents.Add(new SecurityEventRow
                    {
                        Id = e.TryGetProperty("id", out var idEl) && idEl.TryGetInt64(out var id) ? id : 0,
                        CreatedAt = TryGetStringProp(e, "created_at"),
                        Kind = TryGetStringProp(e, "kind"),
                        AccountId = TryGetIntProp(e, "account_id"),
                        PlayerId = TryGetIntProp(e, "player_id"),
                        ServerId = TryGetIntProp(e, "server_id"),
                        Detail = TryGetStringProp(e, "detail"),
                        Ip = TryGetStringProp(e, "ip"),
                    });
                }
            }
            var current = SecurityKindFilter;
            SecurityEventKinds.Clear();
            SecurityEventKinds.Add("");
            if (data.RootElement.TryGetProperty("kinds", out var kinds) && kinds.ValueKind == JsonValueKind.Array)
            {
                foreach (var k in kinds.EnumerateArray())
                {
                    SecurityEventKinds.Add($"{TryGetStringProp(k, "kind")} ({TryGetIntProp(k, "total")})");
                }
            }
            SecurityKindFilter = current ?? "";
        }
        SecurityStatus = $"{SecurityEvents.Count} evento(s) nas últimas {hours} h — {DateTime.Now:HH:mm:ss}";
    }
}
