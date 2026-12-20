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

/// <summary>Refino: chance, custo, bônus e VFX por slot de cada nível.</summary>
public partial class MainViewModel
{
    public ObservableCollection<RefinementConfigRow> RefinementConfigs { get; } = new();
    [ObservableProperty] private RefinementConfigRow? _selectedRefinementConfig;
    [ObservableProperty] private string _refinementFormTitle = "Editar nível de refinação";
    [ObservableProperty] private int _refineFormLevel;
    [ObservableProperty] private double _refineFormSuccessPercentage;
    [ObservableProperty] private int _refineFormRequiredItemId;
    [ObservableProperty] private string _refineFormRequiredItemName = "";
    [ObservableProperty] private int _refineFormRequiredItemQuantity = 1;
    [ObservableProperty] private double _refineFormBonusPercentage;
    [ObservableProperty] private double _refineFormStatBonusMultiplier = 1.0;
    [ObservableProperty] private double _refineFormHpBonusPct;
    [ObservableProperty] private double _refineFormMpBonusPct;
    [ObservableProperty] private string _refineFormVfxMainHand = "";
    [ObservableProperty] private string _refineFormVfxOffHand = "";
    [ObservableProperty] private string _refineFormVfxHead = "";
    [ObservableProperty] private string _refineFormVfxChest = "";
    [ObservableProperty] private string _refineFormVfxHands = "";
    [ObservableProperty] private string _refineFormVfxLegs = "";
    [ObservableProperty] private string _refineFormVfxFeet = "";

    [RelayCommand]
    private async Task RefreshRefinementConfigsAsync()
    {
        var (ok, err, data) = await Php.GetRefinementConfigAsync();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao carregar refinação");
            return;
        }

        var keepLevel = RefineFormLevel;
        RefinementConfigs.Clear();
        if (data!.RootElement.TryGetProperty("config", out var rows))
        {
            foreach (var row in rows.EnumerateArray())
            {
                RefinementConfigs.Add(new RefinementConfigRow
                {
                    RefinementLevel = TryGetIntProp(row, "refinement_level"),
                    SuccessRate = TryGetDoubleProp(row, "success_rate"),
                    SuccessPercentage = TryGetDoubleProp(row, "success_percentage"),
                    RequiredItemId = TryGetIntProp(row, "required_item_id"),
                    RequiredItemName = TryGetStringProp(row, "required_item_name"),
                    RequiredItemIcon = TryGetStringProp(row, "required_item_icon"),
                    RequiredItemQuantity = TryGetIntProp(row, "required_item_quantity"),
                    StatBonusMultiplier = TryGetDoubleProp(row, "stat_bonus_multiplier"),
                    BonusPercentage = TryGetDoubleProp(row, "bonus_percentage"),
                    HpBonusPct = TryGetDoubleProp(row, "hp_bonus_pct"),
                    MpBonusPct = TryGetDoubleProp(row, "mp_bonus_pct"),
                    SlotVfxJson = ExtractSlotVfxJsonRaw(row),
                });
            }
        }
        data.Dispose();

