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

/// <summary>Loot de NPC (npc_loot_entries): lista, edição e reload_loot após salvar/excluir.</summary>
public partial class MainViewModel
{
    public ObservableCollection<NpcLootEntryRow> NpcLootEntries { get; } = new();
    [ObservableProperty] private int _lootEntryKind;
    [ObservableProperty] private int _lootItemTemplateId;
    [ObservableProperty] private string _lootItemName = "";
    [ObservableProperty] private double _lootDropChance = 0.25;
    [ObservableProperty] private int _lootMinQty = 1;
    [ObservableProperty] private int _lootMaxQty = 1;
    [ObservableProperty] private bool _lootEnabled = true;
    [ObservableProperty] private int _lootSortOrder;

    [RelayCommand]
    private async Task RefreshNpcLootAsync()
    {
        await LoadNpcLootInternalAsync(showErrors: true);
    }

    private async Task LoadNpcLootInternalAsync(bool showErrors)
    {
        var templateId = SelectedLootNpcTemplateId > 0 ? SelectedLootNpcTemplateId : SelectedNpcTemplate?.Id ?? 0;
        if (templateId <= 0)
        {
            if (showErrors)
                MessageBox.Show("Selecione um template NPC (aba Templates) antes de carregar o loot.", "Loot NPC");
            return;
        }

        if (Items.Count == 0)
            await RefreshItemsAsync();

        var (ok, err, data) = await Php.ListNpcLootEntriesAsync(templateId);
        if (!ok)
        {
            if (showErrors)
                MessageBox.Show(err, "Erro ao carregar loot");
            else
                StatusText = $"Loot: {err}";
            return;
        }

        SelectedLootNpcTemplateId = templateId;
        if (SelectedNpcTemplate != null && SelectedNpcTemplate.Id == templateId)
            SelectedLootNpcTemplateName = SelectedNpcTemplate.Name;
        else if (string.IsNullOrWhiteSpace(SelectedLootNpcTemplateName))
            SelectedLootNpcTemplateName = $"template #{templateId}";

        NpcLootEntries.Clear();
        if (data!.RootElement.TryGetProperty("entries", out var arr))
        {
            foreach (var row in arr.EnumerateArray())
            {
                var itemId = TryGetIntProp(row, "item_template_id");
                var itemName = TryGetStringProp(row, "item_name");
                if (string.IsNullOrWhiteSpace(itemName) && itemId > 0)
                    itemName = Items.FirstOrDefault(i => i.Id == itemId)?.Name ?? "";

                NpcLootEntries.Add(new NpcLootEntryRow
                {
                    LootEntryId = TryGetIntProp(row, "loot_entry_id"),
                    NpcTemplateId = TryGetIntProp(row, "npc_template_id"),
                    EntryKind = TryGetIntProp(row, "entry_kind"),
                    ItemTemplateId = itemId,
                    ItemName = itemName,
                    DropChance = TryGetDoubleProp(row, "drop_chance"),
                    MinQty = TryGetIntProp(row, "min_qty"),
                    MaxQty = TryGetIntProp(row, "max_qty"),
                    Enabled = TryGetBoolProp(row, "enabled"),
                    SortOrder = TryGetIntProp(row, "sort_order"),
                });
            }
        }
        data.Dispose();
        OnPropertyChanged(nameof(LootTargetLabel));
        StatusText = $"{NpcLootEntries.Count} entrada(s) de loot para {SelectedLootNpcTemplateName} (#{templateId}).";
    }

    [RelayCommand]
    private async Task OpenNpcLootForSelectedTemplateAsync()
    {
        NpcSubTabIndex = 2; // Loot do mob

        if (SelectedNpcTemplate == null && EditingNpcTemplateId <= 0)
        {
            MessageBox.Show("Selecione um template NPC na aba Templates.", "Loot NPC");
            return;
        }

        var id = SelectedNpcTemplate?.Id ?? EditingNpcTemplateId;
        var name = SelectedNpcTemplate?.Name ?? NewNpcName;
        SelectedLootNpcTemplateId = id;
        SelectedLootNpcTemplateName = name;
        NewNpcLootEntry();
        await LoadNpcLootInternalAsync(showErrors: true);
    }

    [RelayCommand]
    private void EditNpcLootEntry(NpcLootEntryRow? row)
    {
        if (row == null)
            return;

        EditingLootEntryId = row.LootEntryId;
        SelectedLootNpcTemplateId = row.NpcTemplateId;
        LootEntryKind = row.EntryKind;
        LootItemTemplateId = row.ItemTemplateId;
        LootItemName = row.ItemName;
        LootDropChance = row.DropChance;
        LootMinQty = row.MinQty;
        LootMaxQty = row.MaxQty;
        LootEnabled = row.Enabled;
        LootSortOrder = row.SortOrder;
    }

