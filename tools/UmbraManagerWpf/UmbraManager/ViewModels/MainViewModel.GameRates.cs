using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;
using UmbraManager.Views;

namespace UmbraManager.ViewModels;

/// <summary>Taxas do jogo (EXP/drop): salvar e reload_game_rates confirmado por zone.</summary>
public partial class MainViewModel
{
    [ObservableProperty] private double _gameExpMultiplier = 1.0;
    [ObservableProperty] private double _gameDropMultiplier = 1.0;
    [ObservableProperty] private string _gameRatesStatus = "";

    [RelayCommand]
    private async Task RefreshGameRatesAsync()
    {
        var (ok, err, data) = await Php.GetGameRatesAsync();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao carregar rates");
            return;
        }

        var root = data!.RootElement;
        GameExpMultiplier = TryGetDoubleProp(root, "exp_multiplier");
        GameDropMultiplier = TryGetDoubleProp(root, "drop_multiplier");
        if (GameExpMultiplier <= 0) GameExpMultiplier = 1.0;
        if (GameDropMultiplier <= 0) GameDropMultiplier = 1.0;
        data.Dispose();
        GameRatesStatus = $"Carregado {DateTime.Now:HH:mm:ss}";
        StatusText = $"Rates globais: EXP x{GameExpMultiplier:0.##} | Drop x{GameDropMultiplier:0.##}";
    }

    [RelayCommand]
    private async Task SaveGameRatesAsync()
    {
        if (GameExpMultiplier < 0 || GameDropMultiplier < 0 || GameExpMultiplier > 100 || GameDropMultiplier > 100)
        {
            MessageBox.Show("Multiplicadores devem estar entre 0 e 100.", "Rates globais");
            return;
        }

        var (ok, err, _) = await Php.SetGameRatesAsync(GameExpMultiplier, GameDropMultiplier);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar rates");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "set_game_rates",
            $"exp={GameExpMultiplier};drop={GameDropMultiplier}");

        // Antes: enviava a todas as zones cadastradas sem esperar resposta e dizia "reload enviado"
        // mesmo com o canal caído. Agora conta só o que a zone confirmou.
        var zoneIds = Definitions.Where(d => d.IsZone).Select(d => d.Id).ToList();
        var okZones = 0;
        var fail = new List<string>();
        foreach (var id in zoneIds)
        {
            var (zok, zmsg) = await AdminHub.SendConfirmedAsync(id, "reload_game_rates");
            if (zok) okZones++; else fail.Add($"{id} ({zmsg})");
        }

        GameRatesStatus = $"Salvo {DateTime.Now:HH:mm:ss}: reload aplicado em {okZones}/{zoneIds.Count} zone(s)." +
                          (fail.Count > 0 ? $" Sem confirmação: {string.Join(", ", fail)}. Essas zones usam o valor novo só após reload ou restart." : "");
        StatusText = GameRatesStatus;
    }
}
