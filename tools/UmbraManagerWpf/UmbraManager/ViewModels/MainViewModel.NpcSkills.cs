using System.Collections.ObjectModel;
using System.Text.Json;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;

namespace UmbraManager.ViewModels;

public partial class MainViewModel
{
    public ObservableCollection<NpcSkillRow> NpcSkills { get; } = new();
    public ObservableCollection<NpcTemplateSkillRow> NpcTemplateSkills { get; } = new();

    [ObservableProperty] private string _npcSkillFilterText = "";
    [ObservableProperty] private int _editingNpcSkillId;
    [ObservableProperty] private string _npcSkillFormKey = "";
    [ObservableProperty] private string _npcSkillFormName = "";
    [ObservableProperty] private int _npcSkillFormTypeId = 1;
    [ObservableProperty] private int _npcSkillFormTargetId = 2;
    [ObservableProperty] private int _npcSkillFormElementId = 1;
    [ObservableProperty] private int _npcSkillFormScalingStatId = 1;
    [ObservableProperty] private string _npcSkillFormDamageType = "PHYSICAL";
    [ObservableProperty] private int _npcSkillFormPowerCoef = 150;

    public string[] NpcSkillDamageTypeOptions { get; } = ["PHYSICAL", "MAGIC", "TRUE"];
    [ObservableProperty] private int _npcSkillFormCooldownMs = 4000;
    [ObservableProperty] private int _npcSkillFormCastTimeMs;
    [ObservableProperty] private int _npcSkillFormRangeMax = 200;
    [ObservableProperty] private int _npcSkillFormAreaRadius;
    // Telegraph (docs_main/PLANO_SKILL_SHOT.md): npc_skills.aim_mode 0-7 + forma (E6a: 4 investida, 6 projétil, 7 salto).
    [ObservableProperty] private int _npcSkillFormAimMode;
    [ObservableProperty] private int _npcSkillFormShapeLength;
    [ObservableProperty] private int _npcSkillFormShapeWidth;
    [ObservableProperty] private int _npcSkillFormShapeAngleDeg;
    /// <summary>E6a: velocidade da investida/salto/projétil (uu/s, 0 = 1500; projétil 1800).</summary>
    [ObservableProperty] private int _npcSkillFormTravelSpeed;
    /// <summary>E6a: projétil atravessa os alvos (aim_flags bit 1).</summary>
    [ObservableProperty] private bool _npcSkillFormProjectilePierce;
    /// <summary>E6a: Niagara do projétil (/Game/...NS.NS).</summary>
    [ObservableProperty] private string _npcSkillFormProjectileVfxPath = "";
    /// <summary>F1: tremor (0–5) e hit-stop (ms) do golpe no jogador; vazio = automático pelo tipo.</summary>
    [ObservableProperty] private string _npcSkillFormImpactShake = "";
    [ObservableProperty] private string _npcSkillFormHitStopMs = "";
    /// <summary>A5 (npc_skills.guard_flags bit0): a guarda do jogador não segura (aviso vermelho).</summary>
    [ObservableProperty] private bool _npcSkillFormUnblockable;
    /// <summary>A5 (npc_skills.guard_flags bit1): a janela de parry vira bloqueio comum.</summary>
    [ObservableProperty] private bool _npcSkillFormUnparryable;
    /// <summary>A7 (npc_skills.poise_damage): equilíbrio tirado do player; 0 = padrão das Fórmulas.</summary>
    [ObservableProperty] private int _npcSkillFormPoiseDamage;

