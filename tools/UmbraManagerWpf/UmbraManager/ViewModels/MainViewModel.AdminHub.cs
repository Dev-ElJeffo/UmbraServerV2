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

public partial class MainViewModel
{
    public ObservableCollection<GmCommandDefinition> GmCommands { get; } =
        new(GmCommandCatalogService.BuildDefaultCatalog());

    public ObservableCollection<MailAttachSlotRow> MailAttachSlots { get; } = new(
        Enumerable.Range(0, 5).Select(i => new MailAttachSlotRow { SlotIndex = i }));



    [ObservableProperty] private GmCommandDefinition? _selectedGmCommandDefinition;
    [ObservableProperty] private string _gmCommandHelp = "Selecione um comando para ver descrição, argumentos e exemplo.";
    public ObservableCollection<CommandArgumentValue> GmCommandArgValues { get; } = new();

    [ObservableProperty] private int _newItemUseCooldownMs = 5000;

    [ObservableProperty] private bool _newNpcHasVendor;
    [ObservableProperty] private bool _newNpcHasQuestDialog;
    [ObservableProperty] private int _newNpcRespawnSeconds = 30;
    [ObservableProperty] private float _newNpcAggroRadius = 0f;
    [ObservableProperty] private float _newNpcLeashRadius = 0f;
    [ObservableProperty] private float _newNpcAttackRange = 150f;
    [ObservableProperty] private float _newNpcCombatStopRange = 0f;
    [ObservableProperty] private int _newNpcAttackCooldownMs = 1500;
    [ObservableProperty] private float _newNpcMoveSpeed = 200f;
    [ObservableProperty] private float _newNpcChaseSpeedMult = 1.5f;
    [ObservableProperty] private float _newNpcKiteSpeedMult = 1f;
    [ObservableProperty] private float _newNpcRoamRadius = 800f;
    [ObservableProperty] private bool _newNpcIsHostile;

    [ObservableProperty] private int _selectedLootNpcTemplateId;
    [ObservableProperty] private string _selectedLootNpcTemplateName = "";
    [ObservableProperty] private int _editingLootEntryId;

    [ObservableProperty] private int _editingExpZoneId;

    [ObservableProperty] private int _inspectPlayerId;

    [ObservableProperty] private string _projectStateText = "Aguardando resumo operacional...";
    [ObservableProperty] private int _summaryItemCount;
    [ObservableProperty] private int _summaryNpcTemplateCount;
    [ObservableProperty] private int _summaryNpcLootCount;
    [ObservableProperty] private int _summaryExpZoneCount;
    [ObservableProperty] private int _summaryGuildCount;
    [ObservableProperty] private int _summaryPartyCount;
    [ObservableProperty] private int _summaryAuctionCount;
    [ObservableProperty] private int _summaryOpenShopCount;

    public string LootFormTitle => EditingLootEntryId > 0 ? $"Editar loot #{EditingLootEntryId}" : "Nova entrada de loot";
    public string LootTargetLabel =>
        SelectedLootNpcTemplateId > 0
            ? $"Loot do mob: {SelectedLootNpcTemplateName} (template #{SelectedLootNpcTemplateId})"
            : (SelectedNpcTemplate != null
                ? $"Loot do mob: {SelectedNpcTemplate.Name} (template #{SelectedNpcTemplate.Id})"
                : "Selecione um template NPC na aba Templates");

    public string ExpZoneFormTitle => EditingExpZoneId > 0 ? $"Editar EXP Zone #{EditingExpZoneId}" : "Nova EXP Zone";
    public string ItemDesignerSummary =>
        $"{NewItemType}/{NewItemSubtype} | {NewItemRarity} | Slot {NewItemSlot} | Lv {NewItemRequiredLevel} | CD {NewItemUseCooldownMs}ms";

    public string ItemTooltipPreview
    {
        get
        {
            var stats = string.Join("  ", ItemStatFields.Where(f => Math.Abs(f.Value) > 0.0001)
                .Select(f => $"{f.Label} {f.Value:+0.##;-0.##}"));
            return string.IsNullOrWhiteSpace(NewItemName)
                ? "Informe um nome para ver o preview."
                : $"{NewItemName}  [{NewItemRarity}]\nLv {NewItemRequiredLevel} · {NewItemType}/{NewItemSubtype}\n{(string.IsNullOrWhiteSpace(stats) ? "Sem atributos extras" : stats)}";
        }
    }

