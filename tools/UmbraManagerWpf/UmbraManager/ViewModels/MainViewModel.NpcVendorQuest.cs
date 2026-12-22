using System.Collections.ObjectModel;
using System.Text.Json;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

public partial class MainViewModel
{
    public ObservableCollection<VendorStockRow> VendorStockEntries { get; } = new();
    public ObservableCollection<NpcQuestOfferRow> NpcQuestOffers { get; } = new();

    public IReadOnlyList<string> QuestObjectiveTypes { get; } =
        new List<string>
        {
            "talk", "kill", "collect", "deliver", "reach_area", "use_item_at",
            // Quests v2
            "kill_any", "use_skill", "use_consumable", "earn_gold", "reach_level", "craft_item", "refine_item",
            // Dungeons: alvo = id da dungeon (0 = qualquer); subtipo = dificuldade (vazio = qualquer)
            "complete_dungeon",
        };

    /// <summary>companion: Amount = companion_id; guild_xp: vai para a guilda do jogador.</summary>
    public IReadOnlyList<string> QuestRewardTypes { get; } =
        new List<string> { "gold", "experience", "item", "skill_points", "stat_points", "companion", "guild_xp" };

    public IReadOnlyList<string> QuestRepeatTypes { get; } = new List<string> { "none", "always", "daily", "weekly" };

    public IReadOnlyList<string> QuestCategories { get; } = new List<string> { "main", "side", "daily", "event" };

    /// <summary>class_ids (JSON array ou string) → "1,3" para o TextBox.</summary>
    private static string ParseQuestClassIdsCsv(JsonElement q)
    {
        if (!q.TryGetProperty("class_ids", out var el)) return "";
        try
        {
            if (el.ValueKind == JsonValueKind.String)
            {
                var s = el.GetString() ?? "";
                if (string.IsNullOrWhiteSpace(s)) return "";
                using var doc = JsonDocument.Parse(s);
                el = doc.RootElement.Clone();
            }
            if (el.ValueKind != JsonValueKind.Array) return "";
            return string.Join(",", el.EnumerateArray().Where(e => e.ValueKind == JsonValueKind.Number).Select(e => e.GetInt32()));
        }
        catch (JsonException)
        {
            return "";
        }
    }

    [ObservableProperty] private int _npcSubTabIndex;

    // Índices das abas de NpcEditorView.xaml, na ordem do TabControl. Aba nova no meio = atualizar aqui.
    private const int NpcTabTemplates = 0;
    private const int NpcTabInstances = 1;
    private const int NpcTabLoot = 2;
    private const int NpcTabBoss = 3;
    private const int NpcTabVendor = 4;
    private const int NpcTabQuests = 5;
    private const int NpcTabAiProfiles = 6;

    [ObservableProperty] private int _selectedVendorNpcTemplateId;
    [ObservableProperty] private string _selectedVendorNpcTemplateName = "";
    [ObservableProperty] private int _vendorId;

    [ObservableProperty] private int _editingVendorStockId;

    [ObservableProperty] private int _selectedQuestNpcTemplateId;
    [ObservableProperty] private string _selectedQuestNpcTemplateName = "";
    [ObservableProperty] private int _editingQuestId;


    public string VendorFormTitle =>
        EditingVendorStockId > 0 ? $"Editar estoque #{EditingVendorStockId}" : "Novo item de venda";

    public string QuestFormTitle =>
        EditingQuestId > 0 ? $"Editar quest #{EditingQuestId}" : "Nova quest do NPC";

    public string VendorTargetLabel =>
        ResolveVendorQuestTemplateId() > 0
            ? $"Vendor: {ResolveVendorQuestTemplateName()} (template #{ResolveVendorQuestTemplateId()})" +
              (VendorId > 0 ? $" | vendor_id={VendorId}" : " | (ensure ao salvar stock)")
            : "Salve o template NPC com Has Vendor e selecione-o nas Templates";

    public string QuestTargetLabel =>
        ResolveVendorQuestTemplateId() > 0
            ? $"Quests do NPC: {ResolveVendorQuestTemplateName()} (template #{ResolveVendorQuestTemplateId()})"
            : "Salve o template NPC com Quest Dialog e selecione-o nas Templates";

    public bool CanEditNpcVendorStock =>
        ResolveVendorQuestTemplateId() > 0 && (NewNpcHasVendor || (SelectedNpcTemplate?.HasVendor ?? false));

