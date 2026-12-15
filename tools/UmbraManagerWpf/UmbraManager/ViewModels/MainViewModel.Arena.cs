using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Threading.Tasks;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Aba Arena (etapa B de PLANO_ARENA_BOTS_UE561.md): regras por modo (arena_settings), partidas ao vivo
/// (list_arena_matches / end_arena_match no servidor de arena), histórico (arena_matches) e partida de teste
/// (arena_test_match). Salvar regras manda reload_arena às zones. Etapa C: campos de fila/rating/honra nos
/// cards; ranking, temporadas e fila em MainViewModel.ArenaRanking.cs.
/// </summary>
public partial class MainViewModel
{
    public IReadOnlyList<string> ArenaWinModes { get; } = new List<string> { "rounds", "points" };
    public IReadOnlyList<string> ArenaTimeoutRules { get; } = new List<string> { "hp_percent", "draw" };
    public IReadOnlyList<string> ArenaTieRules { get; } = new List<string> { "sudden_death", "draw" };
    public IReadOnlyList<int> ArenaModeOptions { get; } = new List<int> { 1, 3, 5 };
    /// <summary>Filtro do histórico: 0 = todos.</summary>
    public IReadOnlyList<int> ArenaHistoryModeOptions { get; } = new List<int> { 0, 1, 3, 5 };

    /// <summary>Começa com os padrões do create_arena.sql (1x1 e 3x3 rodadas, 5x5 pontos até 30) até carregar.</summary>
    public ObservableCollection<ArenaModeSettingsRow> ArenaModeSettings { get; } = new()
    {
        new ArenaModeSettingsRow { Mode = 1 },
        new ArenaModeSettingsRow { Mode = 3 },
        new ArenaModeSettingsRow { Mode = 5, WinMode = "points", ScoreToWin = 30 },
    };
    public ObservableCollection<ArenaMatchRow> ArenaLiveMatches { get; } = new();
    public ObservableCollection<ArenaMatchRow> ArenaHistoryMatches { get; } = new();

    [ObservableProperty] private string _arenaStatus = "";
    [ObservableProperty] private string _arenaLiveStatus = "Clique em \"Ao vivo\" para consultar o servidor de arena.";
    [ObservableProperty] private ArenaMatchRow? _selectedArenaLiveMatch;

    // Histórico
    [ObservableProperty] private int _arenaHistoryMode;
    [ObservableProperty] private int _arenaHistoryPlayerId;
    [ObservableProperty] private int _arenaHistoryLimit = 50;

    // Partida de teste
    [ObservableProperty] private int _arenaTestMode = 1;
    /// <summary>0 = o servidor escolhe o primeiro molde de arena que aceita o modo.</summary>
    [ObservableProperty] private int _arenaTestTemplateId;
    /// <summary>Ids separados por vírgula ("12,34").</summary>
    [ObservableProperty] private string _arenaTestTeamA = "";
    [ObservableProperty] private string _arenaTestTeamB = "";
    /// <summary>Player para "Levar à arena" / "Trazer de volta".</summary>
    [ObservableProperty] private int _arenaTravelPlayerId;
    [ObservableProperty] private string _arenaTestStatus = "";
    // Etapa D: bots completam os times (perfil 0 = alterna classes; nível 0 = regra do perfil).
    [ObservableProperty] private int _arenaTestBotsA;
    [ObservableProperty] private int _arenaTestBotsB;
    [ObservableProperty] private int _arenaTestBotProfileId;
    [ObservableProperty] private int _arenaTestBotLevel;
    /// <summary>Grupo de bots da partida de teste: "normais" ou "elite" (perfis com pool_tag elite).</summary>
    [ObservableProperty] private string _arenaTestBotGroup = "normais";
    public IReadOnlyList<string> ArenaTestBotGroups { get; } = new List<string> { "normais", "elite" };

    private const string ArenaNotHostMarker = "não é o servidor de arena";

    // ---------------- Modos ----------------

