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
/// Tela Conjuntos: bônus por peças equipadas e efeitos ativados (item_sets / item_set_bonuses).
/// Salvar manda reload_item_sets às zones, que recalculam quem está online.
/// </summary>
public partial class MainViewModel
{
    private List<ItemSetRow> _allItemSets = new();

    /// <summary>Conjuntos visíveis (filtro por nome, classe ou tipo).</summary>
    public ObservableCollection<ItemSetRow> ItemSets { get; } = new();

    [ObservableProperty] private string _itemSetFilter = "";
    [ObservableProperty] private ItemSetRow? _selectedItemSet;
    [ObservableProperty] private ItemSetBonusRow? _selectedItemSetBonus;
    [ObservableProperty] private string _itemSetStatus = "";

    public IReadOnlyList<ItemSetOption> ItemSetTriggers { get; } =
    [
        new("NONE", "Nenhum (só atributos)"),
        new("ON_HIT", "Ao acertar um golpe"),
        new("ON_CRIT", "Ao causar crítico"),
        new("ON_HIT_TAKEN", "Ao ser atingido"),
        new("ON_LOW_HEALTH", "Com a vida baixa"),
        new("ON_CC_TAKEN", "Ao sofrer controle"),
    ];

    public IReadOnlyList<ItemSetOption> ItemSetEffects { get; } =
    [
        new("NONE", "Nenhum"),
        new("DAMAGE", "Dano"),
        new("DOT", "Dano por tempo"),
        new("STUN", "Atordoar"),
        new("SILENCE", "Silenciar"),
        new("ROOT", "Enraizar"),
        new("SLOW", "Lentidão"),
        new("KNOCKBACK", "Empurrar"),
        new("HEAL", "Curar"),
        new("RESTORE", "Restaurar vida e mana"),
        new("SHIELD", "Escudo"),
        new("BUFF_STAT", "Aumentar atributo"),
        new("DEBUFF_STAT", "Reduzir atributo"),
        new("CLEANSE", "Remover controle"),
    ];

    public IReadOnlyList<ItemSetOption> ItemSetTargets { get; } =
    [
        new("SELF", "O próprio jogador"),
        new("TARGET", "O alvo do golpe / o atacante"),
        new("AREA", "Inimigos na área"),
        new("PARTY", "Grupo por perto"),
    ];

    public IReadOnlyList<ItemSetOption> ItemSetOnlyVs { get; } =
    [
        new("ANY", "Jogadores e monstros"),
        new("PLAYER", "Só jogadores"),
        new("NPC", "Só monstros"),
    ];

    public IReadOnlyList<ItemSetOption> ItemSetElements { get; } =
    [
        new(1, "Físico"), new(2, "Sombra"), new(3, "Fogo"), new(4, "Sagrado"),
        new(5, "Veneno"), new(6, "Gelo"), new(7, "Raio"), new(8, "Arcano"),
    ];

    partial void OnItemSetFilterChanged(string value) => ApplyItemSetFilter();

    partial void OnSelectedItemSetChanged(ItemSetRow? value) =>
        SelectedItemSetBonus = value?.Bonuses.FirstOrDefault();

    private void ApplyItemSetFilter()
    {
        var keep = SelectedItemSet?.SetId;
        var words = ItemSetFilter.Split(' ', StringSplitOptions.RemoveEmptyEntries);
        ItemSets.Clear();
        foreach (var s in _allItemSets.Where(s => words.All(w =>
                     $"{s.SetName} {s.SetKey} {s.KindLabel}".Contains(w, StringComparison.CurrentCultureIgnoreCase))))
        {
            ItemSets.Add(s);
        }
        SelectedItemSet = ItemSets.FirstOrDefault(s => s.SetId == keep) ?? ItemSets.FirstOrDefault();
    }