    partial void OnNewItemNameChanged(string value) => OnPropertyChanged(nameof(ItemTooltipPreview));

    public string NpcDesignerSummary =>
        $"Lv {NewNpcLevel} | HP {NewNpcMaxHealth} | Roam {NewNpcRoamRadius:0} | Aggro {NewNpcAggroRadius:0} | " +
        $"Stop {NewNpcCombatStopRange:0} | AtkR {NewNpcAttackRange:0} | Vel {NewNpcMoveSpeed:0}×{NewNpcChaseSpeedMult:0.##}/kite×{NewNpcKiteSpeedMult:0.##} | Hostil {(NewNpcIsHostile ? "Sim" : "Nao")} | Resp {NewNpcRespawnSeconds}s";

    partial void OnSelectedGmCommandDefinitionChanged(GmCommandDefinition? value)
    {
        GmCommandHelp = value == null
            ? "Selecione um comando para ver descrição, argumentos e exemplo."
            : $"{value.ScopeLabel} | {value.Description}\nArgs: {value.ArgsHint}\nExemplo: {value.Example}";
        GmCommandArgValues.Clear();
        if (value?.Arguments is { Count: > 0 })
        {
            foreach (var arg in value.Arguments)
            {
                GmCommandArgValues.Add(new CommandArgumentValue
                {
                    Name = arg.Name,
                    Kind = arg.Kind,
                    Required = arg.Required,
                    Value = arg.DefaultValue,
                    Hint = string.IsNullOrWhiteSpace(arg.Hint) ? arg.Name : arg.Hint,
                });
            }
        }
    }

    partial void OnEditingLootEntryIdChanged(int value) => OnPropertyChanged(nameof(LootFormTitle));
    partial void OnSelectedLootNpcTemplateIdChanged(int value) => OnPropertyChanged(nameof(LootTargetLabel));
    partial void OnSelectedLootNpcTemplateNameChanged(string value) => OnPropertyChanged(nameof(LootTargetLabel));
    partial void OnEditingExpZoneIdChanged(int value) => OnPropertyChanged(nameof(ExpZoneFormTitle));

