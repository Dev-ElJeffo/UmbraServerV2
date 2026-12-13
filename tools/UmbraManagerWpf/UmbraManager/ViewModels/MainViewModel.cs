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

public partial class MainViewModel : ObservableObject, IDisposable
{
    private readonly DispatcherTimer _pollTimer = new();
    private readonly DispatcherTimer _playersTimer = new();
    private readonly Dictionary<string, string> _serviceStats = new();
    private readonly Dictionary<string, List<(DateTime, double)>> _cpuSeries = new();
    private DateTime _statusStickyUntilUtc = DateTime.MinValue;

    public ObservableCollection<ServerRow> Servers { get; } = new();
    public ObservableCollection<ZoneInfo> Zones { get; } = new();
    public ObservableCollection<PlayerInfo> Players { get; } = new();
    public ObservableCollection<string> GmOutput { get; } = new();
    [ObservableProperty] private string _gmOutputText = "";
    public ObservableCollection<string> AllLogs { get; } = new();
    public ObservableCollection<ScheduledTaskItem> ScheduledTasks { get; } = new();
    public ObservableCollection<ISeries> CpuChartSeries { get; } = new();

    // Gráfico de CPU no tema escuro (eixos, grade e legenda legíveis).
    private static readonly SKColor ChartLabel = new(0xA8, 0x9D, 0x90);
    private static readonly SKColor ChartGrid = new(0x3B, 0x31, 0x34);
    private static readonly SKColor[] ChartPalette =
    {
        new(0xC9, 0xA2, 0x4D), new(0x5B, 0x8D, 0xBE), new(0x5F, 0xA8, 0x5A),
        new(0xC2, 0x45, 0x3F), new(0x9C, 0x6A, 0xC9), new(0x4F, 0xB3, 0xB0), new(0xD9, 0x84, 0x41),
    };
    public Axis[] CpuXAxes { get; } =
    {
        new Axis { LabelsPaint = new SolidColorPaint(ChartLabel), TextSize = 11, ShowSeparatorLines = false, Name = null },
    };
    public Axis[] CpuYAxes { get; } =
    {
        new Axis
        {
            LabelsPaint = new SolidColorPaint(ChartLabel), TextSize = 11, MinLimit = 0,
            SeparatorsPaint = new SolidColorPaint(ChartGrid) { StrokeThickness = 1 },
            Labeler = v => $"{v:0}%",
        },
    };
    public SolidColorPaint CpuLegendPaint { get; } = new(ChartLabel);
    public ObservableCollection<DashboardCard> DashboardCards { get; } = new();
    public ObservableCollection<AccountRow> Accounts { get; } = new();
    public ObservableCollection<ItemRow> Items { get; } = new();
    public ObservableCollection<NpcTemplateRow> NpcTemplates { get; } = new();
    public ObservableCollection<NpcInstanceRow> NpcInstances { get; } = new();
    public ObservableCollection<LogTabViewModel> LogTabs { get; } = new();
    public ItemsViewModel ItemsFeature { get; private set; } = null!;
    public SkillsViewModel SkillsFeature { get; private set; } = null!;
    public NpcSkillsViewModel NpcSkillsFeature { get; private set; } = null!;
    public NpcContentViewModel NpcContentFeature { get; private set; } = null!;
    public OperationsViewModel OperationsFeature { get; private set; } = null!;
    public AdminHubViewModel AdminHubFeature { get; private set; } = null!;
    public SystemViewModel SystemFeature { get; private set; } = null!;
    public AuditViewModel AuditFeature { get; private set; } = null!;
    public GmConsoleViewModel GmConsoleFeature { get; private set; } = null!;
    public PlayerInspectorViewModel PlayerInspectorFeature { get; private set; } = null!;

    [ObservableProperty] private PlayerInfo? _selectedPlayer;
    [ObservableProperty] private string _auditFilter = "";
    public ObservableCollection<AuditLogRow> AuditLogs { get; } = new();

    [ObservableProperty] private Visibility _tabVisibilityOps = Visibility.Collapsed;
    [ObservableProperty] private Visibility _tabVisibilityContent = Visibility.Collapsed;
    [ObservableProperty] private Visibility _tabVisibilitySuper = Visibility.Collapsed;

    [ObservableProperty] private string _statusText = "Pronto";
    [ObservableProperty] private int _totalPlayers;
    [ObservableProperty] private int _activeZones;
    [ObservableProperty] private string _logFilter = "ALL";
    [ObservableProperty] private string _configJson = "";
    [ObservableProperty] private string _configStatus = "";
    [ObservableProperty] private string _gmInput = "";
    [ObservableProperty] private string _selectedGmService = "auth";
    [ObservableProperty] private string _accountsJson = "";
    [ObservableProperty] private string _itemsJson = "";
    [ObservableProperty] private string _logSearch = "";
    [ObservableProperty] private string _newItemName = "";
    [ObservableProperty] private string _newItemType = "weapon";
    [ObservableProperty] private string _newItemSubtype = "";
    [ObservableProperty] private string _newItemDescription = "";
    [ObservableProperty] private string _newItemRarity = "common";
    [ObservableProperty] private string _newItemSlot = "none";
    [ObservableProperty] private string _newItemCategory = "misc";
    [ObservableProperty] private string _newItemIconPath = "";
    [ObservableProperty] private string _newItemSkeletalMeshPath = "";
    [ObservableProperty] private int _newItemRequiredLevel = 1;
    [ObservableProperty] private int _newItemMaxStack = 1;
    [ObservableProperty] private int _newItemValue = 0;
    [ObservableProperty] private double _newItemWeight = 0.0;
    [ObservableProperty] private bool _newItemTradeable = true;
    [ObservableProperty] private bool _newItemCanBeRefined = false;
    [ObservableProperty] private string _newItemStatsJson = "{}";
    [ObservableProperty] private string _itemFilterText = "";
    [ObservableProperty] private string _itemFilterType = "";
    [ObservableProperty] private string _itemFilterRarity = "";
    [ObservableProperty] private string _banReason = "Violação de regras";
    [ObservableProperty] private int _editingItemId; // 0 = modo "novo", >0 = editando

    [ObservableProperty] private int _editingNpcTemplateId;
    [ObservableProperty] private long _editingNpcInstanceId;
    [ObservableProperty] private string _newNpcName = "";
    [ObservableProperty] private int _newNpcLevel = 1;
    [ObservableProperty] private int _newNpcMaxHealth = 5000;
    [ObservableProperty] private int _newNpcMaxMana = 1000;
    [ObservableProperty] private int _newNpcStrength = 20;
    [ObservableProperty] private int _newNpcDexterity = 20;
    [ObservableProperty] private int _newNpcVitality = 20;
    [ObservableProperty] private int _newNpcIntelligence = 20;
    [ObservableProperty] private int _newNpcLuck = 20;
    [ObservableProperty] private int _newNpcPhysicalAttack = 120;
    [ObservableProperty] private int _newNpcMagicAttack = 80;
    [ObservableProperty] private string _newNpcDamageType = "PHYSICAL";
    [ObservableProperty] private int _newNpcBasicPowerCoef = 100;
    [ObservableProperty] private int _newNpcPhysicalDefense = 80;

    public string[] NpcDamageTypeOptions { get; } = ["PHYSICAL", "MAGIC", "TRUE"];
    [ObservableProperty] private int _newNpcMagicDefense = 80;
    [ObservableProperty] private int _newNpcAccuracy = 100;
    [ObservableProperty] private int _newNpcDodge = 20;
    [ObservableProperty] private int _newNpcCritical = 5;
    [ObservableProperty] private int _newNpcCriticalResistance = 5;
    [ObservableProperty] private int _newNpcDoubleAttackRate = 5;
    [ObservableProperty] private int _newNpcDoubleAttackResistance = 5;
    /// <summary>R5: resistências de CC do template (0–100) e imunidade de chefe.</summary>
    [ObservableProperty] private int _newNpcStunResist;
    [ObservableProperty] private int _newNpcSilenceResist;
    [ObservableProperty] private int _newNpcRootResist;
    [ObservableProperty] private int _newNpcSlowResist;
    [ObservableProperty] private bool _newNpcCcImmune;
    [ObservableProperty] private string _newNpcSkeletalMeshPath = "";
    [ObservableProperty] private string _newNpcAnimBlueprintPath = "";
    [ObservableProperty] private string _newNpcAnimAttacksCsv = "";
    [ObservableProperty] private string _newNpcAnimHitsCsv = "";
    [ObservableProperty] private string _newNpcAnimDeathPath = "";
    [ObservableProperty] private string _newNpcAnimSkillPath = "";
    [ObservableProperty] private string _newNpcAnimIdlePath = "";
    [ObservableProperty] private string _newNpcAnimWalkPath = "";
    [ObservableProperty] private string _newNpcAnimWalkFwdPath = "";
    [ObservableProperty] private string _newNpcAnimWalkBwdPath = "";
    [ObservableProperty] private string _newNpcAnimWalkLeftPath = "";
    [ObservableProperty] private string _newNpcAnimWalkRightPath = "";
    [ObservableProperty] private string _newNpcAnimRunFwdPath = "";
    [ObservableProperty] private string _newNpcAnimRunBwdPath = "";
    [ObservableProperty] private string _newNpcAnimRunLeftPath = "";
    [ObservableProperty] private string _newNpcAnimRunRightPath = "";
    [ObservableProperty] private string _newNpcAnimCastsCsv = "";
    [ObservableProperty] private string _newNpcAnimBuffsCsv = "";
    [ObservableProperty] private int _newNpcAnimDeathMs = 1500;
    [ObservableProperty] private string _newNpcRightHandMeshPath = "";
    [ObservableProperty] private string _newNpcLeftHandMeshPath = "";
    [ObservableProperty] private float _newNpcRightHandRelX;
    [ObservableProperty] private float _newNpcRightHandRelY;
    [ObservableProperty] private float _newNpcRightHandRelZ;
    [ObservableProperty] private float _newNpcRightHandRelRotX;
    [ObservableProperty] private float _newNpcRightHandRelRotY;
    [ObservableProperty] private float _newNpcRightHandRelRotZ;
    [ObservableProperty] private float _newNpcRightHandRelScale = 1f;
    [ObservableProperty] private float _newNpcLeftHandRelX;
    [ObservableProperty] private float _newNpcLeftHandRelY;
    [ObservableProperty] private float _newNpcLeftHandRelZ;
    [ObservableProperty] private float _newNpcLeftHandRelRotX;
    [ObservableProperty] private float _newNpcLeftHandRelRotY;
    [ObservableProperty] private float _newNpcLeftHandRelRotZ;
    [ObservableProperty] private float _newNpcLeftHandRelScale = 1f;
    [ObservableProperty] private int _spawnZoneId = 0;
    [ObservableProperty] private float _spawnPosX = 1000;
    [ObservableProperty] private float _spawnPosY = 0;
    [ObservableProperty] private float _spawnPosZ = 200;
    [ObservableProperty] private float _spawnYaw = 0;
    [ObservableProperty] private NpcTemplateRow? _selectedNpcTemplate;
    [ObservableProperty] private NpcInstanceRow? _selectedNpcInstance;
    [ObservableProperty] private int _instanceZoneFilter;

    public string ItemFormTitle => EditingItemId > 0 ? $"Editar item #{EditingItemId}" : "Novo item";
    public string ItemFormSubtitle => EditingItemId > 0
        ? "Os campos abaixo refletem o item selecionado. Concluir atualizará o template existente no backend admin."
        : "Preencha os campos para criar um novo template em item_templates.";
    public string ItemSaveButtonText => EditingItemId > 0 ? "Salvar item" : "Criar item";

    partial void OnEditingItemIdChanged(int value)
    {
        OnPropertyChanged(nameof(ItemFormTitle));
        OnPropertyChanged(nameof(ItemFormSubtitle));
        OnPropertyChanged(nameof(ItemSaveButtonText));
    }

    public string NpcFormTitle => EditingNpcTemplateId > 0 ? $"Editar NPC template #{EditingNpcTemplateId}" : "Novo template NPC";
    public string NpcSaveButtonText => EditingNpcTemplateId > 0 ? "Salvar template" : "Criar template";

    partial void OnSelectedNpcTemplateChanged(NpcTemplateRow? oldValue, NpcTemplateRow? newValue)
    {
        if (_revertingSelection) return;
        if (newValue == null)
        {
            OnPropertyChanged(nameof(SpawnTemplateLabel));
            return;
        }
        if (!ConfirmDiscardChanges("npc"))
        {
            RevertSelection(() => SelectedNpcTemplate = oldValue);
            return;
        }
        LoadNpcTemplateFromRow(newValue);
        MarkEditorClean("npc");
        QueueBossConfigLoad(newValue);  // etapa 5b: sub-aba Chefe
        SelectedLootNpcTemplateId = newValue.Id;
        SelectedLootNpcTemplateName = newValue.Name;
        OnPropertyChanged(nameof(LootTargetLabel));
        OnPropertyChanged(nameof(SpawnTemplateLabel));
        OnPropertyChanged(nameof(VendorTargetLabel));
        OnPropertyChanged(nameof(QuestTargetLabel));
        OnPropertyChanged(nameof(CanEditNpcVendorStock));
        OnPropertyChanged(nameof(CanEditNpcQuests));
        _ = RefreshVendorAndQuestsForSelectedTemplateAsync();
        _ = RefreshNpcTemplateSkillsAsync();
        if (NpcSkills.Count == 0)
            _ = RefreshNpcSkillsAsync();
    }

    partial void OnEditingNpcTemplateIdChanged(int value)
    {
        OnPropertyChanged(nameof(NpcFormTitle));
        OnPropertyChanged(nameof(NpcSaveButtonText));
        OnPropertyChanged(nameof(SpawnTemplateLabel));
        OnPropertyChanged(nameof(VendorTargetLabel));
        OnPropertyChanged(nameof(QuestTargetLabel));
        OnPropertyChanged(nameof(CanEditNpcVendorStock));
        OnPropertyChanged(nameof(CanEditNpcQuests));
        OnPropertyChanged(nameof(VendorTabHint));
        OnPropertyChanged(nameof(QuestTabHint));
    }

    partial void OnSelectedNpcInstanceChanged(NpcInstanceRow? value)
    {
        if (value == null) return;
        EditingNpcInstanceId = value.InstanceId;
        SpawnZoneId = value.ZoneId;
        SpawnPosX = value.PosX;
        SpawnPosY = value.PosY;
        SpawnPosZ = value.PosZ;
        SpawnYaw = value.Yaw;
        StatusText = $"Instância #{value.InstanceId} selecionada — altere X/Y/Z e clique Atualizar posição.";
        OnPropertyChanged(nameof(EditingNpcInstanceLabel));
        LoadNpcInstanceLinkForm(value);
    }

    partial void OnEditingNpcInstanceIdChanged(long value) =>
        OnPropertyChanged(nameof(EditingNpcInstanceLabel));

    public string EditingNpcInstanceLabel =>
        EditingNpcInstanceId > 0
            ? $"Instância em edição: #{EditingNpcInstanceId} (só para Atualizar posição)"
            : "Nenhuma instância — OK para Criar nova instância a partir do template";

    public string SpawnTemplateLabel
    {
        get
        {
            var id = ResolveNpcTemplateIdForSpawn();
            if (id <= 0)
                return "Template para criar: (nenhum — selecione na lista à esquerda)";
            var name = SelectedNpcTemplate?.Id == id
                ? SelectedNpcTemplate.Name
                : (NpcTemplates.FirstOrDefault(t => t.Id == id)?.Name ?? NewNpcName);
            return $"Template para criar: #{id} {name}";
        }
    }

    public IReadOnlyList<string> ItemTypes { get; } = new[] { "weapon", "armor", "consumable", "material", "quest", "misc" };
    public IReadOnlyList<string> ItemRarities { get; } = new[] { "common", "uncommon", "rare", "epic", "legendary" };
    public IReadOnlyList<string> ItemEquipmentSlots { get; } = new[] {
        "none", "head", "chest", "legs", "feet", "hands", "main_hand", "off_hand",
        "ring", "amulet", "necklace", "earring", "bracelet", "mount", "belt" };