    public IReadOnlyList<SkillLookupOption> NpcSkillAimModeOptions { get; } =
    [
        new() { Id = 0, Name = "Alvo único (sem aviso)" },
        new() { Id = 1, Name = "Círculo no player" },
        new() { Id = 2, Name = "Círculo ao redor do NPC" },
        new() { Id = 3, Name = "Linha" },
        new() { Id = 4, Name = "Investida (o mob avança pela linha)" },
        new() { Id = 5, Name = "Cone" },
        new() { Id = 6, Name = "Projétil" },
        new() { Id = 7, Name = "Salto (círculo no pouso)" },
    ];
    [ObservableProperty] private bool _npcSkillFormCanCrit = true;
    [ObservableProperty] private bool _npcSkillFormIgnoresDefense;
    [ObservableProperty] private bool _npcSkillFormIsEnabled = true;
    [ObservableProperty] private string _npcSkillFormIconPath = "";
    [ObservableProperty] private string _npcSkillFormCastAnimPath = "";
    [ObservableProperty] private string _npcSkillFormVfxKey = "";
    [ObservableProperty] private string _npcSkillFormVfxPath = "";
    [ObservableProperty] private string _npcSkillFormHitVfxPath = "";
    [ObservableProperty] private string _npcSkillFormDescription = "";
    [ObservableProperty] private string _npcSkillFormEffectsJson = "[]";
    [ObservableProperty] private int _npcTemplateSkillPickId;
    [ObservableProperty] private int _npcTemplateSkillWeight = 100;
    [ObservableProperty] private int _npcTemplateSkillRank = 1;

    public string NpcSkillFormTitle => EditingNpcSkillId > 0 ? $"Editar mob skill #{EditingNpcSkillId}" : "Nova skill de mob";
    public string NpcSkillSaveButtonText => EditingNpcSkillId > 0 ? "Salvar" : "Criar";

    partial void OnEditingNpcSkillIdChanged(int value)
    {
        OnPropertyChanged(nameof(NpcSkillFormTitle));
        OnPropertyChanged(nameof(NpcSkillSaveButtonText));
    }

