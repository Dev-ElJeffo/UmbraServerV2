using System.Collections.ObjectModel;
using System.Text.Json;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>Estoque do vendedor do NPC (npc_vendor_stock).</summary>
public partial class MainViewModel
{
    [ObservableProperty] private string _vendorDisplayName = "";
    [ObservableProperty] private int _vendorSellRatePercent = 50;
    [ObservableProperty] private int _vendorStockItemTemplateId;
    [ObservableProperty] private string _vendorStockItemName = "";
    [ObservableProperty] private int _vendorStockBuyPrice;
    [ObservableProperty] private int _vendorStockQty = -1;
    [ObservableProperty] private int _vendorStockMaxBuy = 99;
    [ObservableProperty] private int _vendorStockSortOrder;
    [ObservableProperty] private bool _vendorStockIsActive = true;

    [RelayCommand]
    private async Task RefreshVendorStockAsync()
    {
        await LoadVendorStockInternalAsync(showErrors: true);
    }

    private async Task LoadVendorStockInternalAsync(bool showErrors)
    {
        var templateId = ResolveVendorQuestTemplateId();
        if (templateId <= 0)
        {
            if (showErrors)
                MessageBox.Show("Selecione um template NPC salvo antes de carregar o estoque.", "Vendor");
            return;
        }

        if (Items.Count == 0)
            await RefreshItemsAsync();

        var (ok, err, data) = await Php.ListNpcVendorStockAsync(templateId);
        if (!ok)
        {
            if (showErrors)
                MessageBox.Show(err, "Erro ao carregar vendor stock");
            else
                StatusText = $"Vendor: {err}";
            return;
        }

        SelectedVendorNpcTemplateId = templateId;
        if (data!.RootElement.TryGetProperty("vendor_id", out var vidEl) && vidEl.ValueKind == JsonValueKind.Number)
            VendorId = TryGetIntProp(data.RootElement, "vendor_id");
        else
            VendorId = 0;

        if (data.RootElement.TryGetProperty("vendor", out var vendor) && vendor.ValueKind == JsonValueKind.Object)
        {
            VendorDisplayName = TryGetStringProp(vendor, "vendor_display_name");
            VendorSellRatePercent = TryGetIntProp(vendor, "sell_rate_percent");
            if (VendorSellRatePercent <= 0) VendorSellRatePercent = 50;
        }

        VendorStockEntries.Clear();
        if (data.RootElement.TryGetProperty("entries", out var arr))
        {
            foreach (var row in arr.EnumerateArray())
            {
                var itemId = TryGetIntProp(row, "item_template_id");
                var itemName = TryGetStringProp(row, "item_name");
                if (string.IsNullOrWhiteSpace(itemName) && itemId > 0)
                    itemName = Items.FirstOrDefault(i => i.Id == itemId)?.Name ?? "";

                VendorStockEntries.Add(new VendorStockRow
                {
                    StockId = TryGetIntProp(row, "stock_id"),
                    VendorId = TryGetIntProp(row, "vendor_id"),
                    ItemTemplateId = itemId,
                    ItemName = itemName,
                    BuyPriceGold = TryGetIntProp(row, "buy_price_gold"),
                    StockQty = TryGetIntProp(row, "stock_qty"),
                    MaxBuyPerTx = TryGetIntProp(row, "max_buy_per_tx"),
                    SortOrder = TryGetIntProp(row, "sort_order"),
                    IsActive = TryGetBoolProp(row, "is_active"),
                });
            }
        }
        data.Dispose();
        OnPropertyChanged(nameof(VendorTargetLabel));
        StatusText = $"{VendorStockEntries.Count} item(ns) de venda — template #{templateId}.";
    }

    [RelayCommand]
    private async Task OpenVendorStockForSelectedTemplateAsync()
    {
        NpcSubTabIndex = 3; // Vendor (venda)

        if (ResolveVendorQuestTemplateId() <= 0)
        {
            MessageBox.Show("Salve e selecione um template NPC primeiro.", "Vendor");
            OnPropertyChanged(nameof(VendorTabHint));
            return;
        }

        SelectedVendorNpcTemplateId = ResolveVendorQuestTemplateId();
        SelectedVendorNpcTemplateName = ResolveVendorQuestTemplateName();
        OnPropertyChanged(nameof(CanEditNpcVendorStock));
        OnPropertyChanged(nameof(VendorTabHint));
        OnPropertyChanged(nameof(VendorTargetLabel));

        if (!CanEditNpcVendorStock)
        {
            StatusText = "Template sem flag Vendor — marque Vendor no formulário e salve.";
            return;
        }

        NewVendorStockEntry();
        await EnsureVendorInternalAsync(showErrors: true);
        await LoadVendorStockInternalAsync(showErrors: true);
    }

