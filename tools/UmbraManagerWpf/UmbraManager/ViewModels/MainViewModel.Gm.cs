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

/// <summary>Console GM: envio de comandos, saída, histórico e autocompletar.</summary>
public partial class MainViewModel
{
    public ObservableCollection<string> GmOutput { get; } = new();
    [ObservableProperty] private string _gmOutputText = "";
    public List<string> GmHistory { get; } = new();

    private void AppendGm(string line)
    {
        GmOutput.Add(line);
        while (GmOutput.Count > 2000) GmOutput.RemoveAt(0);
        // Mantém buffer + texto unificado para TextBox selecionável
        const int maxChars = 200_000;
        var next = string.IsNullOrEmpty(GmOutputText) ? line : GmOutputText + "\n" + line;
        if (next.Length > maxChars)
            next = next[(next.Length - maxChars)..];
        GmOutputText = next;
    }

    [RelayCommand]
    private void ClearGmOutput()
    {
        GmOutput.Clear();
        GmOutputText = "";
    }

    [RelayCommand]
    private void CopyGmOutput()
    {
        try
        {
            if (!string.IsNullOrEmpty(GmOutputText))
                Clipboard.SetText(GmOutputText);
        }
        catch (Exception ex)
        {
            StatusText = $"Copiar GM: {ex.Message}";
        }
    }

    [RelayCommand] private async Task SendGmAsync()
    {
        if (string.IsNullOrWhiteSpace(GmInput)) return;
        GmHistory.Add(GmInput);
        GmHistoryIndex = GmHistory.Count;
        var (cmd, args) = GmCommandLineParser.Parse(GmInput);
        if (string.IsNullOrWhiteSpace(cmd)) return;
        var meta = GmCommands.FirstOrDefault(c => string.Equals(c.Name, cmd, StringComparison.OrdinalIgnoreCase));
        if (meta?.IsDestructive == true &&
            MessageBox.Show($"Executar comando destrutivo '{cmd}' em {SelectedGmService}?", "Confirmar comando",
                MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
            return;
        AppendGm($"> [{SelectedGmService}] {GmInput}");
        Audit.Log(AppConfig.Instance.AdminUsername, "gm", $"{SelectedGmService} {GmInput}");
        // Broadcast é para todos os jogadores: com canais o mapa fica dividido em várias zones, então
        // mandar só para a zone selecionada não chegava a quem estava em outro canal.
        var zones = GetAuthenticatedZoneServices();
        if (string.Equals(cmd, "broadcast", StringComparison.OrdinalIgnoreCase) &&
            string.IsNullOrWhiteSpace(args["message"]?.ToString()))
        {
            AppendGm("  broadcast sem mensagem: use  broadcast Seu texto  ou  broadcast message=\"Seu texto\"");
            return;
        }
        if (string.Equals(cmd, "broadcast", StringComparison.OrdinalIgnoreCase) &&
            zones.Contains(SelectedGmService, StringComparer.OrdinalIgnoreCase) && zones.Count > 1)
        {
            foreach (var z in zones)
            {
                _lastUserCmd.Add((z, cmd));
                await AdminHub.SendCommandAsync(z, cmd, args);
            }
            AppendGm($"  broadcast enviado a {zones.Count} zones: {string.Join(", ", zones)}");
            GmInput = "";
            return;
        }
        // Sem canal autenticado o envio era descartado em silêncio: avisa no console.
        if (AdminHub.GetClient(SelectedGmService)?.IsAuthenticated != true)
        {
            AppendGm($"  não enviado: canal admin de {SelectedGmService} desconectado" +
                     (AdminHub.GetLastError(SelectedGmService) is { Length: > 0 } e ? $" ({e})" : ""));
            return;
        }
        _lastUserCmd.Add((SelectedGmService, cmd));
        await AdminHub.SendCommandAsync(SelectedGmService, cmd, args);
        GmInput = "";
    }

    public void GmHistoryUp()
    {
        if (GmHistory.Count == 0) return;
        GmHistoryIndex = Math.Max(0, GmHistoryIndex - 1);
        GmInput = GmHistory[GmHistoryIndex];
    }

    public void GmHistoryDown()
    {
        if (GmHistory.Count == 0) return;
        GmHistoryIndex = Math.Min(GmHistory.Count, GmHistoryIndex + 1);
        GmInput = GmHistoryIndex >= GmHistory.Count ? "" : GmHistory[GmHistoryIndex];
    }

    public void GmAutocompleteTab()
    {
        var parts = GmInput.Trim().Split(' ', StringSplitOptions.RemoveEmptyEntries);
        var prefix = parts.Length > 0 ? parts[0] : GmInput.Trim();
        var match = GmCommands
            .Where(c => c.AppliesTo(SelectedGmService))
            .Select(c => c.Name)
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .FirstOrDefault(c => c.StartsWith(prefix, StringComparison.OrdinalIgnoreCase));
        if (match != null) GmInput = match + (parts.Length > 1 ? " " + string.Join(' ', parts.Skip(1)) : " ");
    }
}
