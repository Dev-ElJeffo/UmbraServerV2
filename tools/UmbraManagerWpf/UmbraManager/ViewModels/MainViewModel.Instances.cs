using System.Collections.ObjectModel;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Aba Instâncias (etapa 4): CRUD de instance_templates, cópias abertas nas zones (list/close_instance)
/// e o vínculo molde/portal do NPC selecionado na aba NPCs.
/// </summary>
public partial class MainViewModel
{
    public ObservableCollection<InstanceTemplateRow> InstanceTemplates { get; } = new();

    [ObservableProperty] private int _editingInstanceTemplateId;
    [ObservableProperty] private string _instanceFormCode = "";
    [ObservableProperty] private string _instanceFormName = "";
    [ObservableProperty] private string _instanceFormDescription = "";
    [ObservableProperty] private int _instanceFormZoneId;
    [ObservableProperty] private string _instanceFormMapPath = "/Game/Maps/Instances/";
    [ObservableProperty] private double _instanceFormOriginX = 600000;
    [ObservableProperty] private double _instanceFormOriginY = -900000;
    [ObservableProperty] private double _instanceFormOriginZ;
    [ObservableProperty] private double _instanceFormSlotSpacing = 150000;
    [ObservableProperty] private double _instanceFormEntryX;
    [ObservableProperty] private double _instanceFormEntryY;
    [ObservableProperty] private double _instanceFormEntryZ = 100;
    [ObservableProperty] private double _instanceFormEntryYaw;
    [ObservableProperty] private int _instanceFormMinLevel = 1;
    [ObservableProperty] private int _instanceFormMaxPlayers = 5;
    [ObservableProperty] private bool _instanceFormPartyRequired;
    [ObservableProperty] private int _instanceFormTimeLimitMinutes;
    [ObservableProperty] private int _instanceFormEmptyCloseSeconds = 120;
    [ObservableProperty] private int _instanceFormMaxCopies = 12;
    [ObservableProperty] private bool _instanceFormIsActive = true;

    // --- Dungeon (etapa 5) ---
    public IReadOnlyList<string> DungeonCompletionModes { get; } = new List<string> { "final_boss", "all_bosses" };
    public IReadOnlyList<string> DungeonLockoutResets { get; } = new List<string> { "daily", "weekly", "none" };
    /// <summary>"" = inimigo comum; trash; boss; final_boss.</summary>
    public IReadOnlyList<string> DungeonRoles { get; } = new List<string> { "", "trash", "boss", "final_boss" };
    public ObservableCollection<DungeonDifficultyRow> DungeonDifficulties { get; } = new();
    public ObservableCollection<DungeonRewardRow> DungeonRewards { get; } = new();
    [ObservableProperty] private bool _instanceFormIsDungeon;
    [ObservableProperty] private string _instanceFormCompletionMode = "final_boss";
    [ObservableProperty] private int _instanceFormRewardExp;
    [ObservableProperty] private int _instanceFormRewardGold;
    [ObservableProperty] private string _instanceFormLockoutReset = "daily";
    [ObservableProperty] private int _instanceFormCompletionCloseSeconds = 300;
    /// <summary>Vida dos inimigos pelo tamanho do grupo (party_hp_scale). Vazio = sem escala.</summary>
    [ObservableProperty] private string _instanceFormPartyHpScale = "";
    [ObservableProperty] private string _npcInstanceFormDungeonRole = "";
    // Céu da instância (add_instance_templates_sky.sql): vazio = céu do mundo; "none" = sem esfera.
    [ObservableProperty] private string _instanceFormSkyMeshPath = "";
    [ObservableProperty] private string _instanceFormSkyMaterialPath = "";
    [ObservableProperty] private double _instanceFormSkyScale = 100;
    [ObservableProperty] private double _instanceFormSkyOffsetZ;

    // --- Arena (etapa B) ---
    [ObservableProperty] private bool _instanceFormIsArena;
    /// <summary>Modos aceitos ("1,3,5").</summary>
    [ObservableProperty] private string _instanceFormArenaModes = "1,3,5";
    /// <summary>JSON [{x,y,z,yaw}] locais; vazio = entrada ±600 em X.</summary>
    [ObservableProperty] private string _instanceFormTeamASpawnsJson = "";
    [ObservableProperty] private string _instanceFormTeamBSpawnsJson = "";
    /// <summary>Arquibancada (etapa E2): JSON [{x,y,z,yaw}] locais; vazio = sem espectadores.</summary>
    [ObservableProperty] private string _instanceFormSpectatorSpawnsJson = "";
    [ObservableProperty] private double _instanceFormSpectatorRadius = 1200;
    // Catálogo de mapas da arena (fase F3; add_arena_spectate_maps.sql).
    [ObservableProperty] private string _instanceFormArenaDisplayName = "";
    [ObservableProperty] private string _instanceFormArenaThumbPath = "";
    [ObservableProperty] private bool _instanceFormArenaInRotation = true;
    [ObservableProperty] private double _instanceFormSpawnRadius = 600;
    [ObservableProperty] private double _instanceFormFloorZ;
    /// <summary>JSON [{x,y,r}] para os bots (etapa D).</summary>
    [ObservableProperty] private string _instanceFormObstaclesJson = "";

    /// <summary>Resumo das cópias abertas (list_instances de cada zone).</summary>
    [ObservableProperty] private string _activeInstancesText = "Clique em \"Cópias abertas\" para consultar as zones.";
    [ObservableProperty] private int _closeInstanceId;

