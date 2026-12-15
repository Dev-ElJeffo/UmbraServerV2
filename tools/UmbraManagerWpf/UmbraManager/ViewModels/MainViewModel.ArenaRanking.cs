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
/// Arena, etapa C (PLANO_ARENA_BOTS_UE561.md): ranking por modo e temporada (arena_ratings), temporadas
/// (arena_seasons; "Nova temporada" encerra a ativa) e a fila agora (arena_queue + penalidades).
/// A zone relê a temporada ativa a cada 30 s: não precisa de reload.
/// </summary>
public partial class MainViewModel
{
    public ObservableCollection<ArenaRatingRow> ArenaRatings { get; } = new();
    public ObservableCollection<ArenaSeasonRow> ArenaSeasons { get; } = new();
    public ObservableCollection<ArenaQueueRow> ArenaQueueRows { get; } = new();
    /// <summary>Penalidades ativas: "Nome (#id) · 95 s".</summary>
    public ObservableCollection<string> ArenaQueuePenalties { get; } = new();

    [ObservableProperty] private int _arenaRankingMode = 1;
    [ObservableProperty] private ArenaSeasonRow? _arenaRankingSeason;
    [ObservableProperty] private string _arenaRankingSearch = "";
    [ObservableProperty] private int _arenaRankingLimit = 100;
    [ObservableProperty] private string _arenaRankingStatus = "";
    [ObservableProperty] private string _arenaNewSeasonName = "";
    [ObservableProperty] private int _arenaNewSeasonSoftReset = 50;
    [ObservableProperty] private string _arenaQueueStatus = "Clique em \"Atualizar fila\".";