    partial void OnNewItemSubtypeChanged(string value)
    {
        OnPropertyChanged(nameof(ItemDesignerSummary));
        OnPropertyChanged(nameof(ItemTooltipPreview));
        ApplyWeaponSubtypeClassDefaults(value);
    }
    partial void OnNewItemRarityChanged(string value)
    {
        OnPropertyChanged(nameof(ItemDesignerSummary));
        OnPropertyChanged(nameof(ItemTooltipPreview));
    }
    partial void OnNewItemSlotChanged(string value)
    {
        OnPropertyChanged(nameof(ItemDesignerSummary));
        OnPropertyChanged(nameof(ItemTooltipPreview));
    }
    partial void OnNewItemRequiredLevelChanged(int value)
    {
        OnPropertyChanged(nameof(ItemDesignerSummary));
        OnPropertyChanged(nameof(ItemTooltipPreview));
    }
    partial void OnNewItemUseCooldownMsChanged(int value) => OnPropertyChanged(nameof(ItemDesignerSummary));
    partial void OnNewNpcLevelChanged(int value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcMaxHealthChanged(int value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcRespawnSecondsChanged(int value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcRoamRadiusChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcAggroRadiusChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcLeashRadiusChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcAttackRangeChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcCombatStopRangeChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcAttackCooldownMsChanged(int value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcMoveSpeedChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcChaseSpeedMultChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcKiteSpeedMultChanged(float value) => OnPropertyChanged(nameof(NpcDesignerSummary));
    partial void OnNewNpcIsHostileChanged(bool value) => OnPropertyChanged(nameof(NpcDesignerSummary));

    [RelayCommand]
    private void UseGmCommand(GmCommandDefinition? command)
    {
        if (command == null)
            return;

        SelectedGmCommandDefinition = command;
        if (GmCommandArgValues.Count > 0)
        {
            var args = string.Join(" ", GmCommandArgValues
                .Where(a => !string.IsNullOrWhiteSpace(a.Value))
                .Select(a => $"{a.Name}={QuoteGmArg(a.Value)}"));
            GmInput = string.IsNullOrWhiteSpace(args) ? command.Name : $"{command.Name} {args}";
            return;
        }
        var argsSuffix = string.IsNullOrWhiteSpace(command.ArgsHint) ? "" : $" {command.ArgsHint}";
        GmInput = $"{command.Name}{argsSuffix}".TrimEnd();
    }

    private static string QuoteGmArg(string value) =>
        value.Contains(' ') || value.Contains('"') ? $"\"{value.Replace("\"", "\\\"")}\"" : value;

    [RelayCommand]
    private async Task RefreshProjectStateAsync()
    {
        var (ok, err, data) = await Php.GetProjectStateSummaryAsync();
        if (!ok)
        {
            ProjectStateText = err;
            return;
        }

        var root = data!.RootElement;
        SummaryItemCount = TryReadSummaryCount(root, "items");
        SummaryNpcTemplateCount = TryReadSummaryCount(root, "npc_templates");
        SummaryNpcLootCount = TryReadSummaryCount(root, "npc_loot_entries");
        SummaryExpZoneCount = TryReadSummaryCount(root, "exp_zones");
        SummaryGuildCount = TryReadSummaryCount(root, "guilds");
        SummaryPartyCount = TryReadSummaryCount(root, "parties");
        SummaryAuctionCount = TryReadSummaryCount(root, "active_auctions");
        SummaryOpenShopCount = TryReadSummaryCount(root, "open_shops");

        ProjectStateText =
            $"Conteudo: {SummaryItemCount} itens, {SummaryNpcTemplateCount} templates NPC, {SummaryNpcLootCount} entradas de loot, {SummaryExpZoneCount} EXP zones.\n" +
            $"Sistemas vivos: {SummaryGuildCount} guilds, {SummaryPartyCount} parties, {SummaryAuctionCount} leiloes ativos, {SummaryOpenShopCount} lojas abertas.";
        data.Dispose();
    }

    [RelayCommand]
    private async Task RefreshAudit()
    {
        AuditLogs.Clear();
        var filter = string.IsNullOrWhiteSpace(AuditFilter) ? null : AuditFilter;
        var (ok, err, doc) = await Php.ListAdminAuditAsync(filter, 300);
        if (ok && doc != null)
        {
            try
            {
                if (doc.RootElement.TryGetProperty("rows", out var rows) && rows.ValueKind == JsonValueKind.Array)
                {
                    foreach (var r in rows.EnumerateArray())
                    {
                        var ts = TryGetIntProp(r, "ts");
                        var created = r.TryGetProperty("created_at", out var c) ? c.GetString() ?? "" : "";
                        AuditLogs.Add(new AuditLogRow
                        {
                            Id = TryGetIntProp(r, "id"),
                            Ts = ts,
                            TimestampLocal = !string.IsNullOrEmpty(created)
                                ? created
                                : (ts > 0
                                    ? DateTimeOffset.FromUnixTimeSeconds(ts).LocalDateTime.ToString("yyyy-MM-dd HH:mm:ss")
                                    : ""),
                            OperatorName = r.TryGetProperty("operator_name", out var on) ? on.GetString() ?? "" : "",
                            Action = r.TryGetProperty("action", out var a) ? a.GetString() ?? "" : "",
                            Details = r.TryGetProperty("details", out var d) ? d.GetString() ?? "" : "",
                        });
                    }
                }
                StatusText = $"Audit MySQL: {AuditLogs.Count} eventos.";
                return;
            }
            finally
            {
                doc.Dispose();
            }
        }

        foreach (var row in Audit.QueryRecent(300, filter))
            AuditLogs.Add(row);
        StatusText = $"Audit local (API offline: {err}): {AuditLogs.Count} eventos.";
    }

    public void ApplyAdminRoleVisibility(string role)
    {
        var r = (role ?? "").Trim().ToLowerInvariant();
        if (r is not "super" and not "ops" and not "content")
            r = "";
        AppConfig.Instance.AdminRole = r;
        TabVisibilitySuper = r == "super" ? Visibility.Visible : Visibility.Collapsed;
        TabVisibilityOps = r is "super" or "ops" ? Visibility.Visible : Visibility.Collapsed;
        TabVisibilityContent = r is "super" or "content" ? Visibility.Visible : Visibility.Collapsed;
        BuildNavRoutes();
    }

}