    /// <summary>Slot de equipamento do item (valor gravado + rótulo do jogo).</summary>
    public IReadOnlyList<Models.ItemSlotOption> ItemEquipmentSlotOptions { get; } = new Models.ItemSlotOption[] {
        new("none", "Nenhum"), new("head", "Elmo"), new("chest", "Peitoral (tronco inteiro)"),
        new("hands", "Luvas"), new("feet", "Botas"), new("legs", "Pernas"),
        new("main_hand", "Mão principal"), new("off_hand", "Mão secundária"),
        new("ring", "Anel"), new("amulet", "Amuleto"), new("necklace", "Colar"),
        new("earring", "Brinco"), new("bracelet", "Bracelete"), new("mount", "Montaria"),
        new("belt", "Cinto") };
    public IReadOnlyList<string> ItemCategories { get; } = new[] { "equipment", "consumable", "material", "upgrade", "quest", "misc" };

    /// <summary>Subtipos sugeridos por tipo. O backend não valida — é só guia.</summary>
    private static readonly Dictionary<string, string[]> SubtypeByType = new()
    {
        ["weapon"]     = new[] { "axe", "cestus", "scythe", "dagger", "sword", "staff", "mace", "hammer", "bow", "crossbow", "wand", "polearm", "spear", "shield", "fist" },
        ["armor"]      = new[] { "helmet", "chest", "legs", "boots", "gloves", "cloak", "belt", "ring", "amulet", "earring", "bracelet" },
        ["consumable"] = new[] { "potion", "elixir", "scroll", "food", "drink", "bandage", "stone" },
        ["material"]   = new[] { "metal", "cloth", "leather", "wood", "gem", "ore", "herb", "essence", "shard", "dust", "enchant_crystal", "enchant_extractor" },
        ["quest"]      = new[] { "key", "document", "token", "relic" },
        ["misc"]       = new[] { "misc", "currency", "tool", "lockpick", "container" }
    };

    public ObservableCollection<string> ItemSubtypes { get; } = new();

    /// <summary>Atualiza ItemSubtypes quando o tipo muda.</summary>
    partial void OnNewItemTypeChanged(string value)
    {
        ItemSubtypes.Clear();
        if (SubtypeByType.TryGetValue(value ?? "", out var list))
            foreach (var s in list) ItemSubtypes.Add(s);
        // Se o subtipo atual não está na lista, escolhe o primeiro
        if (!string.IsNullOrEmpty(NewItemSubtype) && !ItemSubtypes.Contains(NewItemSubtype))
            NewItemSubtype = ItemSubtypes.FirstOrDefault() ?? "";
        else if (string.IsNullOrEmpty(NewItemSubtype))
            NewItemSubtype = ItemSubtypes.FirstOrDefault() ?? "";
        OnPropertyChanged(nameof(ItemDesignerSummary));
    }

    public Dictionary<string, ObservableCollection<string>> LogLines { get; } = new();
    public List<string> GmHistory { get; } = new();
    public int GmHistoryIndex { get; set; } = -1;

    public AdminChannelHub AdminHub { get; }
    public ProcessManagerService ProcessManager { get; }
    public LogTailerService LogTailer { get; }
    public MetricsStore Metrics { get; }
    public AuditLogService Audit { get; }
    public SchedulerService Scheduler { get; }
    public PhpAdminClient Php { get; }

    /// <summary>Serviços conhecidos. Cresce em runtime (canais novos): troca a lista inteira, nunca altera a atual.</summary>
    public IReadOnlyList<ServiceDefinition> Definitions { get; private set; }

    public MainViewModel()
        : this(
            AppConfig.Instance,
            new AdminChannelHub(AppConfig.Instance.AdminSecret),
            new ProcessManagerService(AppConfig.Instance.BuildDirectory),
            new LogTailerService(),
            new MetricsStore(),
            new AuditLogService(),
            new SchedulerService(),
            new PhpAdminClient())
    {
    }

    public MainViewModel(
        AppConfig config,
        AdminChannelHub adminHub,
        ProcessManagerService processManager,
        LogTailerService logTailer,
        MetricsStore metrics,
        AuditLogService audit,
        SchedulerService scheduler,
        PhpAdminClient php)
    {
        if (string.IsNullOrEmpty(config.ManagerConfigPath))
            config.Load();
        Definitions = config.GetServiceDefinitions().ToList();
        // Combo de override visual por classe acompanha a lista de classes carregada.
        GameClasses.CollectionChanged += (_, _) => RefreshVisualOverrideClassOptions();

        if (Definitions.Count == 0)
        {
            var msg = string.IsNullOrEmpty(config.ManagerConfigPath)
                ? "Nenhum config/manager.json encontrado.\n\nProcurado a partir de:\n" +
                  AppContext.BaseDirectory +
                  "\n\nCopie config/manager.json (ou .example) para uma das pastas pai, ou para a pasta do exe."
                : $"manager.json carregado: {config.ManagerConfigPath}\n" +
                  $"server.json: {config.AbsolutePath(config.ConfigPath)}\n\n" +
                  "Mas nenhum serviço foi reconhecido. Verifique se server.json contém os blocos auth/world/zone/chat/gateway.";
            StatusText = "Sem serviços — abra o Config para mais detalhes.";
            ConfigStatus = msg;
        }
        else
        {
            StatusText = $"Carregado: {config.ManagerConfigPath}";
        }

        AdminHub = adminHub;
        ProcessManager = processManager;
        LogTailer = logTailer;
        Metrics = metrics;
        Audit = audit;
        Scheduler = scheduler;
        Php = php;
        Php.Configure(config.PhpApiBase, config.AdminUsername, config.AdminToken);
        Audit.AttachPhpClient(Php);
        ItemsFeature = new ItemsViewModel(this);
        SkillsFeature = new SkillsViewModel(this);
        NpcSkillsFeature = new NpcSkillsViewModel(this);
        NpcContentFeature = new NpcContentViewModel(this);
        OperationsFeature = new OperationsViewModel(this);
        AdminHubFeature = new AdminHubViewModel(this);
        SystemFeature = new SystemViewModel(this);
        AuditFeature = new AuditViewModel(this);
        GmConsoleFeature = new GmConsoleViewModel(this);
        PlayerInspectorFeature = new PlayerInspectorViewModel(this);

        foreach (var def in Definitions)
            RegisterServiceRow(def);

        if (Definitions.Count > 0) SelectedGmService = Definitions[0].Id;

        var configPath = AppConfig.Instance.AbsolutePath(AppConfig.Instance.ConfigPath);
        if (File.Exists(configPath)) ConfigJson = File.ReadAllText(configPath);
        try { ConfigModel = ServerConfigModel.FromJson(ConfigJson); } catch { ConfigModel = new ServerConfigModel(); }
        ConfigPreviewJson = MaskSecretsForPreview(ConfigJson);
        LoadItemStatFields("{}");
        BuildNavRoutes();
        RestorePersistedScheduler();

        AdminHub.ResponseReceived += OnAdminResponse;
        // Não floodar o GM Console com erros transitórios de reconexão.
        // O AdminState do card/server-row já mostra o último erro de forma estável.
        AdminHub.ClientError += (id, err) =>
        {
            var dispatcher = Application.Current?.Dispatcher;
            if (dispatcher == null) return;
            dispatcher.BeginInvoke(() => SetStickyStatus($"[{id}] {err}", 20));
        };
        AdminHub.ClientDisconnected += id => OnUi(() =>
        {
            // Quando o socket admin cai, atualiza UI imediatamente
            RefreshServerRows();
            _ = PollPlayersAsync();
        });
        AdminHub.ClientConnected += id => OnUi(RefreshServerRows);

        // Inicializa lista de subtipos com base no tipo padrão
        OnNewItemTypeChanged(NewItemType);
        EnsureItemAllowedClassOptions();
        ProcessManager.ServiceStateChanged += (_, _) => OnUi(RefreshServerRows);
        ProcessManager.ServiceCrashed += (id, code) => OnUi(() =>
        {
            StatusText = $"{id} encerrou inesperadamente (exit {code})";
            RefreshServerRows();
        });
        LogTailer.LineAppended += (id, line) => OnUi(() => AppendLog(id, line));
        Scheduler.TaskExecuted += (id, desc, ok, result) => OnUi(() =>
        {
            StatusText = $"Scheduler: {id} — {(ok ? "OK" : "FALHOU")}";
            var task = ScheduledTasks.FirstOrDefault(t => t.Id == id);
            if (task != null)
            {
                task.LastRun = DateTime.UtcNow;
                task.LastResult = result.Length > 80 ? result[..80] + "…" : result;
                task.RunCount++;
                task.NextRun = Scheduler.GetNextRun(id) ?? DateTime.UtcNow.AddMinutes(task.IntervalMinutes);
            }
            Audit.Log(AppConfig.Instance.AdminUsername, "scheduler_run", $"{id} ok={ok} {result}");
        });

        _pollTimer.Interval = TimeSpan.FromMilliseconds(AppConfig.Instance.PollIntervalMs);
        _pollTimer.Tick += (_, _) => _ = PollStatsAsync();
        _playersTimer.Interval = TimeSpan.FromMilliseconds(AppConfig.Instance.PlayersPollMs);
        _playersTimer.Tick += (_, _) => _ = PollPlayersAsync();
    }

    private bool _runtimeStarted;
    private bool _isDisposed;

    public void StartRuntime()
    {
        if (_isDisposed || _runtimeStarted) return;
        _runtimeStarted = true;
        _ = InitAsync();
    }

    private async Task InitAsync()
    {
        if (_isDisposed) return;
        await AdminHub.ConnectAllAsync(Definitions);
        if (_isDisposed) return;
        await AdminHub.SendCommandAsync("auth", "ping");
        if (_isDisposed) return;
        // Canais desta máquina já de pé (abertos em outra sessão do Manager) só entravam na lista ao
        // abrir a tela Canais: sem isso o admin deles não conectava (broadcast/mail/reload só na zone_0).
        try { await RefreshGameServersAsync(); } catch { /* opcional: a tela Canais tenta de novo */ }
        if (_isDisposed) return;
        _pollTimer.Start();
        _playersTimer.Start();
        await RefreshGameClassesAsync();
        if (_isDisposed) return;
        EnsureItemAllowedClassOptions();
        if (TabVisibilitySuper == Visibility.Visible)
            await RefreshAccountsAsync();
        if (_isDisposed) return;
        if (TabVisibilityContent == Visibility.Visible)
        {
            await RefreshItemsAsync();
            if (_isDisposed) return;
            await RefreshSkillsAsync();
            if (_isDisposed) return;
            await RefreshNpcTemplatesAsync();
            if (_isDisposed) return;
            await RefreshNpcInstancesAsync();
            if (_isDisposed) return;
            await RefreshExpZonesAsync();
            if (_isDisposed) return;
            await RefreshRefinementConfigsAsync();
            if (_isDisposed) return;
            await RefreshEnchantConfigAsync();
        }
        if (_isDisposed) return;
        if (TabVisibilitySuper == Visibility.Visible)
        {
            await RefreshGameRatesAsync();
            if (_isDisposed) return;
            await RefreshPvpSettingsAsync();
            if (_isDisposed) return;
            await RefreshCombatFormulasAsync();
        }
        if (_isDisposed) return;
        await RefreshProjectStateAsync();
        if (!_isDisposed)
            await RefreshAudit();
    }

    /// <summary>
    /// Executa na thread da UI vinda de eventos de rede/processo/log. Ignora se o app está fechando
    /// (antes: NullReferenceException em Application.Current ao fechar). wait=false usa BeginInvoke e
    /// não segura a thread de rede; wait=true só quando o argumento morre ao fim do evento (JsonElement).
    /// </summary>
    private static void OnUi(Action action, bool wait = false)
    {
        var dispatcher = Application.Current?.Dispatcher;
        if (dispatcher == null || dispatcher.HasShutdownStarted) return;
        if (dispatcher.CheckAccess()) { action(); return; }
        if (wait) dispatcher.Invoke(action);
        else dispatcher.BeginInvoke(action);
    }

    private void OnAdminResponse(string serviceId, string cmd, JsonElement json)
    {
        // wait: o JsonElement pertence a um JsonDocument liberado quando o evento retorna.
        OnUi(wait: true, action: () =>
        {
            if (!json.TryGetProperty("success", out var ok) || !ok.GetBoolean())
            {
                var err = json.TryGetProperty("error", out var e) ? e.GetString() : "erro";
                AppendGm($"[{serviceId}] {cmd} FALHOU: {err}");
                return;
            }

            if (!json.TryGetProperty("data", out var data)) return;

            // Comandos automáticos do polling: tratam dado e NÃO poluem o GM Console
            if (cmd == "stats" && !_lastUserCmd.Contains((serviceId, cmd)))
            {
                var cpu = data.TryGetProperty("cpu_pct", out var c) ? c.GetDouble() : 0;
                var mem = data.TryGetProperty("mem_mb", out var m) ? m.GetDouble() : 0;
                var up = data.TryGetProperty("uptime_s", out var u) ? u.GetInt32() : 0;
                Metrics.RecordMetric(serviceId, cpu, mem, up);
                _serviceStats[serviceId] = $"CPU {cpu:F1}% | RAM {mem:F0} MB | Up {up}s";
                UpdateCpuChart(serviceId, cpu);

                var card = DashboardCards.FirstOrDefault(c2 => c2.ServiceId == serviceId);
                if (card != null)
                {
                    card.CpuPct = cpu;
                    card.MemMb = mem;
                    card.UptimeSec = up;
                }
                return;
            }
            if (cmd == "players" && !_lastUserCmd.Contains((serviceId, cmd)))
            {
                RefreshPlayersFromZone(serviceId, data);
                return;
            }
            if (cmd == "zone_info" && !_lastUserCmd.Contains((serviceId, cmd)))
            {
                UpdateZoneInfo(serviceId, data);
                return;
            }

            // Resposta de comando enviado pelo GM Console: mostra o JSON
            _lastUserCmd.Remove((serviceId, cmd));
            AppendGm($"[{serviceId}] {cmd} OK:");
            var pretty = PrettyJson(data);
            if (pretty.Length > 12000)
                pretty = pretty[..12000] + $"\n… (truncado, total {pretty.Length} chars — use Copiar se necessário)";
            AppendGm(pretty);
        });
    }

    private static string PrettyJson(JsonElement el)
    {
        try
        {
            using var ms = new System.IO.MemoryStream();
            using var w = new Utf8JsonWriter(ms, new JsonWriterOptions { Indented = true });
            el.WriteTo(w);
            w.Flush();
            return System.Text.Encoding.UTF8.GetString(ms.ToArray());
        }
        catch { return el.GetRawText(); }
    }

    /// <summary>Marcadores para distinguir comandos enviados pelo GM Console dos do polling.</summary>
    private readonly HashSet<(string, string)> _lastUserCmd = new();

    private void UpdateZoneInfo(string serviceId, JsonElement data)
    {
        var zone = Zones.FirstOrDefault(z => z.ServiceId == serviceId);
        if (zone == null) return; // Nunca cria zone aqui — Definitions é a fonte
        zone.ZoneId = data.TryGetProperty("zone_id", out var zid) ? zid.GetInt32() : zone.ZoneId;
        if (data.TryGetProperty("port", out var p)) zone.Port = (ushort)p.GetInt32();
        zone.PlayersOnline = data.TryGetProperty("players_online", out var po) ? po.GetInt32() : 0;
        if (data.TryGetProperty("running", out var r)) zone.Online = TryGetBool(r);
    }

    private static bool TryGetBool(JsonElement v) => v.ValueKind switch
    {
        JsonValueKind.True => true,
        JsonValueKind.False => false,
        JsonValueKind.Number => v.TryGetInt32(out var n) ? n != 0 : v.GetDouble() != 0,
        JsonValueKind.String => v.GetString() == "1" || string.Equals(v.GetString(), "true", StringComparison.OrdinalIgnoreCase),
        _ => false
    };

    private static bool TryGetBoolProp(JsonElement obj, string prop) =>
        obj.TryGetProperty(prop, out var v) && TryGetBool(v);