    [RelayCommand]
    private async Task RefreshArenaSeasonsAsync()
    {
        var keepId = ArenaRankingSeason?.SeasonId ?? 0;
        var (ok, err, data) = await Php.ListArenaSeasonsAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            ArenaRankingStatus = "Falha ao carregar temporadas: " + err;
            StatusText = ArenaRankingStatus;
            return;
        }
        using (data)
        {
            ArenaSeasons.Clear();
            var root = data.RootElement;
            if (!TryGetBoolProp(root, "has_table"))
            {
                ArenaRankingStatus = "Tabelas da fila ausentes: rode create_arena_queue.sql.";
                StatusText = ArenaRankingStatus;
                return;
            }
            if (root.TryGetProperty("seasons", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var s in arr.EnumerateArray())
                {
                    ArenaSeasons.Add(new ArenaSeasonRow
                    {
                        SeasonId = TryGetIntProp(s, "season_id"),
                        Name = TryGetStringProp(s, "name"),
                        StartsAt = TryGetStringProp(s, "starts_at"),
                        EndsAt = TryGetStringProp(s, "ends_at"),
                        IsActive = TryGetBoolProp(s, "is_active"),
                        SoftResetPercent = TryGetIntProp(s, "soft_reset_percent"),
                        Players = TryGetIntProp(s, "players"),
                    });
                }
            }
        }
        ArenaRankingSeason = ArenaSeasons.FirstOrDefault(s => s.SeasonId == keepId)
                             ?? ArenaSeasons.FirstOrDefault(s => s.IsActive)
                             ?? ArenaSeasons.FirstOrDefault();
        await RefreshArenaRankingAsync();
    }

    [RelayCommand]
    private async Task RefreshArenaRankingAsync()
    {
        var mode = ArenaRankingMode is 1 or 3 or 5 ? ArenaRankingMode : 1;
        var limit = ArenaRankingLimit <= 0 ? 100 : Math.Min(500, ArenaRankingLimit);
        var (ok, err, data) = await Php.ListArenaRatingsAsync(mode, ArenaRankingSeason?.SeasonId ?? 0, limit,
            (ArenaRankingSearch ?? "").Trim());
        if (!ok || data == null)
        {
            data?.Dispose();
            ArenaRankingStatus = "Falha ao carregar o ranking: " + err;
            StatusText = ArenaRankingStatus;
            return;
        }
        using (data)
        {
            ArenaRatings.Clear();
            var root = data.RootElement;
            if (root.TryGetProperty("ratings", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var r in arr.EnumerateArray())
                {
                    ArenaRatings.Add(new ArenaRatingRow
                    {
                        Position = TryGetIntProp(r, "position"),
                        PlayerId = TryGetIntProp(r, "player_id"),
                        Name = TryGetStringProp(r, "name"),
                        Level = TryGetIntProp(r, "level"),
                        Rating = TryGetIntProp(r, "rating"),
                        Wins = TryGetIntProp(r, "wins"),
                        Losses = TryGetIntProp(r, "losses"),
                        Draws = TryGetIntProp(r, "draws"),
                        Games = TryGetIntProp(r, "games"),
                        WinRate = r.TryGetProperty("win_rate", out var wr) && wr.TryGetDouble(out var w) ? w : 0,
                        UpdatedAt = TryGetStringProp(r, "updated_at"),
                    });
                }
            }
            ArenaRankingStatus = $"{ArenaRatings.Count} personagem(ns) no {mode}x{mode}"
                                 + $" · temporada #{TryGetIntProp(root, "season_id")} · {DateTime.Now:HH:mm:ss}";
        }
        StatusText = ArenaRankingStatus;
    }

    [RelayCommand]
    private async Task StartArenaSeasonAsync()
    {
        var name = (ArenaNewSeasonName ?? "").Trim();
        if (name.Length == 0 || name.Length > 64)
        {
            MessageBox.Show("Informe o nome da nova temporada (até 64 caracteres).", "Nova temporada");
            return;
        }
        var pct = Math.Clamp(ArenaNewSeasonSoftReset, 0, 100);
        var active = ArenaSeasons.FirstOrDefault(s => s.IsActive);
        var msg = (active != null ? $"Encerrar \"{active.Name}\" e começar \"{name}\"?" : $"Começar \"{name}\"?")
                  + $"\n\nNa primeira partida da nova temporada, cada rating vira inicial + (anterior - inicial) × {pct}%."
                  + "\nAs zones passam a usar a nova temporada em até 30 s; partidas já formadas seguem na antiga.";
        if (MessageBox.Show(msg, "Nova temporada", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
            return;
        var (ok, err, data) = await Php.StartArenaSeasonAsync(name, pct);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao iniciar temporada");
            ArenaRankingStatus = "Falha: " + err;
            StatusText = ArenaRankingStatus;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "start_arena_season", $"name={name};soft_reset={pct}");
        ArenaNewSeasonName = "";
        ArenaRankingSeason = null;
        await RefreshArenaSeasonsAsync();
        ArenaRankingStatus = $"Temporada \"{name}\" iniciada. " + ArenaRankingStatus;
        StatusText = ArenaRankingStatus;
    }

    [RelayCommand]
    private async Task RefreshArenaQueueAsync()
    {
        var (ok, err, data) = await Php.ListArenaQueueAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            ArenaQueueStatus = "Falha ao carregar a fila: " + err;
            StatusText = ArenaQueueStatus;
            return;
        }
        using (data)
        {
            ArenaQueueRows.Clear();
            ArenaQueuePenalties.Clear();
            var root = data.RootElement;
            if (!TryGetBoolProp(root, "has_table"))
            {
                ArenaQueueStatus = "Tabela arena_queue ausente: rode create_arena_queue.sql.";
                StatusText = ArenaQueueStatus;
                return;
            }
            if (root.TryGetProperty("queue", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var q in arr.EnumerateArray())
                {
                    var members = new List<string>();
                    if (q.TryGetProperty("members", out var ms) && ms.ValueKind == JsonValueKind.Array)
                    {
                        foreach (var m in ms.EnumerateArray())
                        {
                            var n = TryGetStringProp(m, "name");
                            members.Add($"{(n.Length > 0 ? n : "#" + TryGetIntProp(m, "player_id"))}"
                                        + $" ({TryGetIntProp(m, "rating")}) @{TryGetIntProp(m, "origin_server_id")}");
                        }
                    }
                    var mode = TryGetIntProp(q, "mode");
                    var leader = TryGetStringProp(q, "leader_name");
                    var state = TryGetStringProp(q, "state");
                    var waited = TryGetIntProp(q, "waited_seconds");
                    ArenaQueueRows.Add(new ArenaQueueRow
                    {
                        QueueId = TryGetIntProp(q, "queue_id"),
                        ModeText = $"{mode}x{mode}",
                        LeaderText = leader.Length > 0 ? leader : "#" + TryGetIntProp(q, "leader_id"),
                        MemberCount = TryGetIntProp(q, "member_count"),
                        AvgRating = TryGetIntProp(q, "avg_rating"),
                        StateText = state == "matched" ? "Aceitando" : "Na fila",
                        MatchId = TryGetIntProp(q, "match_id"),
                        WaitedText = waited >= 60 ? $"{waited / 60} min {waited % 60} s" : $"{waited} s",
                        MembersText = string.Join(", ", members),
                    });
                }
            }
            if (root.TryGetProperty("penalties", out var pen) && pen.ValueKind == JsonValueKind.Array)
            {
                foreach (var p in pen.EnumerateArray())
                {
                    var n = TryGetStringProp(p, "name");
                    ArenaQueuePenalties.Add($"{(n.Length > 0 ? n : "?")} (#{TryGetIntProp(p, "player_id")})"
                                            + $" · {TryGetIntProp(p, "seconds_left")} s");
                }
            }
        }
        ArenaQueueStatus = $"{ArenaQueueRows.Count} entrada(s) na fila · {ArenaQueuePenalties.Count} penalidade(s)"
                           + $" · {DateTime.Now:HH:mm:ss}";
        StatusText = ArenaQueueStatus;
    }
}
