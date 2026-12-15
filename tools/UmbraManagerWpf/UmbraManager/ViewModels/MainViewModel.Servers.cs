using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using System.Windows.Threading;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using LiveChartsCore;
using LiveChartsCore.SkiaSharpView;
using LiveChartsCore.SkiaSharpView.Painting;
using SkiaSharp;
using UmbraManager.Models;
using UmbraManager.Models.Editors;
using UmbraManager.Services;
using UmbraManager.Views;

namespace UmbraManager.ViewModels;

/// <summary>Processos da stack: poll de stats, linhas de serviço, start/stop/restart, logs e CPU.</summary>
public partial class MainViewModel
{
    public ObservableCollection<string> AllLogs { get; } = new();
    public ObservableCollection<ISeries> CpuChartSeries { get; } = new();
    public ObservableCollection<LogTabViewModel> LogTabs { get; } = new();
    [ObservableProperty] private int _activeZones;
    [ObservableProperty] private string _logFilter = "ALL";
    [ObservableProperty] private string _logSearch = "";

    private async Task PollStatsAsync()
    {
        try
        {
            try { ProcessManager.RefreshExternalProcesses(Definitions); }
            catch (Exception ex) { StatusText = $"Detecção PID: {ex.Message}"; }

            await AdminHub.ReconnectMissingAsync();
            foreach (var def in Definitions)
            {
                // Stats via canal admin autenticado (não depende de PID detectado)
                if (AdminHub.GetClient(def.Id)?.IsAuthenticated != true) continue;
                await AdminHub.SendCommandAsync(def.Id, "stats");
                if (def.IsZone) await AdminHub.SendCommandAsync(def.Id, "zone_info");
            }
            RefreshServerRows();
            ActiveZones = Zones.Count(z => z.Online);
            var connected = Definitions.Count(d => AdminHub.GetClient(d.Id)?.IsAuthenticated == true);
            if (DateTime.UtcNow >= _statusStickyUntilUtc)
            {
                StatusText = $"Poll {DateTime.Now:HH:mm:ss} | Players {TotalPlayers} | Admin {connected}/{Definitions.Count}";
            }

            foreach (var task in ScheduledTasks)
            {
                var nr = Scheduler.GetNextRun(task.Id);
                if (nr.HasValue && nr.Value != task.NextRun) task.NextRun = nr.Value;
            }
        }
        catch (Exception ex)
        {
            try { RefreshServerRows(); } catch { /* ignore */ }
            StatusText = $"Poll erro: {ex.Message}";
        }
    }

    /// <summary>Linha em Serviços, card no Dashboard, aba e tail de log de um serviço.</summary>
    private void RegisterServiceRow(ServiceDefinition def)
    {
        var config = AppConfig.Instance;
        Servers.Add(new ServerRow { Definition = def, AutoRestart = config.AutoRestartOnCrash });
        LogLines[def.Id] = new ObservableCollection<string>();
        LogTabs.Add(new LogTabViewModel { ServiceId = def.Id, DisplayName = def.DisplayName });
        DashboardCards.Add(new DashboardCard { ServiceId = def.Id, DisplayName = def.DisplayName });
        var logCandidates = new List<string>
        {
            Path.Combine(config.BuildDirectory, "logs", def.LogFile),
            Path.Combine(config.AbsolutePath(config.LogDir), def.LogFile),
        };
        if (def.IsZone)
        {
            logCandidates.Add(Path.Combine(config.BuildDirectory, "logs", "zone_server.log"));
            logCandidates.Add(Path.Combine(config.AbsolutePath(config.LogDir), "zone_server.log"));
        }
        var logPath = logCandidates.FirstOrDefault(File.Exists) ?? logCandidates[0];
        LogTailer.WatchLog(def.Id, logPath);
        try
        {
            foreach (var line in LogTailer.ReadExisting(def.Id, 200).Split('\n', StringSplitOptions.RemoveEmptyEntries))
            {
                LogLines[def.Id].Add(line);
                LogTabs.Last().Lines.Add(line);
            }
        }
        catch { /* log pode estar locked no boot */ }
    }