    [RelayCommand]
    private void NewNpcLootEntry()
    {
        EditingLootEntryId = 0;
        LootEntryKind = 0;
        LootItemTemplateId = 0;
        LootItemName = "";
        LootDropChance = 0.25;
        LootMinQty = 1;
        LootMaxQty = 1;
        LootEnabled = true;
        LootSortOrder = NpcLootEntries.Count;
    }

    [RelayCommand]
    private void PickLootItem(ItemRow? item)
    {
        if (item == null) return;
        LootEntryKind = 0;
        LootItemTemplateId = item.Id;
        LootItemName = item.Name;
    }

    [RelayCommand]
    private async Task SaveNpcLootEntryAsync()
    {
        if (System.Windows.Input.Keyboard.FocusedElement is System.Windows.Controls.TextBox tb)
            tb.GetBindingExpression(System.Windows.Controls.TextBox.TextProperty)?.UpdateSource();

        var templateId = SelectedLootNpcTemplateId > 0 ? SelectedLootNpcTemplateId : SelectedNpcTemplate?.Id ?? EditingNpcTemplateId;
        if (templateId <= 0)
        {
            MessageBox.Show("Selecione um template NPC antes de salvar o loot.", "Loot NPC");
            return;
        }

        SelectedLootNpcTemplateId = templateId;
        if (SelectedNpcTemplate != null && SelectedNpcTemplate.Id == templateId)
            SelectedLootNpcTemplateName = SelectedNpcTemplate.Name;

        if (LootEntryKind == 0 && LootItemTemplateId <= 0)
        {
            MessageBox.Show("Escolha um item na lista ou informe o Item Template ID.", "Loot NPC");
            return;
        }

        if (LootDropChance < 0 || LootDropChance > 1)
        {
            MessageBox.Show("Chance deve estar entre 0 e 1 (ex.: 0.25 = 25%).", "Loot NPC");
            return;
        }

        if (LootMinQty < 1 || LootMaxQty < LootMinQty)
        {
            MessageBox.Show("Quantidade inválida (mín ≥ 1 e máx ≥ mín).", "Loot NPC");
            return;
        }

        var payload = new Dictionary<string, object?>
        {
            ["npc_template_id"] = templateId,
            ["entry_kind"] = LootEntryKind,
            ["item_template_id"] = LootEntryKind == 1 ? null : LootItemTemplateId,
            ["drop_chance"] = LootDropChance,
            ["min_qty"] = LootMinQty,
            ["max_qty"] = LootMaxQty,
            ["enabled"] = LootEnabled ? 1 : 0,
            ["sort_order"] = LootSortOrder,
        };

        bool ok;
        string err;
        if (EditingLootEntryId > 0)
        {
            payload["loot_entry_id"] = EditingLootEntryId;
            (ok, err, _) = await Php.UpdateNpcLootEntryAsync(payload);
        }
        else
        {
            (ok, err, _) = await Php.CreateNpcLootEntryAsync(payload);
        }

        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar loot");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, EditingLootEntryId > 0 ? "update_npc_loot" : "create_npc_loot", $"template={templateId}");
        var reloadNote = await ReloadLootAfterEditAsync();
        NewNpcLootEntry();
        await LoadNpcLootInternalAsync(showErrors: true);
        StatusText = $"Loot salvo para template #{templateId}. {reloadNote}";
    }

    /// <summary>
    /// A zone guarda a tabela de loot em memória (LootService): sem reload_loot a mudança só valia
    /// após salvar o template do NPC ou reiniciar a zone.
    /// </summary>
    private Task<string> ReloadLootAfterEditAsync() => ReloadZonesAfterEditAsync("reload_loot");

    [RelayCommand]
    private async Task DeleteNpcLootEntryAsync(NpcLootEntryRow? row)
    {
        if (row == null)
            return;
        if (MessageBox.Show($"Excluir loot #{row.LootEntryId} ({row.ItemLabel})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;

        var (ok, err, _) = await Php.DeleteNpcLootEntryAsync(row.LootEntryId);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao excluir loot");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "delete_npc_loot", row.LootEntryId.ToString());
        var reloadNote = await ReloadLootAfterEditAsync();
        await LoadNpcLootInternalAsync(showErrors: true);
        StatusText = $"Loot #{row.LootEntryId} excluído. {reloadNote}";
    }
}
