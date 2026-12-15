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

/// <summary>Editor de itens: lista, criar/atualizar, editar, novo e excluir.</summary>
public partial class MainViewModel
{
    [ObservableProperty] private string _itemsJson = "";
    [ObservableProperty] private string _newItemDescription = "";
    [ObservableProperty] private string _newItemCategory = "misc";
    [ObservableProperty] private string _newItemIconPath = "";
    [ObservableProperty] private int _newItemMaxStack = 1;
    [ObservableProperty] private int _newItemValue = 0;
    [ObservableProperty] private double _newItemWeight = 0.0;
    [ObservableProperty] private bool _newItemTradeable = true;
    [ObservableProperty] private bool _newItemCanBeRefined = false;

    [RelayCommand] private async Task RefreshItemsAsync()
    {
        // Sempre a lista completa: Items alimenta os seletores de item; a grade filtra em memória.
        var (ok, err, data) = await Php.ListItemsAsync("", "", "");
        if (!ok) { ItemsJson = err; return; }
        ItemsJson = data!.RootElement.GetRawText();
        Items.Clear();
        if (data.RootElement.TryGetProperty("items", out var arr))
        {
            foreach (var it in arr.EnumerateArray())
            {
                var statsRaw = "";
                if (it.TryGetProperty("stats", out var s) && s.ValueKind == JsonValueKind.Object)
                    statsRaw = s.GetRawText();

                int id = TryGetIntProp(it, "item_id");
                if (id == 0) id = TryGetIntProp(it, "id");

                TryParseAllowedClassIds(it, out var allowedIds, out var allowAll);

                Items.Add(new ItemRow
                {
                    Id = id,
                    Name = TryGetStringProp(it, "item_name"),
                    Type = TryGetStringProp(it, "item_type"),
                    Subtype = TryGetStringProp(it, "item_subtype"),
                    Rarity = TryGetStringProp(it, "rarity"),
                    EquipmentSlot = TryGetStringProp(it, "equipment_slot"),
                    Category = TryGetStringProp(it, "item_category"),
                    RequiredLevel = TryGetIntProp(it, "required_level"),
                    MaxStackSize = TryGetIntProp(it, "max_stack_size"),
                    Value = TryGetIntProp(it, "value"),
                    Weight = it.TryGetProperty("weight", out var w) && w.ValueKind == JsonValueKind.Number ? w.GetDouble() : 0,
                    Tradeable = TryGetBoolProp(it, "tradeable"),
                    CanBeRefined = TryGetBoolProp(it, "can_be_refined"),
                    UseCooldownMs = TryGetIntProp(it, "use_cooldown_ms"),
                    IconPath = TryGetStringProp(it, "icon_path"),
                    SkeletalMeshPath = TryGetStringProp(it, "skeletal_mesh_path"),
                    VisualMeshesJson = TryGetStringProp(it, "visual_meshes_json"),
                    Description = TryGetStringProp(it, "item_description"),
                    StatsJson = statsRaw,
                    AllowedClassIds = allowAll ? null : allowedIds,
                    AllowAllClasses = allowAll
                });
            }
        }
        data.Dispose();
        ApplyItemGridFilter();
    }