    [RelayCommand]
    private async Task RefreshNpcSkillsAsync()
    {
        await EnsureSkillLookupsAsync();
        var (ok, err, data) = await Php.ListNpcSkillsAsync(NpcSkillFilterText);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao listar skills de mob");
            return;
        }
        NpcSkills.Clear();
        if (data!.RootElement.TryGetProperty("skills", out var arr))
        {
            foreach (var s in arr.EnumerateArray())
                NpcSkills.Add(ParseNpcSkillRow(s));
        }
        data.Dispose();
        if (NpcTemplateSkillPickId <= 0 && NpcSkills.Count > 0)
            NpcTemplateSkillPickId = NpcSkills[0].NpcSkillId;
    }

    [RelayCommand]
    private async Task NewNpcSkillAsync()
    {
        if (!ConfirmDiscardChanges("npcskill")) return;
        using var editorScope = EditorLoadScope("npcskill");
        await EnsureSkillLookupsAsync();
        EditingNpcSkillId = 0;
        NpcSkillFormKey = "";
        NpcSkillFormName = "";
        NpcSkillFormTypeId = SkillTypeOptions.FirstOrDefault()?.Id ?? 1;
        NpcSkillFormTargetId = SkillTargetOptions.FirstOrDefault(x => x.Id == 2)?.Id ?? 2;
        NpcSkillFormElementId = SkillElementOptions.FirstOrDefault()?.Id ?? 1;
        NpcSkillFormScalingStatId = SkillScalingOptions.FirstOrDefault()?.Id ?? 1;
        NpcSkillFormDamageType = "PHYSICAL";
        NpcSkillFormPowerCoef = 150;
        NpcSkillFormCooldownMs = 4000;
        NpcSkillFormCastTimeMs = 0;
        NpcSkillFormRangeMax = 200;
        NpcSkillFormAreaRadius = 0;
        NpcSkillFormAimMode = 0;
        NpcSkillFormShapeLength = 0;
        NpcSkillFormShapeWidth = 0;
        NpcSkillFormShapeAngleDeg = 0;
        NpcSkillFormTravelSpeed = 0;
        NpcSkillFormProjectilePierce = false;
        NpcSkillFormProjectileVfxPath = "";
        NpcSkillFormImpactShake = "";
        NpcSkillFormHitStopMs = "";
        NpcSkillFormUnblockable = false;
        NpcSkillFormUnparryable = false;
        NpcSkillFormPoiseDamage = 0;
        NpcSkillFormCanCrit = true;
        NpcSkillFormIgnoresDefense = false;
        NpcSkillFormIsEnabled = true;
        NpcSkillFormIconPath = "";
        NpcSkillFormCastAnimPath = "";
        NpcSkillFormVfxKey = "";
        NpcSkillFormVfxPath = "";
        NpcSkillFormHitVfxPath = "";
        NpcSkillFormDescription = "";
        NpcSkillFormEffectsJson = "[]";
        SyncNpcSkillEffectsFromJson("[]");
        MarkEditorClean("npcskill");
    }

    [RelayCommand]
    private async Task EditNpcSkillAsync(NpcSkillRow? row)
    {
        if (row == null) return;
        if (!ConfirmDiscardChanges("npcskill")) return;
        await EnsureSkillLookupsAsync();
        var (ok, err, data) = await Php.GetNpcSkillAsync(row.NpcSkillId);
        if (!ok || data == null)
        {
            MessageBox.Show(err, "Erro ao carregar skill de mob");
            return;
        }
        if (!data.RootElement.TryGetProperty("skill", out var s))
        {
            data.Dispose();
            return;
        }
        EditingNpcSkillId = JsonInt(s, "npc_skill_id");
        NpcSkillFormKey = JsonStr(s, "skill_key");
        NpcSkillFormName = JsonStr(s, "skill_name");
        NpcSkillFormTypeId = JsonInt(s, "type_id", 1);
        NpcSkillFormTargetId = JsonInt(s, "target_id", 2);
        NpcSkillFormElementId = JsonInt(s, "element_id", 1);
        NpcSkillFormScalingStatId = JsonInt(s, "scaling_stat_id", 1);
        NpcSkillFormDamageType = JsonStr(s, "damage_type").ToUpperInvariant() switch
        {
            "MAGIC" => "MAGIC",
            "TRUE" => "TRUE",
            _ => "PHYSICAL",
        };
        NpcSkillFormPowerCoef = JsonInt(s, "power_coef", 100);
        NpcSkillFormCooldownMs = JsonInt(s, "cooldown_ms", 4000);
        NpcSkillFormCastTimeMs = JsonInt(s, "cast_time_ms");
        NpcSkillFormRangeMax = JsonInt(s, "range_max", 200);
        NpcSkillFormAreaRadius = JsonInt(s, "area_radius");
        NpcSkillFormAimMode = JsonInt(s, "aim_mode") is >= 1 and <= 7 ? JsonInt(s, "aim_mode") : 0;
        NpcSkillFormShapeLength = JsonInt(s, "shape_length");
        NpcSkillFormShapeWidth = JsonInt(s, "shape_width");
        NpcSkillFormShapeAngleDeg = JsonInt(s, "shape_angle_deg");
        NpcSkillFormTravelSpeed = JsonInt(s, "travel_speed");
        NpcSkillFormProjectilePierce = (JsonInt(s, "aim_flags") & 1) != 0;
        NpcSkillFormProjectileVfxPath = JsonStr(s, "projectile_vfx_path");
        NpcSkillFormImpactShake = OptionalNumberText(s, "impact_shake");
        NpcSkillFormHitStopMs = OptionalNumberText(s, "hit_stop_ms");
        var guardFlags = JsonInt(s, "guard_flags");
        NpcSkillFormUnblockable = (guardFlags & 1) != 0;
        NpcSkillFormUnparryable = (guardFlags & 2) != 0;
        NpcSkillFormPoiseDamage = JsonInt(s, "poise_damage");
        NpcSkillFormCanCrit = JsonInt(s, "can_crit", 1) != 0;
        NpcSkillFormIgnoresDefense = JsonInt(s, "ignores_defense") != 0;
        NpcSkillFormIsEnabled = JsonInt(s, "is_enabled", 1) != 0;
        NpcSkillFormIconPath = JsonStr(s, "icon_path");
        NpcSkillFormCastAnimPath = JsonStr(s, "cast_anim_path");
        NpcSkillFormVfxKey = JsonStr(s, "vfx_key");
        NpcSkillFormVfxPath = JsonStr(s, "vfx_path");
        NpcSkillFormHitVfxPath = JsonStr(s, "hit_vfx_path");
        NpcSkillFormDescription = JsonStr(s, "description");
        NpcSkillFormEffectsJson = s.TryGetProperty("effects_json", out var ej) && ej.ValueKind == JsonValueKind.String
            ? ej.GetString() ?? "[]"
            : (s.TryGetProperty("effects", out var e) ? e.GetRawText() : "[]");
        SyncNpcSkillEffectsFromJson(NpcSkillFormEffectsJson);
        data.Dispose();
        MarkEditorClean("npcskill");
    }

    [RelayCommand]
    private async Task SaveNpcSkillAsync()
    {
        if (string.IsNullOrWhiteSpace(NpcSkillFormKey) || string.IsNullOrWhiteSpace(NpcSkillFormName))
        {
            MessageBox.Show("Informe skill_key e skill_name.", "Validação");
            return;
        }
        var payload = new Dictionary<string, object?>
        {
            ["skill_key"] = NpcSkillFormKey.Trim(),
            ["skill_name"] = NpcSkillFormName.Trim(),
            ["type_id"] = NpcSkillFormTypeId,
            ["target_id"] = NpcSkillFormTargetId,
            ["element_id"] = NpcSkillFormElementId,
            ["scaling_stat_id"] = NpcSkillFormScalingStatId,
            ["damage_type"] = NpcSkillFormDamageType is "MAGIC" or "TRUE" ? NpcSkillFormDamageType : "PHYSICAL",
            ["power_coef"] = NpcSkillFormPowerCoef,
            ["resource_type"] = "NONE",
            ["cooldown_ms"] = NpcSkillFormCooldownMs,
            ["cast_time_ms"] = NpcSkillFormCastTimeMs,
            ["range_max"] = NpcSkillFormRangeMax,
            ["area_radius"] = Math.Max(0, NpcSkillFormAreaRadius),
            ["aim_mode"] = NpcSkillFormAimMode is >= 1 and <= 7 ? NpcSkillFormAimMode : 0,
            ["shape_length"] = Math.Max(0, NpcSkillFormShapeLength),
            ["shape_width"] = Math.Max(0, NpcSkillFormShapeWidth),
            ["shape_angle_deg"] = Math.Clamp(NpcSkillFormShapeAngleDeg, 0, 360),
            // E6a: o PHP ignora se add_npc_skills_projectile.sql ainda não rodou.
            ["travel_speed"] = Math.Clamp(NpcSkillFormTravelSpeed, 0, 6000),
            ["aim_flags"] = NpcSkillFormProjectilePierce ? 1 : 0,
            ["projectile_vfx_path"] = (NpcSkillFormProjectileVfxPath ?? "").Trim(),
            // F1: o PHP ignora se add_combat_impact_feel.sql ainda não rodou.
            ["impact_shake"] = ParseOptionalNumber(NpcSkillFormImpactShake, 5),
            ["hit_stop_ms"] = ParseOptionalNumber(NpcSkillFormHitStopMs, 200) is { } stop ? (int)Math.Round(stop) : null,
            // A5: o PHP ignora se add_npc_strike_readability.sql ainda não rodou.
            ["guard_flags"] = (NpcSkillFormUnblockable ? 1 : 0) | (NpcSkillFormUnparryable ? 2 : 0),
            ["poise_damage"] = Math.Clamp(NpcSkillFormPoiseDamage, 0, 10000),
            ["can_crit"] = NpcSkillFormCanCrit,
            ["ignores_defense"] = NpcSkillFormIgnoresDefense,
            ["is_enabled"] = NpcSkillFormIsEnabled,
            ["icon_path"] = NpcSkillFormIconPath,
            ["cast_anim_path"] = NpcSkillFormCastAnimPath,
            ["vfx_key"] = NpcSkillFormVfxKey,
            ["vfx_path"] = NpcSkillFormVfxPath,
            ["hit_vfx_path"] = NpcSkillFormHitVfxPath,
            ["description"] = NpcSkillFormDescription,
            ["effects_json"] = FlushNpcSkillEffectsJson()
        };
        bool ok;
        string err;
        if (EditingNpcSkillId > 0)
        {
            payload["npc_skill_id"] = EditingNpcSkillId;
            (ok, err, _) = await Php.UpdateNpcSkillAsync(payload);
        }
        else
        {
            JsonDocument? created;
            (ok, err, created) = await Php.CreateNpcSkillAsync(payload);
            if (ok && created != null && created.RootElement.TryGetProperty("npc_skill_id", out var sid))
                EditingNpcSkillId = sid.GetInt32();
            created?.Dispose();
        }
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar skill de mob");
            return;
        }
        MarkEditorClean("npcskill");
        Audit.Log(UmbraManager.Services.AppConfig.Instance.AdminUsername, "save_npc_skill", $"{EditingNpcSkillId}:{NpcSkillFormKey}");
        // As skills de mob ficam no SkillService (reload_skills); as instâncias guardam as skills ligadas
        // ao template (reload_npc_instances).
        var note = await ReloadZonesAfterEditAsync("reload_skills", "reload_npc_instances");
        await RefreshNpcSkillsAsync();
        StatusText = $"Skill de mob salva. {note}";
    }

    [RelayCommand]
    private async Task DeleteNpcSkillAsync(NpcSkillRow? row)
    {
        if (row == null) return;
        if (MessageBox.Show($"Remover {row.SkillName}?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;
        var (ok, err, _) = await Php.DeleteNpcSkillAsync(row.NpcSkillId);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        if (EditingNpcSkillId == row.NpcSkillId) EditingNpcSkillId = 0;
        Audit.Log(UmbraManager.Services.AppConfig.Instance.AdminUsername, "delete_npc_skill", row.NpcSkillId.ToString());
        var note = await ReloadZonesAfterEditAsync("reload_skills", "reload_npc_instances");
        await RefreshNpcSkillsAsync();
        await RefreshNpcTemplateSkillsAsync();
        StatusText = $"Skill de mob removida. {note}";
    }

    [RelayCommand]
    private async Task RefreshNpcTemplateSkillsAsync()
    {
        var tplId = SelectedNpcTemplate?.Id ?? 0;
        NpcTemplateSkills.Clear();
        if (tplId <= 0) return;
        var (ok, err, data) = await Php.ListNpcTemplateSkillsAsync(tplId);
        if (!ok || data == null)
        {
            if (!string.IsNullOrWhiteSpace(err)) MessageBox.Show(err, "Skills do template");
            return;
        }
        if (data.RootElement.TryGetProperty("skills", out var arr))
        {
            foreach (var s in arr.EnumerateArray())
            {
                NpcTemplateSkills.Add(new NpcTemplateSkillRow
                {
                    NpcTemplateId = JsonInt(s, "npc_template_id"),
                    NpcSkillId = JsonInt(s, "npc_skill_id"),
                    SkillKey = JsonStr(s, "skill_key"),
                    SkillName = JsonStr(s, "skill_name"),
                    SkillRank = JsonInt(s, "skill_rank", 1),
                    Weight = JsonInt(s, "weight", 100),
                    CooldownOverrideMs = JsonInt(s, "cooldown_override_ms")
                });
            }
        }
        data.Dispose();
    }

    [RelayCommand]
    private async Task AddNpcTemplateSkillAsync()
    {
        var tplId = SelectedNpcTemplate?.Id ?? 0;
        if (tplId <= 0)
        {
            MessageBox.Show("Selecione um template NPC.", "Validação");
            return;
        }
        if (NpcTemplateSkillPickId <= 0)
        {
            MessageBox.Show("Selecione uma skill de mob.", "Validação");
            return;
        }
        if (NpcSkills.Count == 0) await RefreshNpcSkillsAsync();
        if (NpcTemplateSkills.Any(x => x.NpcSkillId == NpcTemplateSkillPickId))
        {
            MessageBox.Show("Essa skill já está no template.", "Validação");
            return;
        }
        var src = NpcSkills.FirstOrDefault(x => x.NpcSkillId == NpcTemplateSkillPickId);
        NpcTemplateSkills.Add(new NpcTemplateSkillRow
        {
            NpcTemplateId = tplId,
            NpcSkillId = NpcTemplateSkillPickId,
            SkillKey = src?.SkillKey ?? "",
            SkillName = src?.SkillName ?? $"#{NpcTemplateSkillPickId}",
            SkillRank = Math.Max(1, NpcTemplateSkillRank),
            Weight = NpcTemplateSkillWeight,
            CooldownOverrideMs = 0
        });
        await SaveNpcTemplateSkillsAsync();
    }

    [RelayCommand]
    private async Task RemoveNpcTemplateSkillAsync(NpcTemplateSkillRow? row)
    {
        if (row == null) return;
        // Grava na hora (não espera o Salvar): confirma antes.
        if (MessageBox.Show("Remover esta skill do template e salvar agora?", "Confirmar",
                MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes) return;
        NpcTemplateSkills.Remove(row);
        await SaveNpcTemplateSkillsAsync();
    }

    [RelayCommand]
    private async Task SaveNpcTemplateSkillsAsync()
    {
        var tplId = SelectedNpcTemplate?.Id ?? 0;
        if (tplId <= 0) return;
        var payload = NpcTemplateSkills.Select(s => new
        {
            npc_skill_id = s.NpcSkillId,
            skill_rank = s.SkillRank,
            weight = s.Weight,
            cooldown_override_ms = s.CooldownOverrideMs
        }).ToList();
        var (ok, err, _) = await Php.SetNpcTemplateSkillsAsync(tplId, payload);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar skills do template");
            return;
        }
        Audit.Log(UmbraManager.Services.AppConfig.Instance.AdminUsername, "set_npc_template_skills", $"{tplId}:{payload.Count}");
        // NpcManager::loadBoundSkills lê npc_template_skills ao (re)carregar as instâncias.
        var note = await ReloadZonesAfterEditAsync("reload_npc_instances");
        StatusText = $"Skills do template #{tplId} salvas. {note}";
    }

    private static NpcSkillRow ParseNpcSkillRow(JsonElement s) => new()
    {
        NpcSkillId = JsonInt(s, "npc_skill_id"),
        SkillKey = JsonStr(s, "skill_key"),
        SkillName = JsonStr(s, "skill_name"),
        TypeId = JsonInt(s, "type_id"),
        TypeName = JsonStr(s, "type_name"),
        TargetId = JsonInt(s, "target_id"),
        ElementId = JsonInt(s, "element_id"),
        ScalingStatId = JsonInt(s, "scaling_stat_id"),
        PowerCoef = JsonInt(s, "power_coef", 100),
        CooldownMs = JsonInt(s, "cooldown_ms"),
        CastTimeMs = JsonInt(s, "cast_time_ms"),
        RangeMax = JsonInt(s, "range_max", 200),
        CanCrit = JsonInt(s, "can_crit", 1) != 0,
        IgnoresDefense = JsonInt(s, "ignores_defense") != 0,
        IsEnabled = JsonInt(s, "is_enabled", 1) != 0,
        IconPath = JsonStr(s, "icon_path"),
        CastAnimPath = JsonStr(s, "cast_anim_path"),
        VfxKey = JsonStr(s, "vfx_key"),
        VfxPath = JsonStr(s, "vfx_path"),
        HitVfxPath = JsonStr(s, "hit_vfx_path"),
        Description = JsonStr(s, "description"),
        EffectsJson = s.TryGetProperty("effects_json", out var ej) && ej.ValueKind == JsonValueKind.String
            ? ej.GetString() ?? "[]" : "[]"
    };

    private static int JsonInt(JsonElement el, string name, int fallback = 0)
    {
        if (!el.TryGetProperty(name, out var p)) return fallback;
        if (p.ValueKind == JsonValueKind.Number && p.TryGetInt32(out var n)) return n;
        if (p.ValueKind == JsonValueKind.String && int.TryParse(p.GetString(), out var n2)) return n2;
        return fallback;
    }

    private static string JsonStr(JsonElement el, string name)
    {
        if (!el.TryGetProperty(name, out var p) || p.ValueKind == JsonValueKind.Null) return "";
        return p.ValueKind == JsonValueKind.String ? (p.GetString() ?? "") : p.ToString();
    }
}