    private async Task PollPlayersAsync()
    {
        foreach (var def in Definitions.Where(d =>
                     d.IsZone && AdminHub.GetClient(d.Id)?.IsAuthenticated == true))
            await AdminHub.SendCommandAsync(def.Id, "players");

        // Atualiza Zones in-place: 1 entry por zona em Definitions, sem duplicar
        var existing = Zones.ToDictionary(z => z.ServiceId, z => z);
        foreach (var def in Definitions.Where(d => d.IsZone))
        {
            if (!existing.TryGetValue(def.Id, out var zone))
            {
                zone = new ZoneInfo { ServiceId = def.Id };
                Zones.Add(zone);
            }
            var client = AdminHub.GetClient(def.Id);
            var authenticated = client?.IsAuthenticated == true;
            zone.ZoneId = def.ZoneMapId;
            zone.ZoneName = def.DisplayName;
            zone.Port = def.GamePort;
            zone.AdminPort = def.AdminPort;
            // Online = canal admin autenticado (processo pode ainda não ter sido detectado)
            zone.Online = authenticated;
            zone.PlayersOnline = zone.Online && _playersByZone.TryGetValue(def.Id, out var pl) ? pl.Count : 0;
        }

        // Remove zonas que não existem mais nas Definitions
        for (int i = Zones.Count - 1; i >= 0; i--)
        {
            if (!Definitions.Any(d => d.IsZone && d.Id == Zones[i].ServiceId))
                Zones.RemoveAt(i);
        }
        OnPropertyChanged(nameof(Zones));
    }

    private void RefreshServerRows()
    {
        try { ProcessManager.RefreshExternalProcesses(Definitions); }
        catch { /* PID opcional; admin continua */ }
        var onlineCount = 0;
        var adminCount = 0;
        foreach (var row in Servers)
        {
            var running = ProcessManager.IsRunning(row.Definition.Id);
            var external = ProcessManager.IsExternal(row.Definition.Id);
            var client = AdminHub.GetClient(row.Definition.Id);
            var authenticated = client?.IsAuthenticated == true;

            row.Status = authenticated
                ? (running ? (external ? "Running (ext)" : "Running") : "Admin OK")
                : (running ? (external ? "Running (ext)" : "Running") : "Stopped");
            row.Pid = ProcessManager.GetPid(row.Definition.Id);

            if (authenticated) onlineCount++;
            if (authenticated) adminCount++;

            var adminState = authenticated ? "OK"
                : !string.IsNullOrEmpty(client?.LastError) ? client.LastError!
                : "off";
            row.AdminState = adminState;
            row.Stats = authenticated || running ? GetServiceStat(row.Definition.Id) : "-";
            if (!authenticated && !running)
                _serviceStats.Remove(row.Definition.Id);

            var card = DashboardCards.FirstOrDefault(c => c.ServiceId == row.Definition.Id);
            if (card != null)
            {
                card.Status = row.Status;
                card.AdminState = adminState;
                card.Pid = row.Pid;
                card.GamePort = row.Definition.GamePort;
                card.AdminPort = row.Definition.AdminPort;
                card.IsOnline = authenticated;
                card.IsExternal = external;
                // Zera métricas só quando admin caiu (stats vêm do canal admin)
                if (!authenticated)
                {
                    card.CpuPct = 0;
                    card.MemMb = 0;
                    card.UptimeSec = 0;
                }
                card.Stats = row.Stats;
            }
        }
        OnlineServiceCount = onlineCount;
        AdminConnectedSummary = $"{adminCount}/{Servers.Count}";
    }

    [ObservableProperty] private int _onlineServiceCount;
    [ObservableProperty] private string _adminConnectedSummary = "0/0";

    private void AppendLog(string serviceId, string line)
    {
        if (!LogLines.TryGetValue(serviceId, out var col)) return;
        if (LogFilter != "ALL" && !line.Contains(LogFilter, StringComparison.OrdinalIgnoreCase)) return;
        if (!string.IsNullOrWhiteSpace(LogSearch) && !line.Contains(LogSearch, StringComparison.OrdinalIgnoreCase)) return;
        col.Add(line);
        var tab = LogTabs.FirstOrDefault(t => t.ServiceId == serviceId);
        tab?.Lines.Add(line);
        AllLogs.Add($"[{serviceId}] {line}");
        while (col.Count > 5000) col.RemoveAt(0);
        if (tab != null) while (tab.Lines.Count > 5000) tab.Lines.RemoveAt(0);
        while (AllLogs.Count > 10000) AllLogs.RemoveAt(0);
    }