    private async Task<bool> EnsureVendorInternalAsync(bool showErrors)
    {
        var templateId = ResolveVendorQuestTemplateId();
        if (templateId <= 0) return false;

        var display = string.IsNullOrWhiteSpace(VendorDisplayName)
            ? ResolveVendorQuestTemplateName()
            : VendorDisplayName;

        var (ok, err, data) = await Php.EnsureNpcVendorAsync(new
        {
            npc_template_id = templateId,
            vendor_display_name = display,
            sell_rate_percent = VendorSellRatePercent <= 0 ? 50 : VendorSellRatePercent,
        });
        if (!ok)
        {
            if (showErrors)
                MessageBox.Show(err, "Erro ao garantir vendor");
            return false;
        }

        if (data!.RootElement.TryGetProperty("vendor_id", out var v) && v.ValueKind == JsonValueKind.Number)
            VendorId = TryGetIntProp(data.RootElement, "vendor_id");
        data.Dispose();
        OnPropertyChanged(nameof(VendorTargetLabel));
        return true;
    }

    [RelayCommand]
    private async Task EnsureNpcVendorAsync()
    {
        if (await EnsureVendorInternalAsync(showErrors: true))
        {
            StatusText = $"Vendor ensure OK (vendor_id={VendorId}).";
            await LoadVendorStockInternalAsync(showErrors: true);
        }
    }

    [RelayCommand]
    private void EditVendorStockEntry(VendorStockRow? row)
    {
        if (row == null) return;
        if (!ConfirmDiscardChanges("vendorstock")) return;
        using var editorScope = EditorLoadScope("vendorstock");
        EditingVendorStockId = row.StockId;
        VendorStockItemTemplateId = row.ItemTemplateId;
        VendorStockItemName = row.ItemName;
        VendorStockBuyPrice = row.BuyPriceGold;
        VendorStockQty = row.StockQty;
        VendorStockMaxBuy = row.MaxBuyPerTx;
        VendorStockSortOrder = row.SortOrder;
        VendorStockIsActive = row.IsActive;
        if (row.VendorId > 0) VendorId = row.VendorId;
    }

    [RelayCommand]
    private void NewVendorStockEntry()
    {
        if (!ConfirmDiscardChanges("vendorstock")) return;
        using var editorScope = EditorLoadScope("vendorstock");
        EditingVendorStockId = 0;
        VendorStockItemTemplateId = 0;
        VendorStockItemName = "";
        VendorStockBuyPrice = 0;
        VendorStockQty = -1;
        VendorStockMaxBuy = 99;
        VendorStockIsActive = true;
        VendorStockSortOrder = VendorStockEntries.Count;
    }

    [RelayCommand]
    private void PickVendorStockItem(ItemRow? item)
    {
        if (item == null) return;
        VendorStockItemTemplateId = item.Id;
        VendorStockItemName = item.Name;
        if (VendorStockBuyPrice <= 0 && item.Value > 0)
            VendorStockBuyPrice = item.Value;
    }

    [RelayCommand]
    private async Task SaveVendorStockEntryAsync()
    {
        if (System.Windows.Input.Keyboard.FocusedElement is System.Windows.Controls.TextBox tb)
            tb.GetBindingExpression(System.Windows.Controls.TextBox.TextProperty)?.UpdateSource();

        var templateId = ResolveVendorQuestTemplateId();
        if (templateId <= 0)
        {
            MessageBox.Show("Selecione um template NPC salvo.", "Vendor");
            return;
        }
        if (VendorStockItemTemplateId <= 0)
        {
            MessageBox.Show("Escolha um item para vender.", "Vendor");
            return;
        }
        if (VendorStockBuyPrice < 0)
        {
            MessageBox.Show("Preço inválido.", "Vendor");
            return;
        }

        if (VendorId <= 0)
        {
            if (!await EnsureVendorInternalAsync(showErrors: true))
                return;
        }

        var payload = new Dictionary<string, object?>
        {
            ["npc_template_id"] = templateId,
            ["vendor_id"] = VendorId > 0 ? VendorId : null,
            ["item_template_id"] = VendorStockItemTemplateId,
            ["buy_price_gold"] = VendorStockBuyPrice,
            ["stock_qty"] = VendorStockQty,
            ["max_buy_per_tx"] = VendorStockMaxBuy < 1 ? 1 : VendorStockMaxBuy,
            ["sort_order"] = VendorStockSortOrder,
            ["is_active"] = VendorStockIsActive ? 1 : 0,
        };

        bool ok;
        string err;
        if (EditingVendorStockId > 0)
        {
            payload["stock_id"] = EditingVendorStockId;
            (ok, err, _) = await Php.UpdateNpcVendorStockAsync(payload);
        }
        else
        {
            (ok, err, _) = await Php.CreateNpcVendorStockAsync(payload);
        }

        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar estoque");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername,
            EditingVendorStockId > 0 ? "update_npc_vendor_stock" : "create_npc_vendor_stock",
            $"template={templateId}");
        MarkEditorClean("vendorstock");
        StatusText = $"Estoque salvo para template #{templateId}.";
        NewVendorStockEntry();
        await LoadVendorStockInternalAsync(showErrors: true);
    }

    [RelayCommand]
    private async Task DeleteVendorStockEntryAsync(VendorStockRow? row)
    {
        if (row == null) return;
        if (MessageBox.Show($"Remover {row.ItemLabel} do estoque?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;

        var (ok, err, _) = await Php.DeleteNpcVendorStockAsync(row.StockId);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao excluir estoque");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "delete_npc_vendor_stock", row.StockId.ToString());
        await LoadVendorStockInternalAsync(showErrors: true);
    }
}
