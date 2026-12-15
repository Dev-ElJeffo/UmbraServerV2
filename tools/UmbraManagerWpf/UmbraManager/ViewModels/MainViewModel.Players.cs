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

/// <summary>Players online (poll das zones) e ações de GM sobre eles: kick, teleport e broadcast.</summary>
public partial class MainViewModel
{
    private void RefreshPlayersFromZone(string serviceId, JsonElement data)
    {
        var list = new List<PlayerInfo>();
        if (data.TryGetProperty("players", out var arr))
        {
            foreach (var p in arr.EnumerateArray())
            {
                list.Add(new PlayerInfo
                {
                    PlayerId = p.TryGetProperty("player_id", out var id) ? id.GetUInt32() : 0,
                    Name = p.TryGetProperty("name", out var n) ? n.GetString() ?? "" : "",
                    ZoneService = serviceId,
                    X = TryGetFloatProp(p, "x"),
                    Y = TryGetFloatProp(p, "y"),
                    Z = TryGetFloatProp(p, "z"),
                    IsDead = TryGetBoolProp(p, "is_dead"),
                    TsMs = p.TryGetProperty("ts_ms", out var t) ? t.GetUInt32() : 0
                });
            }
        }
        _playersByZone[serviceId] = list;
        ReconcilePlayers(_playersByZone.Values.SelectMany(x => x));
    }

    /// <summary>
    /// Comando admin com confirmação: espera a resposta do serviço, mostra ok/falha e audita o
    /// resultado real (antes o comando sumia sem aviso com o canal caído e o Audit registrava mesmo assim).
    /// </summary>
    private async Task<bool> RunConfirmedAdminCommandAsync(
        string serviceId, string cmd, JsonObject? args, string auditDetail, bool showErrorDialog = true, int timeoutMs = 5000)
    {
        var (ok, msg) = await AdminHub.SendConfirmedAsync(serviceId, cmd, args, timeoutMs);
        var who = AppConfig.Instance.AdminUsername;
        if (ok)
        {
            Audit.Log(who, cmd, auditDetail);
            StatusText = $"{cmd} aplicado em {serviceId}." + (string.IsNullOrWhiteSpace(msg) ? "" : $" {msg}");
            return true;
        }
        Audit.Log(who, cmd + "_falhou", $"{serviceId}: {msg} | {auditDetail}");
        StatusText = $"Falha: {cmd} em {serviceId}: {msg}";
        if (showErrorDialog)
            MessageBox.Show($"O comando {cmd} não foi aplicado em {serviceId}.\n\n{msg}", "Comando admin",
                MessageBoxButton.OK, MessageBoxImage.Warning);
        return false;
    }

    /// <summary>Kick/Teleport/Broadcast só habilitam com um player selecionado (o botão reavalia ao mudar o parâmetro).</summary>
    private static bool HasPlayer(PlayerInfo? player) => player != null;

    [RelayCommand(CanExecute = nameof(HasPlayer))] private async Task KickPlayerAsync(PlayerInfo? player)
    {
        if (player == null) return;
        if (MessageBox.Show($"Kick player {player.PlayerId} ({player.Name})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var args = new JsonObject { ["player_id"] = player.PlayerId };
        await RunConfirmedAdminCommandAsync(player.ZoneService, "kick_player", args, $"{player.PlayerId}");
    }

    [RelayCommand(CanExecute = nameof(HasPlayer))] private async Task TeleportPlayerAsync(PlayerInfo? player)
    {
        if (player == null) return;
        var inv = System.Globalization.CultureInfo.InvariantCulture;
        var x = InputPrompt.Show("Coordenada X:", "Teleport", player.X.ToString("F1", inv));
        var y = InputPrompt.Show("Coordenada Y:", "Teleport", player.Y.ToString("F1", inv));
        var z = InputPrompt.Show("Coordenada Z:", "Teleport", player.Z.ToString("F1", inv));
        if (x == null || y == null || z == null) return;
        // Aceita "123.4" e "123,4" (antes, em pt-BR, "123.4" virava 1234).
        if (!DecimalInput.TryParse(x, out var dx) || !DecimalInput.TryParse(y, out var dy) || !DecimalInput.TryParse(z, out var dz))
        {
            MessageBox.Show("Coordenada inválida. Use números como 1234.5 ou 1234,5.", "Teleport", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }
        float fx = (float)dx, fy = (float)dy, fz = (float)dz;
        var pos = string.Format(inv, "{0:0.##}, {1:0.##}, {2:0.##}", fx, fy, fz);
        if (MessageBox.Show($"Teleportar {player.Name} para ({pos})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var args = new JsonObject
        {
            ["player_id"] = player.PlayerId,
            ["x"] = fx,
            ["y"] = fy,
            ["z"] = fz
        };
        await RunConfirmedAdminCommandAsync(player.ZoneService, "teleport", args, $"{player.PlayerId} {pos}");
    }

    [RelayCommand(CanExecute = nameof(HasPlayer))] private async Task BroadcastToZoneAsync(PlayerInfo? player)
    {
        if (player == null) return;
        var msg = InputPrompt.Show("Mensagem broadcast:", "Broadcast", "");
        if (string.IsNullOrWhiteSpace(msg)) return;
        if (MessageBox.Show($"Enviar broadcast na zone {player.ZoneService}?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var args = new JsonObject { ["message"] = msg };
        await RunConfirmedAdminCommandAsync(player.ZoneService, "broadcast", args, msg);
    }
}
