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
    public ObservableCollection<ScheduledTaskItem> ScheduledTasks { get; } = new();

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
    public ObservableCollection<ItemRow> Items { get; } = new();
    public ObservableCollection<NpcTemplateRow> NpcTemplates { get; } = new();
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

    [ObservableProperty] private string _auditFilter = "";
    public ObservableCollection<AuditLogRow> AuditLogs { get; } = new();

    [ObservableProperty] private Visibility _tabVisibilityOps = Visibility.Collapsed;
    [ObservableProperty] private Visibility _tabVisibilityContent = Visibility.Collapsed;
    [ObservableProperty] private Visibility _tabVisibilitySuper = Visibility.Collapsed;

    [ObservableProperty] private string _statusText = "Pronto";
    [ObservableProperty] private int _totalPlayers;
    [ObservableProperty] private string _configJson = "";
    [ObservableProperty] private string _configStatus = "";
    [ObservableProperty] private string _gmInput = "";
    [ObservableProperty] private string _selectedGmService = "auth";
    [ObservableProperty] private string _newItemName = "";
    [ObservableProperty] private string _newItemType = "weapon";
    [ObservableProperty] private string _newItemSubtype = "";
    [ObservableProperty] private string _newItemRarity = "common";
    [ObservableProperty] private string _newItemSlot = "none";
    [ObservableProperty] private string _newItemSkeletalMeshPath = "";
    [ObservableProperty] private int _newItemRequiredLevel = 1;
    [ObservableProperty] private int _editingItemId; // 0 = modo "novo", >0 = editando

    [ObservableProperty] private int _editingNpcTemplateId;
    [ObservableProperty] private long _editingNpcInstanceId;
    [ObservableProperty] private string _newNpcName = "";
    [ObservableProperty] private int _newNpcLevel = 1;
    [ObservableProperty] private int _newNpcMaxHealth = 5000;

    public string[] NpcDamageTypeOptions { get; } = ["PHYSICAL", "MAGIC", "TRUE"];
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
    [ObservableProperty] private int _spawnZoneId = 0;
    [ObservableProperty] private float _spawnPosX = 1000;
    [ObservableProperty] private float _spawnPosY = 0;
    [ObservableProperty] private float _spawnPosZ = 200;
    [ObservableProperty] private float _spawnYaw = 0;
    [ObservableProperty] private NpcTemplateRow? _selectedNpcTemplate;
    [ObservableProperty] private NpcInstanceRow? _selectedNpcInstance;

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
        AdminHub.ClientError += (id, err) => OnUi(() => SetStickyStatus($"[{id}] {err}", 20));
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
        _ = InitSafeAsync();
    }

    /// <summary>InitAsync roda sem await: uma exceção ali parava a carga inicial sem aviso.</summary>
    private async Task InitSafeAsync()
    {
        try { await InitAsync(); }
        catch (Exception ex)
        {
            if (_isDisposed) return;
            StatusText = $"Falha na carga inicial: {ex.Message}. Use Atualizar (F5) na tela.";
        }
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
            if (_isDisposed) return;
            await RefreshItemSetsAsync();
        }
        if (_isDisposed) return;
        if (TabVisibilitySuper == Visibility.Visible)
        {
            await RefreshGameRatesAsync();
            if (_isDisposed) return;
            await RefreshPvpSettingsAsync();
            if (_isDisposed) return;
            await RefreshArenaSettingsAsync();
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
            // Roda dentro do loop de leitura do admin (Invoke): exceção aqui derrubava o canal.
            try { HandleAdminResponse(serviceId, cmd, json); }
            catch (Exception ex) when (ex is InvalidOperationException or FormatException or KeyNotFoundException)
            {
                AppendGm($"[{serviceId}] {cmd}: resposta em formato inesperado ({ex.Message})");
            }
        });
    }

    private void HandleAdminResponse(string serviceId, string cmd, JsonElement json)
    {
        {
            if (!json.TryGetProperty("success", out var ok) || ok.ValueKind != JsonValueKind.True)
            {
                var err = json.TryGetProperty("error", out var e) ? e.GetString() : "erro";
                AppendGm($"[{serviceId}] {cmd} FALHOU: {err}");
                return;
            }

            if (!json.TryGetProperty("data", out var data)) return;

            // Comandos automáticos do polling: tratam dado e NÃO poluem o GM Console
            if (cmd == "stats" && !_lastUserCmd.Contains((serviceId, cmd)))
            {
                var cpu = TryGetDoubleProp(data, "cpu_pct");
                var mem = TryGetDoubleProp(data, "mem_mb");
                var up = TryGetIntProp(data, "uptime_s");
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
        }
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
        if (data.TryGetProperty("zone_id", out _)) zone.ZoneId = TryGetIntProp(data, "zone_id");
        if (data.TryGetProperty("port", out _)) zone.Port = (ushort)Math.Clamp(TryGetIntProp(data, "port"), 0, ushort.MaxValue);
        zone.PlayersOnline = TryGetIntProp(data, "players_online");
        if (data.TryGetProperty("running", out var r)) zone.Online = TryGetBool(r);
    }

    private IReadOnlyList<string> GetAuthenticatedZoneServices() =>
        Definitions.Where(d => d.IsZone && AdminHub.GetClient(d.Id)?.IsAuthenticated == true)
            .Select(d => d.Id)
            .ToList();

    private readonly Dictionary<string, List<PlayerInfo>> _playersByZone = new();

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
