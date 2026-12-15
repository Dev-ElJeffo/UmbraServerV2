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

/// <summary>EXP zones (exp_zones): lista, edição e reload_exp_zones após salvar.</summary>
public partial class MainViewModel
{
    public ObservableCollection<ExpZoneRow> ExpZones { get; } = new();
    [ObservableProperty] private int _expZoneZoneId;
    [ObservableProperty] private string _expZoneName = "";
    [ObservableProperty] private float _expZoneCenterX;
    [ObservableProperty] private float _expZoneCenterY;
    [ObservableProperty] private float _expZoneCenterZ;
    [ObservableProperty] private float _expZoneRadius = 1000f;
    [ObservableProperty] private int _expZoneExpPerTick = 50;
    [ObservableProperty] private double _expZoneTickIntervalSec = 5.0;
    [ObservableProperty] private int _expZoneMinPlayerLevel;
    [ObservableProperty] private int _expZoneMaxPlayerLevel;
    [ObservableProperty] private bool _expZoneEnabled = true;

    [RelayCommand]
    private async Task RefreshExpZonesAsync()
    {
        var (ok, err, data) = await Php.ListExpZonesAsync();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao carregar EXP zones");
            return;
        }

        ExpZones.Clear();
        if (data!.RootElement.TryGetProperty("zones", out var zones))
        {
            foreach (var row in zones.EnumerateArray())
            {
                ExpZones.Add(new ExpZoneRow
                {
                    ExpZoneId = TryGetIntProp(row, "exp_zone_id"),
                    ZoneId = TryGetIntProp(row, "zone_id"),
                    Name = TryGetStringProp(row, "name"),
                    CenterX = TryGetFloatProp(row, "center_x"),
                    CenterY = TryGetFloatProp(row, "center_y"),
                    CenterZ = TryGetFloatProp(row, "center_z"),
                    Radius = TryGetFloatProp(row, "radius"),
                    ExpPerTick = TryGetIntProp(row, "exp_per_tick"),
                    TickIntervalSec = TryGetDoubleProp(row, "tick_interval_sec"),
                    MinPlayerLevel = TryGetIntProp(row, "min_player_level"),
                    MaxPlayerLevel = TryGetIntProp(row, "max_player_level"),
                    Enabled = TryGetBoolProp(row, "enabled"),
                });
            }
        }
        data.Dispose();
        StatusText = $"{ExpZones.Count} EXP zone(s) carregadas.";
    }

    [RelayCommand]
    private void EditExpZone(ExpZoneRow? row)
    {
        if (row == null)
            return;

        EditingExpZoneId = row.ExpZoneId;
        ExpZoneZoneId = row.ZoneId;
        ExpZoneName = row.Name;
        ExpZoneCenterX = row.CenterX;
        ExpZoneCenterY = row.CenterY;
        ExpZoneCenterZ = row.CenterZ;
        ExpZoneRadius = row.Radius;
        ExpZoneExpPerTick = row.ExpPerTick;
        ExpZoneTickIntervalSec = row.TickIntervalSec;
        ExpZoneMinPlayerLevel = row.MinPlayerLevel;
        ExpZoneMaxPlayerLevel = row.MaxPlayerLevel;
        ExpZoneEnabled = row.Enabled;
    }

    [RelayCommand]
    private void NewExpZone()
    {
        EditingExpZoneId = 0;
        ExpZoneZoneId = 0;
        ExpZoneName = "";
        ExpZoneCenterX = 0;
        ExpZoneCenterY = 0;
        ExpZoneCenterZ = 0;
        ExpZoneRadius = 1000f;
        ExpZoneExpPerTick = 50;
        ExpZoneTickIntervalSec = 5.0;
        ExpZoneMinPlayerLevel = 0;
        ExpZoneMaxPlayerLevel = 0;
        ExpZoneEnabled = true;
    }

    [RelayCommand]
    private async Task SaveExpZoneAsync()
    {
        if (string.IsNullOrWhiteSpace(ExpZoneName))
        {
            MessageBox.Show("Informe um nome para a EXP zone.", "EXP Zones");
            return;
        }

        var payload = new Dictionary<string, object?>
        {
            ["exp_zone_id"] = EditingExpZoneId > 0 ? EditingExpZoneId : null,
            ["zone_id"] = ExpZoneZoneId,
            ["name"] = ExpZoneName,
            ["center_x"] = ExpZoneCenterX,
            ["center_y"] = ExpZoneCenterY,
            ["center_z"] = ExpZoneCenterZ,
            ["radius"] = ExpZoneRadius,
            ["exp_per_tick"] = ExpZoneExpPerTick,
            ["tick_interval_sec"] = ExpZoneTickIntervalSec,
            ["min_player_level"] = ExpZoneMinPlayerLevel,
            ["max_player_level"] = ExpZoneMaxPlayerLevel,
            ["enabled"] = ExpZoneEnabled,
        };

        var (ok, err, _) = await Php.UpsertExpZoneAsync(payload);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar EXP zone");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "upsert_exp_zone", $"{ExpZoneZoneId}:{ExpZoneName}");
        var savedName = ExpZoneName;
        // ExpZoneManager guarda as zonas em memória; reload_exp_zones relê no próximo tick (zone antiga
        // sem o comando responde "unknown command": aí vale só após restart).
        var note = await ReloadZonesAfterEditAsync("reload_exp_zones");
        await RefreshExpZonesAsync();
        StatusText = $"EXP zone '{savedName}' salva. {note}";
    }
}
