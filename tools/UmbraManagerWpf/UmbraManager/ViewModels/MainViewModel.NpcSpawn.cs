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

/// <summary>Templates e instâncias de NPC: lista, edição, spawn, duplicar, posição e exclusão.</summary>
public partial class MainViewModel
{
    public ObservableCollection<NpcInstanceRow> NpcInstances { get; } = new();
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
    /// <summary>Resistência à derrubada (KNOCKDOWN), 0–100.</summary>
    [ObservableProperty] private int _newNpcKnockdownResist;
    /// <summary>Resistência a empurrão (KNOCKBACK), 0–100.</summary>
    [ObservableProperty] private int _newNpcKnockbackResist;
    /// <summary>Resistência a puxão (KNOCKBACK negativo), 0–100.</summary>
    [ObservableProperty] private int _newNpcPullResist;
    /// <summary>Resistência a provocar (TAUNT), 0–100.</summary>
    [ObservableProperty] private int _newNpcTauntResist;
    /// <summary>Resistência a interromper (INTERRUPT), 0–100.</summary>
    [ObservableProperty] private int _newNpcInterruptResist;
    [ObservableProperty] private bool _newNpcCcImmune;
    /// <summary>E5: cérebro novo dos mobs (ai_brain = 1). Desligado = IA antiga.</summary>
    [ObservableProperty] private bool _newNpcAiBrain;
    /// <summary>Perfil de IA do template (aba Perfis de IA). 0 = padrão pelo papel.</summary>
    [ObservableProperty] private int _newNpcAiProfileId;
    [ObservableProperty] private string _newNpcSkeletalMeshPath = "";
    [ObservableProperty] private string _newNpcAnimBlueprintPath = "";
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
    [ObservableProperty] private int _instanceZoneFilter;
    [ObservableProperty] private float _newNpcMeshScale = 1f;
    [ObservableProperty] private bool _newNpcIsAttackable = true;
    [ObservableProperty] private float _newNpcInteractionRadius = 300f;
    [ObservableProperty] private float _newNpcCollisionRadius = 45f;
    [ObservableProperty] private float _newNpcNameplateRadius = 2000f;
    [ObservableProperty] private string _newNpcDialogTitle = "";
    [ObservableProperty] private string _newNpcDialogText = "";
    [ObservableProperty] private int _newNpcKillExp = 0;
    /// <summary>Trava de loot por conta (chefe): janela em horas, 0 = sem trava (0–720).</summary>
    [ObservableProperty] private int _newNpcLootLockoutHours = 0;
    /// <summary>Loots por conta dentro da janela (1–100).</summary>
    [ObservableProperty] private int _newNpcLootLockoutMaxKills = 1;
    [ObservableProperty] private string _newNpcBasicVfxPath = "";
    [ObservableProperty] private string _newNpcBasicHitVfxPath = "";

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
        await EnsureNpcAiProfileChoicesAsync();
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
                    KnockdownResist = TryGetIntProp(t, "knockdown_resist"),
                    KnockbackResist = TryGetIntProp(t, "knockback_resist"),
                    PullResist = TryGetIntProp(t, "pull_resist"),
                    TauntResist = TryGetIntProp(t, "taunt_resist"),
                    InterruptResist = TryGetIntProp(t, "interrupt_resist"),
                    CcImmune = TryGetBoolProp(t, "cc_immune"),
                    AiBrain = TryGetBoolProp(t, "ai_brain"),
                    AiProfileId = Math.Max(0, TryGetIntProp(t, "ai_profile_id")),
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
                    IsArenaMaster = TryGetBoolProp(row, "is_arena_master"),
                    PackGroup = TryGetStringProp(row, "pack_group"),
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
                "2) Clique na linha do NPC\n" +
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
                TryGetBoolProp(zoneResp.Value, "success") &&
                zoneResp.Value.TryGetProperty("data", out var zdata) &&
                TryGetBoolProp(zdata, "moved"))
            {
                return (true, TryGetStringProp(zdata, "message"));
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
                "Se o NPC não se moveu no PIE, reinicie o zone_server (build com move_npc_instance).",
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
            ["knockdown_resist"] = Math.Clamp(NewNpcKnockdownResist, 0, 100),
            ["knockback_resist"] = Math.Clamp(NewNpcKnockbackResist, 0, 100),
            ["pull_resist"] = Math.Clamp(NewNpcPullResist, 0, 100),
            ["taunt_resist"] = Math.Clamp(NewNpcTauntResist, 0, 100),
            ["interrupt_resist"] = Math.Clamp(NewNpcInterruptResist, 0, 100),
            ["cc_immune"] = NewNpcCcImmune ? 1 : 0,
            ["ai_brain"] = NewNpcAiBrain ? 1 : 0,
            ["ai_profile_id"] = Math.Max(0, NewNpcAiProfileId),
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
            if (created != null)
            {
                savedTemplateId = TryGetIntProp(created.RootElement, "npc_template_id");
                created.Dispose();
            }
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
        // Trava de loot (e kill_exp) moram no LootService: recarrega as tabelas junto com as instâncias.
        StatusText += " " + await ReloadZonesAfterEditAsync("reload_npc_instances", "reload_loot", "reload_npc_ai");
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
        NewNpcKnockdownResist = row.KnockdownResist;
        NewNpcKnockbackResist = row.KnockbackResist;
        NewNpcPullResist = row.PullResist;
        NewNpcTauntResist = row.TauntResist;
        NewNpcInterruptResist = row.InterruptResist;
        NewNpcCcImmune = row.CcImmune;
        NewNpcAiBrain = row.AiBrain;
        NewNpcAiProfileId = row.AiProfileId;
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
        NewNpcKnockdownResist = 0;
        NewNpcKnockbackResist = 0;
        NewNpcPullResist = 0;
        NewNpcTauntResist = 0;
        NewNpcInterruptResist = 0;
        NewNpcCcImmune = false;
        NewNpcAiBrain = false;
        NewNpcAiProfileId = 0;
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

    [RelayCommand] private Task SpawnNpcAsync() => SpawnNpcCoreAsync(0);

    /// <param name="templateOverride">Duplicar passa o template da instância; 0 = template da tela.</param>
    private async Task SpawnNpcCoreAsync(int templateOverride)
    {
        if (System.Windows.Input.Keyboard.FocusedElement is System.Windows.Controls.TextBox tb)
            tb.GetBindingExpression(System.Windows.Controls.TextBox.TextProperty)?.UpdateSource();

        var templateId = templateOverride > 0 ? templateOverride : ResolveNpcTemplateIdForSpawn();
        if (templateId <= 0)
        {
            StatusText = "Criar instância: selecione um template na lista antes.";
            MessageBox.Show(
                "Selecione um template na aba Templates.\n\n" +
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

        var instanceId = data != null ? TryGetIntProp(data.RootElement, "npc_instance_id") : 0;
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
            var loaded = reloadOk && reloadResp != null && TryGetBoolProp(reloadResp.Value, "success") &&
                         reloadResp.Value.TryGetProperty("data", out var reloadData)
                ? TryGetIntProp(reloadData, "loaded")
                : 0;
            if (loaded > 0)
            {
                StatusText = $"Instância #{instanceId} carregada via reload ({loaded}).";
                MessageBox.Show(
                    $"Nova instância #{instanceId} no MySQL; reload carregou {loaded} NPC(s) no zone.",
                    "Instância criada (reload)",
                    MessageBoxButton.OK,
                    MessageBoxImage.Information);
                return;
            }
        }

        if (zoneOk && zoneResp != null)
        {
            var root = zoneResp.Value;
            if (!TryGetBoolProp(root, "success"))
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

        // Template explícito: antes trocava a seleção/EditingNpcTemplateId e o form ficava com os dados de
        // outro template (um "Salvar template" depois gravava os campos errados no template da instância).
        await SpawnNpcCoreAsync(row.TemplateId);
    }
    private static bool TryParseSpawnZoneResponse(JsonElement? zoneResp, out bool spawned, out string? message, out int serverZoneId)
    {
        spawned = false;
        message = null;
        serverZoneId = -1;
        if (zoneResp == null) return false;

        var root = zoneResp.Value;
        if (root.ValueKind != JsonValueKind.Object || !TryGetBoolProp(root, "success")) return true;
        if (!root.TryGetProperty("data", out var zoneData) || zoneData.ValueKind != JsonValueKind.Object) return true;

        spawned = TryGetBoolProp(zoneData, "spawned");
        message = zoneData.TryGetProperty("message", out var m) && m.ValueKind == JsonValueKind.String ? m.GetString() : null;
        if (zoneData.TryGetProperty("server_zone_id", out _)) serverZoneId = TryGetIntProp(zoneData, "server_zone_id");
        return true;
    }

    [RelayCommand]
    private async Task DespawnNpcInstanceAsync(NpcInstanceRow? row)
    {
        if (row == null)
            return;

        var zoneServiceId = $"zone_{row.ZoneId}";
        var args = new JsonObject { ["npc_instance_id"] = row.InstanceId };
        var (ok, msg) = await AdminHub.SendConfirmedAsync(zoneServiceId, "despawn_npc_instance", args);
        if (!ok)
        {
            MessageBox.Show($"Falha ao despawnar a instância #{row.InstanceId} em runtime: {msg}", "Despawn de NPC");
            return;
        }

        Audit.Log(AppConfig.Instance.AdminUsername, "despawn_npc_instance", row.InstanceId.ToString());
        StatusText = $"Instância #{row.InstanceId} removida do runtime.";
        await RefreshNpcInstancesAsync();
    }
}