    // Vínculo do NPC selecionado (aba NPCs → Instâncias no mundo).
    [ObservableProperty] private int _npcInstanceFormInstanceTemplateId;
    [ObservableProperty] private int _npcInstanceFormPortalTemplateId;
    /// <summary>Arena (etapa C): o NPC abre a fila da arena (só mundo aberto, não portal).</summary>
    [ObservableProperty] private bool _npcInstanceFormArenaMaster;
    /// <summary>E5: grupo do pack ("" = sem pack; letras, números e _).</summary>
    [ObservableProperty] private string _npcInstanceFormPackGroup = "";
    [ObservableProperty] private string _npcInstanceLinkTitle = "Instâncias: selecione um NPC na lista";

    public string InstanceFormTitleText => EditingInstanceTemplateId > 0
        ? $"Editar instância #{EditingInstanceTemplateId}"
        : "Nova instância";
    public string InstanceSaveButtonText => EditingInstanceTemplateId > 0 ? "Salvar" : "Criar";

    partial void OnEditingInstanceTemplateIdChanged(int value)
    {
        OnPropertyChanged(nameof(InstanceFormTitleText));
        OnPropertyChanged(nameof(InstanceSaveButtonText));
    }

    [RelayCommand]
    private async Task RefreshInstanceTemplatesAsync()
    {
        var (ok, err, data) = await Php.ListInstanceTemplatesAsync();
        if (!ok || data == null)
        {
            MessageBox.Show(err, "Erro ao listar instâncias");
            return;
        }
        InstanceTemplates.Clear();
        if (data.RootElement.TryGetProperty("templates", out var arr))
        {
            foreach (var el in arr.EnumerateArray())
            {
                InstanceTemplates.Add(new InstanceTemplateRow
                {
                    InstanceTemplateId = TryGetIntProp(el, "instance_template_id"),
                    Code = TryGetStringProp(el, "code"),
                    Name = TryGetStringProp(el, "name"),
                    Description = TryGetStringProp(el, "description"),
                    ZoneId = TryGetIntProp(el, "zone_id"),
                    MapPath = TryGetStringProp(el, "map_path"),
                    OriginX = TryGetDoubleProp(el, "origin_x"),
                    OriginY = TryGetDoubleProp(el, "origin_y"),
                    OriginZ = TryGetDoubleProp(el, "origin_z"),
                    SlotSpacing = TryGetDoubleProp(el, "slot_spacing"),
                    EntryX = TryGetDoubleProp(el, "entry_x"),
                    EntryY = TryGetDoubleProp(el, "entry_y"),
                    EntryZ = TryGetDoubleProp(el, "entry_z"),
                    EntryYaw = TryGetDoubleProp(el, "entry_yaw"),
                    MinLevel = TryGetIntProp(el, "min_level"),
                    MaxPlayers = TryGetIntProp(el, "max_players"),
                    PartyRequired = TryGetBoolProp(el, "party_required"),
                    TimeLimitMinutes = TryGetIntProp(el, "time_limit_minutes"),
                    EmptyCloseSeconds = TryGetIntProp(el, "empty_close_seconds"),
                    MaxCopies = TryGetIntProp(el, "max_copies"),
                    IsActive = TryGetBoolProp(el, "is_active"),
                    NpcCount = TryGetIntProp(el, "npc_count"),
                    IsDungeon = TryGetBoolProp(el, "is_dungeon"),
                    CompletionMode = TryGetStringProp(el, "completion_mode") is { Length: > 0 } cm ? cm : "final_boss",
                    RewardExp = TryGetIntProp(el, "reward_exp"),
                    RewardGold = TryGetIntProp(el, "reward_gold"),
                    LockoutReset = TryGetStringProp(el, "lockout_reset") is { Length: > 0 } lr ? lr : "daily",
                    CompletionCloseSeconds = TryGetIntProp(el, "completion_close_seconds"),
                    PartyHpScale = TryGetStringProp(el, "party_hp_scale"),
                    SkyMeshPath = TryGetStringProp(el, "sky_mesh_path"),
                    SkyMaterialPath = TryGetStringProp(el, "sky_material_path"),
                    SkyScale = TryGetDoubleProp(el, "sky_scale"),
                    SkyOffsetZ = TryGetDoubleProp(el, "sky_offset_z"),
                    BossCount = TryGetIntProp(el, "boss_count"),
                    IsArena = TryGetBoolProp(el, "is_arena"),
                    ArenaModes = TryGetStringProp(el, "arena_modes") is { Length: > 0 } am ? am : "1,3,5",
                    TeamASpawnsJson = TryGetStringProp(el, "team_a_spawns_json"),
                    TeamBSpawnsJson = TryGetStringProp(el, "team_b_spawns_json"),
                    SpectatorSpawnsJson = TryGetStringProp(el, "spectator_spawns_json"),
                    SpectatorRadius = TryGetDoubleProp(el, "spectator_radius") is var spr && spr > 0 ? spr : 1200,
                    ArenaDisplayName = TryGetStringProp(el, "arena_display_name"),
                    ArenaThumbPath = TryGetStringProp(el, "arena_thumb_path"),
                    ArenaInRotation = !el.TryGetProperty("arena_in_rotation", out _) || TryGetBoolProp(el, "arena_in_rotation"),
                    SpawnRadius = TryGetDoubleProp(el, "spawn_radius") is var sr && sr > 0 ? sr : 600,
                    FloorZ = TryGetDoubleProp(el, "floor_z"),
                    ObstaclesJson = TryGetStringProp(el, "obstacles_json"),
                });
            }
        }
        data.Dispose();
        StatusText = $"{InstanceTemplates.Count} instância(s) cadastrada(s).";
    }

