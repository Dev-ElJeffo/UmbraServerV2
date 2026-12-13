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

    public ObservableCollection<NpcLootEntryRow> NpcLootEntries { get; } = new();
    public ObservableCollection<ExpZoneRow> ExpZones { get; } = new();
    public ObservableCollection<RefinementConfigRow> RefinementConfigs { get; } = new();
    public ObservableCollection<GuildListRow> GuildRows { get; } = new();
    public ObservableCollection<GuildMemberRow> GuildMembers { get; } = new();
    public ObservableCollection<AuctionAdminRow> AuctionAdminRows { get; } = new();
    public ObservableCollection<MailAdminRow> MailAdminRows { get; } = new();
    public ObservableCollection<MailAttachSlotRow> MailAttachSlots { get; } = new(
        Enumerable.Range(0, 5).Select(i => new MailAttachSlotRow { SlotIndex = i }));

    [ObservableProperty] private string _guildSearch = "";
    [ObservableProperty] private GuildListRow? _selectedGuild;
    [ObservableProperty] private GuildMemberRow? _selectedGuildMember;
    [ObservableProperty] private string _auctionStatusFilter = "active";
    [ObservableProperty] private AuctionAdminRow? _selectedAuction;
    [ObservableProperty] private int _mailToPlayerId;
    [ObservableProperty] private string _mailSubject = "";
    [ObservableProperty] private string _mailBody = "";
    [ObservableProperty] private bool _mailSendToAll;
    [ObservableProperty] private string _mailListFilterSubject = "";
    [ObservableProperty] private int _mailListFilterPlayerId;

    [ObservableProperty] private RefinementConfigRow? _selectedRefinementConfig;
    [ObservableProperty] private string _refinementFormTitle = "Editar nível de refinação";
    [ObservableProperty] private int _refineFormLevel;
    [ObservableProperty] private double _refineFormSuccessPercentage;
    [ObservableProperty] private int _refineFormRequiredItemId;
    [ObservableProperty] private string _refineFormRequiredItemName = "";
    [ObservableProperty] private int _refineFormRequiredItemQuantity = 1;
    [ObservableProperty] private double _refineFormBonusPercentage;
    [ObservableProperty] private double _refineFormStatBonusMultiplier = 1.0;
    [ObservableProperty] private string _refineFormVfxMainHand = "";
    [ObservableProperty] private string _refineFormVfxOffHand = "";
    [ObservableProperty] private string _refineFormVfxHead = "";
    [ObservableProperty] private string _refineFormVfxChest = "";
    [ObservableProperty] private string _refineFormVfxHands = "";
    [ObservableProperty] private string _refineFormVfxLegs = "";
    [ObservableProperty] private string _refineFormVfxFeet = "";
    [ObservableProperty] private double _gameExpMultiplier = 1.0;
    [ObservableProperty] private double _gameDropMultiplier = 1.0;
    [ObservableProperty] private string _gameRatesStatus = "";

    [ObservableProperty] private GmCommandDefinition? _selectedGmCommandDefinition;
    [ObservableProperty] private string _gmCommandHelp = "Selecione um comando para ver descrição, argumentos e exemplo.";
    public ObservableCollection<CommandArgumentValue> GmCommandArgValues { get; } = new();

    [ObservableProperty] private int _newItemUseCooldownMs = 5000;

    [ObservableProperty] private float _newNpcMeshScale = 1f;
    [ObservableProperty] private bool _newNpcIsAttackable = true;
    [ObservableProperty] private float _newNpcInteractionRadius = 300f;
    [ObservableProperty] private float _newNpcCollisionRadius = 45f;
    [ObservableProperty] private float _newNpcNameplateRadius = 2000f;
    [ObservableProperty] private bool _newNpcHasVendor;
    [ObservableProperty] private bool _newNpcHasQuestDialog;
    [ObservableProperty] private string _newNpcDialogTitle = "";
    [ObservableProperty] private string _newNpcDialogText = "";
    [ObservableProperty] private int _newNpcRespawnSeconds = 30;
    [ObservableProperty] private int _newNpcKillExp = 0;
    /// <summary>Trava de loot por conta (chefe): janela em horas, 0 = sem trava (0–720).</summary>
    [ObservableProperty] private int _newNpcLootLockoutHours = 0;
    /// <summary>Loots por conta dentro da janela (1–100).</summary>
    [ObservableProperty] private int _newNpcLootLockoutMaxKills = 1;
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
    [ObservableProperty] private string _newNpcBasicVfxPath = "";
    [ObservableProperty] private string _newNpcBasicHitVfxPath = "";

    [ObservableProperty] private int _selectedLootNpcTemplateId;
    [ObservableProperty] private string _selectedLootNpcTemplateName = "";
    [ObservableProperty] private int _editingLootEntryId;
    [ObservableProperty] private int _lootEntryKind;
    [ObservableProperty] private int _lootItemTemplateId;
    [ObservableProperty] private string _lootItemName = "";
    [ObservableProperty] private double _lootDropChance = 0.25;
    [ObservableProperty] private int _lootMinQty = 1;
    [ObservableProperty] private int _lootMaxQty = 1;
    [ObservableProperty] private bool _lootEnabled = true;
    [ObservableProperty] private int _lootSortOrder;

    [ObservableProperty] private int _editingExpZoneId;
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

    [ObservableProperty] private int _inspectPlayerId;
    [ObservableProperty] private PlayerInspectorSummary _playerInspector = new();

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

    /// <summary>
    /// Depois de gravar no MySQL, manda os reloads às zones autenticadas e devolve um resumo para o
    /// StatusText. Cada comando é confirmado (resposta da zone), não só enviado.
    /// </summary>
    private async Task<string> ReloadZonesAfterEditAsync(params string[] commands)
    {
        var zones = GetAuthenticatedZoneServices();
        var cmdText = string.Join(" + ", commands);
        if (zones.Count == 0)
            return $"Nenhuma zone conectada: vale após {cmdText} ou restart da zone.";
        var ok = 0;
        var fail = new List<string>();
        foreach (var z in zones)
        {
            var zoneOk = true;
            foreach (var cmd in commands)
            {
                var (zok, zmsg) = await AdminHub.SendConfirmedAsync(z, cmd, null, 8000);
                if (!zok) { zoneOk = false; fail.Add($"{z}:{cmd} ({zmsg})"); }
            }
            if (zoneOk) ok++;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "auto_reload", $"{cmdText} zones_ok={ok}/{zones.Count}");
        return $"{cmdText} em {ok}/{zones.Count} zone(s)." +
               (fail.Count > 0 ? $" Sem confirmação: {string.Join(", ", fail)}." : "");
    }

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
        await RefreshExpZonesAsync();
        // A zone guarda as EXP zones em memória (ExpZoneManager) e ainda não tem reload_exp_zones.
        StatusText = $"EXP zone '{ExpZoneName}' salva. Vale após reiniciar a zone {ExpZoneZoneId}.";
    }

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
            ["slot_vfx_json"] = BuildSlotVfxJsonObject(),
        };

        var (ok, err, _) = await Php.UpsertRefinementConfigAsync(payload);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar refinação");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "upsert_refinement_config", $"lvl={RefineFormLevel}");
        StatusText = $"Refinação nível {RefineFormLevel} salva.";
        await RefreshRefinementConfigsAsync();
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

    [RelayCommand]
    private async Task RefreshGameRatesAsync()
    {
        var (ok, err, data) = await Php.GetGameRatesAsync();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao carregar rates");
            return;
        }

        var root = data!.RootElement;
        GameExpMultiplier = TryGetDoubleProp(root, "exp_multiplier");
        GameDropMultiplier = TryGetDoubleProp(root, "drop_multiplier");
        if (GameExpMultiplier <= 0) GameExpMultiplier = 1.0;
        if (GameDropMultiplier <= 0) GameDropMultiplier = 1.0;
        data.Dispose();
        GameRatesStatus = $"Carregado {DateTime.Now:HH:mm:ss}";
        StatusText = $"Rates globais: EXP x{GameExpMultiplier:0.##} | Drop x{GameDropMultiplier:0.##}";
    }

    [RelayCommand]
    private async Task SaveGameRatesAsync()
    {
        if (GameExpMultiplier < 0 || GameDropMultiplier < 0 || GameExpMultiplier > 100 || GameDropMultiplier > 100)
        {
            MessageBox.Show("Multiplicadores devem estar entre 0 e 100.", "Rates globais");
            return;
        }

        var (ok, err, _) = await Php.SetGameRatesAsync(GameExpMultiplier, GameDropMultiplier);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar rates");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "set_game_rates",
            $"exp={GameExpMultiplier};drop={GameDropMultiplier}");

        // Antes: enviava a todas as zones cadastradas sem esperar resposta e dizia "reload enviado"
        // mesmo com o canal caído. Agora conta só o que a zone confirmou.
        var zoneIds = Definitions.Where(d => d.IsZone).Select(d => d.Id).ToList();
        var okZones = 0;
        var fail = new List<string>();
        foreach (var id in zoneIds)
        {
            var (zok, zmsg) = await AdminHub.SendConfirmedAsync(id, "reload_game_rates");
            if (zok) okZones++; else fail.Add($"{id} ({zmsg})");
        }

        GameRatesStatus = $"Salvo {DateTime.Now:HH:mm:ss}: reload aplicado em {okZones}/{zoneIds.Count} zone(s)." +
                          (fail.Count > 0 ? $" Sem confirmação: {string.Join(", ", fail)}. Essas zones usam o valor novo só após reload ou restart." : "");
        StatusText = GameRatesStatus;
    }

    [RelayCommand]
    private async Task InspectPlayerAsync()
    {
        _ = EnsureItemsLoadedAsync(); // seletor do Give
        if (InspectPlayerId <= 0)
        {
            MessageBox.Show("Informe um Player ID válido.", "Player Inspector");
            return;
        }

        var (ok, err, data) = await Php.GetPlayerInspectorAsync(InspectPlayerId);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao inspecionar player");
            return;
        }

        var summary = new PlayerInspectorSummary();
        var root = data!.RootElement;
        if (root.TryGetProperty("player", out var player))
        {
            summary.PlayerId = TryGetIntProp(player, "player_id");
            summary.CharacterName = TryGetStringProp(player, "character_name");
            summary.AccountName = TryGetStringProp(player, "account_username");
            summary.AccountId = TryGetIntProp(player, "account_id");
            summary.Level = TryGetIntProp(player, "level");
            summary.ClassName = TryGetStringProp(player, "class_name");
            summary.ZoneId = TryGetIntProp(player, "zone_id");
            summary.X = TryGetFloatProp(player, "pos_x");
            summary.Y = TryGetFloatProp(player, "pos_y");
            summary.Z = TryGetFloatProp(player, "pos_z");
            summary.Health = TryGetIntProp(player, "health");
            summary.MaxHealth = TryGetIntProp(player, "max_health");
            summary.Mana = TryGetIntProp(player, "mana");
            summary.MaxMana = TryGetIntProp(player, "max_mana");
            summary.Gold = TryGetIntProp(player, "gold");
            summary.Online = TryGetBoolProp(player, "online");
            summary.GuildName = TryGetStringProp(player, "guild_name");
            summary.PartyLabel = TryGetStringProp(player, "party_label");
            summary.InventoryExtraTabs = TryGetIntProp(player, "inventory_extra_tabs");
            var capacity = TryGetIntProp(player, "inventory_capacity");
            summary.InventoryCapacity = capacity <= 0 ? 50 : capacity;
        }

        if (root.TryGetProperty("summary", out var details))
        {
            summary.ActiveQuestCount = TryGetIntProp(details, "active_quest_count");
            summary.CompletedQuestCount = TryGetIntProp(details, "completed_quest_count");
            summary.InventoryCount = TryGetIntProp(details, "inventory_count");
            summary.StorageCount = TryGetIntProp(details, "storage_count");
            summary.ActiveAuctionCount = TryGetIntProp(details, "active_auction_count");
            summary.OpenShopCount = TryGetIntProp(details, "open_shop_count");
        }

        FillInspectorInventory(summary, root);
        FillInspectorQuests(summary, root);
        FillInspectorSocialRows(summary, root);
        FillInspectorEconomy(summary, root);

        PlayerInspector = summary;
        data.Dispose();
        StatusText = $"Player #{summary.PlayerId} carregado em Player Inspector.";
    }

    private PlayerInfo? FindOnlinePlayer(int playerId) =>
        Players.FirstOrDefault(p => p.PlayerId == playerId);

    [RelayCommand]
    private async Task KickInspectedPlayerAsync()
    {
        var online = FindOnlinePlayer(PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId);
        if (online == null)
        {
            MessageBox.Show("Player não está online nas zones autenticadas.", "Kick");
            return;
        }
        await KickPlayerAsync(online);
    }

    [RelayCommand]
    private async Task TeleportInspectedPlayerAsync()
    {
        var online = FindOnlinePlayer(PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId);
        if (online == null)
        {
            MessageBox.Show("Player não está online nas zones autenticadas.", "Teleport");
            return;
        }
        await TeleportPlayerAsync(online);
    }

    [RelayCommand]
    private async Task GiveItemToInspectedPlayerAsync()
    {
        var playerId = PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId;
        if (playerId <= 0)
        {
            MessageBox.Show("Inspecione um player primeiro.", "Give item");
            return;
        }
        var online = FindOnlinePlayer(playerId);
        if (online == null)
        {
            MessageBox.Show("Player precisa estar online para receber item via zone.", "Give item");
            return;
        }
        // Item e quantidade vêm do seletor da própria tela (antes eram dois prompts de ID).
        var itemId = GiveItemTemplateId;
        var qty = GiveItemQuantity;
        if (itemId <= 0 || qty < 1)
        {
            MessageBox.Show("Escolha o item e a quantidade (>= 1) ao lado do botão Give.", "Give item");
            return;
        }
        var itemLabel = Items.FirstOrDefault(i => i.Id == itemId)?.Name ?? $"#{itemId}";
        if (MessageBox.Show($"Dar {qty}x {itemLabel} ao player #{playerId}?", "Give item",
                MessageBoxButton.YesNo, MessageBoxImage.Question) != MessageBoxResult.Yes)
            return;

        var args = new JsonObject
        {
            ["player_id"] = playerId,
            ["item_template_id"] = itemId,
            ["quantity"] = qty
        };
        var (ok, resp) = await AdminHub.SendCommandAndWaitAsync(online.ZoneService, "give_item", args, 5000);
        if (!ok)
        {
            MessageBox.Show("Falha ao enviar give_item (comando pode não existir nesta zone).", "Give item");
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "give_item", $"player={playerId};item={itemId};qty={qty}");
        StatusText = $"Give item {itemId} x{qty} → player #{playerId}";
        await InspectPlayerAsync();
    }

    [RelayCommand]
    private async Task SetInspectedPlayerInventoryTabsAsync()
    {
        var playerId = PlayerInspector.PlayerId > 0 ? PlayerInspector.PlayerId : InspectPlayerId;
        if (playerId <= 0)
        {
            MessageBox.Show("Inspecione um player primeiro.", "Abas da bolsa");
            return;
        }
        var current = PlayerInspector.PlayerId == playerId ? PlayerInspector.InventoryExtraTabs : 0;
        var input = InputPrompt.Show(
            $"Abas extras liberadas (0 = abas 1-2, 1 = até a aba 3, 2 = todas). Atual: {current}",
            "Abas da bolsa", current.ToString());
        if (input == null) return;
        if (!int.TryParse(input, out var tabs) || tabs < 0 || tabs > 2)
        {
            MessageBox.Show("Use 0, 1 ou 2.", "Abas da bolsa");
            return;
        }
        var (ok, err, data) = await Php.SetPlayerInventoryTabsAsync(playerId, tabs);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao alterar abas da bolsa");
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "set_inventory_tabs", $"player={playerId};extra_tabs={tabs}");
        StatusText = $"Player #{playerId}: {50 + tabs * 25} slots na bolsa (o jogo aplica ao recarregar o inventário).";
        await InspectPlayerAsync();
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
                        var ts = r.TryGetProperty("ts", out var t) ? t.GetInt64() : 0;
                        var created = r.TryGetProperty("created_at", out var c) ? c.GetString() ?? "" : "";
                        AuditLogs.Add(new AuditLogRow
                        {
                            Id = r.TryGetProperty("id", out var id) ? id.GetInt64() : 0,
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

    [RelayCommand]
    private async Task RefreshGuildsAsync()
    {
        GuildRows.Clear();
        GuildMembers.Clear();
        SelectedGuild = null;
        var (ok, err, doc) = await Php.ListGuildsAsync(GuildSearch);
        if (!ok || doc == null)
        {
            StatusText = $"Guilds: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("guilds", out var arr))
            {
                foreach (var g in arr.EnumerateArray())
                {
                    GuildRows.Add(new GuildListRow
                    {
                        GuildId = g.GetProperty("guild_id").GetInt32(),
                        GuildName = g.TryGetProperty("guild_name", out var n) ? n.GetString() ?? "" : "",
                        LeaderId = g.TryGetProperty("guild_leader_id", out var l) ? l.GetInt32() : 0,
                        LeaderName = g.TryGetProperty("leader_name", out var ln) ? ln.GetString() ?? "" : "",
                        MemberCount = g.TryGetProperty("member_count", out var mc) ? mc.GetInt32() : 0,
                        MemberLimit = g.TryGetProperty("member_limit", out var ml) ? ml.GetInt32() : 0,
                        GuildLevel = g.TryGetProperty("guild_level", out var gl) ? gl.GetInt32() : 1,
                    });
                }
            }
            StatusText = $"Guilds: {GuildRows.Count}";
        }
        finally { doc.Dispose(); }
    }

    partial void OnSelectedGuildChanged(GuildListRow? value)
    {
        if (value != null)
            _ = LoadGuildDetailAsync(value.GuildId);
    }

    private async Task LoadGuildDetailAsync(int guildId)
    {
        GuildMembers.Clear();
        var (ok, err, doc) = await Php.GetGuildAsync(guildId);
        if (!ok || doc == null)
        {
            StatusText = $"Guild detalhe: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("members", out var arr))
            {
                foreach (var m in arr.EnumerateArray())
                {
                    GuildMembers.Add(new GuildMemberRow
                    {
                        PlayerId = m.GetProperty("player_id").GetInt32(),
                        CharacterName = m.TryGetProperty("character_name", out var n) ? n.GetString() ?? "" : "",
                        MemberRank = m.TryGetProperty("member_rank", out var r) ? r.GetString() ?? "" : "",
                        JoinedAt = m.TryGetProperty("joined_at", out var j) ? j.GetString() ?? "" : "",
                    });
                }
            }
        }
        finally { doc.Dispose(); }
    }

    [RelayCommand]
    private async Task KickSelectedGuildMemberAsync()
    {
        if (SelectedGuild == null || SelectedGuildMember == null) return;
        if (MessageBox.Show($"Expulsar o player {SelectedGuildMember.PlayerId} da guild '{SelectedGuild.GuildName}'?",
                "Confirmar", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.KickGuildMemberAsync(SelectedGuild.GuildId, SelectedGuildMember.PlayerId);
        if (!ok) { MessageBox.Show(err, "Kick guild"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "kick_guild_member",
            $"guild={SelectedGuild.GuildId};player={SelectedGuildMember.PlayerId}");
        await LoadGuildDetailAsync(SelectedGuild.GuildId);
        await RefreshGuildsAsync();
    }

    [RelayCommand]
    private async Task DisbandSelectedGuildAsync()
    {
        if (SelectedGuild == null) return;
        if (MessageBox.Show($"Dissolver guild '{SelectedGuild.GuildName}'?", "Confirmar",
                MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.DisbandGuildAdminAsync(SelectedGuild.GuildId);
        if (!ok) { MessageBox.Show(err, "Disband"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "disband_guild_admin", $"guild={SelectedGuild.GuildId}");
        await RefreshGuildsAsync();
    }

    [RelayCommand]
    private async Task TransferGuildOwnerAsync()
    {
        if (SelectedGuild == null || SelectedGuildMember == null) return;
        var (ok, err, _) = await Php.TransferGuildOwnerAsync(SelectedGuild.GuildId, SelectedGuildMember.PlayerId);
        if (!ok) { MessageBox.Show(err, "Transfer owner"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "transfer_owner_admin",
            $"guild={SelectedGuild.GuildId};leader={SelectedGuildMember.PlayerId}");
        await LoadGuildDetailAsync(SelectedGuild.GuildId);
        await RefreshGuildsAsync();
    }

    [RelayCommand]
    private async Task RefreshAuctionsAdminAsync()
    {
        AuctionAdminRows.Clear();
        var (ok, err, doc) = await Php.ListAuctionsAdminAsync(AuctionStatusFilter);
        if (!ok || doc == null)
        {
            StatusText = $"Auction: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("listings", out var arr))
            {
                foreach (var a in arr.EnumerateArray())
                {
                    AuctionAdminRows.Add(new AuctionAdminRow
                    {
                        ListingId = a.GetProperty("listing_id").GetInt32(),
                        SellerPlayerId = a.TryGetProperty("seller_player_id", out var s) ? s.GetInt32() : 0,
                        SellerName = a.TryGetProperty("seller_name", out var sn) ? sn.GetString() ?? "" : "",
                        ItemName = a.TryGetProperty("item_name", out var inn) ? inn.GetString() ?? "" : "",
                        ItemTemplateId = a.TryGetProperty("item_template_id", out var it) ? it.GetInt32() : 0,
                        Quantity = a.TryGetProperty("quantity", out var q) ? q.GetInt32() : 0,
                        PriceGold = a.TryGetProperty("price_gold", out var p) ? p.GetInt32() : 0,
                        Status = a.TryGetProperty("status", out var st) ? st.GetString() ?? "" : "",
                        ExpiresAt = a.TryGetProperty("expires_at", out var e) ? e.GetString() ?? "" : "",
                    });
                }
            }
            StatusText = $"Auction: {AuctionAdminRows.Count}";
        }
        finally { doc.Dispose(); }
    }

    [RelayCommand]
    private async Task ForceCancelSelectedAuctionAsync()
    {
        if (SelectedAuction == null) return;
        var (ok, err, _) = await Php.ForceCancelAuctionAsync(SelectedAuction.ListingId);
        if (!ok) { MessageBox.Show(err, "Cancel auction"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "force_cancel_auction", $"listing={SelectedAuction.ListingId}");
        await RefreshAuctionsAdminAsync();
    }

    [RelayCommand]
    private async Task ExpireStaleAuctionsAsync()
    {
        var (ok, err, doc) = await Php.ExpireStaleAuctionsAsync();
        if (!ok) { MessageBox.Show(err, "Expire stale"); return; }
        doc?.Dispose();
        Audit.Log(AppConfig.Instance.AdminUsername, "expire_stale_auctions", "ok");
        await RefreshAuctionsAdminAsync();
    }

    [RelayCommand]
    private async Task RefreshMailAdminAsync()
    {
        await EnsureItemsLoadedAsync(); // seletor de item dos anexos
        MailAdminRows.Clear();
        var (ok, err, doc) = await Php.ListMailAdminAsync(MailListFilterPlayerId, MailListFilterSubject);
        if (!ok || doc == null)
        {
            StatusText = $"Mail: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("mails", out var arr))
            {
                foreach (var m in arr.EnumerateArray())
                {
                    MailAdminRows.Add(new MailAdminRow
                    {
                        MailId = m.GetProperty("mail_id").GetInt64(),
                        RecipientPlayerId = m.TryGetProperty("recipient_player_id", out var r) ? r.GetInt32() : 0,
                        ToName = m.TryGetProperty("to_name", out var tn) ? tn.GetString() ?? "" : "",
                        FromName = m.TryGetProperty("from_name", out var fn) ? fn.GetString() ?? "" : "",
                        Subject = m.TryGetProperty("subject", out var s) ? s.GetString() ?? "" : "",
                        AttachmentCount = m.TryGetProperty("attachment_count", out var ac) ? ac.GetInt32() : 0,
                        IsRead = m.TryGetProperty("is_read", out var ir) && ir.GetBoolean(),
                        CreatedAt = m.TryGetProperty("created_at", out var c) ? c.GetString() ?? "" : "",
                    });
                }
            }
            StatusText = $"Mail: {MailAdminRows.Count}";
        }
        finally { doc.Dispose(); }
    }

    private object[] BuildMailAttachmentsPayload()
    {
        var list = new List<object>();
        foreach (var slot in MailAttachSlots)
        {
            var p = slot.ToPayload();
            if (p != null) list.Add(p);
        }
        return list.ToArray();
    }

    [RelayCommand]
    private async Task AdminSendMailAsync()
    {
        if (string.IsNullOrWhiteSpace(MailSubject) || string.IsNullOrWhiteSpace(MailBody))
        {
            MessageBox.Show("Assunto e corpo obrigatórios.", "Mail");
            return;
        }
        var atts = BuildMailAttachmentsPayload();
        if (MailSendToAll)
        {
            if (MessageBox.Show(
                    $"Enviar carta a TODOS os players com {atts.Length} anexo(s)?",
                    "Confirmar envio em massa",
                    MessageBoxButton.YesNo) != MessageBoxResult.Yes)
                return;
            var (ok, err, doc) = await Php.AdminSendMailAllAsync(MailSubject, MailBody, atts);
            if (!ok) { MessageBox.Show(err, "Mail all"); return; }
            var sent = 0;
            if (doc != null)
            {
                if (doc.RootElement.TryGetProperty("sent", out var s)) sent = s.GetInt32();
                doc.Dispose();
            }
            Audit.Log(AppConfig.Instance.AdminUsername, "admin_send_mail_all", $"sent={sent};atts={atts.Length}");
            foreach (var z in GetAuthenticatedZoneServices())
                await AdminHub.SendCommandAsync(z, "flush_mail_notify_queue");
            StatusText = $"Mail enviado a {sent} players.";
        }
        else
        {
            if (MailToPlayerId <= 0)
            {
                MessageBox.Show("Informe to_player_id.", "Mail");
                return;
            }
            var (ok, err, doc) = await Php.AdminSendMailAsync(MailToPlayerId, MailSubject, MailBody, atts);
            if (!ok) { MessageBox.Show(err, "Mail"); return; }
            long mailId = 0;
            if (doc != null)
            {
                if (doc.RootElement.TryGetProperty("mail_id", out var mid)) mailId = mid.GetInt64();
                doc.Dispose();
            }
            Audit.Log(AppConfig.Instance.AdminUsername, "admin_send_mail",
                $"to={MailToPlayerId};mail={mailId};atts={atts.Length}");
            var args = new JsonObject
            {
                ["player_id"] = MailToPlayerId,
                ["mail_id"] = mailId,
                ["from_name"] = "Sistema",
                ["subject"] = MailSubject,
            };
            foreach (var z in GetAuthenticatedZoneServices())
                await AdminHub.SendCommandAsync(z, "notify_mail", args);
            StatusText = $"Mail #{mailId} enviado ao player {MailToPlayerId}.";
        }
        await RefreshMailAdminAsync();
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

    private static void FillInspectorInventory(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.InventoryItems.Clear();
        summary.InventorySummary.Clear();
        if (!root.TryGetProperty("inventory_items", out var list) || list.ValueKind != JsonValueKind.Array)
            return;
        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind != JsonValueKind.Object) continue;
            var item = new InspectorItemRow
            {
                SlotLabel = TryGetStringProp(row, "slot_label"),
                ItemName = TryGetStringProp(row, "item_name"),
                ItemTemplateId = TryGetIntProp(row, "item_template_id"),
                Quantity = TryGetIntProp(row, "quantity"),
            };
            if (string.IsNullOrEmpty(item.ItemName))
                item.ItemName = TryGetStringProp(row, "label");
            if (string.IsNullOrEmpty(item.ItemName))
                item.ItemName = item.SlotLabel;
            if (string.IsNullOrEmpty(item.SlotLabel) && !string.IsNullOrEmpty(item.ItemName))
                item.SlotLabel = item.ItemName;
            summary.InventoryItems.Add(item);
            summary.InventorySummary.Add($"{item.SlotLabel}: {item.ItemName} x{item.Quantity}");
        }
    }

    private static void FillInspectorQuests(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.QuestRows.Clear();
        summary.QuestSummary.Clear();
        if (!root.TryGetProperty("quests", out var list) || list.ValueKind != JsonValueKind.Array)
            return;
        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind != JsonValueKind.Object) continue;
            var q = new InspectorQuestRow
            {
                QuestId = TryGetIntProp(row, "quest_id"),
                Title = TryGetStringProp(row, "quest_title"),
                Status = TryGetStringProp(row, "status"),
            };
            if (string.IsNullOrEmpty(q.Title))
                q.Title = TryGetStringProp(row, "label");
            if (string.IsNullOrEmpty(q.Status) && !string.IsNullOrEmpty(q.Title) && q.Title.StartsWith('['))
            {
                var end = q.Title.IndexOf(']');
                if (end > 1)
                {
                    q.Status = q.Title.Substring(1, end - 1);
                    q.Title = q.Title.Substring(end + 1).Trim();
                }
            }
            summary.QuestRows.Add(q);
            summary.QuestSummary.Add($"{q.Title} [{q.Status}]");
        }
    }

    private static void FillInspectorSocialRows(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.SocialRows.Clear();
        summary.SocialSummary.Clear();
        var partyCount = 0;
        if (root.TryGetProperty("party_members", out var party) && party.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in party.EnumerateArray())
            {
                partyCount++;
                var label = row.ValueKind == JsonValueKind.Object
                    ? (row.TryGetProperty("label", out var l) ? l.GetString() ?? "" : row.GetRawText())
                    : (row.GetString() ?? "");
                summary.SocialRows.Add(new InspectorSocialRow { Kind = "Party", Label = label });
                summary.SocialSummary.Add($"Party: {label}");
            }
        }
        if (partyCount == 0)
        {
            summary.SocialRows.Add(new InspectorSocialRow { Kind = "Party", Label = "(Sem party)" });
            summary.SocialSummary.Add("--- Party ---");
            summary.SocialSummary.Add("(Sem party)");
        }

        var friendCount = 0;
        if (root.TryGetProperty("friends", out var friends) && friends.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in friends.EnumerateArray())
            {
                friendCount++;
                var label = row.ValueKind == JsonValueKind.Object
                    ? (row.TryGetProperty("label", out var l) ? l.GetString() ?? "" : row.GetRawText())
                    : (row.GetString() ?? "");
                summary.SocialRows.Add(new InspectorSocialRow { Kind = "Friend", Label = label });
                summary.SocialSummary.Add($"Friend: {label}");
            }
        }
        if (friendCount == 0)
        {
            summary.SocialRows.Add(new InspectorSocialRow { Kind = "Friend", Label = "(Sem amigos)" });
            summary.SocialSummary.Add("--- Friends ---");
            summary.SocialSummary.Add("(Sem amigos)");
        }
    }

    private static void FillInspectorEconomy(PlayerInspectorSummary summary, JsonElement root)
    {
        summary.EconomyRows.Clear();
        summary.EconomySummary.Clear();
        if (!root.TryGetProperty("economy", out var list) || list.ValueKind != JsonValueKind.Array)
            return;
        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind != JsonValueKind.Object) continue;
            var e = new InspectorEconomyRow
            {
                Kind = TryGetStringProp(row, "kind"),
                Label = TryGetStringProp(row, "label"),
            };
            if (string.IsNullOrEmpty(e.Kind))
                e.Kind = "Info";
            summary.EconomyRows.Add(e);
            summary.EconomySummary.Add(e.Label);
        }
    }

    private static void FillInspectorSocial(ObservableCollection<string> target, JsonElement root)
    {
        target.Clear();
        target.Add("--- Party ---");
        var partyCount = 0;
        if (root.TryGetProperty("party_members", out var party) && party.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in party.EnumerateArray())
            {
                partyCount++;
                if (row.ValueKind == JsonValueKind.Object && row.TryGetProperty("label", out var label))
                    target.Add(label.GetString() ?? "");
                else if (row.ValueKind == JsonValueKind.String)
                    target.Add(row.GetString() ?? "");
            }
        }
        if (partyCount == 0)
            target.Add("(Sem party)");

        target.Add("--- Friends ---");
        var friendCount = 0;
        if (root.TryGetProperty("friends", out var friends) && friends.ValueKind == JsonValueKind.Array)
        {
            foreach (var row in friends.EnumerateArray())
            {
                friendCount++;
                if (row.ValueKind == JsonValueKind.Object && row.TryGetProperty("label", out var label))
                    target.Add(label.GetString() ?? "");
                else if (row.ValueKind == JsonValueKind.String)
                    target.Add(row.GetString() ?? "");
            }
        }
        if (friendCount == 0)
            target.Add("(Sem amigos)");
    }

    [RelayCommand]
    private async Task DespawnNpcInstanceAsync(NpcInstanceRow? row)
    {
        if (row == null)
            return;

        var zoneServiceId = $"zone_{row.ZoneId}";
        var args = new JsonObject { ["npc_instance_id"] = row.InstanceId };
        var (ok, resp) = await AdminHub.SendCommandAndWaitAsync(zoneServiceId, "despawn_npc_instance", args, 5000);
        if (!ok || resp == null || !resp.Value.TryGetProperty("success", out var success) || !success.GetBoolean())
        {
            MessageBox.Show($"Falha ao despawnar a instância #{row.InstanceId} em runtime.", "Despawning NPC");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "despawn_npc_instance", row.InstanceId.ToString());
        StatusText = $"Instância #{row.InstanceId} removida do runtime.";
        await RefreshNpcInstancesAsync();
    }

    private static int TryReadSummaryCount(JsonElement root, string key)
    {
        if (!root.TryGetProperty(key, out var node))
            return 0;
        if (node.ValueKind == JsonValueKind.Number)
            return node.GetInt32();
        if (node.ValueKind == JsonValueKind.Object && node.TryGetProperty("count", out var count))
            return count.GetInt32();
        return 0;
    }

    private static void FillInspectorSection(ObservableCollection<string> target, JsonElement root, string propertyName, string labelProperty)
    {
        target.Clear();
        if (!root.TryGetProperty(propertyName, out var list) || list.ValueKind != JsonValueKind.Array)
            return;

        foreach (var row in list.EnumerateArray())
        {
            if (row.ValueKind == JsonValueKind.String)
            {
                target.Add(row.GetString() ?? "");
                continue;
            }

            if (row.ValueKind == JsonValueKind.Object)
            {
                if (row.TryGetProperty(labelProperty, out var label))
                    target.Add(label.GetString() ?? "");
                else
                    target.Add(row.GetRawText());
            }
        }
    }
}