    private static int TryGetIntProp(JsonElement obj, string prop)
    {
        if (!obj.TryGetProperty(prop, out var v)) return 0;
        return v.ValueKind switch
        {
            JsonValueKind.Number => v.TryGetInt32(out var n) ? n : (int)v.GetDouble(),
            JsonValueKind.String => int.TryParse(v.GetString(), System.Globalization.NumberStyles.Any, System.Globalization.CultureInfo.InvariantCulture, out var n) ? n : 0,
            _ => 0
        };
    }

    private static string TryGetStringProp(JsonElement obj, string prop) =>
        obj.TryGetProperty(prop, out var v) && v.ValueKind == JsonValueKind.String ? v.GetString() ?? "" : "";

    private static float TryGetFloatProp(JsonElement obj, string prop)
    {
        if (!obj.TryGetProperty(prop, out var v)) return 0;
        return v.ValueKind switch
        {
            JsonValueKind.Number => (float)v.GetDouble(),
            JsonValueKind.String => float.TryParse(v.GetString(), System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out var f) ? f : 0,
            _ => 0
        };
    }

    private static string TryGetAnimStatesJsonRaw(JsonElement obj)
    {
        if (!obj.TryGetProperty("anim_states_json", out var v)) return "";
        return v.ValueKind switch
        {
            JsonValueKind.String => v.GetString() ?? "",
            JsonValueKind.Object or JsonValueKind.Array => v.GetRawText(),
            JsonValueKind.Null => "",
            _ => ""
        };
    }

    private static List<string> SplitAnimPathCsv(string? csv)
    {
        var list = new List<string>();
        if (string.IsNullOrWhiteSpace(csv)) return list;
        foreach (var part in csv.Replace('\n', ';').Replace('\r', ';').Split(';', StringSplitOptions.RemoveEmptyEntries))
        {
            var t = part.Trim();
            if (!string.IsNullOrEmpty(t)) list.Add(t);
        }
        return list;
    }

    private static string JoinAnimPathCsv(IEnumerable<string>? paths) =>
        paths == null ? "" : string.Join(";", paths.Where(p => !string.IsNullOrWhiteSpace(p)).Select(p => p.Trim()));

    private object? BuildAnimStatesJsonObject()
    {
        var attacks = SplitAnimPathCsv(NewNpcAnimAttacksCsv);
        var hits = SplitAnimPathCsv(NewNpcAnimHitsCsv);
        var death = (NewNpcAnimDeathPath ?? "").Trim();
        var skill = (NewNpcAnimSkillPath ?? "").Trim();
        var idle = (NewNpcAnimIdlePath ?? "").Trim();
        var walk = (NewNpcAnimWalkPath ?? "").Trim();
        var walkFwd = (NewNpcAnimWalkFwdPath ?? "").Trim();
        var walkBwd = (NewNpcAnimWalkBwdPath ?? "").Trim();
        var walkLeft = (NewNpcAnimWalkLeftPath ?? "").Trim();
        var walkRight = (NewNpcAnimWalkRightPath ?? "").Trim();
        var runFwd = (NewNpcAnimRunFwdPath ?? "").Trim();
        var runBwd = (NewNpcAnimRunBwdPath ?? "").Trim();
        var runLeft = (NewNpcAnimRunLeftPath ?? "").Trim();
        var runRight = (NewNpcAnimRunRightPath ?? "").Trim();
        var casts = SplitAnimPathCsv(NewNpcAnimCastsCsv);
        var buffs = SplitAnimPathCsv(NewNpcAnimBuffsCsv);
        if (attacks.Count == 0 && hits.Count == 0 && death.Length == 0 && skill.Length == 0
            && idle.Length == 0 && walk.Length == 0
            && walkFwd.Length == 0 && walkBwd.Length == 0 && walkLeft.Length == 0 && walkRight.Length == 0
            && runFwd.Length == 0 && runBwd.Length == 0 && runLeft.Length == 0 && runRight.Length == 0
            && casts.Count == 0 && buffs.Count == 0)
        {
            return null;
        }