    [RelayCommand]
    private void NewInstanceTemplate()
    {
        if (!ConfirmDiscardChanges("instance")) return;
        using var editorScope = EditorLoadScope("instance");
        EditingInstanceTemplateId = 0;
        InstanceFormCode = "";
        InstanceFormName = "";
        InstanceFormDescription = "";
        InstanceFormZoneId = 0;
        InstanceFormMapPath = "/Game/Maps/Instances/";
        // Molde novo nasce numa faixa de X livre (vagas são por molde: mesma área = cópias empilhadas).
        InstanceFormOriginX = NextFreeInstanceOriginX();
        InstanceFormOriginY = -900000;
        InstanceFormOriginZ = 0;
        InstanceFormSlotSpacing = 150000;
        InstanceFormEntryX = 0;
        InstanceFormEntryY = 0;
        InstanceFormEntryZ = 100;
        InstanceFormEntryYaw = 0;
        InstanceFormMinLevel = 1;
        InstanceFormMaxPlayers = 5;
        InstanceFormPartyRequired = false;
        InstanceFormTimeLimitMinutes = 0;
        InstanceFormEmptyCloseSeconds = 120;
        InstanceFormMaxCopies = 12;
        InstanceFormIsActive = true;
        InstanceFormIsDungeon = false;
        InstanceFormCompletionMode = "final_boss";
        InstanceFormRewardExp = 0;
        InstanceFormRewardGold = 0;
        InstanceFormLockoutReset = "daily";
        InstanceFormCompletionCloseSeconds = 300;
        InstanceFormPartyHpScale = "";
        InstanceFormSkyMeshPath = "";
        InstanceFormSkyMaterialPath = "";
        InstanceFormSkyScale = 100;
        InstanceFormSkyOffsetZ = 0;
        InstanceFormIsArena = false;
        InstanceFormArenaModes = "1,3,5";
        InstanceFormTeamASpawnsJson = "";
        InstanceFormTeamBSpawnsJson = "";
        InstanceFormSpectatorSpawnsJson = "";
        InstanceFormSpectatorRadius = 1200;
        InstanceFormArenaDisplayName = "";
        InstanceFormArenaThumbPath = "";
        InstanceFormArenaInRotation = true;
        InstanceFormSpawnRadius = 600;
        InstanceFormFloorZ = 0;
        InstanceFormObstaclesJson = "";
        DungeonDifficulties.Clear();
        DungeonRewards.Clear();
    }

    [RelayCommand]
    private async Task EditInstanceTemplateAsync(InstanceTemplateRow? row)
    {
        if (row == null) return;
        if (!ConfirmDiscardChanges("instance")) return;
        using var editorScope = EditorLoadScope("instance");
        InstanceFormIsDungeon = row.IsDungeon;
        InstanceFormCompletionMode = row.CompletionMode;
        InstanceFormRewardExp = row.RewardExp;
        InstanceFormRewardGold = row.RewardGold;
        InstanceFormLockoutReset = row.LockoutReset;
        InstanceFormCompletionCloseSeconds = row.CompletionCloseSeconds <= 0 ? 300 : row.CompletionCloseSeconds;
        InstanceFormPartyHpScale = row.PartyHpScale ?? "";
        InstanceFormSkyMeshPath = row.SkyMeshPath ?? "";
        InstanceFormSkyMaterialPath = row.SkyMaterialPath ?? "";
        InstanceFormSkyScale = row.SkyScale <= 0 ? 100 : row.SkyScale;
        InstanceFormSkyOffsetZ = row.SkyOffsetZ;
        InstanceFormIsArena = row.IsArena;
        InstanceFormArenaModes = string.IsNullOrWhiteSpace(row.ArenaModes) ? "1,3,5" : row.ArenaModes;
        InstanceFormTeamASpawnsJson = row.TeamASpawnsJson;
        InstanceFormTeamBSpawnsJson = row.TeamBSpawnsJson;
        InstanceFormSpectatorSpawnsJson = row.SpectatorSpawnsJson;
        InstanceFormSpectatorRadius = row.SpectatorRadius <= 0 ? 1200 : row.SpectatorRadius;
        InstanceFormArenaDisplayName = row.ArenaDisplayName;
        InstanceFormArenaThumbPath = row.ArenaThumbPath;
        InstanceFormArenaInRotation = row.ArenaInRotation;
        InstanceFormSpawnRadius = row.SpawnRadius <= 0 ? 600 : row.SpawnRadius;
        InstanceFormFloorZ = row.FloorZ;
        InstanceFormObstaclesJson = row.ObstaclesJson;
        FillInstanceForm(row);
        await LoadDungeonConfigAsync(row.InstanceTemplateId);
    }