    private void UpdateCpuChart(string serviceId, double cpu)
    {
        if (!_cpuSeries.ContainsKey(serviceId))
            _cpuSeries[serviceId] = new List<(DateTime, double)>();
        _cpuSeries[serviceId].Add((DateTime.Now, cpu));
        if (_cpuSeries[serviceId].Count > 120) _cpuSeries[serviceId].RemoveAt(0);

        CpuChartSeries.Clear();
        var colorIndex = 0;
        foreach (var (sid, points) in _cpuSeries)
        {
            // Uma cor por serviço (antes todas eram azuis e indistinguíveis).
            var color = ChartPalette[colorIndex++ % ChartPalette.Length];
            CpuChartSeries.Add(new LineSeries<double>
            {
                Name = sid,
                Values = points.Select(p => p.Item2).ToArray(),
                GeometrySize = 0,
                LineSmoothness = 0.4,
                Fill = null,
                Stroke = new SolidColorPaint(color) { StrokeThickness = 2 }
            });
        }
    }

    [RelayCommand] private async Task StartService(ServerRow? row)
    {
        if (row == null) return;
        var r = MessageBox.Show(
            $"Iniciar serviço {row.Definition.DisplayName} ({row.Definition.Id})?",
            "Confirmar Start", MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;

        if (!ProcessManager.StartService(row.Definition, out var err))
        {
            StatusText = $"{row.Definition.Id}: {err}";
            MessageBox.Show(err ?? "Falha desconhecida", "UmbraManager — Start", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "start", row.Definition.Id);
        ProcessManager.RefreshExternalProcesses(Definitions);

        // Zone demora a carregar NPC/skills; espera porta admin + processo vivo antes do handshake.
        var ready = await WaitServiceReadyAsync(row.Definition, row.Definition.IsZone ? 12000 : 5000);
        if (!ready)
        {
            var dead = !ProcessManager.IsRunning(row.Definition.Id);
            var msg = dead
                ? $"{row.Definition.Id} encerrou ao iniciar. Veja logs/{row.Definition.LogFile}"
                : $"{row.Definition.Id} iniciou mas a porta admin {row.Definition.AdminPort} não abriu a tempo";
            SetStickyStatus(msg, 30);
            MessageBox.Show(msg, "UmbraManager — Start", MessageBoxButton.OK, MessageBoxImage.Warning);
            RefreshServerRows();
            return;
        }

        var timeout = row.Definition.IsZone ? 5000 : 3000;
        var adminOk = false;
        for (var attempt = 0; attempt < 5 && !adminOk; attempt++)
        {
            if (attempt > 0) await Task.Delay(400);
            if (!ProcessManager.IsRunning(row.Definition.Id)) break;
            adminOk = await AdminHub.ForceReconnectAsync(row.Definition.Id, timeout);
        }
        RefreshServerRows();
        if (adminOk)
        {
            SetStickyStatus($"{row.Definition.DisplayName} iniciado (admin OK).", 8);
        }
        else
        {
            var last = AdminHub.GetLastError(row.Definition.Id) ?? "admin sem resposta";
            var stillUp = ProcessManager.IsRunning(row.Definition.Id);
            var failMsg = stillUp
                ? $"{row.Definition.DisplayName} rodando, admin falhou: {last}"
                : $"{row.Definition.DisplayName} caiu após o start: {last}";
            SetStickyStatus(failMsg, 30);
            if (!stillUp)
            {
                MessageBox.Show(failMsg, "UmbraManager — Start", MessageBoxButton.OK, MessageBoxImage.Warning);
            }
        }
    }

    private void SetStickyStatus(string message, int stickySeconds)
    {
        StatusText = message;
        _statusStickyUntilUtc = DateTime.UtcNow.AddSeconds(Math.Max(1, stickySeconds));
    }

    private async Task<bool> WaitServiceReadyAsync(ServiceDefinition def, int timeoutMs)
    {
        var until = DateTime.UtcNow.AddMilliseconds(timeoutMs);
        while (DateTime.UtcNow < until)
        {
            if (!ProcessManager.IsRunning(def.Id))
                return false;
            if (def.AdminPort > 0 && ProcessManager.IsPortListening(def.AdminPort))
                return true;
            await Task.Delay(200);
        }
        return ProcessManager.IsRunning(def.Id) &&
               (def.AdminPort == 0 || ProcessManager.IsPortListening(def.AdminPort));
    }

    [RelayCommand] private async Task StopService(ServerRow? row)
    {
        if (row == null) return;
        var r = MessageBox.Show(
            $"Parar serviço {row.Definition.DisplayName} ({row.Definition.Id})?\n\nSerá tentado shutdown gracioso antes do kill.",
            "Confirmar Stop", MessageBoxButton.YesNo, MessageBoxImage.Warning);
        if (r != MessageBoxResult.Yes) return;
        await StopServiceCoreAsync(row);
    }

    private async Task StopServiceCoreAsync(ServerRow row)
    {
        var client = AdminHub.GetClient(row.Definition.Id);
        if (client?.IsAuthenticated == true)
        {
            if (row.Definition.IsZone)
                await client.SendCommandAndWaitAsync("force_save_positions", null, 4000);
            await client.SendCommandAndWaitAsync("shutdown", new JsonObject { ["grace_sec"] = 3 }, 4000);
            await Task.Delay(3000);
        }
        AdminHub.GetClient(row.Definition.Id)?.Disconnect();
        _serviceStats.Remove(row.Definition.Id);
        ProcessManager.StopServiceByDefinition(row.Definition);
        Audit.Log(AppConfig.Instance.AdminUsername, "stop", row.Definition.Id);
        RefreshServerRows();
        _ = PollPlayersAsync();
        StatusText = $"{row.Definition.DisplayName} parado.";
    }

    [RelayCommand] private async Task RestartService(ServerRow? row)
    {
        if (row == null) return;
        var r = MessageBox.Show(
            $"Reiniciar serviço {row.Definition.DisplayName} ({row.Definition.Id})?",
            "Confirmar Restart", MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;

        await StopServiceCoreAsync(row);
        await Task.Delay(400);
        if (!ProcessManager.StartService(row.Definition, out var err))
        {
            StatusText = $"{row.Definition.Id}: {err}";
            return;
        }
        RefreshServerRows();
        StatusText = $"{row.Definition.DisplayName} reiniciando...";
        await Task.Delay(1500);
        var timeout = row.Definition.IsZone ? 5000 : 3000;
        await AdminHub.ForceReconnectAsync(row.Definition.Id, timeout);
        RefreshServerRows();
    }

    [RelayCommand] private void StartAll()
    {
        // O chat_server é legado (o chat roda na zone): fica fora do Start All; pode ser iniciado à mão.
        var defs = Definitions.Where(d => !d.Id.Equals("chat", StringComparison.OrdinalIgnoreCase)).ToList();
        var r = MessageBox.Show(
            $"Iniciar TODOS os {defs.Count} serviços da stack?",
            "Confirmar Start All", MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;

        ProcessManager.StartAll(defs);
        Audit.Log(AppConfig.Instance.AdminUsername, "start_all", "stack");
        RefreshServerRows();
        StatusText = "Stack iniciando...";
    }

    [RelayCommand] private void StopAll()
    {
        var r = MessageBox.Show(
            $"Parar TODOS os {Definitions.Count} serviços da stack?\n\nIsso vai encerrar todos os processos.",
            "Confirmar Stop All", MessageBoxButton.YesNo, MessageBoxImage.Warning);
        if (r != MessageBoxResult.Yes) return;

        foreach (var def in Definitions)
            AdminHub.GetClient(def.Id)?.Disconnect();
        ProcessManager.StopAll(Definitions);
        Audit.Log(AppConfig.Instance.AdminUsername, "stop_all", "stack");
        RefreshServerRows();
        _ = PollPlayersAsync();
        StatusText = "Stack parada.";
    }

    [RelayCommand] private void ExportLogs(string? serviceId)
    {
        var dlg = new Microsoft.Win32.SaveFileDialog
        {
            Filter = "Log files (*.log)|*.log|Text (*.txt)|*.txt",
            FileName = string.IsNullOrEmpty(serviceId) ? "umbra_all.log" : $"{serviceId}.log"
        };
        if (dlg.ShowDialog() != true) return;
        IEnumerable<string> lines;
        if (string.IsNullOrEmpty(serviceId))
            lines = AllLogs;
        else if (LogLines.TryGetValue(serviceId, out var col))
            lines = col;
        else
            return;
        File.WriteAllLines(dlg.FileName, lines);
        Audit.Log(AppConfig.Instance.AdminUsername, "export_logs", dlg.FileName);
    }
}