    [RelayCommand] private async Task CreateItemAsync()
    {
        if (string.IsNullOrWhiteSpace(NewItemName))
        {
            MessageBox.Show("Informe o nome do item.", "Validação");
            return;
        }

        Dictionary<string, object>? stats = CurrentItemStatsMap().ToDictionary(kv => kv.Key, kv => (object)kv.Value);

        var payload = new Dictionary<string, object?>
        {
            ["item_name"] = NewItemName,
            ["item_description"] = NewItemDescription,
            ["item_type"] = NewItemType,
            ["item_subtype"] = NewItemSubtype,
            ["icon_path"] = NewItemIconPath,
            ["skeletal_mesh_path"] = NewItemSkeletalMeshPath,
            ["max_stack_size"] = NewItemMaxStack,
            ["equipment_slot"] = string.IsNullOrWhiteSpace(NewItemSlot) ? "none" : NewItemSlot,
            ["required_level"] = NewItemRequiredLevel,
            ["rarity"] = NewItemRarity,
            ["value"] = NewItemValue,
            ["weight"] = NewItemWeight,
            ["can_be_refined"] = NewItemCanBeRefined,
            ["tradeable"] = NewItemTradeable,
            ["use_cooldown_ms"] = NewItemUseCooldownMs,
            ["item_category"] = string.IsNullOrWhiteSpace(NewItemCategory) ? "misc" : NewItemCategory,
            ["stats"] = stats ?? new Dictionary<string, object>(),
            ["allowed_class_ids"] = BuildAllowedClassIdsPayload()
        };

        SeedDefaultVisualFromLegacyPath();
        var visualError = ValidateVisualParts();
        if (visualError != null)
        {
            MessageBox.Show(visualError, "Peças visuais");
            return;
        }
        payload["visual_meshes_json"] = BuildVisualMeshesPayload();

        bool ok;
        string err;
        if (EditingItemId > 0)
        {
            payload["item_id"] = EditingItemId;
            (ok, err, _) = await Php.UpdateItemAsync(payload);
            if (!ok) { MessageBox.Show(err, "Erro ao salvar item"); return; }
            Audit.Log(AppConfig.Instance.AdminUsername, "update_item", $"{EditingItemId}:{NewItemName}");
            StatusText = $"Item '{NewItemName}' atualizado com sucesso.";
            MarkEditorClean("item");
        }
        else
        {
            (ok, err, _) = await Php.CreateItemAsync(payload);
            if (!ok) { MessageBox.Show(err, "Erro ao criar item"); return; }
            Audit.Log(AppConfig.Instance.AdminUsername, "create_item", NewItemName);
            StatusText = $"Item '{NewItemName}' criado com sucesso.";
            MarkEditorClean("item"); // acabou de salvar: o NewItem() abaixo não deve pedir confirmação
            NewItem(); // limpa form e volta ao modo "novo"
        }
        // Consumíveis (reload_consumables) e raridade usada no loot (reload_loot) ficam em cache na zone.
        var savedStatus = StatusText;
        var reloadNote = await ReloadZonesAfterEditAsync("reload_consumables", "reload_loot");
        await RefreshItemsAsync();
        StatusText = $"{savedStatus} {reloadNote} {UeReloadHint}";
    }

    [RelayCommand] private void EditItem(ItemRow? item)
    {
        if (item == null) return;
        if (!ConfirmDiscardChanges("item")) return;
        EditingItemId = item.Id;
        NewItemName = item.Name;
        NewItemDescription = item.Description;
        NewItemType = string.IsNullOrEmpty(item.Type) ? "weapon" : item.Type;
        NewItemSubtype = item.Subtype;
        NewItemRarity = string.IsNullOrEmpty(item.Rarity) ? "common" : item.Rarity;
        NewItemSlot = string.IsNullOrEmpty(item.EquipmentSlot) ? "none" : item.EquipmentSlot;
        NewItemCategory = string.IsNullOrEmpty(item.Category) ? "misc" : item.Category;
        NewItemIconPath = item.IconPath;
        NewItemSkeletalMeshPath = item.SkeletalMeshPath;
        LoadItemVisualMeshesFromJson(item.VisualMeshesJson);
        NewItemRequiredLevel = item.RequiredLevel <= 0 ? 1 : item.RequiredLevel;
        NewItemMaxStack = item.MaxStackSize <= 0 ? 1 : item.MaxStackSize;
        NewItemValue = item.Value;
        NewItemWeight = item.Weight;
        NewItemTradeable = item.Tradeable;
        NewItemCanBeRefined = item.CanBeRefined;
        NewItemUseCooldownMs = item.UseCooldownMs <= 0 ? 5000 : item.UseCooldownMs;
        LoadItemStatFields(item.StatsJson);
        ApplyAllowedClassesFromIds(item.AllowedClassIds, item.AllowAllClasses);
        MarkEditorClean("item");
    }

    [RelayCommand] private void NewItem()
    {
        if (!ConfirmDiscardChanges("item")) return;
        EditingItemId = 0;
        NewItemName = "";
        NewItemDescription = "";
        NewItemType = "weapon";
        NewItemSubtype = "";
        NewItemRarity = "common";
        NewItemSlot = "none";
        NewItemCategory = "misc";
        NewItemIconPath = "";
        NewItemSkeletalMeshPath = "";
        ClearItemVisualMeshEditor();
        NewItemRequiredLevel = 1;
        NewItemMaxStack = 1;
        NewItemValue = 0;
        NewItemWeight = 0.0;
        NewItemTradeable = true;
        NewItemCanBeRefined = false;
        NewItemUseCooldownMs = 5000;
        LoadItemStatFields("{}");
        ResetItemAllowedClassesToAll();
        MarkEditorClean("item");
    }

    [RelayCommand] private async Task DeleteItemAsync(ItemRow? item)
    {
        if (item == null) return;
        if (MessageBox.Show($"Excluir item {item.Name} (ID {item.Id})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.DeleteItemAsync(item.Id);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "delete_item", item.Id.ToString());
        var reloadNote = await ReloadZonesAfterEditAsync("reload_consumables", "reload_loot");
        await RefreshItemsAsync();
        StatusText = $"Item {item.Name} excluído. {reloadNote}";
    }
}