    [RelayCommand]
    private async Task RefreshArenaSettingsAsync()
    {
        var (ok, err, data) = await Php.GetArenaSettingsAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            ArenaStatus = "Falha ao carregar: " + err;
            StatusText = ArenaStatus;
            return;
        }
        using (data)
        {
            var root = data.RootElement;
            ArenaModeSettings.Clear();
            if (root.TryGetProperty("modes", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var el in arr.EnumerateArray())
                    ArenaModeSettings.Add(ParseArenaModeSettings(el));
            }
            ArenaStatus = TryGetBoolProp(root, "has_table")
                ? $"Carregado {DateTime.Now:HH:mm:ss}"
                  + (TryGetBoolProp(root, "has_queue_columns") ? "" : " · fila/rating/honra sem colunas: rode create_arena_queue.sql")
                  + (TryGetBoolProp(root, "has_bot_columns") ? "" : " · bots sem colunas: rode create_arena_bots.sql")
                : "Tabela arena_settings não existe: rode create_arena.sql. Mostrando os padrões.";
        }
        StatusText = ArenaStatus;
        await RefreshArenaHistoryAsync();
        await RefreshArenaSeasonsAsync();
        await RefreshArenaBotProfilesAsync();
    }

    /// <summary>Campo que pode ser 0 de propósito: ausente = padrão; negativo = 0.</summary>
    private static int IntOr(JsonElement el, string name, int def) =>
        el.TryGetProperty(name, out _) ? Math.Max(0, TryGetIntProp(el, name)) : def;

    /// <summary>Valor em ouro (BIGINT): ausente ou inválido = padrão; negativo = 0.</summary>
    private static long LongOr(JsonElement el, string name, long def)
    {
        if (!el.TryGetProperty(name, out var v)) return def;
        if (v.ValueKind == JsonValueKind.Number && v.TryGetInt64(out var n)) return Math.Max(0, n);
        if (v.ValueKind == JsonValueKind.String && long.TryParse(v.GetString(), out n)) return Math.Max(0, n);
        return def;
    }

    /// <summary>Teto de aposta e ingresso (igual a ArenaRules::kWagerHardMax).</summary>
    private const long ArenaGoldHardMax = 100_000_000_000;

    private static ArenaModeSettingsRow ParseArenaModeSettings(JsonElement el)
    {
        static int Pos(int v, int def) => v <= 0 ? def : v;
        var mode = TryGetIntProp(el, "mode");
        return new ArenaModeSettingsRow
        {
            Mode = mode is 1 or 3 or 5 ? mode : 1,
            Enabled = TryGetBoolProp(el, "enabled"),
            WinMode = TryGetStringProp(el, "win_mode") is "points" ? "points" : "rounds",
            MinLevel = Pos(TryGetIntProp(el, "min_level"), 20),
            WaitPlayersSeconds = Pos(TryGetIntProp(el, "wait_players_seconds"), 60),
            PrepSeconds = Math.Max(0, TryGetIntProp(el, "prep_seconds")),
            CountdownSeconds = Math.Max(0, TryGetIntProp(el, "countdown_seconds")),
            RoundsToWin = Pos(TryGetIntProp(el, "rounds_to_win"), 2),
            RoundTimeSeconds = Pos(TryGetIntProp(el, "round_time_seconds"), 120),
            RoundEndSeconds = Pos(TryGetIntProp(el, "round_end_seconds"), 4),
            TimeoutRule = TryGetStringProp(el, "timeout_rule") is "draw" ? "draw" : "hp_percent",
            ResetCooldownsEachRound = TryGetBoolProp(el, "reset_cooldowns_each_round"),
            MatchTimeSeconds = Pos(TryGetIntProp(el, "match_time_seconds"), 600),
            PointsPerKill = Math.Max(0, TryGetIntProp(el, "points_per_kill")),
            PointsPerAssist = Math.Max(0, TryGetIntProp(el, "points_per_assist")),
            ScoreToWin = Pos(TryGetIntProp(el, "score_to_win"), 10),
            RespawnSeconds = Pos(TryGetIntProp(el, "respawn_seconds"), 5),
            RespawnProtectSeconds = Math.Clamp(IntOr(el, "respawn_protect_seconds", 3), 0, 30),
            TieRule = TryGetStringProp(el, "tie_rule") is "draw" ? "draw" : "sudden_death",
            SuddenDeathSeconds = Pos(TryGetIntProp(el, "sudden_death_seconds"), 60),
            AssistWindowSeconds = Pos(TryGetIntProp(el, "assist_window_seconds"), 10),
            ResultScreenSeconds = Pos(TryGetIntProp(el, "result_screen_seconds"), 10),
            QueueEnabled = !el.TryGetProperty("queue_enabled", out _) || TryGetBoolProp(el, "queue_enabled"),
            ReadyCheckSeconds = Pos(TryGetIntProp(el, "ready_check_seconds"), 20),
            DeclinePenaltySeconds = IntOr(el, "decline_penalty_seconds", 120),
            RatingInitial = IntOr(el, "rating_initial", 1500),
            KFactor = Pos(TryGetIntProp(el, "k_factor"), 32),
            RatingWindow = IntOr(el, "rating_window", 100),
            RatingWindowGrowth = IntOr(el, "rating_window_growth", 50),
            RatingWindowGrowthSeconds = Pos(TryGetIntProp(el, "rating_window_growth_seconds"), 30),
            HonorWin = IntOr(el, "honor_win", 20),
            HonorLoss = IntOr(el, "honor_loss", 5),
            HonorPerKill = IntOr(el, "honor_per_kill", 2),
            HonorDailyCap = IntOr(el, "honor_daily_cap", 500),
            BotsEnabled = !el.TryGetProperty("bots_enabled", out _) || TryGetBoolProp(el, "bots_enabled"),
            BotsFillAfterSeconds = IntOr(el, "bots_fill_after_seconds", 60),
            RatingWithBots = TryGetBoolProp(el, "rating_with_bots"),
            ShowBotTag = !el.TryGetProperty("show_bot_tag", out _) || TryGetBoolProp(el, "show_bot_tag"),
            TrainingEnabled = !el.TryGetProperty("training_enabled", out _) || TryGetBoolProp(el, "training_enabled"),
            RoomsEnabled = !el.TryGetProperty("rooms_enabled", out _) || TryGetBoolProp(el, "rooms_enabled"),
            RoomMaxMinutes = Math.Clamp(IntOr(el, "room_max_minutes", 30), 1, 120),
            RoomMaxScore = Math.Clamp(IntOr(el, "room_max_score", 50), 1, 1000),
            WagerEnabled = TryGetBoolProp(el, "wager_enabled"),
            WagerMinLevel = Math.Clamp(IntOr(el, "wager_min_level", 30), 1, 1000),
            WagerMin = Math.Clamp(LongOr(el, "wager_min", 1000), 1, ArenaGoldHardMax),
            WagerMax = Math.Clamp(LongOr(el, "wager_max", 1_000_000_000), 1, ArenaGoldHardMax),
            WagerTaxPct = Math.Clamp(IntOr(el, "wager_tax_pct", 5), 0, 50),
            WagerHonorMultPct = Math.Clamp(IntOr(el, "wager_honor_mult_pct", 100), 0, 1000),
            WagerAllowBots = TryGetBoolProp(el, "wager_allow_bots"),
            WagerBlockSameIp = !el.TryGetProperty("wager_block_same_ip", out _) || TryGetBoolProp(el, "wager_block_same_ip"),
            TicketMin = Math.Clamp(LongOr(el, "ticket_min", 100), 1, ArenaGoldHardMax),
            TicketMax = Math.Clamp(LongOr(el, "ticket_max", 10_000_000), 0, ArenaGoldHardMax),
            TicketTaxPct = Math.Clamp(IntOr(el, "ticket_tax_pct", 10), 0, 50),
            SpectatorMax = Math.Clamp(IntOr(el, "spectator_max", 20), 0, 100),
            SpectateOpen = !el.TryGetProperty("spectate_open", out _) || TryGetBoolProp(el, "spectate_open"),
            SpectateTicket = Math.Clamp(LongOr(el, "spectate_ticket", 0), 0, ArenaGoldHardMax),
        };
    }

    private static Dictionary<string, object?> BuildArenaModePayload(ArenaModeSettingsRow r)
    {
        static int Pos(int v, int def) => v <= 0 ? def : v;
        return new Dictionary<string, object?>
        {
            ["mode"] = r.Mode,
            ["enabled"] = r.Enabled ? 1 : 0,
            ["win_mode"] = r.WinMode == "points" ? "points" : "rounds",
            ["min_level"] = Pos(r.MinLevel, 20),
            ["wait_players_seconds"] = Pos(r.WaitPlayersSeconds, 60),
            ["prep_seconds"] = Math.Max(0, r.PrepSeconds),
            ["countdown_seconds"] = Math.Max(0, r.CountdownSeconds),
            ["rounds_to_win"] = Pos(r.RoundsToWin, 2),
            ["round_time_seconds"] = Pos(r.RoundTimeSeconds, 120),
            ["round_end_seconds"] = Pos(r.RoundEndSeconds, 4),
            ["timeout_rule"] = r.TimeoutRule == "draw" ? "draw" : "hp_percent",
            ["reset_cooldowns_each_round"] = r.ResetCooldownsEachRound ? 1 : 0,
            ["match_time_seconds"] = Pos(r.MatchTimeSeconds, 600),
            ["points_per_kill"] = Math.Max(0, r.PointsPerKill),
            ["points_per_assist"] = Math.Max(0, r.PointsPerAssist),
            ["score_to_win"] = Pos(r.ScoreToWin, 10),
            ["respawn_seconds"] = Pos(r.RespawnSeconds, 5),
            ["respawn_protect_seconds"] = Math.Clamp(r.RespawnProtectSeconds, 0, 30),
            ["tie_rule"] = r.TieRule == "draw" ? "draw" : "sudden_death",
            ["sudden_death_seconds"] = Pos(r.SuddenDeathSeconds, 60),
            ["assist_window_seconds"] = Pos(r.AssistWindowSeconds, 10),
            ["result_screen_seconds"] = Pos(r.ResultScreenSeconds, 10),
            ["queue_enabled"] = r.QueueEnabled ? 1 : 0,
            ["ready_check_seconds"] = Pos(r.ReadyCheckSeconds, 20),
            ["decline_penalty_seconds"] = Math.Max(0, r.DeclinePenaltySeconds),
            ["rating_initial"] = Math.Max(0, r.RatingInitial),
            ["k_factor"] = Pos(r.KFactor, 32),
            ["rating_window"] = Math.Max(0, r.RatingWindow),
            ["rating_window_growth"] = Math.Max(0, r.RatingWindowGrowth),
            ["rating_window_growth_seconds"] = Pos(r.RatingWindowGrowthSeconds, 30),
            ["honor_win"] = Math.Max(0, r.HonorWin),
            ["honor_loss"] = Math.Max(0, r.HonorLoss),
            ["honor_per_kill"] = Math.Max(0, r.HonorPerKill),
            ["honor_daily_cap"] = Math.Max(0, r.HonorDailyCap),
            ["bots_enabled"] = r.BotsEnabled ? 1 : 0,
            ["bots_fill_after_seconds"] = Math.Clamp(r.BotsFillAfterSeconds, 0, 3600),
            ["rating_with_bots"] = r.RatingWithBots ? 1 : 0,
            ["show_bot_tag"] = r.ShowBotTag ? 1 : 0,
            ["training_enabled"] = r.TrainingEnabled ? 1 : 0,
            ["rooms_enabled"] = r.RoomsEnabled ? 1 : 0,
            ["room_max_minutes"] = Math.Clamp(r.RoomMaxMinutes, 1, 120),
            ["room_max_score"] = Math.Clamp(r.RoomMaxScore, 1, 1000),
            ["wager_enabled"] = r.WagerEnabled ? 1 : 0,
            ["wager_min_level"] = Math.Clamp(r.WagerMinLevel <= 0 ? 30 : r.WagerMinLevel, 1, 1000),
            ["wager_min"] = Math.Clamp(r.WagerMin <= 0 ? 1000 : r.WagerMin, 1, ArenaGoldHardMax),
            ["wager_max"] = Math.Clamp(r.WagerMax <= 0 ? 1_000_000_000 : r.WagerMax, 1, ArenaGoldHardMax),
            ["wager_tax_pct"] = Math.Clamp(r.WagerTaxPct, 0, 50),
            ["wager_honor_mult_pct"] = Math.Clamp(r.WagerHonorMultPct, 0, 1000),
            ["wager_allow_bots"] = r.WagerAllowBots ? 1 : 0,
            ["wager_block_same_ip"] = r.WagerBlockSameIp ? 1 : 0,
            ["ticket_min"] = Math.Clamp(r.TicketMin <= 0 ? 100 : r.TicketMin, 1, ArenaGoldHardMax),
            ["ticket_max"] = Math.Clamp(r.TicketMax, 0, ArenaGoldHardMax),
            ["ticket_tax_pct"] = Math.Clamp(r.TicketTaxPct, 0, 50),
            ["spectator_max"] = Math.Clamp(r.SpectatorMax, 0, 100),
            ["spectate_open"] = r.SpectateOpen ? 1 : 0,
            ["spectate_ticket"] = Math.Clamp(r.SpectateTicket, 0, ArenaGoldHardMax),
        };
    }

    [RelayCommand]
    private async Task SaveArenaSettingsAsync()
    {
        if (ArenaModeSettings.Count == 0)
        {
            MessageBox.Show("Carregue as regras antes de salvar (Atualizar).", "Arena");
            return;
        }
        var modes = ArenaModeSettings.Select(BuildArenaModePayload).Cast<IDictionary<string, object?>>().ToList();
        var (ok, err, data) = await Php.SaveArenaSettingsAsync(modes);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar a arena");
            ArenaStatus = "Falha ao salvar: " + err;
            StatusText = ArenaStatus;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "save_arena_settings",
            string.Join(";", ArenaModeSettings.Select(m => $"{m.Mode}:{m.WinMode}:{(m.Enabled ? 1 : 0)}")));
        ArenaStatus = $"Salvo {DateTime.Now:HH:mm:ss}. Partidas em andamento seguem com as regras antigas. "
                      + await ReloadZonesAfterEditAsync("reload_arena");
        StatusText = ArenaStatus;
    }

    // ---------------- Partidas ----------------

    private static string ArenaPhaseText(int phase) => phase switch
    {
        0 => "Aguardando jogadores",
        1 => "Preparação",
        2 => "Contagem",
        3 => "Luta",
        4 => "Fim da rodada",
        5 => "Morte súbita",
        6 => "Resultado",
        _ => $"Fase {phase}"
    };

    private static string ArenaEndReasonText(int reason) => reason switch
    {
        1 => "rodadas",
        2 => "pontuação",
        3 => "tempo esgotado",
        4 => "abandono",
        5 => "empate",
        6 => "cancelada",
        7 => "morte súbita",
        _ => ""
    };

    private static string ArenaWinnerText(int winnerTeam) => winnerTeam switch
    {
        1 => "Time A",
        2 => "Time B",
        _ => "Empate"
    };

    [RelayCommand]
    private async Task RefreshArenaLiveAsync()
    {
        ArenaLiveMatches.Clear();
        var zones = GetAuthenticatedZoneServices();
        if (zones.Count == 0)
        {
            ArenaLiveStatus = "Nenhuma zone autenticada no AdminHub.";
            return;
        }
        var noAnswer = new List<string>();
        foreach (var z in zones)
        {
            var (ok, resp) = await AdminHub.SendCommandAndWaitAsync(z, "list_arena_matches", null, 5000);
            if (!ok || resp == null || !resp.Value.TryGetProperty("data", out var d)
                || !d.TryGetProperty("matches", out var arr) || arr.ValueKind != JsonValueKind.Array)
            {
                noAnswer.Add(z);
                continue;
            }
            foreach (var m in arr.EnumerateArray())
            {
                var teamA = new List<string>();
                var teamB = new List<string>();
                if (m.TryGetProperty("players", out var ps) && ps.ValueKind == JsonValueKind.Array)
                {
                    foreach (var p in ps.EnumerateArray())
                    {
                        var name = TryGetStringProp(p, "name");
                        var label = $"{(name.Length > 0 ? name : "#" + TryGetIntProp(p, "player_id"))}"
                                    + $" {TryGetIntProp(p, "kills")}/{TryGetIntProp(p, "deaths")}/{TryGetIntProp(p, "assists")}"
                                    + (TryGetBoolProp(p, "left") ? " (saiu)"
                                        : !TryGetBoolProp(p, "placed") ? " (chegando)"
                                        : !TryGetBoolProp(p, "alive") ? " (morto)" : "");
                        (TryGetIntProp(p, "team") == 2 ? teamB : teamA).Add(label);
                    }
                }
                var mode = TryGetIntProp(m, "mode");
                ArenaLiveMatches.Add(new ArenaMatchRow
                {
                    MatchId = TryGetIntProp(m, "match_id"),
                    ZoneService = z,
                    ModeText = $"{mode}x{mode}",
                    WinMode = TryGetStringProp(m, "win_mode"),
                    StateText = $"{ArenaPhaseText(TryGetIntProp(m, "phase"))} ({TryGetIntProp(m, "phase_seconds_left")} s)",
                    ScoreText = $"{TryGetIntProp(m, "score_a")} x {TryGetIntProp(m, "score_b")} · rodada {TryGetIntProp(m, "round")}",
                    TeamAText = string.Join(", ", teamA),
                    TeamBText = string.Join(", ", teamB),
                    WhenText = $"há {TryGetIntProp(m, "age_seconds")} s",
                    IsTest = TryGetBoolProp(m, "is_test"),
                    TemplateId = TryGetIntProp(m, "template_id"),
                });
            }
        }
        ArenaLiveStatus = $"{ArenaLiveMatches.Count} partida(s) ao vivo · {DateTime.Now:HH:mm:ss}"
                          + (noAnswer.Count > 0 ? $" · sem resposta: {string.Join(", ", noAnswer)}" : "");
    }

    [RelayCommand]
    private async Task EndArenaLiveMatchAsync()
    {
        var row = SelectedArenaLiveMatch;
        if (row == null || row.MatchId <= 0)
        {
            MessageBox.Show("Selecione uma partida ao vivo.", "Arena");
            return;
        }
        if (MessageBox.Show($"Encerrar a partida #{row.MatchId} ({row.ModeText}) sem vencedor?\nTodos voltam ao mapa de origem.",
                "Encerrar partida", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
            return;
        var args = new JsonObject { ["match_id"] = row.MatchId, ["reason"] = "manager" };
        var (ok, msg) = await AdminHub.SendConfirmedAsync(row.ZoneService, "end_arena_match", args);
        Audit.Log(AppConfig.Instance.AdminUsername, "end_arena_match", $"id={row.MatchId} ok={ok}");
        ArenaLiveStatus = ok ? $"Partida #{row.MatchId} encerrada." : $"Falha ao encerrar #{row.MatchId}: {msg}";
        StatusText = ArenaLiveStatus;
        await RefreshArenaLiveAsync();
    }

    [RelayCommand]
    private async Task RefreshArenaHistoryAsync()
    {
        var limit = ArenaHistoryLimit <= 0 ? 50 : Math.Min(200, ArenaHistoryLimit);
        var (ok, err, data) = await Php.ListArenaMatchesAsync(limit, ArenaHistoryMode, Math.Max(0, ArenaHistoryPlayerId));
        if (!ok || data == null)
        {
            data?.Dispose();
            StatusText = "Falha ao carregar o histórico da arena: " + err;
            return;
        }
        using (data)
        {
            ArenaHistoryMatches.Clear();
            if (!data.RootElement.TryGetProperty("matches", out var arr) || arr.ValueKind != JsonValueKind.Array)
                return;
            foreach (var m in arr.EnumerateArray())
            {
                var teamA = new List<string>();
                var teamB = new List<string>();
                if (m.TryGetProperty("players", out var ps) && ps.ValueKind == JsonValueKind.Array)
                {
                    foreach (var p in ps.EnumerateArray())
                    {
                        var name = TryGetStringProp(p, "name");
                        var label = $"{(name.Length > 0 ? name : "#" + TryGetIntProp(p, "player_id"))}"
                                    + (TryGetBoolProp(p, "is_bot") ? " [bot]" : "")
                                    + $" {TryGetIntProp(p, "kills")}/{TryGetIntProp(p, "deaths")}/{TryGetIntProp(p, "assists")}";
                        (TryGetIntProp(p, "team") == 2 ? teamB : teamA).Add(label);
                    }
                }
                var mode = TryGetIntProp(m, "mode");
                var status = TryGetStringProp(m, "status");
                var reason = ArenaEndReasonText(TryGetIntProp(m, "end_reason"));
                ArenaHistoryMatches.Add(new ArenaMatchRow
                {
                    MatchId = TryGetIntProp(m, "match_id"),
                    ModeText = $"{mode}x{mode}",
                    WinMode = TryGetStringProp(m, "win_mode"),
                    StateText = status switch
                    {
                        "finished" => "Encerrada",
                        "aborted" => "Cancelada",
                        "running" => "Em andamento",
                        "waiting" => "Aguardando",
                        _ => status
                    },
                    ScoreText = $"{TryGetIntProp(m, "score_a")} x {TryGetIntProp(m, "score_b")}",
                    TeamAText = string.Join(", ", teamA),
                    TeamBText = string.Join(", ", teamB),
                    ResultText = status == "finished"
                        ? $"{ArenaWinnerText(TryGetIntProp(m, "winner_team"))}{(reason.Length > 0 ? " · " + reason : "")}"
                        : reason,
                    WhenText = $"{TryGetStringProp(m, "created_at")} · {TryGetIntProp(m, "duration_seconds")} s",
                    IsTest = TryGetBoolProp(m, "is_test"),
                    TemplateId = TryGetIntProp(m, "instance_template_id"),
                });
            }
        }
        StatusText = $"{ArenaHistoryMatches.Count} partida(s) no histórico.";
    }

    // ---------------- Partida de teste ----------------

    /// <summary>Ids "12, 34" → [12, 34] (até 5, sem repetir).</summary>
    private static List<int> ParseArenaIds(string? text) =>
        (text ?? "").Split(new[] { ',', ';', ' ' }, StringSplitOptions.RemoveEmptyEntries)
            .Select(s => int.TryParse(s.Trim(), out var v) ? v : 0)
            .Where(v => v > 0).Distinct().Take(5).ToList();

    [RelayCommand]
    private async Task CreateArenaTestMatchAsync()
    {
        var teamA = ParseArenaIds(ArenaTestTeamA);
        var teamB = ParseArenaIds(ArenaTestTeamB);
        var mode = ArenaTestMode is 1 or 3 or 5 ? ArenaTestMode : 1;
        var botsA = Math.Clamp(ArenaTestBotsA, 0, 5);
        var botsB = Math.Clamp(ArenaTestBotsB, 0, 5);
        var sizeA = teamA.Count + botsA;
        var sizeB = teamB.Count + botsB;
        if (sizeA == 0 || sizeB == 0 || sizeA > mode || sizeB > mode)
        {
            MessageBox.Show($"Cada time precisa de 1 a {mode} participante(s): ids de personagem (ex.: 12,34) e/ou bots.",
                "Partida de teste");
            return;
        }
        if (teamA.Count + teamB.Count == 0)
        {
            MessageBox.Show("Coloque pelo menos um jogador (só bots não tem quem assista).", "Partida de teste");
            return;
        }
        if (teamA.Intersect(teamB).Any())
        {
            MessageBox.Show("O mesmo personagem está nos dois times.", "Partida de teste");
            return;
        }
        var zones = GetAuthenticatedZoneServices();
        if (zones.Count == 0)
        {
            ArenaTestStatus = "Nenhuma zone autenticada no AdminHub.";
            return;
        }
        // Só o servidor de arena aceita: tenta as zones até uma não responder "não é o servidor de arena".
        var notes = new List<string>();
        foreach (var z in zones)
        {
            var args = new JsonObject
            {
                ["mode"] = mode,
                ["template_id"] = Math.Max(0, ArenaTestTemplateId),
                ["team_a"] = new JsonArray(teamA.Select(i => (JsonNode)i).ToArray()),
                ["team_b"] = new JsonArray(teamB.Select(i => (JsonNode)i).ToArray()),
                ["bots_a"] = botsA,
                ["bots_b"] = botsB,
                ["bot_profile_id"] = Math.Max(0, ArenaTestBotProfileId),
                ["bot_level"] = Math.Clamp(ArenaTestBotLevel, 0, 200),
                ["bot_group"] = ArenaTestBotGroup == "elite" ? "elite" : "",
            };
            var (got, resp) = await AdminHub.SendCommandAndWaitAsync(z, "arena_test_match", args, 8000);
            if (!got || resp == null || !resp.Value.TryGetProperty("data", out var d))
            {
                notes.Add($"{z}: sem resposta");
                continue;
            }
            var message = TryGetStringProp(d, "message");
            if (message.Contains(ArenaNotHostMarker, StringComparison.OrdinalIgnoreCase))
                continue;
            var ok = TryGetBoolProp(d, "ok");
            var matchId = TryGetIntProp(d, "match_id");
            Audit.Log(AppConfig.Instance.AdminUsername, "arena_test_match",
                $"zone={z};mode={mode};a={string.Join(',', teamA)};b={string.Join(',', teamB)};bots={botsA}+{botsB};ok={ok};id={matchId}");
            ArenaTestStatus = ok
                ? $"Partida #{matchId} criada em {z}. {message}".Trim()
                : $"{z} recusou: {message}";
            StatusText = ArenaTestStatus;
            if (ok) await RefreshArenaLiveAsync();
            return;
        }
        ArenaTestStatus = "Nenhuma zone conectada é o servidor de arena (marque Arena em Operação → Canais)."
                          + (notes.Count > 0 ? " " + string.Join("; ", notes) : "");
        StatusText = ArenaTestStatus;
    }

    [RelayCommand]
    private Task ArenaTravelToArenaAsync() => ArenaTravelCoreAsync(true);

    [RelayCommand]
    private Task ArenaTravelBackAsync() => ArenaTravelCoreAsync(false);

    /// <summary>arena_travel_test / arena_travel_return (etapa A): a zone onde o player está agenda a viagem.</summary>
    private async Task ArenaTravelCoreAsync(bool toArena)
    {
        if (ArenaTravelPlayerId <= 0)
        {
            MessageBox.Show("Informe o id do personagem.", "Arena");
            return;
        }
        var zones = GetAuthenticatedZoneServices();
        if (zones.Count == 0)
        {
            ArenaTestStatus = "Nenhuma zone autenticada no AdminHub.";
            return;
        }
        var cmd = toArena ? "arena_travel_test" : "arena_travel_return";
        var fails = new List<string>();
        foreach (var z in zones)
        {
            var (ok, msg) = await AdminHub.SendConfirmedAsync(z, cmd, new JsonObject { ["player_id"] = ArenaTravelPlayerId });
            if (ok)
            {
                Audit.Log(AppConfig.Instance.AdminUsername, cmd, $"player={ArenaTravelPlayerId};zone={z}");
                ArenaTestStatus = $"{z}: {msg}";
                StatusText = ArenaTestStatus;
                return;
            }
            fails.Add($"{z}: {msg}");
        }
        ArenaTestStatus = "Nenhuma zone agendou a viagem. " + string.Join("; ", fails);
        StatusText = ArenaTestStatus;
    }
}