        var root = new JsonObject();
        if (attacks.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in attacks) arr.Add(p);
            root["attacks"] = arr;
        }
        if (hits.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in hits) arr.Add(p);
            root["hits"] = arr;
        }
        if (death.Length > 0) root["death"] = death;
        if (skill.Length > 0) root["skill"] = skill;
        if (idle.Length > 0) root["idle"] = idle;
        if (walkFwd.Length > 0 || walkBwd.Length > 0 || walkLeft.Length > 0 || walkRight.Length > 0)
        {
            var w = new JsonObject();
            if (walkFwd.Length > 0) w["fwd"] = walkFwd;
            if (walkBwd.Length > 0) w["bwd"] = walkBwd;
            if (walkLeft.Length > 0) w["left"] = walkLeft;
            if (walkRight.Length > 0) w["right"] = walkRight;
            root["walk"] = w;
        }
        else if (walk.Length > 0)
        {
            root["walk"] = walk;
        }
        if (runFwd.Length > 0 || runBwd.Length > 0 || runLeft.Length > 0 || runRight.Length > 0)
        {
            var r = new JsonObject();
            if (runFwd.Length > 0) r["fwd"] = runFwd;
            if (runBwd.Length > 0) r["bwd"] = runBwd;
            if (runLeft.Length > 0) r["left"] = runLeft;
            if (runRight.Length > 0) r["right"] = runRight;
            root["run"] = r;
        }
        if (casts.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in casts) arr.Add(p);
            root["casts"] = arr;
        }
        if (buffs.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in buffs) arr.Add(p);
            root["buffs"] = arr;
        }
        if (death.Length > 0 || NewNpcAnimDeathMs > 0)
        {
            root["death_ms"] = NewNpcAnimDeathMs <= 0 ? 1500 : NewNpcAnimDeathMs;
        }
        return root;
    }

    private void ApplyAnimStatesJsonToForm(string? json)
    {
        NewNpcAnimAttacksCsv = "";
        NewNpcAnimHitsCsv = "";
        NewNpcAnimDeathPath = "";
        NewNpcAnimSkillPath = "";
        NewNpcAnimIdlePath = "";
        NewNpcAnimWalkPath = "";
        NewNpcAnimWalkFwdPath = "";
        NewNpcAnimWalkBwdPath = "";
        NewNpcAnimWalkLeftPath = "";
        NewNpcAnimWalkRightPath = "";
        NewNpcAnimRunFwdPath = "";
        NewNpcAnimRunBwdPath = "";
        NewNpcAnimRunLeftPath = "";
        NewNpcAnimRunRightPath = "";
        NewNpcAnimCastsCsv = "";
        NewNpcAnimBuffsCsv = "";
        NewNpcAnimDeathMs = 1500;
        if (string.IsNullOrWhiteSpace(json)) return;
        try
        {
            using var doc = JsonDocument.Parse(json);
            var root = doc.RootElement;
            NewNpcAnimAttacksCsv = JoinAnimPathCsv(ReadAnimPathList(root, "attacks", "attack"));
            NewNpcAnimHitsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "hits", "hit"));
            NewNpcAnimDeathPath = ReadAnimPathScalar(root, "death");
            NewNpcAnimSkillPath = ReadAnimPathScalar(root, "skill");
            NewNpcAnimIdlePath = ReadAnimPathScalar(root, "idle");
            ReadDirPaths(root, "walk", out var wFwd, out var wBwd, out var wLeft, out var wRight, out var wLegacy);
            NewNpcAnimWalkPath = wLegacy;
            NewNpcAnimWalkFwdPath = wFwd;
            NewNpcAnimWalkBwdPath = wBwd;
            NewNpcAnimWalkLeftPath = wLeft;
            NewNpcAnimWalkRightPath = wRight;
            ReadDirPaths(root, "run", out var rFwd, out var rBwd, out var rLeft, out var rRight, out _);
            NewNpcAnimRunFwdPath = rFwd;
            NewNpcAnimRunBwdPath = rBwd;
            NewNpcAnimRunLeftPath = rLeft;
            NewNpcAnimRunRightPath = rRight;
            NewNpcAnimCastsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "casts", "cast"));
            NewNpcAnimBuffsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "buffs", "buff"));
            if (root.TryGetProperty("death_ms", out var ms))
            {
                if (ms.ValueKind == JsonValueKind.Number && ms.TryGetInt32(out var n) && n > 0)
                    NewNpcAnimDeathMs = n;
                else if (ms.ValueKind == JsonValueKind.String && int.TryParse(ms.GetString(), out var ns) && ns > 0)
                    NewNpcAnimDeathMs = ns;
            }
        }
        catch
        {
            // ignore invalid JSON from DB
        }
    }

    private static List<string> ReadAnimPathList(JsonElement root, string pluralKey, string singularKey)
    {
        var list = new List<string>();
        if (root.TryGetProperty(pluralKey, out var arr) && arr.ValueKind == JsonValueKind.Array)
        {
            foreach (var el in arr.EnumerateArray())
            {
                if (el.ValueKind == JsonValueKind.String)
                {
                    var s = (el.GetString() ?? "").Trim();
                    if (s.Length > 0) list.Add(s);
                }
            }
            return list;
        }
        var one = ReadAnimPathScalar(root, singularKey);
        if (one.Length > 0) list.Add(one);
        return list;
    }

    private static void ReadDirPaths(JsonElement root, string key,
        out string fwd, out string bwd, out string left, out string right, out string legacy)
    {
        fwd = bwd = left = right = legacy = "";
        if (!root.TryGetProperty(key, out var node)) return;
        if (node.ValueKind == JsonValueKind.String)
        {
            legacy = (node.GetString() ?? "").Trim();
            fwd = legacy;
            return;
        }
        if (node.ValueKind != JsonValueKind.Object) return;
        string Pick(params string[] keys)
        {
            foreach (var k in keys)
            {
                if (node.TryGetProperty(k, out var el) && el.ValueKind == JsonValueKind.String)
                {
                    var s = (el.GetString() ?? "").Trim();
                    if (s.Length > 0) return s;
                }
            }
            return "";
        }
        fwd = Pick("fwd", "f", "forward");
        bwd = Pick("bwd", "b", "back", "backward");
        left = Pick("left", "l");
        right = Pick("right", "r");
        legacy = fwd;
    }

    private static string ReadAnimPathScalar(JsonElement root, string key)
    {
        if (!root.TryGetProperty(key, out var v) || v.ValueKind != JsonValueKind.String) return "";
        return (v.GetString() ?? "").Trim();
    }

    private static double TryGetDoubleProp(JsonElement obj, string prop)
    {
        if (!obj.TryGetProperty(prop, out var v)) return 0;
        return v.ValueKind switch
        {
            JsonValueKind.Number => v.GetDouble(),
            // DECIMAL do MySQL chega como texto ("0.2500"); sem cultura fixa o pt-BR lia 2500.
            JsonValueKind.String => DecimalInput.ParseOrDefault(v.GetString()),
            _ => 0
        };
    }

    private int ResolveNpcTemplateIdForSpawn() =>
        SelectedNpcTemplate?.Id > 0
            ? SelectedNpcTemplate.Id
            : (EditingNpcTemplateId > 0
                ? EditingNpcTemplateId
                : SelectedNpcInstance?.TemplateId ?? 0);

    private static int ParseZoneIdFromService(string zoneService)
    {
        if (string.IsNullOrWhiteSpace(zoneService)) return -1;
        var m = System.Text.RegularExpressions.Regex.Match(zoneService, @"(\d+)\s*$");
        return m.Success && int.TryParse(m.Groups[1].Value, out var z) ? z : -1;
    }

    /// <summary>Zone efetiva para spawn: somente o campo informado.</summary>
    private int ResolveSpawnZoneId() => SpawnZoneId;

    private IReadOnlyList<string> GetAuthenticatedZoneServices() =>
        Definitions.Where(d => d.IsZone && AdminHub.GetClient(d.Id)?.IsAuthenticated == true)
            .Select(d => d.Id)
            .ToList();

    private readonly Dictionary<string, List<PlayerInfo>> _playersByZone = new();

    private void RefreshPlayersFromZone(string serviceId, JsonElement data)
    {
        var list = new List<PlayerInfo>();
        if (data.TryGetProperty("players", out var arr))
        {
            foreach (var p in arr.EnumerateArray())
            {
                list.Add(new PlayerInfo
                {
                    PlayerId = p.TryGetProperty("player_id", out var id) ? id.GetUInt32() : 0,
                    Name = p.TryGetProperty("name", out var n) ? n.GetString() ?? "" : "",
                    ZoneService = serviceId,
                    X = p.TryGetProperty("x", out var x) ? (float)x.GetDouble() : 0,
                    Y = p.TryGetProperty("y", out var y) ? (float)y.GetDouble() : 0,
                    Z = p.TryGetProperty("z", out var z) ? (float)z.GetDouble() : 0,
                    IsDead = p.TryGetProperty("is_dead", out var d) && d.GetBoolean(),
                    TsMs = p.TryGetProperty("ts_ms", out var t) ? t.GetUInt32() : 0
                });
            }
        }
        _playersByZone[serviceId] = list;
        ReconcilePlayers(_playersByZone.Values.SelectMany(x => x));
    }

    private async Task PollStatsAsync()
    {
        try
        {
            try { ProcessManager.RefreshExternalProcesses(Definitions); }
            catch (Exception ex) { StatusText = $"Detecção PID: {ex.Message}"; }

            await AdminHub.ReconnectMissingAsync();
            foreach (var def in Definitions)
            {
                // Stats via canal admin autenticado (não depende de PID detectado)
                if (AdminHub.GetClient(def.Id)?.IsAuthenticated != true) continue;
                await AdminHub.SendCommandAsync(def.Id, "stats");
                if (def.IsZone) await AdminHub.SendCommandAsync(def.Id, "zone_info");
            }
            RefreshServerRows();
            ActiveZones = Zones.Count(z => z.Online);
            var connected = Definitions.Count(d => AdminHub.GetClient(d.Id)?.IsAuthenticated == true);
            if (DateTime.UtcNow >= _statusStickyUntilUtc)
            {
                StatusText = $"Poll {DateTime.Now:HH:mm:ss} | Players {TotalPlayers} | Admin {connected}/{Definitions.Count}";
            }

            foreach (var task in ScheduledTasks)
            {
                var nr = Scheduler.GetNextRun(task.Id);
                if (nr.HasValue && nr.Value != task.NextRun) task.NextRun = nr.Value;
            }
        }
        catch (Exception ex)
        {
            try { RefreshServerRows(); } catch { /* ignore */ }
            StatusText = $"Poll erro: {ex.Message}";
        }
    }

    /// <summary>Linha em Serviços, card no Dashboard, aba e tail de log de um serviço.</summary>
    private void RegisterServiceRow(ServiceDefinition def)
    {
        var config = AppConfig.Instance;
        Servers.Add(new ServerRow { Definition = def, AutoRestart = config.AutoRestartOnCrash });
        LogLines[def.Id] = new ObservableCollection<string>();
        LogTabs.Add(new LogTabViewModel { ServiceId = def.Id, DisplayName = def.DisplayName });
        DashboardCards.Add(new DashboardCard { ServiceId = def.Id, DisplayName = def.DisplayName });
        var logCandidates = new List<string>
        {
            Path.Combine(config.BuildDirectory, "logs", def.LogFile),
            Path.Combine(config.AbsolutePath(config.LogDir), def.LogFile),
        };
        if (def.IsZone)
        {
            logCandidates.Add(Path.Combine(config.BuildDirectory, "logs", "zone_server.log"));
            logCandidates.Add(Path.Combine(config.AbsolutePath(config.LogDir), "zone_server.log"));
        }
        var logPath = logCandidates.FirstOrDefault(File.Exists) ?? logCandidates[0];
        LogTailer.WatchLog(def.Id, logPath);
        try
        {
            foreach (var line in LogTailer.ReadExisting(def.Id, 200).Split('\n', StringSplitOptions.RemoveEmptyEntries))
            {
                LogLines[def.Id].Add(line);
                LogTabs.Last().Lines.Add(line);
            }
        }
        catch { /* log pode estar locked no boot */ }
    }

    private async Task PollPlayersAsync()
    {
        foreach (var def in Definitions.Where(d =>
                     d.IsZone && AdminHub.GetClient(d.Id)?.IsAuthenticated == true))
            await AdminHub.SendCommandAsync(def.Id, "players");

        // Atualiza Zones in-place: 1 entry por zona em Definitions, sem duplicar
        var existing = Zones.ToDictionary(z => z.ServiceId, z => z);
        foreach (var def in Definitions.Where(d => d.IsZone))
        {
            if (!existing.TryGetValue(def.Id, out var zone))
            {
                zone = new ZoneInfo { ServiceId = def.Id };
                Zones.Add(zone);
            }
            var client = AdminHub.GetClient(def.Id);
            var authenticated = client?.IsAuthenticated == true;
            zone.ZoneId = def.ZoneMapId;
            zone.ZoneName = def.DisplayName;
            zone.Port = def.GamePort;
            zone.AdminPort = def.AdminPort;
            // Online = canal admin autenticado (processo pode ainda não ter sido detectado)
            zone.Online = authenticated;
            zone.PlayersOnline = zone.Online && _playersByZone.TryGetValue(def.Id, out var pl) ? pl.Count : 0;
        }

        // Remove zonas que não existem mais nas Definitions
        for (int i = Zones.Count - 1; i >= 0; i--)
        {
            if (!Definitions.Any(d => d.IsZone && d.Id == Zones[i].ServiceId))
                Zones.RemoveAt(i);
        }
        OnPropertyChanged(nameof(Zones));
    }

    private void RefreshServerRows()
    {
        try { ProcessManager.RefreshExternalProcesses(Definitions); }
        catch { /* PID opcional; admin continua */ }
        var onlineCount = 0;
        var adminCount = 0;
        foreach (var row in Servers)
        {
            var running = ProcessManager.IsRunning(row.Definition.Id);
            var external = ProcessManager.IsExternal(row.Definition.Id);
            var client = AdminHub.GetClient(row.Definition.Id);
            var authenticated = client?.IsAuthenticated == true;

            row.Status = authenticated
                ? (running ? (external ? "Running (ext)" : "Running") : "Admin OK")
                : (running ? (external ? "Running (ext)" : "Running") : "Stopped");
            row.Pid = ProcessManager.GetPid(row.Definition.Id);

            if (authenticated) onlineCount++;
            if (authenticated) adminCount++;

            var adminState = authenticated ? "OK"
                : !string.IsNullOrEmpty(client?.LastError) ? client.LastError!
                : "off";
            row.AdminState = adminState;
            row.Stats = authenticated || running ? GetServiceStat(row.Definition.Id) : "-";
            if (!authenticated && !running)
                _serviceStats.Remove(row.Definition.Id);

            var card = DashboardCards.FirstOrDefault(c => c.ServiceId == row.Definition.Id);
            if (card != null)
            {
                card.Status = row.Status;
                card.AdminState = adminState;
                card.Pid = row.Pid;
                card.GamePort = row.Definition.GamePort;
                card.AdminPort = row.Definition.AdminPort;
                card.IsOnline = authenticated;
                card.IsExternal = external;
                // Zera métricas só quando admin caiu (stats vêm do canal admin)
                if (!authenticated)
                {
                    card.CpuPct = 0;
                    card.MemMb = 0;
                    card.UptimeSec = 0;
                }
                card.Stats = row.Stats;
            }
        }
        OnlineServiceCount = onlineCount;
        AdminConnectedSummary = $"{adminCount}/{Servers.Count}";
    }

    [ObservableProperty] private int _onlineServiceCount;
    [ObservableProperty] private string _adminConnectedSummary = "0/0";

    private void AppendLog(string serviceId, string line)
    {
        if (!LogLines.TryGetValue(serviceId, out var col)) return;
        if (LogFilter != "ALL" && !line.Contains(LogFilter, StringComparison.OrdinalIgnoreCase)) return;
        if (!string.IsNullOrWhiteSpace(LogSearch) && !line.Contains(LogSearch, StringComparison.OrdinalIgnoreCase)) return;
        col.Add(line);
        var tab = LogTabs.FirstOrDefault(t => t.ServiceId == serviceId);
        tab?.Lines.Add(line);
        AllLogs.Add($"[{serviceId}] {line}");
        while (col.Count > 5000) col.RemoveAt(0);
        if (tab != null) while (tab.Lines.Count > 5000) tab.Lines.RemoveAt(0);
        while (AllLogs.Count > 10000) AllLogs.RemoveAt(0);
    }

    private void AppendGm(string line)
    {
        GmOutput.Add(line);
        while (GmOutput.Count > 2000) GmOutput.RemoveAt(0);
        // Mantém buffer + texto unificado para TextBox selecionável
        const int maxChars = 200_000;
        var next = string.IsNullOrEmpty(GmOutputText) ? line : GmOutputText + "\n" + line;
        if (next.Length > maxChars)
            next = next[(next.Length - maxChars)..];
        GmOutputText = next;
    }

    [RelayCommand]
    private void ClearGmOutput()
    {
        GmOutput.Clear();
        GmOutputText = "";
    }

    [RelayCommand]
    private void CopyGmOutput()
    {
        try
        {
            if (!string.IsNullOrEmpty(GmOutputText))
                Clipboard.SetText(GmOutputText);
        }
        catch (Exception ex)
        {
            StatusText = $"Copiar GM: {ex.Message}";
        }
    }

    private void UpdateCpuChart(string serviceId, double cpu)
    {
        if (!_cpuSeries.ContainsKey(serviceId))
            _cpuSeries[serviceId] = new List<(DateTime, double)>();
        _cpuSeries[serviceId].Add((DateTime.Now, cpu));
        if (_cpuSeries[serviceId].Count > 120) _cpuSeries[serviceId].RemoveAt(0);

        CpuChartSeries.Clear();
        var colorIndex = 0;
        foreach (var (sid, points) in _cpuSeries)
        {
            // Uma cor por serviço (antes todas eram azuis e indistinguíveis).
            var color = ChartPalette[colorIndex++ % ChartPalette.Length];
            CpuChartSeries.Add(new LineSeries<double>
            {
                Name = sid,
                Values = points.Select(p => p.Item2).ToArray(),
                GeometrySize = 0,
                LineSmoothness = 0.4,
                Fill = null,
                Stroke = new SolidColorPaint(color) { StrokeThickness = 2 }
            });
        }
    }

    [RelayCommand] private async Task StartService(ServerRow? row)
    {
        if (row == null) return;
        var r = MessageBox.Show(
            $"Iniciar serviço {row.Definition.DisplayName} ({row.Definition.Id})?",
            "Confirmar Start", MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;

        if (!ProcessManager.StartService(row.Definition, out var err))
        {
            StatusText = $"{row.Definition.Id}: {err}";
            MessageBox.Show(err ?? "Falha desconhecida", "UmbraManager — Start", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "start", row.Definition.Id);
        ProcessManager.RefreshExternalProcesses(Definitions);

        // Zone demora a carregar NPC/skills; espera porta admin + processo vivo antes do handshake.
        var ready = await WaitServiceReadyAsync(row.Definition, row.Definition.IsZone ? 12000 : 5000);
        if (!ready)
        {
            var dead = !ProcessManager.IsRunning(row.Definition.Id);
            var msg = dead
                ? $"{row.Definition.Id} encerrou ao iniciar. Veja logs/{row.Definition.LogFile}"
                : $"{row.Definition.Id} iniciou mas a porta admin {row.Definition.AdminPort} não abriu a tempo";
            SetStickyStatus(msg, 30);
            MessageBox.Show(msg, "UmbraManager — Start", MessageBoxButton.OK, MessageBoxImage.Warning);
            RefreshServerRows();
            return;
        }

        var timeout = row.Definition.IsZone ? 5000 : 3000;
        var adminOk = false;
        for (var attempt = 0; attempt < 5 && !adminOk; attempt++)
        {
            if (attempt > 0) await Task.Delay(400);
            if (!ProcessManager.IsRunning(row.Definition.Id)) break;
            adminOk = await AdminHub.ForceReconnectAsync(row.Definition.Id, timeout);
        }
        RefreshServerRows();
        if (adminOk)
        {
            SetStickyStatus($"{row.Definition.DisplayName} iniciado (admin OK).", 8);
        }
        else
        {
            var last = AdminHub.GetLastError(row.Definition.Id) ?? "admin sem resposta";
            var stillUp = ProcessManager.IsRunning(row.Definition.Id);
            var failMsg = stillUp
                ? $"{row.Definition.DisplayName} rodando, admin falhou: {last}"
                : $"{row.Definition.DisplayName} caiu após o start: {last}";
            SetStickyStatus(failMsg, 30);
            if (!stillUp)
            {
                MessageBox.Show(failMsg, "UmbraManager — Start", MessageBoxButton.OK, MessageBoxImage.Warning);
            }
        }
    }

    private void SetStickyStatus(string message, int stickySeconds)
    {
        StatusText = message;
        _statusStickyUntilUtc = DateTime.UtcNow.AddSeconds(Math.Max(1, stickySeconds));
    }

    private async Task<bool> WaitServiceReadyAsync(ServiceDefinition def, int timeoutMs)
    {
        var until = DateTime.UtcNow.AddMilliseconds(timeoutMs);
        while (DateTime.UtcNow < until)
        {
            if (!ProcessManager.IsRunning(def.Id))
                return false;
            if (def.AdminPort > 0 && ProcessManager.IsPortListening(def.AdminPort))
                return true;
            await Task.Delay(200);
        }
        return ProcessManager.IsRunning(def.Id) &&
               (def.AdminPort == 0 || ProcessManager.IsPortListening(def.AdminPort));
    }

    [RelayCommand] private async Task StopService(ServerRow? row)
    {
        if (row == null) return;
        var r = MessageBox.Show(
            $"Parar serviço {row.Definition.DisplayName} ({row.Definition.Id})?\n\nSerá tentado shutdown gracioso antes do kill.",
            "Confirmar Stop", MessageBoxButton.YesNo, MessageBoxImage.Warning);
        if (r != MessageBoxResult.Yes) return;
        await StopServiceCoreAsync(row);
    }

    private async Task StopServiceCoreAsync(ServerRow row)
    {
        var client = AdminHub.GetClient(row.Definition.Id);
        if (client?.IsAuthenticated == true)
        {
            if (row.Definition.IsZone)
                await client.SendCommandAndWaitAsync("force_save_positions", null, 4000);
            await client.SendCommandAndWaitAsync("shutdown", new JsonObject { ["grace_sec"] = 3 }, 4000);
            await Task.Delay(3000);
        }
        AdminHub.GetClient(row.Definition.Id)?.Disconnect();
        _serviceStats.Remove(row.Definition.Id);
        ProcessManager.StopServiceByDefinition(row.Definition);
        Audit.Log(AppConfig.Instance.AdminUsername, "stop", row.Definition.Id);
        RefreshServerRows();
        _ = PollPlayersAsync();
        StatusText = $"{row.Definition.DisplayName} parado.";
    }

    [RelayCommand] private async Task RestartService(ServerRow? row)
    {
        if (row == null) return;
        var r = MessageBox.Show(
            $"Reiniciar serviço {row.Definition.DisplayName} ({row.Definition.Id})?",
            "Confirmar Restart", MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;

        await StopServiceCoreAsync(row);
        await Task.Delay(400);
        if (!ProcessManager.StartService(row.Definition, out var err))
        {
            StatusText = $"{row.Definition.Id}: {err}";
            return;
        }
        RefreshServerRows();
        StatusText = $"{row.Definition.DisplayName} reiniciando...";
        await Task.Delay(1500);
        var timeout = row.Definition.IsZone ? 5000 : 3000;
        await AdminHub.ForceReconnectAsync(row.Definition.Id, timeout);
        RefreshServerRows();
    }

    [RelayCommand] private void StartAll()
    {
        // O chat_server é legado (o chat roda na zone): fica fora do Start All; pode ser iniciado à mão.
        var defs = Definitions.Where(d => !d.Id.Equals("chat", StringComparison.OrdinalIgnoreCase)).ToList();
        var r = MessageBox.Show(
            $"Iniciar TODOS os {defs.Count} serviços da stack?",
            "Confirmar Start All", MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;

        ProcessManager.StartAll(defs);
        Audit.Log(AppConfig.Instance.AdminUsername, "start_all", "stack");
        RefreshServerRows();
        StatusText = "Stack iniciando...";
    }

    [RelayCommand] private void StopAll()
    {
        var r = MessageBox.Show(
            $"Parar TODOS os {Definitions.Count} serviços da stack?\n\nIsso vai encerrar todos os processos.",
            "Confirmar Stop All", MessageBoxButton.YesNo, MessageBoxImage.Warning);
        if (r != MessageBoxResult.Yes) return;

        foreach (var def in Definitions)
            AdminHub.GetClient(def.Id)?.Disconnect();
        ProcessManager.StopAll(Definitions);
        Audit.Log(AppConfig.Instance.AdminUsername, "stop_all", "stack");
        RefreshServerRows();
        _ = PollPlayersAsync();
        StatusText = "Stack parada.";
    }

    [RelayCommand] private async Task SendGmAsync()
    {
        if (string.IsNullOrWhiteSpace(GmInput)) return;
        GmHistory.Add(GmInput);
        GmHistoryIndex = GmHistory.Count;
        var (cmd, args) = GmCommandLineParser.Parse(GmInput);
        if (string.IsNullOrWhiteSpace(cmd)) return;
        var meta = GmCommands.FirstOrDefault(c => string.Equals(c.Name, cmd, StringComparison.OrdinalIgnoreCase));
        if (meta?.IsDestructive == true &&
            MessageBox.Show($"Executar comando destrutivo '{cmd}' em {SelectedGmService}?", "Confirmar comando",
                MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
            return;
        AppendGm($"> [{SelectedGmService}] {GmInput}");
        Audit.Log(AppConfig.Instance.AdminUsername, "gm", $"{SelectedGmService} {GmInput}");
        // Broadcast é para todos os jogadores: com canais o mapa fica dividido em várias zones, então
        // mandar só para a zone selecionada não chegava a quem estava em outro canal.
        var zones = GetAuthenticatedZoneServices();
        if (string.Equals(cmd, "broadcast", StringComparison.OrdinalIgnoreCase) &&
            string.IsNullOrWhiteSpace(args["message"]?.ToString()))
        {
            AppendGm("  broadcast sem mensagem: use  broadcast Seu texto  ou  broadcast message=\"Seu texto\"");
            return;
        }
        if (string.Equals(cmd, "broadcast", StringComparison.OrdinalIgnoreCase) &&
            zones.Contains(SelectedGmService, StringComparer.OrdinalIgnoreCase) && zones.Count > 1)
        {
            foreach (var z in zones)
            {
                _lastUserCmd.Add((z, cmd));
                await AdminHub.SendCommandAsync(z, cmd, args);
            }
            AppendGm($"  broadcast enviado a {zones.Count} zones: {string.Join(", ", zones)}");
            GmInput = "";
            return;
        }
        // Sem canal autenticado o envio era descartado em silêncio: avisa no console.
        if (AdminHub.GetClient(SelectedGmService)?.IsAuthenticated != true)
        {
            AppendGm($"  não enviado: canal admin de {SelectedGmService} desconectado" +
                     (AdminHub.GetLastError(SelectedGmService) is { Length: > 0 } e ? $" ({e})" : ""));
            return;
        }
        _lastUserCmd.Add((SelectedGmService, cmd));
        await AdminHub.SendCommandAsync(SelectedGmService, cmd, args);
        GmInput = "";
    }

    [RelayCommand] private async Task ReloadConfigAsync()
    {
        if (MessageBox.Show("Enviar reload_config a todos servidores?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;
        var results = await AdminHub.BroadcastConfirmedAsync("reload_config");
        var okCount = results.Count(r => r.Ok);
        var failed = results.Where(r => !r.Ok).Select(r => $"{r.ServiceId} ({r.Message})").ToList();
        Audit.Log(AppConfig.Instance.AdminUsername, "reload_config", $"ok={okCount}/{results.Count}" +
            (failed.Count > 0 ? $" falhas: {string.Join(", ", failed)}" : ""));
        ConfigStatus = results.Count == 0
            ? "reload_config não enviado: nenhum canal admin conectado."
            : $"reload_config aplicado em {okCount}/{results.Count} serviço(s)." +
              (failed.Count > 0 ? $" Falhas: {string.Join(", ", failed)}" : "");
    }

    [RelayCommand] private void SaveConfig()
    {
        try
        {
            if (ConfigModel != null)
                ConfigJson = ConfigModel.MergeInto(ConfigJson);
            JsonDocument.Parse(ConfigJson).Dispose();
            var path = AppConfig.Instance.AbsolutePath(AppConfig.Instance.ConfigPath);
            var backup = WriteConfigSafely(path, ConfigJson);
            var notes = AppConfig.Instance.ReloadServerJsonFromDisk();
            ConfigPreviewJson = MaskSecretsForPreview(ConfigJson);
            ConfigStatus = $"Salvo: {path}." + (backup != null ? $" Versão anterior: {backup}." : "") + $" {notes}";
            Audit.Log(AppConfig.Instance.AdminUsername, "save_config", path);
        }
        catch (JsonException ex)
        {
            ConfigStatus = $"JSON inválido: {ex.Message}";
        }
        catch (Exception ex)
        {
            ConfigStatus = $"Falha ao salvar a config: {ex.Message}";
        }
    }

    /// <summary>
    /// Grava server.json sem risco de deixá-lo pela metade: escreve num .tmp ao lado e troca os
    /// arquivos (File.Replace é atômico no mesmo volume NTFS). A versão anterior vai para
    /// %LOCALAPPDATA%\UmbraManager\config_backups (fora do repo: o arquivo tem segredos), 20 últimas.
    /// Devolve o caminho do backup, ou null se não havia arquivo.
    /// </summary>
    private static string? WriteConfigSafely(string path, string content)
    {
        string? backup = null;
        if (File.Exists(path))
        {
            var dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "UmbraManager", "config_backups");
            Directory.CreateDirectory(dir);
            backup = Path.Combine(dir, $"{Path.GetFileNameWithoutExtension(path)}_{DateTime.Now:yyyyMMdd_HHmmss}.json");
            File.Copy(path, backup, overwrite: true);
            foreach (var old in new DirectoryInfo(dir).GetFiles("*.json").OrderByDescending(f => f.LastWriteTimeUtc).Skip(20))
            {
                try { old.Delete(); } catch { /* backup antigo em uso: fica para a próxima */ }
            }
        }
        var tmp = path + ".tmp";
        File.WriteAllText(tmp, content, new System.Text.UTF8Encoding(false));
        if (File.Exists(path))
            File.Replace(tmp, path, null, ignoreMetadataErrors: true);
        else
            File.Move(tmp, path);
        return backup;
    }

    [RelayCommand] private void ValidateConfig()
    {
        try { JsonDocument.Parse(ConfigJson); ConfigStatus = "JSON válido."; }
        catch (Exception ex) { ConfigStatus = ex.Message; }
    }

    [RelayCommand] private async Task RefreshAccountsAsync()
    {
        var (ok, err, data) = await Php.ListAccountsAsync(
            AccountSearch, AccountPageSize, (Math.Max(1, AccountPage) - 1) * AccountPageSize);
        if (!ok) { AccountsJson = err; StatusText = $"Contas: {err}"; return; }
        AccountsJson = data!.RootElement.GetRawText();
        Accounts.Clear();
        if (data.RootElement.TryGetProperty("accounts", out var arr))
        {
            foreach (var a in arr.EnumerateArray())
            {
                Accounts.Add(new AccountRow
                {
                    Id = TryGetIntProp(a, "id"),
                    Username = TryGetStringProp(a, "username"),
                    Email = TryGetStringProp(a, "email"),
                    Banned = TryGetBoolProp(a, "banned"),
                    BanReason = TryGetStringProp(a, "ban_reason"),
                    IsAdmin = TryGetBoolProp(a, "isadmin"),
                    PlayerCount = TryGetIntProp(a, "player_count")
                });
            }
        }
        // total_filtered vem do PHP novo; PHP antigo (sem paginação) devolve tudo: usa a contagem local.
        AccountTotal = data.RootElement.TryGetProperty("total_filtered", out var tf) && tf.ValueKind == JsonValueKind.Number
            ? tf.GetInt32()
            : Accounts.Count;
        data.Dispose();
        UpdateAccountPager();
    }

    [RelayCommand] private async Task BanAccountAsync(AccountRow? account)
    {
        if (account == null) return;
        if (MessageBox.Show($"Banir conta {account.Username} (ID {account.Id})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.BanAccountAsync(account.Id, BanReason);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "ban_account", $"{account.Id} {BanReason}");
        // Rodada 11 (B1): derruba a conta das zones na hora (o ban já invalida o token).
        var kickArgs = new JsonObject { ["account_id"] = account.Id, ["message"] = "Conta banida." };
        var zones = GetAuthenticatedZoneServices().ToList();
        var kickOk = 0;
        var kickFail = new List<string>();
        foreach (var z in zones)
        {
            var (kok, kmsg) = await AdminHub.SendConfirmedAsync(z, "kick_account", kickArgs);
            if (kok) kickOk++; else kickFail.Add($"{z} ({kmsg})");
        }
        StatusText = $"Conta {account.Username} banida; kick confirmado em {kickOk}/{zones.Count} zone(s)." +
                     (kickFail.Count > 0 ? $" Sem confirmação: {string.Join(", ", kickFail)}" : "");
        await RefreshAccountsAsync();
    }

    [RelayCommand] private async Task UnbanAccountAsync(AccountRow? account)
    {
        if (account == null) return;
        if (MessageBox.Show($"Desbanir conta {account.Username}?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.UnbanAccountAsync(account.Id);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "unban_account", account.Id.ToString());
        await RefreshAccountsAsync();
    }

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

    [RelayCommand] private async Task RefreshNpcTemplatesAsync()
    {
        if (_isDisposed) return;
        var (ok, err, data) = await Php.ListNpcTemplatesAsync();
        if (!ok)
        {
            if (_isDisposed || err.Contains("encerrado", StringComparison.OrdinalIgnoreCase))
                return;
            StatusText = $"NPCs: {err}";
            MessageBox.Show(err, "Erro ao listar NPCs");
            return;
        }
        NpcTemplates.Clear();
        if (data!.RootElement.TryGetProperty("templates", out var arr))
        {
            foreach (var t in arr.EnumerateArray())
            {
                int id = TryGetIntProp(t, "npc_template_id");
                if (id == 0) id = TryGetIntProp(t, "id");
                NpcTemplates.Add(new NpcTemplateRow
                {
                    Id = id,
                    Name = TryGetStringProp(t, "npc_name"),
                    Level = TryGetIntProp(t, "level"),
                    MaxHealth = TryGetIntProp(t, "max_health"),
                    MaxMana = TryGetIntProp(t, "max_mana"),
                    Strength = TryGetIntProp(t, "strength"),
                    Dexterity = TryGetIntProp(t, "dexterity"),
                    Vitality = TryGetIntProp(t, "vitality"),
                    Intelligence = TryGetIntProp(t, "intelligence"),
                    Luck = TryGetIntProp(t, "luck"),
                    PhysicalAttack = TryGetIntProp(t, "physical_attack"),
                    MagicAttack = TryGetIntProp(t, "magic_attack"),
                    DamageType = string.IsNullOrWhiteSpace(TryGetStringProp(t, "damage_type"))
                        ? "PHYSICAL"
                        : TryGetStringProp(t, "damage_type").ToUpperInvariant(),
                    BasicPowerCoef = Math.Max(1, TryGetIntProp(t, "basic_power_coef") is var bpc && bpc > 0 ? bpc : 100),
                    PhysicalDefense = TryGetIntProp(t, "physical_defense"),
                    MagicDefense = TryGetIntProp(t, "magic_defense"),
                    Accuracy = TryGetIntProp(t, "accuracy"),
                    Dodge = TryGetIntProp(t, "dodge"),
                    Critical = TryGetIntProp(t, "critical"),
                    CriticalResistance = TryGetIntProp(t, "critical_resistance"),
                    DoubleAttackRate = TryGetIntProp(t, "double_attack_rate"),
                    DoubleAttackResistance = TryGetIntProp(t, "double_attack_resistance"),
                    StunResist = TryGetIntProp(t, "stun_resist"),
                    SilenceResist = TryGetIntProp(t, "silence_resist"),
                    RootResist = TryGetIntProp(t, "root_resist"),
                    SlowResist = TryGetIntProp(t, "slow_resist"),
                    CcImmune = TryGetBoolProp(t, "cc_immune"),
                    SkeletalMeshPath = TryGetStringProp(t, "skeletal_mesh_path"),
                    AnimBlueprintPath = TryGetStringProp(t, "anim_blueprint_path"),
                    AnimStatesJson = TryGetAnimStatesJsonRaw(t),
                    RightHandMeshPath = TryGetStringProp(t, "right_hand_mesh_path"),
                    LeftHandMeshPath = TryGetStringProp(t, "left_hand_mesh_path"),
                    RightHandRelX = TryGetFloatProp(t, "right_hand_rel_x"),
                    RightHandRelY = TryGetFloatProp(t, "right_hand_rel_y"),
                    RightHandRelZ = TryGetFloatProp(t, "right_hand_rel_z"),
                    // DB pitch/yaw/roll ↔ UI Rot Y/Z/X (Details UE: X=Roll, Y=Pitch, Z=Yaw)
                    RightHandRelRotX = TryGetFloatProp(t, "right_hand_rel_roll"),
                    RightHandRelRotY = TryGetFloatProp(t, "right_hand_rel_pitch"),
                    RightHandRelRotZ = TryGetFloatProp(t, "right_hand_rel_yaw"),
                    RightHandRelScale = TryGetFloatProp(t, "right_hand_rel_scale") is float rhs && rhs > 0.01f ? rhs : 1f,
                    LeftHandRelX = TryGetFloatProp(t, "left_hand_rel_x"),
                    LeftHandRelY = TryGetFloatProp(t, "left_hand_rel_y"),
                    LeftHandRelZ = TryGetFloatProp(t, "left_hand_rel_z"),
                    LeftHandRelRotX = TryGetFloatProp(t, "left_hand_rel_roll"),
                    LeftHandRelRotY = TryGetFloatProp(t, "left_hand_rel_pitch"),
                    LeftHandRelRotZ = TryGetFloatProp(t, "left_hand_rel_yaw"),
                    LeftHandRelScale = TryGetFloatProp(t, "left_hand_rel_scale") is float lhs && lhs > 0.01f ? lhs : 1f,
                    MeshScale = TryGetFloatProp(t, "mesh_scale"),
                    IsEditable = TryGetBoolProp(t, "is_editable"),
                    IsAttackable = TryGetBoolProp(t, "is_attackable"),
                    InteractionRadius = TryGetFloatProp(t, "interaction_radius"),
                    CollisionRadius = TryGetFloatProp(t, "collision_radius") is float cr && cr > 0 ? cr : 45f,
                    NameplateRadius = TryGetFloatProp(t, "nameplate_radius") is float nr && nr > 0 ? nr : 2000f,
                    HasVendor = TryGetBoolProp(t, "has_vendor"),
                    VendorId = TryGetIntProp(t, "vendor_id"),
                    HasQuestDialog = TryGetBoolProp(t, "has_quest_dialog"),
                    DialogTitle = TryGetStringProp(t, "dialog_title"),
                    DialogText = TryGetStringProp(t, "dialog_text"),
                    RespawnSeconds = TryGetIntProp(t, "respawn_seconds"),
                    KillExp = TryGetIntProp(t, "kill_exp"),
                    LootLockoutHours = TryGetIntProp(t, "loot_lockout_hours"),
                    LootLockoutMaxKills = TryGetIntProp(t, "loot_lockout_max_kills") is int lk && lk > 0 ? lk : 1,
                    AggroRadius = TryGetFloatProp(t, "aggro_radius"),
                    LeashRadius = TryGetFloatProp(t, "leash_radius"),
                    AttackRange = TryGetFloatProp(t, "attack_range") is float ar && ar > 0 ? ar : 150f,
                    CombatStopRange = TryGetFloatProp(t, "combat_stop_range"),
                    AttackCooldownMs = TryGetIntProp(t, "attack_cooldown_ms") is int cd && cd > 0 ? cd : 1500,
                    MoveSpeed = TryGetFloatProp(t, "move_speed") is float ms && ms > 0 ? ms : 200f,
                    ChaseSpeedMult = TryGetFloatProp(t, "chase_speed_mult") is float csm && csm > 0 ? csm : 1.5f,
                    KiteSpeedMult = TryGetFloatProp(t, "kite_speed_mult") is float ksm && ksm > 0 ? ksm : 1f,
                    RoamRadius = TryGetFloatProp(t, "roam_radius"),
                    IsHostile = !t.TryGetProperty("is_hostile", out _) || TryGetBoolProp(t, "is_hostile"),
                    BasicVfxPath = TryGetStringProp(t, "basic_vfx_path"),
                    BasicHitVfxPath = TryGetStringProp(t, "basic_hit_vfx_path"),
                });
            }
        }
        data.Dispose();
        StatusText = $"{NpcTemplates.Count} template(s) NPC carregado(s).";
    }

    [RelayCommand] private async Task RefreshNpcInstancesAsync()
    {
        int? zoneFilter = InstanceZoneFilter > 0 ? InstanceZoneFilter : null;
        var (ok, err, data) = await Php.ListNpcInstancesAsync(zoneFilter);
        if (!ok)
        {
            StatusText = $"Erro ao listar instâncias NPC: {err}";
            MessageBox.Show(err, "Erro ao listar instâncias NPC");
            return;
        }

        NpcInstances.Clear();
        if (data!.RootElement.TryGetProperty("instances", out var arr))
        {
            foreach (var row in arr.EnumerateArray())
            {
                long id = TryGetIntProp(row, "npc_instance_id");
                NpcInstances.Add(new NpcInstanceRow
                {
                    InstanceId = id,
                    TemplateId = TryGetIntProp(row, "npc_template_id"),
                    TemplateName = TryGetStringProp(row, "npc_name"),
                    ZoneId = TryGetIntProp(row, "zone_id"),
                    PosX = TryGetFloatProp(row, "pos_x"),
                    PosY = TryGetFloatProp(row, "pos_y"),
                    PosZ = TryGetFloatProp(row, "pos_z"),
                    Yaw = TryGetFloatProp(row, "yaw"),
                    CurrentHealth = TryGetIntProp(row, "current_health"),
                    CurrentMana = TryGetIntProp(row, "current_mana"),
                    IsDead = TryGetBoolProp(row, "is_dead"),
                    CreatedAt = TryGetStringProp(row, "created_at"),
                    InstanceTemplateId = TryGetIntProp(row, "instance_template_id"),
                    PortalInstanceTemplateId = TryGetIntProp(row, "portal_instance_template_id"),
                    DungeonRole = TryGetStringProp(row, "dungeon_role"),
                });
            }
        }
        data.Dispose();
        StatusText = $"{NpcInstances.Count} instância(s) NPC no banco.";
    }

    [RelayCommand] private void CopySpawnFromPlayer()
    {
        var zoneKey = $"zone_{SpawnZoneId}";
        PlayerInfo? player = Players.FirstOrDefault(p =>
            p.ZoneService.Equals(zoneKey, StringComparison.OrdinalIgnoreCase) ||
            p.ZoneService.EndsWith($"_{SpawnZoneId}", StringComparison.OrdinalIgnoreCase));

        player ??= Players.FirstOrDefault(p =>
            SelectedNpcInstance != null &&
            ParseZoneIdFromService(p.ZoneService) == SelectedNpcInstance.ZoneId);

        if (player == null)
        {
            MessageBox.Show("Nenhum jogador online na zona informada para copiar posição.", "Spawn NPC");
            return;
        }

        var playerZone = ParseZoneIdFromService(player.ZoneService);
        if (playerZone >= 0)
            SpawnZoneId = playerZone;

        SpawnPosX = player.X;
        SpawnPosY = player.Y;
        SpawnPosZ = player.Z;
        StatusText = $"Coords spawn = player {player.Name} zone {player.ZoneService} ({player.X:F1}, {player.Y:F1}, {player.Z:F1})";
    }

    [RelayCommand] private void FillSpawnFromInstance(NpcInstanceRow? row)
    {
        if (row == null) return;
        SelectedNpcInstance = row;
    }

    [RelayCommand] private async Task UpdateNpcInstancePositionAsync(NpcInstanceRow? row = null)
    {
        // Garante que o TextBox com foco commitou o valor digitado
        if (System.Windows.Input.Keyboard.FocusedElement is System.Windows.Controls.TextBox tb)
            tb.GetBindingExpression(System.Windows.Controls.TextBox.TextProperty)?.UpdateSource();

        if (row != null)
            SelectedNpcInstance = row;

        var instanceId = EditingNpcInstanceId > 0
            ? EditingNpcInstanceId
            : SelectedNpcInstance?.InstanceId ?? 0;
        if (instanceId <= 0)
        {
            MessageBox.Show(
                "Nenhuma instância selecionada.\n\n" +
                "1) Aba NPCs → Instâncias no mundo\n" +
                "2) Clique na linha do Warrior Goblin\n" +
                "3) Volte em Templates, altere X/Y/Z\n" +
                "4) Clique em Atualizar posição (não em Salvar template)",
                "Nenhuma instância selecionada");
            return;
        }

        var instanceZone = SelectedNpcInstance?.ZoneId
            ?? (SpawnZoneId > 0 ? SpawnZoneId : 0);
        if (instanceZone < 0)
            instanceZone = 0;
        var effectiveZone = instanceZone;
        if (SpawnZoneId != instanceZone && SpawnZoneId >= 0
            && MessageBox.Show(
                $"A instância está na zona {instanceZone}, mas o campo Zone está {SpawnZoneId}.\n\nAlterar a zona da instância para {SpawnZoneId}?",
                "Mudar zona",
                MessageBoxButton.YesNo,
                MessageBoxImage.Question) == MessageBoxResult.Yes)
        {
            effectiveZone = SpawnZoneId;
        }
        else
        {
            SpawnZoneId = effectiveZone;
        }

        var x = SpawnPosX;
        var y = SpawnPosY;
        var z = SpawnPosZ;
        var yaw = SpawnYaw;

        StatusText = $"Gravando posição #{instanceId} → ({x:F1},{y:F1},{z:F1}) zone={effectiveZone}...";
        var (ok, err, data) = await Php.UpdateNpcInstanceAsync(instanceId, effectiveZone, x, y, z, yaw);
        data?.Dispose();
        if (!ok)
        {
            StatusText = $"Erro MySQL ao atualizar posição: {err}";
            MessageBox.Show(
                $"Falha ao gravar no MySQL:\n{err}\n\n" +
                "Verifique WAMP e se update_npc_instance.php está em www/umbra_api/api/admin/.",
                "Erro ao atualizar posição");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "update_npc_instance",
            $"{instanceId} zone={effectiveZone} ({x:F1},{y:F1},{z:F1})");

        var zoneServiceId = $"zone_{effectiveZone}";
        var onlineZones = GetAuthenticatedZoneServices();
        var moved = false;
        string? moveMsg = null;

        async Task<(bool movedOk, string? msg)> TryMoveOnZoneAsync(string serviceId)
        {
            var zoneArgs = new JsonObject
            {
                ["npc_instance_id"] = instanceId,
                ["pos_x"] = x,
                ["pos_y"] = y,
                ["pos_z"] = z,
                ["yaw"] = yaw,
            };
            var (zoneOk, zoneResp) = await AdminHub.SendCommandAndWaitAsync(serviceId, "move_npc_instance", zoneArgs, 5000);
            if (zoneOk && zoneResp != null &&
                zoneResp.Value.TryGetProperty("success", out var okEl) && okEl.GetBoolean() &&
                zoneResp.Value.TryGetProperty("data", out var zdata) &&
                zdata.TryGetProperty("moved", out var movedEl) && movedEl.GetBoolean())
            {
                var m = zdata.TryGetProperty("message", out var msgEl) ? msgEl.GetString() : null;
                return (true, m);
            }
            if (zoneOk && zoneResp != null)
            {
                var m = zoneResp.Value.TryGetProperty("error", out var e)
                    ? e.GetString()
                    : (zoneResp.Value.TryGetProperty("data", out var d2) && d2.TryGetProperty("message", out var m2)
                        ? m2.GetString()
                        : "zone retornou moved=false");
                return (false, m);
            }
            return (false, $"{serviceId} não respondeu ao move_npc_instance");
        }

        if (onlineZones.Contains(zoneServiceId, StringComparer.OrdinalIgnoreCase))
        {
            (moved, moveMsg) = await TryMoveOnZoneAsync(zoneServiceId);
        }

        if (!moved)
        {
            moveMsg = $"{zoneServiceId} não moveu a instância. MySQL gravado na zona {effectiveZone}.";
        }

        if (!moved && onlineZones.Count == 0)
        {
            moveMsg = $"{zoneServiceId} offline — MySQL atualizado; reinicie o zone ou suba o admin TCP";
        }

        await RefreshNpcInstancesAsync();
        var refreshed = NpcInstances.FirstOrDefault(i => i.InstanceId == instanceId);
        var dbConfirm = refreshed != null
            ? $"DB agora: ({refreshed.PosX:F1}, {refreshed.PosY:F1}, {refreshed.PosZ:F1})"
            : "DB: instância não apareceu no refresh";

        if (moved)
        {
            StatusText = $"Instância #{instanceId} movida. {dbConfirm}";
            MessageBox.Show(
                $"Posição da instância #{instanceId} atualizada.\n" +
                $"Enviado: ({x:F1}, {y:F1}, {z:F1}) zone={effectiveZone}\n{dbConfirm}\n\n" +
                "Runtime zone notificado (opcode 100).",
                "Posição atualizada",
                MessageBoxButton.OK,
                MessageBoxImage.Information);
        }
        else
        {
            StatusText = $"MySQL OK #{instanceId}. Runtime: {moveMsg}. {dbConfirm}";
            MessageBox.Show(
                $"MySQL gravou a posição da instância #{instanceId}.\n" +
                $"Enviado: ({x:F1}, {y:F1}, {z:F1})\n{dbConfirm}\n\n" +
                $"Runtime: {moveMsg}\n\n" +
                "Se o goblin não se moveu no PIE, reinicie o zone_server (build com move_npc_instance).",
                "Posição no banco (runtime pendente)",
                MessageBoxButton.OK,
                MessageBoxImage.Warning);
        }
    }

    [RelayCommand] private async Task DeleteNpcInstanceAsync(NpcInstanceRow? row)
    {
        if (row == null) return;
        if (MessageBox.Show($"Excluir instância NPC #{row.InstanceId} ({row.TemplateLabel})?", "Confirmar",
                MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;

        var zoneServiceId = $"zone_{row.ZoneId}";
        var despawnNote = $" Zone {zoneServiceId} desconectada: o NPC some no próximo restart/reload.";
        if (GetAuthenticatedZoneServices().Contains(zoneServiceId, StringComparer.OrdinalIgnoreCase))
        {
            var zoneArgs = new JsonObject { ["npc_instance_id"] = row.InstanceId };
            var (dok, dmsg) = await AdminHub.SendConfirmedAsync(zoneServiceId, "despawn_npc_instance", zoneArgs);
            despawnNote = dok ? " Despawn confirmado na zone." : $" Despawn sem confirmação ({dmsg}).";
        }

        var (ok, err, _) = await Php.DeleteNpcInstanceAsync(row.InstanceId);
        if (!ok)
        {
            StatusText = $"Erro ao excluir instância: {err}";
            MessageBox.Show(err, "Erro ao excluir instância");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "delete_npc_instance", row.InstanceId.ToString());
        StatusText = $"Instância NPC #{row.InstanceId} removida.{despawnNote}";
        await RefreshNpcInstancesAsync();
    }

    private Dictionary<string, object?> BuildNpcTemplatePayload()
    {
        return new Dictionary<string, object?>
        {
            ["npc_name"] = NewNpcName,
            ["level"] = NewNpcLevel,
            ["max_health"] = NewNpcMaxHealth,
            ["max_mana"] = NewNpcMaxMana,
            ["strength"] = NewNpcStrength,
            ["dexterity"] = NewNpcDexterity,
            ["vitality"] = NewNpcVitality,
            ["intelligence"] = NewNpcIntelligence,
            ["luck"] = NewNpcLuck,
            ["physical_attack"] = NewNpcPhysicalAttack,
            ["magic_attack"] = NewNpcMagicAttack,
            ["damage_type"] = NewNpcDamageType is "MAGIC" or "TRUE" ? NewNpcDamageType : "PHYSICAL",
            ["basic_power_coef"] = NewNpcBasicPowerCoef > 0 ? NewNpcBasicPowerCoef : 100,
            ["physical_defense"] = NewNpcPhysicalDefense,
            ["magic_defense"] = NewNpcMagicDefense,
            ["accuracy"] = NewNpcAccuracy,
            ["dodge"] = NewNpcDodge,
            ["critical"] = NewNpcCritical,
            ["critical_resistance"] = NewNpcCriticalResistance,
            ["double_attack_rate"] = NewNpcDoubleAttackRate,
            ["double_attack_resistance"] = NewNpcDoubleAttackResistance,
            ["stun_resist"] = Math.Clamp(NewNpcStunResist, 0, 100),
            ["silence_resist"] = Math.Clamp(NewNpcSilenceResist, 0, 100),
            ["root_resist"] = Math.Clamp(NewNpcRootResist, 0, 100),
            ["slow_resist"] = Math.Clamp(NewNpcSlowResist, 0, 100),
            ["cc_immune"] = NewNpcCcImmune ? 1 : 0,
            ["skeletal_mesh_path"] = NewNpcSkeletalMeshPath,
            ["anim_blueprint_path"] = NewNpcAnimBlueprintPath,
            ["anim_states_json"] = BuildAnimStatesJsonObject(),
            ["right_hand_mesh_path"] = NewNpcRightHandMeshPath,
            ["left_hand_mesh_path"] = NewNpcLeftHandMeshPath,
            ["right_hand_rel_x"] = NewNpcRightHandRelX,
            ["right_hand_rel_y"] = NewNpcRightHandRelY,
            ["right_hand_rel_z"] = NewNpcRightHandRelZ,
            ["right_hand_rel_pitch"] = NewNpcRightHandRelRotY,
            ["right_hand_rel_yaw"] = NewNpcRightHandRelRotZ,
            ["right_hand_rel_roll"] = NewNpcRightHandRelRotX,
            ["right_hand_rel_scale"] = NewNpcRightHandRelScale <= 0.01f ? 1f : NewNpcRightHandRelScale,
            ["left_hand_rel_x"] = NewNpcLeftHandRelX,
            ["left_hand_rel_y"] = NewNpcLeftHandRelY,
            ["left_hand_rel_z"] = NewNpcLeftHandRelZ,
            ["left_hand_rel_pitch"] = NewNpcLeftHandRelRotY,
            ["left_hand_rel_yaw"] = NewNpcLeftHandRelRotZ,
            ["left_hand_rel_roll"] = NewNpcLeftHandRelRotX,
            ["left_hand_rel_scale"] = NewNpcLeftHandRelScale <= 0.01f ? 1f : NewNpcLeftHandRelScale,
            ["mesh_scale"] = NewNpcMeshScale,
            ["is_editable"] = 1,
            ["is_attackable"] = NewNpcIsAttackable ? 1 : 0,
            ["interaction_radius"] = NewNpcInteractionRadius,
            ["collision_radius"] = NewNpcCollisionRadius < 1f ? 45f : NewNpcCollisionRadius,
            ["nameplate_radius"] = NewNpcNameplateRadius < 1f ? 2000f : NewNpcNameplateRadius,
            ["has_vendor"] = NewNpcHasVendor ? 1 : 0,
            ["has_quest_dialog"] = NewNpcHasQuestDialog ? 1 : 0,
            ["dialog_title"] = NewNpcDialogTitle,
            ["dialog_text"] = NewNpcDialogText,
            ["respawn_seconds"] = NewNpcRespawnSeconds,
            ["kill_exp"] = NewNpcKillExp,
            ["loot_lockout_hours"] = Math.Clamp(NewNpcLootLockoutHours, 0, 720),
            ["loot_lockout_max_kills"] = NewNpcLootLockoutMaxKills <= 0 ? 1 : Math.Min(100, NewNpcLootLockoutMaxKills),
            ["aggro_radius"] = NewNpcAggroRadius,
            ["leash_radius"] = NewNpcLeashRadius,
            ["attack_range"] = NewNpcAttackRange,
            ["combat_stop_range"] = NewNpcCombatStopRange,
            ["attack_cooldown_ms"] = NewNpcAttackCooldownMs,
            ["move_speed"] = NewNpcMoveSpeed,
            ["chase_speed_mult"] = NewNpcChaseSpeedMult,
            ["kite_speed_mult"] = NewNpcKiteSpeedMult,
            ["roam_radius"] = NewNpcRoamRadius,
            ["is_hostile"] = NewNpcIsHostile ? 1 : 0,
            ["basic_vfx_path"] = string.IsNullOrWhiteSpace(NewNpcBasicVfxPath) ? null : NewNpcBasicVfxPath.Trim(),
            ["basic_hit_vfx_path"] = string.IsNullOrWhiteSpace(NewNpcBasicHitVfxPath) ? null : NewNpcBasicHitVfxPath.Trim(),
        };
    }

    [RelayCommand] private async Task SaveNpcTemplateAsync()
    {
        if (string.IsNullOrWhiteSpace(NewNpcName))
        {
            MessageBox.Show("Informe o nome do template NPC.", "Validação");
            return;
        }

        var payload = BuildNpcTemplatePayload();
        bool ok;
        string err;
        int savedTemplateId = EditingNpcTemplateId;
        if (EditingNpcTemplateId > 0)
        {
            payload["npc_template_id"] = EditingNpcTemplateId;
            (ok, err, _) = await Php.UpdateNpcTemplateAsync(payload);
            if (!ok) { MessageBox.Show(err, "Erro ao salvar template"); return; }
            Audit.Log(AppConfig.Instance.AdminUsername, "update_npc_template", EditingNpcTemplateId.ToString());
            MarkEditorClean("npc");
            StatusText = $"Template NPC '{NewNpcName}' atualizado.";
            if (NewNpcHasVendor)
            {
                SelectedVendorNpcTemplateId = EditingNpcTemplateId;
                SelectedVendorNpcTemplateName = NewNpcName;
                await EnsureVendorInternalAsync(showErrors: false);
            }
            if (EditingNpcInstanceId > 0 &&
                MessageBox.Show(
                    $"Template salvo.\n\nTambém atualizar a posição da instância #{EditingNpcInstanceId} " +
                    $"para ({SpawnPosX:F1}, {SpawnPosY:F1}, {SpawnPosZ:F1})?",
                    "Atualizar posição da instância?",
                    MessageBoxButton.YesNo,
                    MessageBoxImage.Question) == MessageBoxResult.Yes)
            {
                await UpdateNpcInstancePositionAsync();
            }
            await ReloadZoneNpcInstancesAfterTemplateSaveAsync();
        }
        else
        {
            JsonDocument? created = null;
            (ok, err, created) = await Php.CreateNpcTemplateAsync(payload);
            if (!ok) { MessageBox.Show(err, "Erro ao criar template"); return; }
            if (created!.RootElement.TryGetProperty("npc_template_id", out var idEl) && idEl.ValueKind == System.Text.Json.JsonValueKind.Number)
                savedTemplateId = idEl.GetInt32();
            created.Dispose();
            Audit.Log(AppConfig.Instance.AdminUsername, "create_npc_template", NewNpcName);
            MarkEditorClean("npc");
            StatusText = $"Template NPC '{NewNpcName}' criado.";
            if (NewNpcHasVendor && savedTemplateId > 0)
            {
                SelectedVendorNpcTemplateId = savedTemplateId;
                SelectedVendorNpcTemplateName = NewNpcName;
                EditingNpcTemplateId = savedTemplateId;
                await EnsureVendorInternalAsync(showErrors: false);
            }
            if (savedTemplateId <= 0)
                NewNpcTemplate();
        }
        await RefreshNpcTemplatesAsync();
        if (savedTemplateId > 0)
        {
            var row = NpcTemplates.FirstOrDefault(t => t.Id == savedTemplateId);
            if (row != null)
                SelectedNpcTemplate = row;
        }
    }

    private async Task ReloadZoneNpcInstancesAfterTemplateSaveAsync()
    {
        var zones = GetAuthenticatedZoneServices();
        if (zones.Count == 0)
        {
            StatusText += " (offsets no MySQL; reinicie a zone ou conecte admin para reload)";
            return;
        }

        var reloaded = 0;
        foreach (var zoneServiceId in zones)
        {
            var (reloadOk, reloadResp) = await AdminHub.SendCommandAndWaitAsync(
                zoneServiceId, "reload_npc_instances", null, 8000);
            if (!reloadOk || reloadResp == null) continue;
            if (!reloadResp.Value.TryGetProperty("success", out var okEl) || !okEl.GetBoolean()) continue;
            if (reloadResp.Value.TryGetProperty("data", out var data) &&
                data.TryGetProperty("loaded", out var loadedEl))
            {
                reloaded += loadedEl.GetInt32();
            }
            else
            {
                ++reloaded;
            }
        }

        // Trava de loot (e kill_exp) moram no LootService: recarrega as tabelas também.
        foreach (var zoneServiceId in zones)
        {
            await AdminHub.SendCommandAndWaitAsync(zoneServiceId, "reload_loot", null, 5000);
        }

        StatusText += reloaded > 0
            ? $" Zone reload OK ({reloaded} NPC(s))."
            : " Zone reload enviado.";
    }

    [RelayCommand] private void EditNpcTemplate(NpcTemplateRow? row)
    {
        if (row == null) return;
        SelectedNpcTemplate = row;
    }

    private void LoadNpcTemplateFromRow(NpcTemplateRow row)
    {
        EditingNpcTemplateId = row.Id;
        NewNpcName = row.Name;
        NewNpcLevel = row.Level <= 0 ? 1 : row.Level;
        NewNpcMaxHealth = row.MaxHealth <= 0 ? 5000 : row.MaxHealth;
        NewNpcMaxMana = row.MaxMana;
        NewNpcStrength = row.Strength;
        NewNpcDexterity = row.Dexterity;
        NewNpcVitality = row.Vitality;
        NewNpcIntelligence = row.Intelligence;
        NewNpcLuck = row.Luck;
        NewNpcPhysicalAttack = row.PhysicalAttack;
        NewNpcMagicAttack = row.MagicAttack;
        NewNpcDamageType = string.IsNullOrWhiteSpace(row.DamageType) ? "PHYSICAL" : row.DamageType;
        NewNpcBasicPowerCoef = row.BasicPowerCoef > 0 ? row.BasicPowerCoef : 100;
        NewNpcPhysicalDefense = row.PhysicalDefense;
        NewNpcMagicDefense = row.MagicDefense;
        NewNpcAccuracy = row.Accuracy;
        NewNpcDodge = row.Dodge;
        NewNpcCritical = row.Critical;
        NewNpcCriticalResistance = row.CriticalResistance;
        NewNpcDoubleAttackRate = row.DoubleAttackRate;
        NewNpcDoubleAttackResistance = row.DoubleAttackResistance;
        NewNpcStunResist = row.StunResist;
        NewNpcSilenceResist = row.SilenceResist;
        NewNpcRootResist = row.RootResist;
        NewNpcSlowResist = row.SlowResist;
        NewNpcCcImmune = row.CcImmune;
        NewNpcSkeletalMeshPath = row.SkeletalMeshPath ?? "";
        NewNpcAnimBlueprintPath = row.AnimBlueprintPath ?? "";
        ApplyAnimStatesJsonToForm(row.AnimStatesJson);
        NewNpcRightHandMeshPath = row.RightHandMeshPath ?? "";
        NewNpcLeftHandMeshPath = row.LeftHandMeshPath ?? "";
        NewNpcRightHandRelX = row.RightHandRelX;
        NewNpcRightHandRelY = row.RightHandRelY;
        NewNpcRightHandRelZ = row.RightHandRelZ;
        NewNpcRightHandRelRotX = row.RightHandRelRotX;
        NewNpcRightHandRelRotY = row.RightHandRelRotY;
        NewNpcRightHandRelRotZ = row.RightHandRelRotZ;
        NewNpcRightHandRelScale = row.RightHandRelScale <= 0.01f ? 1f : row.RightHandRelScale;
        NewNpcLeftHandRelX = row.LeftHandRelX;
        NewNpcLeftHandRelY = row.LeftHandRelY;
        NewNpcLeftHandRelZ = row.LeftHandRelZ;
        NewNpcLeftHandRelRotX = row.LeftHandRelRotX;
        NewNpcLeftHandRelRotY = row.LeftHandRelRotY;
        NewNpcLeftHandRelRotZ = row.LeftHandRelRotZ;
        NewNpcLeftHandRelScale = row.LeftHandRelScale <= 0.01f ? 1f : row.LeftHandRelScale;
        NewNpcMeshScale = row.MeshScale <= 0 ? 1f : row.MeshScale;
        NewNpcIsAttackable = row.IsAttackable;
        NewNpcInteractionRadius = row.InteractionRadius <= 0 ? 300f : row.InteractionRadius;
        NewNpcCollisionRadius = row.CollisionRadius < 1f ? 45f : row.CollisionRadius;
        NewNpcNameplateRadius = row.NameplateRadius < 1f ? 2000f : row.NameplateRadius;
        NewNpcHasVendor = row.HasVendor;
        NewNpcHasQuestDialog = row.HasQuestDialog;
        NewNpcDialogTitle = row.DialogTitle ?? "";
        NewNpcDialogText = row.DialogText ?? "";
        NewNpcRespawnSeconds = row.RespawnSeconds <= 0 ? 30 : row.RespawnSeconds;
        NewNpcKillExp = row.KillExp;
        NewNpcLootLockoutHours = Math.Max(0, row.LootLockoutHours);
        NewNpcLootLockoutMaxKills = row.LootLockoutMaxKills <= 0 ? 1 : row.LootLockoutMaxKills;
        NewNpcAggroRadius = row.AggroRadius;
        NewNpcLeashRadius = row.LeashRadius;
        NewNpcAttackRange = row.AttackRange <= 0 ? 150f : row.AttackRange;
        NewNpcCombatStopRange = row.CombatStopRange;
        NewNpcAttackCooldownMs = row.AttackCooldownMs <= 0 ? 1500 : row.AttackCooldownMs;
        NewNpcMoveSpeed = row.MoveSpeed <= 0 ? 200f : row.MoveSpeed;
        NewNpcChaseSpeedMult = row.ChaseSpeedMult <= 0 ? 1.5f : row.ChaseSpeedMult;
        NewNpcKiteSpeedMult = row.KiteSpeedMult <= 0 ? 1f : row.KiteSpeedMult;
        NewNpcRoamRadius = row.RoamRadius;
        NewNpcIsHostile = row.IsHostile;
        NewNpcBasicVfxPath = row.BasicVfxPath ?? "";
        NewNpcBasicHitVfxPath = row.BasicHitVfxPath ?? "";
    }

    [RelayCommand] private void NewNpcTemplate()
    {
        if (!ConfirmDiscardChanges("npc")) return;
        using var editorScope = EditorLoadScope("npc");
        EditingNpcTemplateId = 0;
        EditingNpcInstanceId = 0;
        NewNpcName = "";
        NewNpcLevel = 1;
        NewNpcMaxHealth = 5000;
        NewNpcMaxMana = 1000;
        NewNpcStrength = 20;
        NewNpcDexterity = 20;
        NewNpcVitality = 20;
        NewNpcIntelligence = 20;
        NewNpcLuck = 20;
        NewNpcPhysicalAttack = 120;
        NewNpcMagicAttack = 80;
        NewNpcDamageType = "PHYSICAL";
        NewNpcBasicPowerCoef = 100;
        NewNpcPhysicalDefense = 80;
        NewNpcMagicDefense = 80;
        NewNpcAccuracy = 100;
        NewNpcDodge = 20;
        NewNpcCritical = 5;
        NewNpcCriticalResistance = 5;
        NewNpcDoubleAttackRate = 5;
        NewNpcDoubleAttackResistance = 5;
        NewNpcStunResist = 0;
        NewNpcSilenceResist = 0;
        NewNpcRootResist = 0;
        NewNpcSlowResist = 0;
        NewNpcCcImmune = false;
        NewNpcSkeletalMeshPath = "";
        NewNpcAnimBlueprintPath = "";
        NewNpcAnimAttacksCsv = "";
        NewNpcAnimHitsCsv = "";
        NewNpcAnimDeathPath = "";
        NewNpcAnimSkillPath = "";
        NewNpcAnimIdlePath = "";
        NewNpcAnimWalkPath = "";
        NewNpcAnimWalkFwdPath = "";
        NewNpcAnimWalkBwdPath = "";
        NewNpcAnimWalkLeftPath = "";
        NewNpcAnimWalkRightPath = "";
        NewNpcAnimRunFwdPath = "";
        NewNpcAnimRunBwdPath = "";
        NewNpcAnimRunLeftPath = "";
        NewNpcAnimRunRightPath = "";
        NewNpcAnimCastsCsv = "";
        NewNpcAnimBuffsCsv = "";
        NewNpcAnimDeathMs = 1500;
        NewNpcRightHandMeshPath = "";
        NewNpcLeftHandMeshPath = "";
        NewNpcRightHandRelX = 0f;
        NewNpcRightHandRelY = 0f;
        NewNpcRightHandRelZ = 0f;
        NewNpcRightHandRelRotX = 0f;
        NewNpcRightHandRelRotY = 0f;
        NewNpcRightHandRelRotZ = 0f;
        NewNpcRightHandRelScale = 1f;
        NewNpcLeftHandRelX = 0f;
        NewNpcLeftHandRelY = 0f;
        NewNpcLeftHandRelZ = 0f;
        NewNpcLeftHandRelRotX = 0f;
        NewNpcLeftHandRelRotY = 0f;
        NewNpcLeftHandRelRotZ = 0f;
        NewNpcLeftHandRelScale = 1f;
        NewNpcMeshScale = 1f;
        NewNpcIsAttackable = true;
        NewNpcInteractionRadius = 300f;
        NewNpcCollisionRadius = 45f;
        NewNpcNameplateRadius = 2000f;
        NewNpcHasVendor = false;
        NewNpcHasQuestDialog = false;
        NewNpcDialogTitle = "";
        NewNpcDialogText = "";
        NewNpcRespawnSeconds = 30;
        NewNpcKillExp = 0;
        NewNpcLootLockoutHours = 0;
        NewNpcLootLockoutMaxKills = 1;
        NewNpcAggroRadius = 0f;
        NewNpcLeashRadius = 0f;
        NewNpcAttackRange = 150f;
        NewNpcCombatStopRange = 0f;
        NewNpcAttackCooldownMs = 1500;
        NewNpcMoveSpeed = 200f;
        NewNpcChaseSpeedMult = 1.5f;
        NewNpcKiteSpeedMult = 1f;
        NewNpcRoamRadius = 800f;
        NewNpcIsHostile = false;
        NewNpcBasicVfxPath = "";
        NewNpcBasicHitVfxPath = "";
    }

    [RelayCommand] private async Task SpawnNpcAsync()
    {
        if (System.Windows.Input.Keyboard.FocusedElement is System.Windows.Controls.TextBox tb)
            tb.GetBindingExpression(System.Windows.Controls.TextBox.TextProperty)?.UpdateSource();

        var templateId = ResolveNpcTemplateIdForSpawn();
        if (templateId <= 0)
        {
            StatusText = "Criar instância: selecione um template na lista antes.";
            MessageBox.Show(
                "Selecione um template na aba Templates (ex.: Warrior Goblin).\n\n" +
                "Depois informe Zone/X/Y/Z e clique em Criar nova instância.",
                "Validação");
            return;
        }

        var effectiveZone = ResolveSpawnZoneId();

        var x = SpawnPosX;
        var y = SpawnPosY;
        var z = SpawnPosZ;
        var yaw = SpawnYaw;

        if (MessageBox.Show(
                $"Criar NOVA instância do template #{templateId}?\n\n" +
                $"Zone: {effectiveZone}\n" +
                $"Posição: ({x:F1}, {y:F1}, {z:F1}) yaw={yaw:F1}\n\n" +
                "Isso NÃO move a instância já existente — cria outra cópia no mundo.",
                "Criar nova instância",
                MessageBoxButton.YesNo,
                MessageBoxImage.Question) != MessageBoxResult.Yes)
            return;

        StatusText = $"Criando instância template #{templateId} na zone {effectiveZone}...";

        var zoneServiceId = $"zone_{effectiveZone}";
        var onlineZones = GetAuthenticatedZoneServices();
        if (onlineZones.Count == 0)
        {
            MessageBox.Show(
                "Nenhum zone_server com admin conectado.\n\n" +
                "Inicie zone_0 na aba Servers para o NPC aparecer no PIE.",
                "Zone offline",
                MessageBoxButton.OK,
                MessageBoxImage.Warning);
            return;
        }

        if (!onlineZones.Contains(zoneServiceId, StringComparer.OrdinalIgnoreCase))
        {
            var onlineList = string.Join(", ", onlineZones);
            if (MessageBox.Show(
                    $"O admin de {zoneServiceId} não está conectado.\n" +
                    $"Zones online: {onlineList}\n\n" +
                    $"Continuar gravando no MySQL com zone_id={effectiveZone} mesmo assim?",
                    "Zone admin ausente",
                    MessageBoxButton.YesNo,
                    MessageBoxImage.Warning) != MessageBoxResult.Yes)
                return;
        }

        var payload = new Dictionary<string, object?>
        {
            ["npc_template_id"] = templateId,
            ["zone_id"] = effectiveZone,
            ["pos_x"] = x,
            ["pos_y"] = y,
            ["pos_z"] = z,
            ["yaw"] = yaw,
        };

        var (ok, err, data) = await Php.SpawnNpcAsync(payload);
        if (!ok)
        {
            StatusText = $"Criar instância falhou: {err}";
            MessageBox.Show(err, "Erro ao criar instância");
            return;
        }

        int instanceId = 0;
        if (data != null && data.RootElement.TryGetProperty("npc_instance_id", out var idEl))
        {
            instanceId = idEl.ValueKind == JsonValueKind.Number
                ? idEl.GetInt32()
                : (int.TryParse(idEl.GetString(), out var parsed) ? parsed : 0);
        }
        data?.Dispose();

        if (instanceId <= 0)
        {
            StatusText = "API retornou sucesso sem npc_instance_id.";
            MessageBox.Show("A API não retornou npc_instance_id. Verifique logs PHP/MySQL.", "Criar instância");
            return;
        }

        EditingNpcInstanceId = instanceId;
        Audit.Log(AppConfig.Instance.AdminUsername, "spawn_npc", $"{templateId} zone={effectiveZone} instance={instanceId}");
        await RefreshNpcInstancesAsync();
        SelectedNpcInstance = NpcInstances.FirstOrDefault(i => i.InstanceId == instanceId);

        var zoneArgs = new JsonObject { ["npc_instance_id"] = instanceId };
        var (zoneOk, zoneResp) = await AdminHub.SendCommandAndWaitAsync(zoneServiceId, "spawn_npc_instance", zoneArgs, 6000);

        if (TryParseSpawnZoneResponse(zoneResp, out var spawned, out var spawnMsg, out var serverZoneId))
        {
            if (spawned)
            {
                StatusText = $"Nova instância #{instanceId} criada e enviada ao {zoneServiceId}.";
                MessageBox.Show(
                    $"Nova instância #{instanceId} criada.\n" +
                    $"Template #{templateId} em ({x:F1}, {y:F1}, {z:F1}) zone={effectiveZone}.\n\n" +
                    "Deve aparecer no PIE sem reiniciar o zone.",
                    "Instância criada",
                    MessageBoxButton.OK,
                    MessageBoxImage.Information);
                return;
            }

            if (spawnMsg?.Contains("CombatCoreEngine", StringComparison.OrdinalIgnoreCase) == true)
            {
                StatusText = $"MySQL OK #{instanceId}; zone sem CombatCoreEngine.";
                MessageBox.Show(
                    $"Instância #{instanceId} gravada no MySQL, mas o zone não tem CombatCoreEngine.\n\n{spawnMsg}",
                    "Instância no banco",
                    MessageBoxButton.OK,
                    MessageBoxImage.Warning);
                return;
            }
        }

        if (onlineZones.Contains(zoneServiceId, StringComparer.OrdinalIgnoreCase))
        {
            var (reloadOk, reloadResp) = await AdminHub.SendCommandAndWaitAsync(zoneServiceId, "reload_npc_instances", null, 6000);
            if (reloadOk && reloadResp != null &&
                reloadResp.Value.TryGetProperty("success", out var reloadSuccess) && reloadSuccess.GetBoolean() &&
                reloadResp.Value.TryGetProperty("data", out var reloadData) &&
                reloadData.TryGetProperty("loaded", out var loadedEl) && loadedEl.GetInt32() > 0)
            {
                StatusText = $"Instância #{instanceId} carregada via reload ({loadedEl.GetInt32()}).";
                MessageBox.Show(
                    $"Nova instância #{instanceId} no MySQL; reload carregou {loadedEl.GetInt32()} NPC(s) no zone.",
                    "Instância criada (reload)",
                    MessageBoxButton.OK,
                    MessageBoxImage.Information);
                return;
            }
        }

        if (zoneOk && zoneResp != null)
        {
            var root = zoneResp.Value;
            if (!root.TryGetProperty("success", out var okEl) || !okEl.GetBoolean())
            {
                var zoneErr = root.TryGetProperty("error", out var e) ? e.GetString() : "Erro no zone";
                StatusText = $"MySQL OK #{instanceId}; zone: {zoneErr}";
                MessageBox.Show(
                    $"Instância #{instanceId} gravada no MySQL, mas o zone retornou erro:\n{zoneErr}",
                    "Instância parcial",
                    MessageBoxButton.OK,
                    MessageBoxImage.Warning);
                return;
            }

            StatusText = $"MySQL OK #{instanceId}; zone: {spawnMsg ?? "falha"}";
            MessageBox.Show(
                $"Instância #{instanceId} no MySQL (zone_id={effectiveZone}), mas o zone não spawnou:\n{spawnMsg}\n\n" +
                $"Servidor: {zoneServiceId} (zone_id={serverZoneId}).",
                "Instância parcial",
                MessageBoxButton.OK,
                MessageBoxImage.Warning);
            return;
        }

        var onlineZonesList = onlineZones.Count > 0 ? string.Join(", ", onlineZones) : "(nenhuma)";
        StatusText = $"MySQL OK #{instanceId}; {zoneServiceId} sem resposta.";
        MessageBox.Show(
            $"Instância #{instanceId} gravada no MySQL (zone_id={effectiveZone}).\n\n" +
            $"{zoneServiceId} não respondeu ao spawn_npc_instance.\n" +
            $"Zones admin online: {onlineZonesList}",
            "Instância no banco",
            MessageBoxButton.OK,
            MessageBoxImage.Warning);
    }

    /// <summary>Duplica o template da instância selecionada nas coords atuais do formulário.</summary>
    [RelayCommand] private async Task DuplicateNpcInstanceAsync(NpcInstanceRow? row)
    {
        row ??= SelectedNpcInstance;
        if (row == null)
        {
            MessageBox.Show(
                "Selecione uma instância na aba Instâncias no mundo.\n\n" +
                "Depois ajuste X/Y/Z (ou Copiar posição do player) e use Duplicar.",
                "Duplicar instância");
            return;
        }

        if (SelectedNpcTemplate == null || SelectedNpcTemplate.Id != row.TemplateId)
        {
            var tpl = NpcTemplates.FirstOrDefault(t => t.Id == row.TemplateId);
            if (tpl != null)
                SelectedNpcTemplate = tpl;
            else
                EditingNpcTemplateId = row.TemplateId;
        }

        var samePos = Math.Abs(SpawnPosX - row.PosX) < 0.01f
                      && Math.Abs(SpawnPosY - row.PosY) < 0.01f
                      && Math.Abs(SpawnPosZ - row.PosZ) < 0.01f;
        if (samePos)
        {
            var r = MessageBox.Show(
                $"As coordenadas do formulário são as mesmas da instância #{row.InstanceId}.\n\n" +
                "Deseja copiar a posição do player online antes de duplicar?\n\n" +
                "Sim = copiar player e criar\nNão = criar mesmo assim nestas coords\nCancelar = abortar",
                "Mesma posição",
                MessageBoxButton.YesNoCancel,
                MessageBoxImage.Question);
            if (r == MessageBoxResult.Cancel) return;
            if (r == MessageBoxResult.Yes)
            {
                if (Players.Count == 0)
                {
                    MessageBox.Show("Nenhum player online para copiar a posição.", "Duplicar");
                    return;
                }
                CopySpawnFromPlayer();
            }
        }

        await SpawnNpcAsync();
    }
    private static bool TryParseSpawnZoneResponse(JsonElement? zoneResp, out bool spawned, out string? message, out int serverZoneId)
    {
        spawned = false;
        message = null;
        serverZoneId = -1;
        if (zoneResp == null) return false;

        var root = zoneResp.Value;
        if (!root.TryGetProperty("success", out var okEl) || !okEl.GetBoolean()) return true;
        if (!root.TryGetProperty("data", out var zoneData)) return true;

        spawned = zoneData.TryGetProperty("spawned", out var sp) && sp.GetBoolean();
        message = zoneData.TryGetProperty("message", out var m) ? m.GetString() : null;
        if (zoneData.TryGetProperty("server_zone_id", out var sz)) serverZoneId = sz.GetInt32();
        return true;
    }

    /// <summary>
    /// Comando admin com confirmação: espera a resposta do serviço, mostra ok/falha e audita o
    /// resultado real (antes o comando sumia sem aviso com o canal caído e o Audit registrava mesmo assim).
    /// </summary>
    private async Task<bool> RunConfirmedAdminCommandAsync(
        string serviceId, string cmd, JsonObject? args, string auditDetail, bool showErrorDialog = true, int timeoutMs = 5000)
    {
        var (ok, msg) = await AdminHub.SendConfirmedAsync(serviceId, cmd, args, timeoutMs);
        var who = AppConfig.Instance.AdminUsername;
        if (ok)
        {
            Audit.Log(who, cmd, auditDetail);
            StatusText = $"{cmd} aplicado em {serviceId}." + (string.IsNullOrWhiteSpace(msg) ? "" : $" {msg}");
            return true;
        }
        Audit.Log(who, cmd + "_falhou", $"{serviceId}: {msg} | {auditDetail}");
        StatusText = $"Falha: {cmd} em {serviceId}: {msg}";
        if (showErrorDialog)
            MessageBox.Show($"O comando {cmd} não foi aplicado em {serviceId}.\n\n{msg}", "Comando admin",
                MessageBoxButton.OK, MessageBoxImage.Warning);
        return false;
    }

    /// <summary>Kick/Teleport/Broadcast só habilitam com um player selecionado (o botão reavalia ao mudar o parâmetro).</summary>
    private static bool HasPlayer(PlayerInfo? player) => player != null;

    [RelayCommand(CanExecute = nameof(HasPlayer))] private async Task KickPlayerAsync(PlayerInfo? player)
    {
        if (player == null) return;
        if (MessageBox.Show($"Kick player {player.PlayerId} ({player.Name})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var args = new JsonObject { ["player_id"] = player.PlayerId };
        await RunConfirmedAdminCommandAsync(player.ZoneService, "kick_player", args, $"{player.PlayerId}");
    }

    [RelayCommand(CanExecute = nameof(HasPlayer))] private async Task TeleportPlayerAsync(PlayerInfo? player)
    {
        if (player == null) return;
        var inv = System.Globalization.CultureInfo.InvariantCulture;
        var x = InputPrompt.Show("Coordenada X:", "Teleport", player.X.ToString("F1", inv));
        var y = InputPrompt.Show("Coordenada Y:", "Teleport", player.Y.ToString("F1", inv));
        var z = InputPrompt.Show("Coordenada Z:", "Teleport", player.Z.ToString("F1", inv));
        if (x == null || y == null || z == null) return;
        // Aceita "123.4" e "123,4" (antes, em pt-BR, "123.4" virava 1234).
        if (!DecimalInput.TryParse(x, out var dx) || !DecimalInput.TryParse(y, out var dy) || !DecimalInput.TryParse(z, out var dz))
        {
            MessageBox.Show("Coordenada inválida. Use números como 1234.5 ou 1234,5.", "Teleport", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }
        float fx = (float)dx, fy = (float)dy, fz = (float)dz;
        var pos = string.Format(inv, "{0:0.##}, {1:0.##}, {2:0.##}", fx, fy, fz);
        if (MessageBox.Show($"Teleportar {player.Name} para ({pos})?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var args = new JsonObject
        {
            ["player_id"] = player.PlayerId,
            ["x"] = fx,
            ["y"] = fy,
            ["z"] = fz
        };
        await RunConfirmedAdminCommandAsync(player.ZoneService, "teleport", args, $"{player.PlayerId} {pos}");
    }

    [RelayCommand(CanExecute = nameof(HasPlayer))] private async Task BroadcastToZoneAsync(PlayerInfo? player)
    {
        if (player == null) return;
        var msg = InputPrompt.Show("Mensagem broadcast:", "Broadcast", "");
        if (string.IsNullOrWhiteSpace(msg)) return;
        if (MessageBox.Show($"Enviar broadcast na zone {player.ZoneService}?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var args = new JsonObject { ["message"] = msg };
        await RunConfirmedAdminCommandAsync(player.ZoneService, "broadcast", args, msg);
    }

    [RelayCommand] private void ExportLogs(string? serviceId)
    {
        var dlg = new Microsoft.Win32.SaveFileDialog
        {
            Filter = "Log files (*.log)|*.log|Text (*.txt)|*.txt",
            FileName = string.IsNullOrEmpty(serviceId) ? "umbra_all.log" : $"{serviceId}.log"
        };
        if (dlg.ShowDialog() != true) return;
        IEnumerable<string> lines;
        if (string.IsNullOrEmpty(serviceId))
            lines = AllLogs;
        else if (LogLines.TryGetValue(serviceId, out var col))
            lines = col;
        else
            return;
        File.WriteAllLines(dlg.FileName, lines);
        Audit.Log(AppConfig.Instance.AdminUsername, "export_logs", dlg.FileName);
    }

    public void GmHistoryUp()
    {
        if (GmHistory.Count == 0) return;
        GmHistoryIndex = Math.Max(0, GmHistoryIndex - 1);
        GmInput = GmHistory[GmHistoryIndex];
    }

    public void GmHistoryDown()
    {
        if (GmHistory.Count == 0) return;
        GmHistoryIndex = Math.Min(GmHistory.Count, GmHistoryIndex + 1);
        GmInput = GmHistoryIndex >= GmHistory.Count ? "" : GmHistory[GmHistoryIndex];
    }

    public void GmAutocompleteTab()
    {
        var parts = GmInput.Trim().Split(' ', StringSplitOptions.RemoveEmptyEntries);
        var prefix = parts.Length > 0 ? parts[0] : GmInput.Trim();
        var match = GmCommands
            .Where(c => c.AppliesTo(SelectedGmService))
            .Select(c => c.Name)
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .FirstOrDefault(c => c.StartsWith(prefix, StringComparison.OrdinalIgnoreCase));
        if (match != null) GmInput = match + (parts.Length > 1 ? " " + string.Join(' ', parts.Skip(1)) : " ");
    }

    // ============== Scheduler: ações rápidas ==============

    [ObservableProperty] private string _newTaskDescription = "";
    [ObservableProperty] private string _newTaskAction = "broadcast_zones";
    [ObservableProperty] private string _newTaskTarget = "";
    [ObservableProperty] private int _newTaskIntervalMinutes = 30;

    public IReadOnlyList<string> TaskActionTypes { get; } = new[]
    {
        "restart_stack", "restart_service", "broadcast_zones", "save_positions",
        "reload_config", "custom_command"
    };

    [RelayCommand] private void ScheduleRestartAll() =>
        AddSchedulerTask("restart_all", "Restart stack", 360, "restart_stack", "");

    [RelayCommand] private void ScheduleSavePositions() =>
        AddSchedulerTask("save_positions", "Save player positions (force)", 15, "save_positions", "");

    [RelayCommand] private void ScheduleReloadConfig() =>
        AddSchedulerTask("reload_config", "Reload config in all services", 60, "reload_config", "");

    [RelayCommand] private void ScheduleHourlyBroadcast() =>
        AddSchedulerTask("broadcast", "Broadcast '[ServerInfo] Online' a todas zonas", 30,
            "broadcast_zones", "[ServerInfo] Servidor online — boas aventuras!");

    [RelayCommand] private void ScheduleStatsLog() =>
        AddSchedulerTask("stats_log", "Logar stats no auditoria", 5, "custom_command", "");

    [RelayCommand] private void AddCustomTask()
    {
        if (string.IsNullOrWhiteSpace(NewTaskDescription))
        {
            MessageBox.Show("Informe uma descrição para a tarefa.", "Validação");
            return;
        }
        if (NewTaskIntervalMinutes <= 0)
        {
            MessageBox.Show("Intervalo deve ser maior que zero (em minutos).", "Validação");
            return;
        }
        AddSchedulerTask(NewTaskAction, NewTaskDescription, NewTaskIntervalMinutes, NewTaskAction, NewTaskTarget);
        NewTaskDescription = "";
        NewTaskTarget = "";
    }

    private void AddSchedulerTask(string baseId, string description, int minutes,
                                  string action, string target)
    {
        var runner = BuildSchedulerRunner(action, target);
        var id = Scheduler.AddTask(baseId, description, minutes, action, target, runner);
        var item = new ScheduledTaskItem
        {
            Id = id,
            Description = description,
            Action = action,
            Target = target,
            IntervalMinutes = minutes,
            NextRun = Scheduler.GetNextRun(id) ?? DateTime.UtcNow.AddMinutes(minutes),
            Enabled = true
        };
        ScheduledTasks.Add(item);
        StatusText = $"Tarefa '{id}' agendada (a cada {minutes} min).";
    }

    [RelayCommand] private async Task RunTaskNow(ScheduledTaskItem? task)
    {
        if (task == null) return;
        await Scheduler.RunNowAsync(task.Id);
    }

    [RelayCommand] private void ToggleTask(ScheduledTaskItem? task)
    {
        if (task == null) return;
        task.Enabled = !task.Enabled;
        Scheduler.SetEnabled(task.Id, task.Enabled);
        StatusText = $"Tarefa '{task.Id}' {(task.Enabled ? "ativada" : "pausada")}.";
    }

    [RelayCommand] private void RemoveTask(ScheduledTaskItem? task)
    {
        if (task == null) return;
        var r = MessageBox.Show($"Remover tarefa '{task.Id}'?", "Confirmar",
            MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;
        Scheduler.RemoveTask(task.Id);
        ScheduledTasks.Remove(task);
    }

    public string GetServiceStat(string serviceId) =>
        _serviceStats.TryGetValue(serviceId, out var s) ? s : "-";

    public void Dispose()
    {
        if (_isDisposed) return;
        _isDisposed = true;
        _pollTimer.Stop();
        _playersTimer.Stop();
        try { AdminHub.Dispose(); } catch { /* ignore */ }
        try { LogTailer.Dispose(); } catch { /* ignore */ }
        try { Metrics.Dispose(); } catch { /* ignore */ }
        try { Audit.Dispose(); } catch { /* ignore */ }
        try { Scheduler.Dispose(); } catch { /* ignore */ }
    }
}
