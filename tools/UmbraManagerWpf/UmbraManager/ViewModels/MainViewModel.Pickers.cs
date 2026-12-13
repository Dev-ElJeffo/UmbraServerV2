using CommunityToolkit.Mvvm.ComponentModel;
using UmbraManager.Models;

namespace UmbraManager.ViewModels;

/// <summary>
/// Seletores pesquisáveis (ComboBox editável por nome) que preenchem os campos de ID já existentes.
/// O campo de ID continua na tela para quem prefere digitar; o seletor só escreve nele.
/// </summary>
public partial class MainViewModel
{
    // ---- Craft: item de receita (o campo é string; vazio = padrão) ---------------------------
    public int CraftFormRecipeItemPick
    {
        get => int.TryParse(CraftFormRecipeItemTemplateId, out var v) ? v : 0;
        set => CraftFormRecipeItemTemplateId = value > 0 ? value.ToString() : "";
    }

    partial void OnCraftFormRecipeItemTemplateIdChanged(string value) =>
        OnPropertyChanged(nameof(CraftFormRecipeItemPick));

    // ---- Player Inspector: escolher um player online preenche o ID ---------------------------
    [ObservableProperty] private PlayerInfo? _inspectOnlinePick;

    partial void OnInspectOnlinePickChanged(PlayerInfo? value)
    {
        if (value != null) InspectPlayerId = (int)value.PlayerId;
    }

    // ---- Give (Inspector): item e quantidade na própria tela, sem prompt de ID ----------------
    [ObservableProperty] private int _giveItemTemplateId;
    [ObservableProperty] private int _giveItemQuantity = 1;

    /// <summary>Carrega a lista completa de itens se ainda não veio (os seletores dependem dela).</summary>
    private async Task EnsureItemsLoadedAsync()
    {
        if (Items.Count == 0)
            await RefreshItemsAsync();
    }

    private async Task EnsureClassesLoadedAsync()
    {
        if (GameClasses.Count == 0)
            await RefreshGameClassesAsync();
    }
}