        if (keepLevel > 0)
        {
            var match = RefinementConfigs.FirstOrDefault(r => r.RefinementLevel == keepLevel);
            if (match != null)
            {
                SelectedRefinementConfig = match;
                LoadRefinementFormFromRow(match);
            }
        }
    }

    [RelayCommand]
    private void EditRefinementConfig(RefinementConfigRow? row)
    {
        if (row == null) return;
        SelectedRefinementConfig = row;
        LoadRefinementFormFromRow(row);
    }

    [RelayCommand]
    private void ClearRefinementForm()
    {
        if (SelectedRefinementConfig != null)
            LoadRefinementFormFromRow(SelectedRefinementConfig);
        else
            ResetRefinementForm();
    }

    private void LoadRefinementFormFromRow(RefinementConfigRow row)
    {
        RefineFormLevel = row.RefinementLevel;
        RefineFormSuccessPercentage = row.SuccessPercentage > 0
            ? row.SuccessPercentage
            : row.SuccessRate * 100.0;
        RefineFormRequiredItemId = row.RequiredItemId;
        RefineFormRequiredItemName = row.RequiredItemName;
        RefineFormRequiredItemQuantity = row.RequiredItemQuantity;
        RefineFormBonusPercentage = row.BonusPercentage != 0
            ? row.BonusPercentage
            : (row.StatBonusMultiplier - 1.0) * 100.0;
        RefineFormStatBonusMultiplier = row.StatBonusMultiplier;
        RefineFormHpBonusPct = row.HpBonusPct;
        RefineFormMpBonusPct = row.MpBonusPct;
        ApplySlotVfxJsonToForm(row.SlotVfxJson);
        RefinementFormTitle = $"Editar refinação — nível {row.RefinementLevel}";
    }

    private void ResetRefinementForm()
    {
        RefineFormLevel = 0;
        RefineFormSuccessPercentage = 0;
        RefineFormRequiredItemId = 0;
        RefineFormRequiredItemName = "";
        RefineFormRequiredItemQuantity = 1;
        RefineFormBonusPercentage = 0;
        RefineFormStatBonusMultiplier = 1.0;
        RefineFormHpBonusPct = 0;
        RefineFormMpBonusPct = 0;
        ClearSlotVfxFormFields();
        RefinementFormTitle = "Editar nível de refinação";
    }

    [RelayCommand]
    private async Task SaveSelectedRefinementConfigAsync()
    {
        if (RefineFormLevel <= 0)
        {
            MessageBox.Show("Selecione um nível na lista e clique em Editar.", "Refino");
            return;
        }

        var rate = RefineFormSuccessPercentage / 100.0;
        if (rate < 0 || rate > 1)
        {
            MessageBox.Show("Sucesso % deve estar entre 0 e 100.", "Refino");
            return;
        }
        if (RefineFormHpBonusPct is < 0 or > 100 || RefineFormMpBonusPct is < 0 or > 100)
        {
            MessageBox.Show("HP % e MP % devem estar entre 0 e 100.", "Refino");
            return;
        }
        if (RefineFormRequiredItemId <= 0 || RefineFormRequiredItemQuantity < 0)
        {
            MessageBox.Show("Informe Item ID válido e quantidade >= 0.", "Refino");
            return;
        }

        var mult = RefineFormStatBonusMultiplier;
        if (Math.Abs(RefineFormBonusPercentage - (mult - 1) * 100) > 0.01)
            mult = 1.0 + RefineFormBonusPercentage / 100.0;

        var payload = new Dictionary<string, object?>
        {
            ["refinement_level"] = RefineFormLevel,
            ["success_rate"] = rate,
            ["required_item_id"] = RefineFormRequiredItemId,
            ["required_item_quantity"] = RefineFormRequiredItemQuantity,
            ["stat_bonus_multiplier"] = mult,
            ["hp_bonus_pct"] = RefineFormHpBonusPct,
            ["mp_bonus_pct"] = RefineFormMpBonusPct,
            ["slot_vfx_json"] = BuildSlotVfxJsonObject(),
        };

        var (ok, err, _) = await Php.UpsertRefinementConfigAsync(payload);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar refinação");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "upsert_refinement_config", $"lvl={RefineFormLevel}");
        // reload_item_sets recalcula os atributos de quem está online (HP/MP do refino).
        var reload = await ReloadZonesAfterEditAsync("reload_item_sets");
        await RefreshRefinementConfigsAsync();
        StatusText = $"Refinação nível {RefineFormLevel} salva. {reload}";
    }

    private static string ExtractSlotVfxJsonRaw(JsonElement row)
    {
        if (!row.TryGetProperty("slot_vfx_json", out var el))
            return "";
        if (el.ValueKind == JsonValueKind.String)
            return el.GetString() ?? "";
        if (el.ValueKind == JsonValueKind.Object || el.ValueKind == JsonValueKind.Array)
            return el.GetRawText();
        return "";
    }

    private void ApplySlotVfxJsonToForm(string? json)
    {
        ClearSlotVfxFormFields();
        if (string.IsNullOrWhiteSpace(json)) return;
        try
        {
            using var doc = JsonDocument.Parse(json);
            if (doc.RootElement.ValueKind != JsonValueKind.Object) return;
            var root = doc.RootElement;
            RefineFormVfxMainHand = TryGetStringProp(root, "main_hand");
            RefineFormVfxOffHand = TryGetStringProp(root, "off_hand");
            RefineFormVfxHead = TryGetStringProp(root, "head");
            RefineFormVfxChest = TryGetStringProp(root, "chest");
            RefineFormVfxHands = TryGetStringProp(root, "hands");
            RefineFormVfxLegs = TryGetStringProp(root, "legs");
            RefineFormVfxFeet = TryGetStringProp(root, "feet");
        }
        catch
        {
            // ignore invalid JSON from DB
        }
    }

    private void ClearSlotVfxFormFields()
    {
        RefineFormVfxMainHand = "";
        RefineFormVfxOffHand = "";
        RefineFormVfxHead = "";
        RefineFormVfxChest = "";
        RefineFormVfxHands = "";
        RefineFormVfxLegs = "";
        RefineFormVfxFeet = "";
    }

    private Dictionary<string, string> BuildSlotVfxJsonObject()
    {
        var map = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        void Put(string key, string value)
        {
            var v = (value ?? "").Trim();
            if (!string.IsNullOrEmpty(v))
                map[key] = v;
        }
        Put("main_hand", RefineFormVfxMainHand);
        Put("off_hand", RefineFormVfxOffHand);
        Put("head", RefineFormVfxHead);
        Put("chest", RefineFormVfxChest);
        Put("hands", RefineFormVfxHands);
        Put("legs", RefineFormVfxLegs);
        Put("feet", RefineFormVfxFeet);
        return map;
    }
}