    public bool CanEditNpcQuests =>
        ResolveVendorQuestTemplateId() > 0 && (NewNpcHasQuestDialog || (SelectedNpcTemplate?.HasQuestDialog ?? false));

    public string QuestTabHint =>
        ResolveVendorQuestTemplateId() <= 0
            ? "Selecione um template salvo na aba Templates."
            : (CanEditNpcQuests
                ? "Template com diálogo de quest. Carregue a lista ou crie uma nova."
                : "Marque 'Diálogo de quest' no formulário do template, salve, e volte aqui para gerenciar missões.");

    public string VendorTabHint =>
        ResolveVendorQuestTemplateId() <= 0
            ? "Selecione um template salvo na aba Templates."
            : (CanEditNpcVendorStock
                ? "Template vendor ativo. Carregue o estoque ou adicione itens."
                : "Marque 'Vendor' no formulário do template, salve, e volte aqui para o estoque.");

    partial void OnNewNpcHasVendorChanged(bool value)
    {
        OnPropertyChanged(nameof(NpcDesignerSummary));
        OnPropertyChanged(nameof(CanEditNpcVendorStock));
        OnPropertyChanged(nameof(VendorTargetLabel));
        OnPropertyChanged(nameof(VendorTabHint));
    }

    partial void OnNewNpcHasQuestDialogChanged(bool value)
    {
        OnPropertyChanged(nameof(NpcDesignerSummary));
        OnPropertyChanged(nameof(CanEditNpcQuests));
        OnPropertyChanged(nameof(QuestTargetLabel));
        OnPropertyChanged(nameof(QuestTabHint));
    }

    partial void OnEditingVendorStockIdChanged(int value) => OnPropertyChanged(nameof(VendorFormTitle));
    partial void OnEditingQuestIdChanged(int value) => OnPropertyChanged(nameof(QuestFormTitle));
    partial void OnVendorIdChanged(int value) => OnPropertyChanged(nameof(VendorTargetLabel));

    private int ResolveVendorQuestTemplateId()
    {
        if (SelectedVendorNpcTemplateId > 0) return SelectedVendorNpcTemplateId;
        if (SelectedQuestNpcTemplateId > 0) return SelectedQuestNpcTemplateId;
        if (SelectedNpcTemplate?.Id > 0) return SelectedNpcTemplate.Id;
        return EditingNpcTemplateId;
    }

    private string ResolveVendorQuestTemplateName()
    {
        if (!string.IsNullOrWhiteSpace(SelectedVendorNpcTemplateName))
            return SelectedVendorNpcTemplateName;
        if (!string.IsNullOrWhiteSpace(SelectedQuestNpcTemplateName))
            return SelectedQuestNpcTemplateName;
        if (SelectedNpcTemplate != null)
            return SelectedNpcTemplate.Name;
        return string.IsNullOrWhiteSpace(NewNpcName) ? $"template #{ResolveVendorQuestTemplateId()}" : NewNpcName;
    }

    private async Task RefreshVendorAndQuestsForSelectedTemplateAsync()
    {
        var id = SelectedNpcTemplate?.Id ?? EditingNpcTemplateId;
        if (id <= 0) return;

        SelectedVendorNpcTemplateId = id;
        SelectedQuestNpcTemplateId = id;
        SelectedVendorNpcTemplateName = SelectedNpcTemplate?.Name ?? NewNpcName;
        SelectedQuestNpcTemplateName = SelectedVendorNpcTemplateName;
        OnPropertyChanged(nameof(VendorTargetLabel));
        OnPropertyChanged(nameof(QuestTargetLabel));
        OnPropertyChanged(nameof(CanEditNpcVendorStock));
        OnPropertyChanged(nameof(CanEditNpcQuests));
        OnPropertyChanged(nameof(VendorTabHint));
        OnPropertyChanged(nameof(QuestTabHint));

        if (NewNpcHasVendor || (SelectedNpcTemplate?.HasVendor ?? false))
            await LoadVendorStockInternalAsync(showErrors: false);
        else
        {
            VendorStockEntries.Clear();
            VendorId = 0;
        }

        if (NewNpcHasQuestDialog || (SelectedNpcTemplate?.HasQuestDialog ?? false))
            await LoadNpcQuestOffersInternalAsync(showErrors: false);
        else
            NpcQuestOffers.Clear();
    }

}