    [RelayCommand]
    private async Task RefreshItemSetsAsync()
    {
        var (ok, err, data) = await Php.ListItemSetsAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            ItemSetStatus = "Falha ao carregar: " + err;
            StatusText = ItemSetStatus;
            return;
        }
        var bonusId = SelectedItemSetBonus?.BonusId;
        using (data)
        {
            var list = new List<ItemSetRow>();
            if (data.RootElement.TryGetProperty("sets", out var sets) && sets.ValueKind == JsonValueKind.Array)
            {
                foreach (var s in sets.EnumerateArray()) list.Add(ParseItemSet(s));
            }
            _allItemSets = list;
        }
        ApplyItemSetFilter();
        SelectedItemSetBonus = SelectedItemSet?.Bonuses.FirstOrDefault(b => b.BonusId == bonusId)
                               ?? SelectedItemSet?.Bonuses.FirstOrDefault();
        ItemSetStatus = $"{_allItemSets.Count} conjuntos carregados às {DateTime.Now:HH:mm:ss}";
    }

    private static ItemSetRow ParseItemSet(JsonElement s)
    {
        var row = new ItemSetRow
        {
            SetId = TryGetIntProp(s, "set_id"),
            SetKey = TryGetStringProp(s, "set_key"),
            SetName = TryGetStringProp(s, "set_name"),
            ClassId = TryGetIntProp(s, "class_id"),
            SetKind = TryGetStringProp(s, "set_kind"),
            PieceCount = TryGetIntProp(s, "piece_count"),
            PiecesText = TryGetStringProp(s, "pieces_text"),
        };
        if (s.TryGetProperty("bonuses", out var bonuses) && bonuses.ValueKind == JsonValueKind.Array)
        {
            foreach (var b in bonuses.EnumerateArray())
            {
                row.Bonuses.Add(new ItemSetBonusRow
                {
                    BonusId = TryGetIntProp(b, "bonus_id"),
                    PiecesRequired = TryGetIntProp(b, "pieces_required"),
                    StatsJson = TryGetStringProp(b, "stats_json"),
                    StatsPercentJson = TryGetStringProp(b, "stats_percent_json"),
                    Description = TryGetStringProp(b, "description"),
                    TriggerType = TryGetStringProp(b, "trigger_type"),
                    ChancePercent = TryGetIntProp(b, "chance_percent"),
                    CooldownMs = TryGetIntProp(b, "cooldown_ms"),
                    HealthThresholdPercent = TryGetIntProp(b, "health_threshold_percent"),
                    EffectType = TryGetStringProp(b, "effect_type"),
                    EffectTarget = TryGetStringProp(b, "effect_target"),
                    OnlyVs = TryGetStringProp(b, "only_vs"),
                    EffectStat = TryGetStringProp(b, "effect_stat"),
                    ValueFlat = TryGetIntProp(b, "value_flat"),
                    ValuePercent = TryGetIntProp(b, "value_percent"),
                    Radius = TryGetIntProp(b, "radius"),
                    DurationMs = TryGetIntProp(b, "duration_ms"),
                    TickIntervalMs = TryGetIntProp(b, "tick_interval_ms"),
                    ElementId = TryGetIntProp(b, "element_id"),
                    VfxPath = TryGetStringProp(b, "vfx_path"),
                    VfxScalePercent = TryGetIntProp(b, "vfx_scale_percent"),
                    IsActive = TryGetBoolProp(b, "is_active"),
                });
            }
        }
        return row;
    }

    [RelayCommand]
    private async Task SaveItemSetBonusAsync()
    {
        if (SelectedItemSetBonus is not { } b)
        {
            MessageBox.Show("Escolha um conjunto e um bônus.", "Conjuntos");
            return;
        }
        var fields = new Dictionary<string, object?>
        {
            ["pieces_required"] = b.PiecesRequired,
            ["stats_json"] = b.StatsJson.Trim(),
            ["stats_percent_json"] = b.StatsPercentJson.Trim(),
            ["description"] = b.Description.Trim(),
            ["trigger_type"] = b.TriggerType,
            ["chance_percent"] = b.ChancePercent,
            ["cooldown_ms"] = b.CooldownMs,
            ["health_threshold_percent"] = b.HealthThresholdPercent,
            ["effect_type"] = b.EffectType,
            ["effect_target"] = b.EffectTarget,
            ["only_vs"] = b.OnlyVs,
            ["effect_stat"] = (b.EffectStat ?? "").Trim(),
            ["value_flat"] = b.ValueFlat,
            ["value_percent"] = b.ValuePercent,
            ["radius"] = b.Radius,
            ["duration_ms"] = b.DurationMs,
            ["tick_interval_ms"] = b.TickIntervalMs,
            ["element_id"] = b.ElementId,
            ["vfx_path"] = b.VfxPath.Trim(),
            ["vfx_scale_percent"] = b.VfxScalePercent,
            ["is_active"] = b.IsActive ? 1 : 0,
        };
        var (ok, err, data) = await Php.UpdateItemSetBonusAsync(b.BonusId, fields);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar o bônus do conjunto");
            StatusText = "Falha ao salvar bônus: " + err;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "update_item_set_bonus",
            $"bonus={b.BonusId};set={SelectedItemSet?.SetKey}");
        var reload = await ReloadZonesAfterEditAsync("reload_item_sets");
        await RefreshItemSetsAsync();
        ItemSetStatus = $"Bônus salvo {DateTime.Now:HH:mm:ss}. {reload}";
        StatusText = ItemSetStatus;
    }
}