    private void FillInstanceForm(InstanceTemplateRow row)
    {
        EditingInstanceTemplateId = row.InstanceTemplateId;
        InstanceFormCode = row.Code;
        InstanceFormName = row.Name;
        InstanceFormDescription = row.Description;
        InstanceFormZoneId = row.ZoneId;
        InstanceFormMapPath = row.MapPath;
        InstanceFormOriginX = row.OriginX;
        InstanceFormOriginY = row.OriginY;
        InstanceFormOriginZ = row.OriginZ;
        InstanceFormSlotSpacing = row.SlotSpacing;
        InstanceFormEntryX = row.EntryX;
        InstanceFormEntryY = row.EntryY;
        InstanceFormEntryZ = row.EntryZ;
        InstanceFormEntryYaw = row.EntryYaw;
        InstanceFormMinLevel = row.MinLevel;
        InstanceFormMaxPlayers = row.MaxPlayers;
        InstanceFormPartyRequired = row.PartyRequired;
        InstanceFormTimeLimitMinutes = row.TimeLimitMinutes;
        InstanceFormEmptyCloseSeconds = row.EmptyCloseSeconds;
        InstanceFormMaxCopies = row.MaxCopies;
        InstanceFormIsActive = row.IsActive;
    }

    [RelayCommand]
    private async Task SaveInstanceTemplateAsync()
    {
        var code = (InstanceFormCode ?? "").Trim().ToUpperInvariant();
        var name = (InstanceFormName ?? "").Trim();
        var mapPath = (InstanceFormMapPath ?? "").Trim();
        if (code.Length < 2 || name.Length == 0)
        {
            MessageBox.Show("Código (2-64, A-Z/0-9/_) e nome são obrigatórios.", "Validação");
            return;
        }
        if (!mapPath.StartsWith("/Game/", StringComparison.Ordinal) || !mapPath.Contains('.'))
        {
            MessageBox.Show("Mapa: use o soft path do level, ex.: /Game/Maps/Instances/Lvl_Inst_Test.Lvl_Inst_Test", "Validação");
            return;
        }
        if (Math.Abs(InstanceFormOriginX) > 1_000_000 || Math.Abs(InstanceFormOriginY) > 1_000_000
            || Math.Abs(InstanceFormOriginZ) > 1_000_000)
        {
            MessageBox.Show("Origem: fique dentro de ±1.000.000.", "Validação");
            return;
        }
        var lastCopyY = InstanceFormOriginY + Math.Max(0, InstanceFormMaxCopies - 1) * InstanceFormSlotSpacing;
        if (Math.Abs(lastCopyY) > 1_000_000
            && MessageBox.Show(
                $"A última cópia fica em Y = {lastCopyY:N0}, fora de ±1.000.000.\nReduza as cópias ou o espaçamento.\n\nSalvar mesmo assim?",
                "Validação", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
        {
            return;
        }

        // Mesma área de cópias de outro molde da mesma zone = cópias empilhadas (a zone também loga um WARN).
        var clash = InstanceTemplates.FirstOrDefault(t => t.InstanceTemplateId != EditingInstanceTemplateId
            && (t.ZoneId == 0 || InstanceFormZoneId <= 0 || t.ZoneId == InstanceFormZoneId)
            && InstanceCopyAreasOverlap(InstanceFormOriginX, InstanceFormOriginY, InstanceFormOriginZ, InstanceFormSlotSpacing,
                InstanceFormMaxCopies, t.OriginX, t.OriginY, t.OriginZ, t.SlotSpacing, t.MaxCopies));
        if (clash != null
            && MessageBox.Show(
                $"A área das cópias encosta na do molde {clash.Code} (origem X {clash.OriginX:N0}, Y {clash.OriginY:N0}).\n" +
                $"As cópias dos dois vão se sobrepor. Faixa livre sugerida: X = {NextFreeInstanceOriginX():N0}.\n\nSalvar mesmo assim?",
                "Validação", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
        {
            return;
        }

        // Vida por grupo: até 20 números de 0.1 a 20 separados por vírgula (mesma regra do PHP e da zone).
        var partyHpScale = (InstanceFormPartyHpScale ?? "").Replace(" ", "").Trim();
        if (partyHpScale.Length > 0 && !IsValidPartyHpScale(partyHpScale))
        {
            MessageBox.Show("Vida por grupo: use até 20 números de 0.1 a 20 separados por vírgula (ex.: 1.0,1.7,2.3,2.8,3.2) ou deixe vazio.",
                "Validação", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }

        // Céu: vazio, "none" ou /Game/... (mesma regra do PHP).
        var skyMesh = (InstanceFormSkyMeshPath ?? "").Trim();
        var skyMat = (InstanceFormSkyMaterialPath ?? "").Trim();
        if ((skyMesh.Length > 0 && !skyMesh.Equals("none", StringComparison.OrdinalIgnoreCase) && !skyMesh.StartsWith("/Game/", StringComparison.Ordinal))
            || (skyMat.Length > 0 && !skyMat.StartsWith("/Game/", StringComparison.Ordinal)))
        {
            MessageBox.Show("Céu da instância: use um path /Game/... (a mesh também aceita \"none\") ou deixe vazio.",
                "Validação", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }

        var payload = new Dictionary<string, object?>
        {
            ["code"] = code,
            ["name"] = name,
            ["description"] = (InstanceFormDescription ?? "").Trim(),
            ["zone_id"] = Math.Max(0, InstanceFormZoneId),
            ["map_path"] = mapPath,
            ["origin_x"] = InstanceFormOriginX,
            ["origin_y"] = InstanceFormOriginY,
            ["origin_z"] = InstanceFormOriginZ,
            ["slot_spacing"] = InstanceFormSlotSpacing < 30000 ? 150000 : InstanceFormSlotSpacing,
            ["entry_x"] = InstanceFormEntryX,
            ["entry_y"] = InstanceFormEntryY,
            ["entry_z"] = InstanceFormEntryZ,
            ["entry_yaw"] = InstanceFormEntryYaw,
            ["min_level"] = InstanceFormMinLevel <= 0 ? 1 : InstanceFormMinLevel,
            ["max_players"] = InstanceFormMaxPlayers <= 0 ? 5 : InstanceFormMaxPlayers,
            ["party_required"] = InstanceFormPartyRequired ? 1 : 0,
            ["time_limit_minutes"] = Math.Max(0, InstanceFormTimeLimitMinutes),
            ["empty_close_seconds"] = InstanceFormEmptyCloseSeconds <= 0 ? 120 : InstanceFormEmptyCloseSeconds,
            ["max_copies"] = InstanceFormMaxCopies <= 0 ? 12 : InstanceFormMaxCopies,
            ["is_active"] = InstanceFormIsActive ? 1 : 0,
            ["is_dungeon"] = InstanceFormIsDungeon ? 1 : 0,
            ["completion_mode"] = string.IsNullOrWhiteSpace(InstanceFormCompletionMode) ? "final_boss" : InstanceFormCompletionMode,
            ["reward_exp"] = Math.Max(0, InstanceFormRewardExp),
            ["reward_gold"] = Math.Max(0, InstanceFormRewardGold),
            ["lockout_reset"] = string.IsNullOrWhiteSpace(InstanceFormLockoutReset) ? "daily" : InstanceFormLockoutReset,
            ["completion_close_seconds"] = InstanceFormCompletionCloseSeconds <= 0 ? 300 : InstanceFormCompletionCloseSeconds,
            // O PHP ignora se add_instance_templates_party_hp_scale.sql ainda não rodou.
            ["party_hp_scale"] = partyHpScale,
            // Céu da instância: o PHP ignora se add_instance_templates_sky.sql ainda não rodou.
            ["sky_mesh_path"] = skyMesh,
            ["sky_material_path"] = skyMat,
            ["sky_scale"] = Math.Clamp(InstanceFormSkyScale <= 0 ? 100 : InstanceFormSkyScale, 0.01, 100000),
            ["sky_offset_z"] = InstanceFormSkyOffsetZ,
            // Arena (etapa B): o PHP ignora se add_instance_templates_arena.sql ainda não rodou.
            ["is_arena"] = InstanceFormIsArena ? 1 : 0,
            ["arena_modes"] = string.IsNullOrWhiteSpace(InstanceFormArenaModes) ? "1,3,5" : InstanceFormArenaModes.Trim(),
            ["team_a_spawns_json"] = (InstanceFormTeamASpawnsJson ?? "").Trim(),
            ["team_b_spawns_json"] = (InstanceFormTeamBSpawnsJson ?? "").Trim(),
            // Arquibancada (etapa E2): o PHP ignora se add_arena_spectators.sql ainda não rodou.
            ["spectator_spawns_json"] = (InstanceFormSpectatorSpawnsJson ?? "").Trim(),
            ["spectator_radius"] = Math.Clamp(InstanceFormSpectatorRadius <= 0 ? 1200 : InstanceFormSpectatorRadius, 200, 20000),
            // Catálogo de mapas (fase F3): o PHP ignora se add_arena_spectate_maps.sql ainda não rodou.
            ["arena_display_name"] = (InstanceFormArenaDisplayName ?? "").Trim(),
            ["arena_thumb_path"] = (InstanceFormArenaThumbPath ?? "").Trim(),
            ["arena_in_rotation"] = InstanceFormArenaInRotation ? 1 : 0,
            ["spawn_radius"] = InstanceFormSpawnRadius <= 0 ? 600 : InstanceFormSpawnRadius,
            ["floor_z"] = InstanceFormFloorZ,
            ["obstacles_json"] = (InstanceFormObstaclesJson ?? "").Trim(),
        };

        bool ok;
        string err;
        if (EditingInstanceTemplateId > 0)
        {
            payload["instance_template_id"] = EditingInstanceTemplateId;
            (ok, err, _) = await Php.UpdateInstanceTemplateAsync(payload);
        }
        else
        {
            JsonDocument? created;
            (ok, err, created) = await Php.CreateInstanceTemplateAsync(payload);
            if (ok && created != null)
            {
                EditingInstanceTemplateId = TryGetIntProp(created.RootElement, "instance_template_id");
                created.Dispose();
            }
        }
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar instância");
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "save_instance_template", $"id={EditingInstanceTemplateId} code={code}");
        MarkEditorClean("instance");
        StatusText = "Instância salva.";
        // Etapa 5: dificuldades e recompensas vão junto quando o molde é dungeon.
        if (InstanceFormIsDungeon && EditingInstanceTemplateId > 0 && !await SaveDungeonConfigCoreAsync())
        {
            return;
        }
        await RefreshInstanceTemplatesAsync();
        await ReloadInstancesOnZonesCoreAsync(showDialog: false);
    }

    // ---- Dungeon (etapa 5): dificuldades e recompensas ----

    private async Task LoadDungeonConfigAsync(int templateId)
    {
        DungeonDifficulties.Clear();
        DungeonRewards.Clear();
        if (templateId <= 0) return;
        var (okD, errD, dataD) = await Php.ListDungeonDifficultiesAsync(templateId);
        if (okD && dataD != null && dataD.RootElement.TryGetProperty("difficulties", out var arrD))
        {
            foreach (var el in arrD.EnumerateArray())
            {
                DungeonDifficulties.Add(new DungeonDifficultyRow
                {
                    DifficultyKey = TryGetStringProp(el, "difficulty_key"),
                    Name = TryGetStringProp(el, "name"),
                    SortOrder = TryGetIntProp(el, "sort_order"),
                    MinLevel = TryGetIntProp(el, "min_level"),
                    HpMult = TryGetDoubleProp(el, "hp_mult"),
                    DamageMult = TryGetDoubleProp(el, "damage_mult"),
                    RewardMult = TryGetDoubleProp(el, "reward_mult"),
                    IsActive = TryGetBoolProp(el, "is_active"),
                });
            }
        }
        else if (!okD)
        {
            StatusText = $"Dificuldades: {errD}";
        }
        dataD?.Dispose();
        var (okR, errR, dataR) = await Php.ListDungeonRewardsAsync(templateId);
        if (okR && dataR != null && dataR.RootElement.TryGetProperty("rewards", out var arrR))
        {
            foreach (var el in arrR.EnumerateArray())
            {
                DungeonRewards.Add(new DungeonRewardRow
                {
                    DifficultyKey = TryGetStringProp(el, "difficulty_key"),
                    ItemTemplateId = TryGetIntProp(el, "item_template_id"),
                    ItemName = TryGetStringProp(el, "item_name"),
                    DropChance = TryGetDoubleProp(el, "drop_chance"),
                    MinQty = TryGetIntProp(el, "min_qty"),
                    MaxQty = TryGetIntProp(el, "max_qty"),
                    IsActive = TryGetBoolProp(el, "is_active"),
                });
            }
        }
        else if (!okR)
        {
            StatusText = $"Recompensas: {errR}";
        }
        dataR?.Dispose();
    }

    [RelayCommand]
    private void AddDungeonDifficulty()
    {
        var n = DungeonDifficulties.Count;
        DungeonDifficulties.Add(n == 0
            ? new DungeonDifficultyRow()
            : new DungeonDifficultyRow
            {
                DifficultyKey = n == 1 ? "heroic" : $"tier{n + 1}",
                Name = n == 1 ? "Heroica" : $"Nível {n + 1}",
                SortOrder = n,
                HpMult = 2.0,
                DamageMult = 1.5,
                RewardMult = 2.0,
            });
    }

    [RelayCommand]
    private void RemoveDungeonDifficulty(DungeonDifficultyRow? row)
    {
        if (row != null) DungeonDifficulties.Remove(row);
    }

    [RelayCommand]
    private void AddDungeonReward() => DungeonRewards.Add(new DungeonRewardRow());

    [RelayCommand]
    private void RemoveDungeonReward(DungeonRewardRow? row)
    {
        if (row != null) DungeonRewards.Remove(row);
    }

    /// <summary>Salva dificuldades e recompensas do molde em edição (substitui as listas no banco).</summary>
    private async Task<bool> SaveDungeonConfigCoreAsync()
    {
        if (System.Windows.Input.Keyboard.FocusedElement is System.Windows.Controls.TextBox tb)
            tb.GetBindingExpression(System.Windows.Controls.TextBox.TextProperty)?.UpdateSource();
        var keys = DungeonDifficulties.Select(d => (d.DifficultyKey ?? "").Trim().ToLowerInvariant()).ToList();
        if (keys.Count == 0)
        {
            MessageBox.Show("Cadastre ao menos uma dificuldade (ex.: normal).", "Validação");
            return false;
        }
        if (keys.Distinct().Count() != keys.Count || keys.Any(k => k.Length == 0))
        {
            MessageBox.Show("Chaves de dificuldade vazias ou repetidas.", "Validação");
            return false;
        }
        var unknown = DungeonRewards.Select(r => (r.DifficultyKey ?? "").Trim().ToLowerInvariant())
            .Where(k => k.Length > 0 && !keys.Contains(k)).Distinct().ToList();
        if (unknown.Count > 0)
        {
            MessageBox.Show($"Recompensa com dificuldade inexistente: {string.Join(", ", unknown)}.", "Validação");
            return false;
        }
        var diffs = DungeonDifficulties.Select((d, i) => (object)new Dictionary<string, object?>
        {
            ["difficulty_key"] = (d.DifficultyKey ?? "").Trim().ToLowerInvariant(),
            ["name"] = (d.Name ?? "").Trim(),
            ["sort_order"] = d.SortOrder != 0 ? d.SortOrder : i,
            ["min_level"] = d.MinLevel <= 0 ? 1 : d.MinLevel,
            ["hp_mult"] = d.HpMult <= 0 ? 1.0 : d.HpMult,
            ["damage_mult"] = d.DamageMult <= 0 ? 1.0 : d.DamageMult,
            ["reward_mult"] = d.RewardMult < 0 ? 1.0 : d.RewardMult,
            ["is_active"] = d.IsActive ? 1 : 0,
        }).ToList();
        var (okD, errD, dataD) = await Php.SaveDungeonDifficultiesAsync(EditingInstanceTemplateId, diffs);
        dataD?.Dispose();
        if (!okD)
        {
            MessageBox.Show(errD, "Erro ao salvar dificuldades");
            return false;
        }
        var rewards = DungeonRewards.Where(r => r.ItemTemplateId > 0).Select(r => (object)new Dictionary<string, object?>
        {
            ["difficulty_key"] = (r.DifficultyKey ?? "").Trim().ToLowerInvariant(),
            ["item_template_id"] = r.ItemTemplateId,
            ["drop_chance"] = Math.Clamp(r.DropChance, 0.0, 1.0),
            ["min_qty"] = r.MinQty <= 0 ? 1 : r.MinQty,
            ["max_qty"] = Math.Max(r.MinQty <= 0 ? 1 : r.MinQty, r.MaxQty),
            ["is_active"] = r.IsActive ? 1 : 0,
        }).ToList();
        var (okR, errR, dataR) = await Php.SaveDungeonRewardsAsync(EditingInstanceTemplateId, rewards);
        dataR?.Dispose();
        if (!okR)
        {
            MessageBox.Show(errR, "Erro ao salvar recompensas");
            return false;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "save_dungeon_config",
            $"id={EditingInstanceTemplateId} difficulties={diffs.Count} rewards={rewards.Count}");
        MarkEditorClean("instance");
        StatusText = $"Instância salva ({diffs.Count} dificuldade(s), {rewards.Count} recompensa(s)).";
        await LoadDungeonConfigAsync(EditingInstanceTemplateId);
        return true;
    }

    [RelayCommand]
    private async Task ReloadInstancesOnZonesAsync() => await ReloadInstancesOnZonesCoreAsync(showDialog: true);

    /// <summary>
    /// Navmesh: depois do Umbra.Nav.Export no editor, as zones releem data/navmesh/*.navgeo sem reiniciar
    /// (GUIA_NAVMESH_UE561.md §6). A malha nova troca a antiga em alguns segundos.
    /// </summary>
    [RelayCommand]
    private async Task ReloadNavmeshOnZonesAsync() =>
        await ReloadOnZonesManualAsync("Recarregar navmesh",
            "As zones releem data/navmesh em alguns segundos; cópias abertas passam a usar a malha nova.",
            "reload_navmesh");

    private List<string> AuthenticatedZoneIds() =>
        Definitions.Where(d => d.IsZone && AdminHub.GetClient(d.Id)?.IsAuthenticated == true).Select(d => d.Id).ToList();

    private async Task ReloadInstancesOnZonesCoreAsync(bool showDialog)
    {
        const string note = "Cópias abertas mantêm origem e NPCs.";
        if (showDialog)
            await ReloadOnZonesManualAsync("Reload instâncias", note, "reload_instances");
        else
            StatusText = $"{StatusText} {await ReloadZonesAfterEditAsync("reload_instances")} {note}".Trim();
    }

    [RelayCommand]
    private async Task RefreshActiveInstancesAsync()
    {
        var zones = AuthenticatedZoneIds();
        if (zones.Count == 0)
        {
            ActiveInstancesText = "Nenhuma zone autenticada no AdminHub.";
            return;
        }
        var sb = new StringBuilder();
        foreach (var z in zones)
        {
            var (ok, resp) = await AdminHub.SendCommandAndWaitAsync(z, "list_instances", null, 5000);
            if (!ok || resp == null)
            {
                sb.AppendLine($"[{z}] sem resposta");
                continue;
            }
            var root = resp.Value;
            if (!root.TryGetProperty("data", out var d) || !d.TryGetProperty("instances", out var arr)
                || arr.ValueKind != JsonValueKind.Array)
            {
                sb.AppendLine($"[{z}] resposta inesperada");
                continue;
            }
            if (arr.GetArrayLength() == 0)
            {
                sb.AppendLine($"[{z}] nenhuma cópia aberta");
                continue;
            }
            foreach (var inst in arr.EnumerateArray())
            {
                var members = inst.TryGetProperty("members", out var m) && m.ValueKind == JsonValueKind.Array
                    ? string.Join(", ", m.EnumerateArray().Select(x => x.ToString()))
                    : "";
                sb.AppendLine(
                    $"[{z}] #{TryGetIntProp(inst, "instance_id")} {TryGetStringProp(inst, "code")} slot={TryGetIntProp(inst, "slot")} " +
                    $"jogadores=[{members}] idade={TryGetIntProp(inst, "age_seconds")}s");
            }
        }
        ActiveInstancesText = sb.ToString().TrimEnd();
    }

    [RelayCommand]
    private async Task CloseActiveInstanceAsync()
    {
        if (CloseInstanceId <= 0)
        {
            MessageBox.Show("Informe o número da cópia (instance_id).", "Fechar cópia");
            return;
        }
        if (MessageBox.Show($"Fechar a cópia #{CloseInstanceId}? Os jogadores voltam para a frente do portal.",
                "Fechar cópia", MessageBoxButton.YesNo, MessageBoxImage.Question) != MessageBoxResult.Yes)
        {
            return;
        }
        var closed = false;
        foreach (var z in AuthenticatedZoneIds())
        {
            var args = new JsonObject { ["instance_id"] = CloseInstanceId };
            var (ok, resp) = await AdminHub.SendCommandAndWaitAsync(z, "close_instance", args, 5000);
            if (ok && resp != null && resp.Value.TryGetProperty("data", out var d)
                && d.TryGetProperty("ok", out var okEl) && okEl.ValueKind == JsonValueKind.True)
            {
                closed = true;
            }
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "close_instance", $"id={CloseInstanceId} ok={closed}");
        StatusText = closed ? $"Cópia #{CloseInstanceId} fechada." : $"Cópia #{CloseInstanceId} não encontrada nas zones.";
        await RefreshActiveInstancesAsync();
    }

    // ---- Vínculo do NPC (aba NPCs) ----

    private void LoadNpcInstanceLinkForm(NpcInstanceRow? row)
    {
        if (row == null) return;
        NpcInstanceFormInstanceTemplateId = row.InstanceTemplateId;
        NpcInstanceFormPortalTemplateId = row.PortalInstanceTemplateId;
        NpcInstanceFormDungeonRole = row.DungeonRole ?? "";
        NpcInstanceFormArenaMaster = row.IsArenaMaster;
        NpcInstanceFormPackGroup = row.PackGroup ?? "";
        NpcInstanceLinkTitle = $"Instâncias do NPC #{row.InstanceId} ({row.TemplateName})";
    }

    [RelayCommand]
    private async Task SaveNpcInstanceLinkAsync()
    {
        var row = SelectedNpcInstance;
        if (row == null)
        {
            MessageBox.Show("Selecione um NPC na lista.", "Vínculo de instância");
            return;
        }
        var moldeId = Math.Max(0, NpcInstanceFormInstanceTemplateId);
        var portalId = Math.Max(0, NpcInstanceFormPortalTemplateId);
        if (moldeId > 0 && portalId > 0)
        {
            MessageBox.Show("Um NPC de molde não pode ser portal (o portal fica no mundo aberto).", "Validação");
            return;
        }
        var arenaMaster = NpcInstanceFormArenaMaster;
        if (arenaMaster && (moldeId > 0 || portalId > 0))
        {
            MessageBox.Show("O Mestre da Arena fica no mundo aberto e não pode ser portal nem NPC de molde.", "Validação");
            return;
        }
        // Papel na dungeon só vale para NPC de molde.
        var role = moldeId > 0 ? (NpcInstanceFormDungeonRole ?? "").Trim() : "";
        // E5: grupo do pack (vale no mundo aberto e nos moldes).
        var pack = (NpcInstanceFormPackGroup ?? "").Trim();
        if (pack.Length > 32 || pack.Any(ch => !(char.IsAsciiLetterOrDigit(ch) || ch == '_')))
        {
            MessageBox.Show("Grupo do pack: use letras, números e _ (até 32 caracteres).", "Validação");
            return;
        }
        var (ok, err, data) = await Php.UpdateNpcInstanceInstanceFieldsAsync((int)row.InstanceId, moldeId, portalId, role, arenaMaster, pack);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar vínculo de instância");
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "npc_instance_link",
            $"npc={row.InstanceId} molde={moldeId} portal={portalId} papel={role} arena={(arenaMaster ? 1 : 0)} pack={pack}");
        // Moldes e portais: a zone relê moldes (reload_instances) e o mundo aberto (reload_npc_instances).
        var note = await ReloadZonesAfterEditAsync("reload_instances", "reload_npc_instances");
        StatusText = $"NPC #{row.InstanceId}: molde={moldeId}, portal={portalId}, papel={(role.Length > 0 ? role : "comum")}{(pack.Length > 0 ? $", pack={pack}" : "")}{(arenaMaster ? ", Mestre da Arena" : "")}. {note}";
        await RefreshNpcInstancesAsync();
    }

    /// <summary>Vida por grupo: até 20 números de 0.1 a 20 separados por vírgula (ponto decimal).</summary>
    /// <summary>Mesma regra da zone (instanceCopyAreasOverlap): X a menos de 1 km e faixas de Y que se encostam.</summary>
    private static bool InstanceCopyAreasOverlap(double ax, double ay, double az, double aSpacing, int aCopies,
        double bx, double by, double bz, double bSpacing, int bCopies)
    {
        const double margin = 100000;
        if (Math.Abs(ax - bx) >= margin || Math.Abs(az - bz) >= margin) return false;
        static (double lo, double hi) Span(double oy, double sp, int n)
        {
            var last = oy + Math.Max(0, n - 1) * sp;
            return (Math.Min(oy, last) - margin / 2, Math.Max(oy, last) + margin / 2);
        }
        var a = Span(ay, aSpacing, aCopies);
        var b = Span(by, bSpacing, bCopies);
        return a.lo < b.hi && b.lo < a.hi;
    }

    /// <summary>Primeira faixa de X sem molde (longe do mundo aberto, dentro de ±1.000.000).</summary>
    private double NextFreeInstanceOriginX()
    {
        double[] lanes = { 600000, -600000, 900000, -900000, 300000, -300000, 750000, -750000, 450000, -450000 };
        foreach (var x in lanes)
        {
            if (!InstanceTemplates.Any(t => t.InstanceTemplateId != EditingInstanceTemplateId && Math.Abs(t.OriginX - x) < 100000))
                return x;
        }
        return 600000;
    }

    private static bool IsValidPartyHpScale(string v)
    {
        var parts = v.Split(',');
        if (parts.Length > 20 || v.Length > 64) return false;
        foreach (var p in parts)
        {
            if (!System.Text.RegularExpressions.Regex.IsMatch(p, @"^\d+(\.\d+)?$")) return false;
            var d = double.Parse(p, System.Globalization.CultureInfo.InvariantCulture);
            if (d < 0.1 || d > 20) return false;
        }
        return true;
    }
}
