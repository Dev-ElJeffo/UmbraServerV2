using System.Collections.ObjectModel;
using System.Text.Json;
using System.Threading.Tasks;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;

namespace UmbraManager.ViewModels;

/// <summary>
/// Arena, etapa E (GUIA_ARENA_APOSTA_UE561.md): auditoria de apostas e ingressos (list_arena_wagers.php).
/// Só leitura: o acerto é feito pelo servidor de arena (arena_matches.settled).
/// </summary>
public partial class MainViewModel
{
    public ObservableCollection<ArenaWagerRow> ArenaWagerRows { get; } = new();

    [ObservableProperty] private int _arenaWagerMatchId;
    [ObservableProperty] private int _arenaWagerPlayerId;
    /// <summary>0 = tudo · 1 = só apostas · 2 = só ingressos.</summary>
    [ObservableProperty] private int _arenaWagerKindIndex;
    [ObservableProperty] private int _arenaWagerLimit = 200;
    [ObservableProperty] private string _arenaWagerStatus = "Clique em \"Atualizar\".";

    private static string WagerStateText(string s) => s switch
    {
        "escrowed" => "retido",
        "paid" => "pago",
        "lost" => "perdido",
        "refunded" => "devolvido",
        _ => s,
    };

    [RelayCommand]
    private async Task RefreshArenaWagersAsync()
    {
        var kind = ArenaWagerKindIndex switch { 1 => "wager", 2 => "ticket", _ => "" };
        var limit = ArenaWagerLimit <= 0 ? 200 : System.Math.Min(ArenaWagerLimit, 500);
        var (ok, err, data) = await Php.ListArenaWagersAsync(limit, System.Math.Max(0, ArenaWagerMatchId),
            System.Math.Max(0, ArenaWagerPlayerId), kind);
        if (!ok || data == null)
        {
            data?.Dispose();
            ArenaWagerStatus = "Falha ao carregar apostas: " + err;
            StatusText = ArenaWagerStatus;
            return;
        }
        using (data)
        {
            ArenaWagerRows.Clear();
            var root = data.RootElement;
            var hasW = TryGetBoolProp(root, "has_wagers");
            var hasT = TryGetBoolProp(root, "has_tickets");
            if (!hasW && !hasT)
            {
                ArenaWagerStatus = "Tabelas ausentes: rode add_arena_wagers.sql e add_arena_spectators.sql.";
                StatusText = ArenaWagerStatus;
                return;
            }
            long totalIn = 0, totalOut = 0;
            if (root.TryGetProperty("rows", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var r in arr.EnumerateArray())
                {
                    var k = TryGetStringProp(r, "kind");
                    var name = TryGetStringProp(r, "name");
                    var pid = TryGetIntProp(r, "player_id");
                    var team = TryGetIntProp(r, "team");
                    var mode = TryGetIntProp(r, "mode");
                    var amount = LongOr(r, "amount", 0);
                    var payout = LongOr(r, "payout", 0);
                    totalIn += amount;
                    totalOut += payout;
                    ArenaWagerRows.Add(new ArenaWagerRow
                    {
                        KindText = k == "ticket" ? "Ingresso" : "Aposta",
                        MatchId = TryGetIntProp(r, "match_id"),
                        PlayerId = pid,
                        PlayerText = name.Length > 0 ? $"{name} (#{pid})" : $"#{pid}",
                        TeamText = k == "ticket" ? "" : (team == 2 ? "B" : "A"),
                        Amount = amount,
                        Payout = payout,
                        StateText = WagerStateText(TryGetStringProp(r, "state")),
                        MatchStatusText = TryGetStringProp(r, "match_status"),
                        ModeText = mode > 0 ? $"{mode}x{mode}" : "",
                        CreatedText = TryGetStringProp(r, "created_at"),
                        SettledText = TryGetStringProp(r, "settled_at"),
                    });
                }
            }
            ArenaWagerStatus = $"{ArenaWagerRows.Count} linha(s) · entrou {totalIn:N0} · voltou {totalOut:N0} ouro"
                + (hasW ? "" : " · sem arena_wagers") + (hasT ? "" : " · sem arena_tickets");
            StatusText = ArenaWagerStatus;
        }
    }
}
