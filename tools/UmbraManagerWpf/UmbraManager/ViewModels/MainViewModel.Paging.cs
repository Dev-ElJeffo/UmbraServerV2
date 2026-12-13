using System.Collections.ObjectModel;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;

namespace UmbraManager.ViewModels;

/// <summary>
/// Busca e paginação das grades de Itens e Contas.
/// Itens: a lista completa (Items) continua carregada porque alimenta todos os seletores de item do
/// Manager (loot, vendedor, craft, mail); a grade do editor mostra uma página filtrada em memória.
/// Contas: busca e paginação no servidor (list_accounts.php com search/limit/offset).
/// </summary>
public partial class MainViewModel
{
    [ObservableProperty] private string _itemFilterText = "";
    [ObservableProperty] private string _itemFilterType = "";
    [ObservableProperty] private string _itemFilterRarity = "";

    public const int ItemPageSize = 100;
    public const int AccountPageSize = 50;

    // ---- Itens -------------------------------------------------------------------------------
    public ObservableCollection<ItemRow> ItemsGrid { get; } = new();
    [ObservableProperty] private int _itemPage = 1;
    [ObservableProperty] private int _itemPageCount = 1;
    [ObservableProperty] private string _itemGridSummary = "";

    partial void OnItemFilterTextChanged(string value) => ResetItemPage();
    partial void OnItemFilterTypeChanged(string value) => ResetItemPage();
    partial void OnItemFilterRarityChanged(string value) => ResetItemPage();

    private void ResetItemPage()
    {
        ItemPage = 1;
        ApplyItemGridFilter();
    }

    /// <summary>Filtra Items (nome, descrição ou ID; tipo; raridade) e mostra só a página atual.</summary>
    public void ApplyItemGridFilter()
    {
        var text = (ItemFilterText ?? "").Trim();
        IEnumerable<ItemRow> q = Items;
        if (text.Length > 0)
        {
            q = int.TryParse(text, out var id)
                ? q.Where(i => i.Id == id || i.Name.Contains(text, StringComparison.OrdinalIgnoreCase))
                : q.Where(i => i.Name.Contains(text, StringComparison.OrdinalIgnoreCase)
                               || (i.Description ?? "").Contains(text, StringComparison.OrdinalIgnoreCase));
        }
        if (!string.IsNullOrEmpty(ItemFilterType))
            q = q.Where(i => string.Equals(i.Type, ItemFilterType, StringComparison.OrdinalIgnoreCase));
        if (!string.IsNullOrEmpty(ItemFilterRarity))
            q = q.Where(i => string.Equals(i.Rarity, ItemFilterRarity, StringComparison.OrdinalIgnoreCase));

        var filtered = q.ToList();
        ItemPageCount = Math.Max(1, (filtered.Count + ItemPageSize - 1) / ItemPageSize);
        if (ItemPage > ItemPageCount) ItemPage = ItemPageCount;
        if (ItemPage < 1) ItemPage = 1;

        ItemsGrid.Clear();
        foreach (var row in filtered.Skip((ItemPage - 1) * ItemPageSize).Take(ItemPageSize))
            ItemsGrid.Add(row);
        ItemGridSummary = filtered.Count == Items.Count
            ? $"{Items.Count} itens · página {ItemPage}/{ItemPageCount}"
            : $"{filtered.Count} de {Items.Count} itens · página {ItemPage}/{ItemPageCount}";
        ItemPrevPageCommand.NotifyCanExecuteChanged();
        ItemNextPageCommand.NotifyCanExecuteChanged();
    }

    private bool CanItemPrevPage() => ItemPage > 1;
    private bool CanItemNextPage() => ItemPage < ItemPageCount;

    [RelayCommand(CanExecute = nameof(CanItemPrevPage))]
    private void ItemPrevPage() { ItemPage--; ApplyItemGridFilter(); }

    [RelayCommand(CanExecute = nameof(CanItemNextPage))]
    private void ItemNextPage() { ItemPage++; ApplyItemGridFilter(); }

    // ---- Contas ------------------------------------------------------------------------------
    [ObservableProperty] private string _accountSearch = "";
    [ObservableProperty] private int _accountPage = 1;
    [ObservableProperty] private int _accountTotal;
    [ObservableProperty] private string _accountGridSummary = "";

    public int AccountPageCount => Math.Max(1, (AccountTotal + AccountPageSize - 1) / AccountPageSize);

    partial void OnAccountTotalChanged(int value) => OnPropertyChanged(nameof(AccountPageCount));

    [RelayCommand]
    private async Task SearchAccountsAsync()
    {
        AccountPage = 1;
        await RefreshAccountsAsync();
    }

    private bool CanAccountPrevPage() => AccountPage > 1;
    private bool CanAccountNextPage() => AccountPage < AccountPageCount;

    [RelayCommand(CanExecute = nameof(CanAccountPrevPage))]
    private async Task AccountPrevPageAsync() { AccountPage--; await RefreshAccountsAsync(); }

    [RelayCommand(CanExecute = nameof(CanAccountNextPage))]
    private async Task AccountNextPageAsync() { AccountPage++; await RefreshAccountsAsync(); }

    private void UpdateAccountPager()
    {
        AccountGridSummary = $"{AccountTotal} conta(s) · página {AccountPage}/{AccountPageCount}";
        AccountPrevPageCommand.NotifyCanExecuteChanged();
        AccountNextPageCommand.NotifyCanExecuteChanged();
    }
}
