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
    public ObservableCollection<SkillRow> Skills { get; } = new();
    public ObservableCollection<SkillRankScalingRow> SkillRankScalings { get; } = new();
    [ObservableProperty] private SkillRankScalingRow? _selectedSkillRank;
    public ObservableCollection<SkillLookupOption> SkillClassOptions { get; } = new();
    public ObservableCollection<SkillLookupOption> SkillTypeOptions { get; } = new();
    public ObservableCollection<SkillLookupOption> SkillTargetOptions { get; } = new();
    public ObservableCollection<SkillLookupOption> SkillElementOptions { get; } = new();
    public ObservableCollection<SkillLookupOption> SkillScalingOptions { get; } = new();
    public ObservableCollection<string> SkillResourceTypes { get; } = new() { "MANA", "HEALTH", "STAMINA", "NONE" };

    [ObservableProperty] private string _skillFilterText = "";
    [ObservableProperty] private int _skillFilterClassId;
    [ObservableProperty] private int _skillFilterTypeId;
    [ObservableProperty] private int _editingSkillId;
    [ObservableProperty] private string _skillFormKey = "";
    [ObservableProperty] private string _skillFormName = "";
    [ObservableProperty] private int _skillFormClassId = 1;
    [ObservableProperty] private int _skillFormOrder = 1;
    [ObservableProperty] private int _skillFormRequiredLevel = 1;
    [ObservableProperty] private int _skillFormCost = 1;
    [ObservableProperty] private int _skillFormMaxRank = 5;
    /// <summary>R5: % de crescimento por rank; vazio = padrão por tipo de efeito (12,5% dano/cura, 10% stats); 0 = não escala.</summary>
    [ObservableProperty] private string _skillFormRankGrowthPercent = "";
    /// <summary>R5: pontos extras por rank (custo(N) = skill_cost + step × (N − 1)).</summary>
    [ObservableProperty] private int _skillFormRankCostStep = 1;
    /// <summary>R5: níveis extras por rank (nível(N) = required_level + step × (N − 1)).</summary>
    [ObservableProperty] private int _skillFormRankLevelStep = 4;
    /// <summary>Árvore: skill pré-requisito (0 = nenhuma). Validada no learn_skill.php.</summary>
    [ObservableProperty] private int _skillFormPrereqSkillId;
    /// <summary>Árvore: rank mínimo da skill pré-requisito (padrão 1).</summary>
    [ObservableProperty] private int _skillFormPrereqRank = 1;
    /// <summary>Árvore: linha do nó (vazio = automático pelo nível exigido).</summary>
    [ObservableProperty] private string _skillFormTreeRow = "";
    /// <summary>Árvore: coluna do nó (vazio = automático).</summary>
    [ObservableProperty] private string _skillFormTreeColumn = "";
    /// <summary>Opções do combo de pré-requisito: skills da mesma classe (menos a própria).</summary>
    public ObservableCollection<SkillLookupOption> SkillPrereqOptions { get; } = new();
    public ObservableCollection<SkillRankPreviewRow> SkillRankPreviews { get; } = new();
    [ObservableProperty] private string _skillRankWarningsText = "";
    [ObservableProperty] private int _skillFormTypeId = 1;
    [ObservableProperty] private int _skillFormTargetId = 2;
    [ObservableProperty] private int _skillFormElementId = 1;
    [ObservableProperty] private int _skillFormScalingStatId = 1;
    [ObservableProperty] private string _skillFormDamageType = "PHYSICAL";
    [ObservableProperty] private int _skillFormStrScaling;

    public string[] SkillDamageTypeOptions { get; } = ["PHYSICAL", "MAGIC", "TRUE"];
    [ObservableProperty] private int _skillFormDexScaling;
    [ObservableProperty] private int _skillFormVitScaling;
    [ObservableProperty] private int _skillFormIntScaling;
    [ObservableProperty] private int _skillFormLckScaling;
    [ObservableProperty] private int _skillFormPowerCoef = 100;
    [ObservableProperty] private int _skillFormSecondaryCoef;
    [ObservableProperty] private string _skillFormResourceType = "MANA";
    [ObservableProperty] private int _skillFormResourceCost;
    [ObservableProperty] private int _skillFormResourceCostPercent;
    [ObservableProperty] private bool _skillFormIsStackable;
    [ObservableProperty] private int _skillFormMaxStacks = 1;
    [ObservableProperty] private bool _skillFormIsInterrupt;
    [ObservableProperty] private bool _skillFormCanMoveWhileCasting;
    [ObservableProperty] private bool _skillFormIncludeCaster;
    [ObservableProperty] private int _skillFormThreatModifier = 100;
    [ObservableProperty] private int _skillFormPvpModifier = 100;
    [ObservableProperty] private string _skillFormVfxKey = "";
    [ObservableProperty] private string _skillFormSfxKey = "";
    [ObservableProperty] private string _skillFormSfxPath = "";
    [ObservableProperty] private string _skillFormTooltipTemplate = "";
    [ObservableProperty] private string _skillFormServerTags = "";
    [ObservableProperty] private int _skillFormCooldownMs;
    [ObservableProperty] private int _skillFormCastTimeMs;
    [ObservableProperty] private int _skillFormDurationMs;
    [ObservableProperty] private int _skillFormRangeMin;
    [ObservableProperty] private int _skillFormRangeMax = 100;
    [ObservableProperty] private int _skillFormAreaRadius;
    // Skill shot (docs_main/PLANO_SKILL_SHOT.md): modo de mira e forma; 0 = padrão do servidor.
    [ObservableProperty] private int _skillFormAimMode;
    [ObservableProperty] private int _skillFormShapeLength;
    [ObservableProperty] private int _skillFormShapeWidth;
    [ObservableProperty] private int _skillFormShapeAngleDeg;
    [ObservableProperty] private int _skillFormTravelSpeed;
    [ObservableProperty] private bool _skillFormProjectilePierce;
    [ObservableProperty] private string _skillFormProjectileVfxPath = "";
    // Sensação de impacto (F1, PLANO_FLUIDEZ_COMBATE_UE561): vazio = automático pelo tipo da skill.
    [ObservableProperty] private string _skillFormImpactShake = "";
    [ObservableProperty] private string _skillFormHitStopMs = "";
    /// <summary>Só ataque básico: momento do contato do clipe (ms) — tremor/hit-stop/reação esperam por ele. 0 = 300.</summary>
    [ObservableProperty] private int _skillFormHitWindowMs = 300;
    // Fases do golpe (F2, PLANO_FLUIDEZ_COMBATE_UE561 §7), ms do início do clipe. Vazio = automático
    // (marca UmbraLink/UmbraCancel do clipe ou contato + 90 ms / contato + 45% do resto).
    [ObservableProperty] private string _skillFormLinkMs = "";
    [ObservableProperty] private string _skillFormCancelMs = "";
    /// <summary>Reação de dano leve ignorada na antecipação (skills pesadas).</summary>
    [ObservableProperty] private bool _skillFormSuperArmor;
    /// <summary>A7 (skills.poise_damage): equilíbrio tirado do alvo; 0 = padrão das Fórmulas.</summary>
    [ObservableProperty] private int _skillFormPoiseDamage;
    /// <summary>A9 (skills.max_targets): limite de alvos da forma; 0 = padrão (10), 1 = só o primeiro.</summary>
    [ObservableProperty] private int _skillFormMaxTargets;
    /// <summary>A8 (skills.frontal_guard_ms): guarda frontal da skill, ms do início do cast; 0 = sem.</summary>
    [ObservableProperty] private int _skillFormFrontalGuardMs;
    /// <summary>A8 (skills.frontal_guard_pct): quanto a guarda da skill reduz do dano frontal (%).</summary>
    [ObservableProperty] private int _skillFormFrontalGuardPct;
    /// <summary>A8 (skills.iframe_start_ms / iframe_end_ms): i-frames da skill, ms do início do cast; fim &lt;= início = sem.</summary>
    [ObservableProperty] private int _skillFormIframeStartMs;
    [ObservableProperty] private int _skillFormIframeEndMs;
    /// <summary>A10 (skills.charge_*): golpe carregado do ataque básico; ms até a carga máxima (0 = não carrega).</summary>
    [ObservableProperty] private int _skillFormChargeMaxMs;
    /// <summary>A10: dano do golpe carregado no máximo (%, 100 = igual ao normal).</summary>
    [ObservableProperty] private int _skillFormChargeDamagePct = 250;
    /// <summary>A10: dano ao equilíbrio do golpe carregado no máximo (%).</summary>
    [ObservableProperty] private int _skillFormChargePoisePct = 300;
    /// <summary>A10: estamina gasta por segundo carregando.</summary>
    [ObservableProperty] private double _skillFormChargeStaminaPerSec = 10;
    /// <summary>A10: velocidade ao andar carregando (%, 0 = parado).</summary>
    [ObservableProperty] private int _skillFormChargeMoveSpeedPct = 40;
    /// <summary>A10: a partir de quanto da carga (%) não cambaleia; 101 = nunca.</summary>
    [ObservableProperty] private int _skillFormChargeSuperArmorPct = 100;
    /// <summary>A10 (skills.channel_*): feixe canalizado (modo de mira 9). 0 = padrão da zone.</summary>
    [ObservableProperty] private int _skillFormChannelMs;
    /// <summary>A10: intervalo entre os acertos do feixe (ms; 0 = 250).</summary>
    [ObservableProperty] private int _skillFormChannelTickMs;
    /// <summary>A10: giro máximo do feixe (graus/s; 0 = 360).</summary>
    [ObservableProperty] private int _skillFormChannelTurnDps;
    /// <summary>A10: velocidade andando enquanto canaliza (%; 0 = 40).</summary>
    [ObservableProperty] private int _skillFormChannelMovePct;
    /// <summary>F3: contato (ms) de cada golpe do combo do básico, separado por vírgula; vazio = Contato do golpe em todos.</summary>
    [ObservableProperty] private string _skillFormComboHitMs = "";
    /// <summary>Salto (aim_mode 7) com cast time: ms do cast em que os pés saem do chão; vazio = 1/4 do cast. O dano sai no pouso.</summary>
    [ObservableProperty] private string _skillFormLeapTakeoffMs = "";
    /// <summary>Combate action (A1): cápsulas de acerto por golpe do básico (hit_shapes_json). Vazio = padrão pelo alcance.</summary>
    public ObservableCollection<HitCapsuleRow> SkillFormHitCapsules { get; } = new();
    [ObservableProperty] private HitCapsuleRow? _selectedSkillHitCapsule;

    /// <summary>skills.aim_mode (0–9). Cura/buff ignoram, exceto o arremesso (8), que também leva poção de aliado ao ponto.</summary>
    public IReadOnlyList<SkillLookupOption> SkillAimModeOptions { get; } =
    [
        new() { Id = 0, Name = "Alvo (clássico)" },
        new() { Id = 1, Name = "Círculo no chão (mira)" },
        new() { Id = 2, Name = "Círculo no personagem" },
        new() { Id = 3, Name = "Linha" },
        new() { Id = 4, Name = "Investida (seta)" },
        new() { Id = 5, Name = "Cone" },
        new() { Id = 6, Name = "Projétil" },
        new() { Id = 7, Name = "Salto (círculo no pouso)" },
        new() { Id = 8, Name = "Arremesso em arco (explode no pouso)" },
        new() { Id = 9, Name = "Feixe canalizado (segue a mira)" },
    ];
    [ObservableProperty] private bool _skillFormCanCrit = true;
    [ObservableProperty] private bool _skillFormIgnoresDefense;
    [ObservableProperty] private bool _skillFormRequiresTarget = true;
    [ObservableProperty] private bool _skillFormIsEnabled = true;
    [ObservableProperty] private string _skillFormIconPath = "";
    [ObservableProperty] private string _skillFormVfxPath = "";
    [ObservableProperty] private string _skillFormHitVfxPath = "";
    [ObservableProperty] private string _skillFormBuffVfxPath = "";
    [ObservableProperty] private string _skillFormDescription = "";
    [ObservableProperty] private string _skillFormEffectsJson = "[]";

    partial void OnSelectedSkillRankChanged(SkillRankScalingRow? oldValue, SkillRankScalingRow? newValue)
    {
        if (oldValue != null)
            oldValue.ExtraEffectsJson = StructuredJsonSerializer.SerializeEffects(SelectedRankEffects);
        SelectedRankEffects.Clear();
        if (newValue == null) return;
        foreach (var row in StructuredJsonSerializer.DeserializeEffects(newValue.ExtraEffectsJson))
            SelectedRankEffects.Add(row);
    }

    public void FlushSelectedRankEffects()
    {
        if (SelectedSkillRank == null) return;
        SelectedSkillRank.ExtraEffectsJson = StructuredJsonSerializer.SerializeEffects(SelectedRankEffects);
    }

    public string SkillFormTitle => EditingSkillId > 0 ? $"Editar skill #{EditingSkillId}" : "Nova skill";
    public string SkillSaveButtonText => EditingSkillId > 0 ? "Salvar skill" : "Criar skill";

    partial void OnEditingSkillIdChanged(int value)
    {
        OnPropertyChanged(nameof(SkillFormTitle));
        OnPropertyChanged(nameof(SkillSaveButtonText));
        RebuildSkillPrereqOptions();
    }

    partial void OnSkillFormClassIdChanged(int value) => RebuildSkillPrereqOptions();

    /// <summary>Monta o combo de pré-requisito sem perder o valor escolhido (limpar a lista zera o SelectedValue).</summary>
    private void RebuildSkillPrereqOptions()
    {
        var keep = SkillFormPrereqSkillId;
        SkillPrereqOptions.Clear();
        SkillPrereqOptions.Add(new SkillLookupOption { Id = 0, Key = "", Name = "(nenhum)" });
        foreach (var row in Skills.Where(r => r.ClassId == SkillFormClassId && r.SkillId != EditingSkillId)
                     .OrderBy(r => r.RequiredLevel).ThenBy(r => r.SkillOrder))
        {
            SkillPrereqOptions.Add(new SkillLookupOption { Id = row.SkillId, Key = row.SkillKey, Name = row.SkillName });
        }
        if (keep > 0 && SkillPrereqOptions.All(o => o.Id != keep))
        {
            // Pré-requisito fora do filtro atual da lista: mantém pelo id.
            SkillPrereqOptions.Add(new SkillLookupOption { Id = keep, Key = "", Name = $"skill #{keep}" });
        }
        SkillFormPrereqSkillId = keep;
    }

    /// <summary>Linha/coluna da árvore: vazio ou negativo = null (automático).</summary>
    private static int? ParseOptionalTreePos(string? raw)
    {
        return int.TryParse((raw ?? "").Trim(), out var v) && v >= 0 ? v : null;
    }

    [RelayCommand]
    private async Task RefreshSkillsAsync()
    {
        await EnsureSkillLookupsAsync();
        int? classId = SkillFilterClassId > 0 ? SkillFilterClassId : null;
        int? typeId = SkillFilterTypeId > 0 ? SkillFilterTypeId : null;
        var (ok, err, data) = await Php.ListSkillsAsync(classId, typeId, SkillFilterText);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao listar skills");
            return;
        }

        Skills.Clear();
        if (data!.RootElement.TryGetProperty("skills", out var arr))
        {
            foreach (var s in arr.EnumerateArray())
                Skills.Add(ParseSkillListRow(s));
        }
        data.Dispose();
        RebuildSkillPrereqOptions();
    }

    [RelayCommand]
    private async Task NewSkillAsync()
    {
        if (!ConfirmDiscardChanges("skill")) return;
        await EnsureSkillLookupsAsync();
        EditingSkillId = 0;
        SkillFormKey = "";
        SkillFormName = "";
        SkillFormClassId = SkillClassOptions.FirstOrDefault()?.Id ?? 1;
        SkillFormOrder = 1;
        SkillFormRequiredLevel = 1;
        SkillFormCost = 1;
        SkillFormMaxRank = 5;
        SkillFormRankGrowthPercent = "";
        SkillFormRankCostStep = 1;
        SkillFormRankLevelStep = 4;
        SkillFormPrereqSkillId = 0;
        SkillFormPrereqRank = 1;
        SkillFormTreeRow = "";
        SkillFormTreeColumn = "";
        SkillRankPreviews.Clear();
        SkillRankWarningsText = "";
        SkillFormTypeId = SkillTypeOptions.FirstOrDefault()?.Id ?? 1;
        SkillFormTargetId = SkillTargetOptions.FirstOrDefault(t => t.Key.Contains("ENEMY", StringComparison.OrdinalIgnoreCase))?.Id
                            ?? SkillTargetOptions.FirstOrDefault()?.Id ?? 2;
        SkillFormElementId = SkillElementOptions.FirstOrDefault()?.Id ?? 1;
        SkillFormScalingStatId = SkillScalingOptions.FirstOrDefault()?.Id ?? 1;
        SkillFormDamageType = "PHYSICAL";
        SkillFormStrScaling = 0;
        SkillFormDexScaling = 0;
        SkillFormVitScaling = 0;
        SkillFormIntScaling = 0;
        SkillFormLckScaling = 0;
        SkillFormPowerCoef = 100;
        SkillFormSecondaryCoef = 0;
        SkillFormResourceType = "MANA";
        SkillFormResourceCost = 0;
        SkillFormResourceCostPercent = 0;
        SkillFormIsStackable = false;
        SkillFormMaxStacks = 1;
        SkillFormIsInterrupt = false;
        SkillFormCanMoveWhileCasting = false;
        SkillFormIncludeCaster = false;
        SkillFormThreatModifier = 100;
        SkillFormPvpModifier = 100;
        SkillFormVfxKey = "";
        SkillFormSfxKey = "";
        SkillFormSfxPath = "";
        SkillFormTooltipTemplate = "";
        SkillFormServerTags = "";
        SkillFormCooldownMs = 0;
        SkillFormCastTimeMs = 0;
        SkillFormDurationMs = 0;
        SkillFormRangeMin = 0;
        SkillFormRangeMax = 100;
        SkillFormAreaRadius = 0;
        SkillFormAimMode = 0;
        SkillFormShapeLength = 0;
        SkillFormShapeWidth = 0;
        SkillFormShapeAngleDeg = 0;
        SkillFormTravelSpeed = 0;
        SkillFormProjectilePierce = false;
        SkillFormProjectileVfxPath = "";
        SkillFormImpactShake = "";
        SkillFormHitStopMs = "";
        SkillFormHitWindowMs = 300;
        SkillFormLinkMs = "";
        SkillFormCancelMs = "";
        SkillFormSuperArmor = false;
        SkillFormPoiseDamage = 0;
        SkillFormFrontalGuardMs = 0;
        SkillFormMaxTargets = 0;
        SkillFormFrontalGuardPct = 0;
        SkillFormIframeStartMs = 0;
        SkillFormIframeEndMs = 0;
        SkillFormChargeMaxMs = 0;
        SkillFormChargeDamagePct = 250;
        SkillFormChargePoisePct = 300;
        SkillFormChargeStaminaPerSec = 10;
        SkillFormChargeMoveSpeedPct = 40;
        SkillFormChargeSuperArmorPct = 100;
        SkillFormChannelMs = 0;
        SkillFormChannelTickMs = 0;
        SkillFormChannelTurnDps = 0;
        SkillFormChannelMovePct = 0;
        SkillFormComboHitMs = "";
        SkillFormLeapTakeoffMs = "";
        SkillFormHitCapsules.Clear();
        SkillFormCanCrit = true;
        SkillFormIgnoresDefense = false;
        SkillFormRequiresTarget = true;
        SkillFormIsEnabled = true;
        SkillFormIconPath = "";
        SkillFormVfxPath = "";
        SkillFormHitVfxPath = "";
        SkillFormBuffVfxPath = "";
        SkillFormDescription = "";
        SkillFormEffectsJson = "[]";
        SkillRankScalings.Clear();
        for (var r = 1; r <= 5; r++)
            SkillRankScalings.Add(new SkillRankScalingRow { Rank = r, ExtraEffectsJson = "[]" });
        SyncSkillEffectsFromJson("[]");
        MarkEditorClean("skill");
    }

    [RelayCommand]
    private async Task EditSkillAsync(SkillRow? row)
    {
        if (row == null) return;
        if (!ConfirmDiscardChanges("skill")) return;
        await EnsureSkillLookupsAsync();
        var (ok, err, data) = await Php.GetSkillAsync(row.SkillId);
        if (!ok || data == null)
        {
            MessageBox.Show(err, "Erro ao carregar skill");
            return;
        }

        if (!data.RootElement.TryGetProperty("skill", out var s))
        {
            data.Dispose();
            MessageBox.Show("Resposta sem skill", "Erro");
            return;
        }

        EditingSkillId = TryGetIntProp(s, "skill_id");
        SkillFormKey = TryGetStringProp(s, "skill_key");
        SkillFormName = TryGetStringProp(s, "skill_name");
        SkillFormClassId = TryGetIntProp(s, "class_id");
        SkillFormOrder = TryGetIntProp(s, "skill_order");
        SkillFormRequiredLevel = TryGetIntProp(s, "required_level");
        SkillFormCost = TryGetIntProp(s, "skill_cost");
        SkillFormMaxRank = Math.Max(1, TryGetIntProp(s, "max_rank"));
        SkillFormRankGrowthPercent =
            s.TryGetProperty("rank_growth_percent", out var rg) && rg.ValueKind == JsonValueKind.Number
                ? rg.GetDouble().ToString("0.##", System.Globalization.CultureInfo.InvariantCulture)
                : "";
        SkillFormRankCostStep = s.TryGetProperty("rank_cost_step", out _) ? TryGetIntProp(s, "rank_cost_step") : 1;
        SkillFormRankLevelStep = s.TryGetProperty("rank_level_step", out _) ? TryGetIntProp(s, "rank_level_step") : 4;
        SkillFormPrereqSkillId = Math.Max(0, TryGetIntProp(s, "prereq_skill_id"));
        SkillFormPrereqRank = s.TryGetProperty("prereq_rank", out _) ? Math.Max(1, TryGetIntProp(s, "prereq_rank")) : 1;
        SkillFormTreeRow = s.TryGetProperty("tree_row", out var tr) && tr.ValueKind == JsonValueKind.Number ? tr.GetInt32().ToString() : "";
        SkillFormTreeColumn = s.TryGetProperty("tree_column", out var tc) && tc.ValueKind == JsonValueKind.Number ? tc.GetInt32().ToString() : "";
        RebuildSkillPrereqOptions();
        SkillFormTypeId = TryGetIntProp(s, "type_id");
        SkillFormTargetId = TryGetIntProp(s, "target_id");
        SkillFormElementId = TryGetIntProp(s, "element_id");
        SkillFormScalingStatId = TryGetIntProp(s, "scaling_stat_id");
        SkillFormDamageType = TryGetStringProp(s, "damage_type").ToUpperInvariant() switch
        {
            "MAGIC" => "MAGIC",
            "TRUE" => "TRUE",
            _ => "PHYSICAL",
        };
        SkillFormStrScaling = TryGetIntProp(s, "str_scaling");
        SkillFormDexScaling = TryGetIntProp(s, "dex_scaling");
        SkillFormVitScaling = TryGetIntProp(s, "vit_scaling");
        SkillFormIntScaling = TryGetIntProp(s, "int_scaling");
        SkillFormLckScaling = TryGetIntProp(s, "lck_scaling");
        SkillFormPowerCoef = TryGetIntProp(s, "power_coef");
        SkillFormSecondaryCoef = TryGetIntProp(s, "secondary_coef");
        var rt = TryGetStringProp(s, "resource_type");
        SkillFormResourceType = string.IsNullOrEmpty(rt) ? "MANA" : rt;
        SkillFormResourceCost = TryGetIntProp(s, "resource_cost");
        SkillFormResourceCostPercent = TryGetIntProp(s, "resource_cost_percent");
        SkillFormIsStackable = TryGetBoolProp(s, "is_stackable");
        SkillFormMaxStacks = Math.Max(1, TryGetIntProp(s, "max_stacks"));
        SkillFormIsInterrupt = TryGetBoolProp(s, "is_interrupt");
        SkillFormCanMoveWhileCasting = TryGetBoolProp(s, "can_move_while_casting");
        SkillFormIncludeCaster = TryGetBoolProp(s, "include_caster");
        SkillFormThreatModifier = TryGetIntProp(s, "threat_modifier");
        if (SkillFormThreatModifier == 0) SkillFormThreatModifier = 100;
        SkillFormPvpModifier = TryGetIntProp(s, "pvp_modifier");
        if (SkillFormPvpModifier == 0) SkillFormPvpModifier = 100;
        SkillFormVfxKey = TryGetStringProp(s, "vfx_key");
        SkillFormSfxKey = TryGetStringProp(s, "sfx_key");
        SkillFormSfxPath = TryGetStringProp(s, "sfx_path");
        SkillFormTooltipTemplate = TryGetStringProp(s, "tooltip_template");
        if (s.TryGetProperty("server_tags_decoded", out var tags) && tags.ValueKind == JsonValueKind.Array)
            SkillFormServerTags = string.Join(",", tags.EnumerateArray().Select(x => x.GetString()).Where(x => !string.IsNullOrWhiteSpace(x)));
        else if (s.TryGetProperty("server_tags", out var tagsRaw) && tagsRaw.ValueKind == JsonValueKind.String)
            SkillFormServerTags = tagsRaw.GetString() ?? "";
        SkillFormCooldownMs = TryGetIntProp(s, "cooldown_ms");
        SkillFormCastTimeMs = TryGetIntProp(s, "cast_time_ms");
        SkillFormDurationMs = TryGetIntProp(s, "duration_ms");
        SkillFormRangeMin = TryGetIntProp(s, "range_min");
        SkillFormRangeMax = TryGetIntProp(s, "range_max");
        SkillFormAreaRadius = TryGetIntProp(s, "area_radius");
        SkillFormAimMode = Math.Clamp(TryGetIntProp(s, "aim_mode"), 0, 9);
        SkillFormShapeLength = TryGetIntProp(s, "shape_length");
        SkillFormShapeWidth = TryGetIntProp(s, "shape_width");
        SkillFormShapeAngleDeg = TryGetIntProp(s, "shape_angle_deg");
        SkillFormTravelSpeed = TryGetIntProp(s, "travel_speed");
        SkillFormProjectilePierce = (TryGetIntProp(s, "aim_flags") & 1) != 0;
        SkillFormProjectileVfxPath = TryGetStringProp(s, "projectile_vfx_path");
        SkillFormImpactShake = OptionalNumberText(s, "impact_shake");
        SkillFormHitStopMs = OptionalNumberText(s, "hit_stop_ms");
        SkillFormHitWindowMs = s.TryGetProperty("hit_window_ms", out _) ? TryGetIntProp(s, "hit_window_ms") : 300;
        SkillFormLinkMs = OptionalNumberText(s, "link_ms");
        SkillFormCancelMs = OptionalNumberText(s, "cancel_ms");
        SkillFormSuperArmor = TryGetIntProp(s, "super_armor") != 0;
        SkillFormPoiseDamage = TryGetIntProp(s, "poise_damage");
        SkillFormFrontalGuardMs = TryGetIntProp(s, "frontal_guard_ms");
        SkillFormMaxTargets = TryGetIntProp(s, "max_targets");
        SkillFormFrontalGuardPct = TryGetIntProp(s, "frontal_guard_pct");
        SkillFormIframeStartMs = TryGetIntProp(s, "iframe_start_ms");
        SkillFormIframeEndMs = TryGetIntProp(s, "iframe_end_ms");
        // A10: sem add_action_charge_fury.sql as colunas não vêm (ficam os padrões).
        SkillFormChargeMaxMs = TryGetIntProp(s, "charge_max_ms");
        SkillFormChargeDamagePct = TryGetIntProp(s, "charge_damage_pct") is var cd && cd > 0 ? cd : 250;
        SkillFormChargePoisePct = TryGetIntProp(s, "charge_poise_pct") is var cp && cp > 0 ? cp : 300;
        SkillFormChargeStaminaPerSec = s.TryGetProperty("charge_stamina_per_sec", out _) ? TryGetDoubleProp(s, "charge_stamina_per_sec") : 10;
        SkillFormChargeMoveSpeedPct = s.TryGetProperty("charge_move_speed_pct", out _) ? TryGetIntProp(s, "charge_move_speed_pct") : 40;
        SkillFormChargeSuperArmorPct = s.TryGetProperty("charge_super_armor_pct", out _) ? TryGetIntProp(s, "charge_super_armor_pct") : 100;
        // A10: sem add_skills_channel_beam.sql as colunas não vêm (fica 0 = padrão).
        SkillFormChannelMs = TryGetIntProp(s, "channel_ms");
        SkillFormChannelTickMs = TryGetIntProp(s, "channel_tick_ms");
        SkillFormChannelTurnDps = TryGetIntProp(s, "channel_turn_dps");
        SkillFormChannelMovePct = TryGetIntProp(s, "channel_move_pct");
        SkillFormComboHitMs = TryGetStringProp(s, "combo_hit_ms");
        SkillFormLeapTakeoffMs = OptionalNumberText(s, "leap_takeoff_ms");
        LoadHitCapsules(TryGetStringProp(s, "hit_shapes_json"));
        SkillFormCanCrit = TryGetBoolProp(s, "can_crit");
        SkillFormIgnoresDefense = TryGetBoolProp(s, "ignores_defense");
        SkillFormRequiresTarget = TryGetBoolProp(s, "requires_target");
        SkillFormIsEnabled = TryGetBoolProp(s, "is_enabled");
        SkillFormIconPath = TryGetStringProp(s, "icon_path");
        SkillFormVfxPath = TryGetStringProp(s, "vfx_path");
        SkillFormHitVfxPath = TryGetStringProp(s, "hit_vfx_path");
        SkillFormBuffVfxPath = TryGetStringProp(s, "buff_vfx_path");
        SkillFormDescription = TryGetStringProp(s, "description");
        if (s.TryGetProperty("effects_json", out var ej) && ej.ValueKind == JsonValueKind.String)
            SkillFormEffectsJson = ej.GetString() ?? "[]";
        else if (s.TryGetProperty("effects", out var ea))
            SkillFormEffectsJson = ea.GetRawText();
        else
            SkillFormEffectsJson = "[]";

        SyncSkillEffectsFromJson(SkillFormEffectsJson);

        SkillRankScalings.Clear();
        if (data.RootElement.TryGetProperty("rank_scalings", out var ranks))
        {
            foreach (var rk in ranks.EnumerateArray())
            {
                var extra = "[]";
                if (rk.TryGetProperty("extra_effects_json", out var exj) && exj.ValueKind == JsonValueKind.String)
                    extra = exj.GetString() ?? "[]";
                else if (rk.TryGetProperty("extra_effects", out var exa))
                    extra = exa.GetRawText();

                SkillRankScalings.Add(new SkillRankScalingRow
                {
                    ScalingId = TryGetIntProp(rk, "scaling_id"),
                    SkillId = TryGetIntProp(rk, "skill_id"),
                    Rank = TryGetIntProp(rk, "rank"),
                    PowerCoefBonus = TryGetIntProp(rk, "power_coef_bonus"),
                    ResourceCostBonus = TryGetIntProp(rk, "resource_cost_bonus"),
                    CooldownReductionMs = TryGetIntProp(rk, "cooldown_reduction_ms"),
                    DurationBonusMs = TryGetIntProp(rk, "duration_bonus_ms"),
                    ExtraEffectsJson = string.IsNullOrWhiteSpace(extra) ? "[]" : extra
                });
                SkillRankScalings[^1].PullResistFromExtraJson();
            }
        }
        data.Dispose();

        for (var r = 1; r <= Math.Max(5, SkillFormMaxRank); r++)
        {
            if (SkillRankScalings.Any(x => x.Rank == r)) continue;
            SkillRankScalings.Add(new SkillRankScalingRow { SkillId = EditingSkillId, Rank = r, ExtraEffectsJson = "[]" });
        }
        await RunSkillRankPreviewAsync(showErrors: false);
        MarkEditorClean("skill");
    }

    /// <summary>Campo numérico opcional do PHP (null = vazio no formulário).</summary>
    private static string OptionalNumberText(JsonElement s, string key) =>
        s.TryGetProperty(key, out var v) && v.ValueKind == JsonValueKind.Number
            ? v.GetDouble().ToString("0.#", System.Globalization.CultureInfo.InvariantCulture)
            : "";

    /// <summary>Vazio ou inválido = null (automático); aceita vírgula; aplica o teto.</summary>
    private static double? ParseOptionalNumber(string? text, double max)
    {
        var raw = (text ?? "").Trim().Replace(',', '.');
        if (raw.Length == 0) return null;
        if (!double.TryParse(raw, System.Globalization.NumberStyles.Float,
                System.Globalization.CultureInfo.InvariantCulture, out var v) || v < 0)
            return null;
        return Math.Min(max, v);
    }

    /// <summary>R5: null = padrão por tipo; número (aceita vírgula) com teto 100.</summary>
    private double? ParseRankGrowthPercent()
    {
        var raw = (SkillFormRankGrowthPercent ?? "").Trim().Replace(',', '.');
        if (raw.Length == 0) return null;
        if (!double.TryParse(raw, System.Globalization.NumberStyles.Float,
                System.Globalization.CultureInfo.InvariantCulture, out var v) || v < 0)
            return null;
        return Math.Min(100, v);
    }

    [RelayCommand]
    private void AddSkillHitCapsule()
    {
        // Nova linha no golpe seguinte ao último (ou no mesmo, se ele ainda tem menos de 3 cápsulas).
        var last = SkillFormHitCapsules.LastOrDefault();
        var step = last == null ? 1 : last.Step;
        if (last != null && step > 0 && SkillFormHitCapsules.Count(c => c.Step == step) >= 3) step = Math.Min(8, step + 1);
        var row = new HitCapsuleRow { Step = step };
        SkillFormHitCapsules.Add(row);
        SelectedSkillHitCapsule = row;
    }

    [RelayCommand]
    private void RemoveSkillHitCapsule(HitCapsuleRow? row)
    {
        row ??= SelectedSkillHitCapsule;
        if (row != null) SkillFormHitCapsules.Remove(row);
    }

    /// <summary>
    /// hit_shapes_json → linhas. Lista de golpes ([[...],[...]]) = golpe 1, 2...; lista simples ou objeto = 0 (todos).
    /// </summary>
    private void LoadHitCapsules(string json)
    {
        SkillFormHitCapsules.Clear();
        if (string.IsNullOrWhiteSpace(json)) return;
        try
        {
            using var doc = JsonDocument.Parse(json);
            var root = doc.RootElement;
            if (root.ValueKind == JsonValueKind.Object)
            {
                AddCapsuleRow(root, 0);
                return;
            }
            if (root.ValueKind != JsonValueKind.Array) return;
            var nested = root.GetArrayLength() > 0 && root[0].ValueKind != JsonValueKind.Object;
            if (!nested)
            {
                foreach (var c in root.EnumerateArray()) AddCapsuleRow(c, 0);
                return;
            }
            var step = 0;
            foreach (var stepEl in root.EnumerateArray())
            {
                ++step;
                if (stepEl.ValueKind == JsonValueKind.Object) AddCapsuleRow(stepEl, step);
                else if (stepEl.ValueKind == JsonValueKind.Array)
                    foreach (var c in stepEl.EnumerateArray()) AddCapsuleRow(c, step);
            }
        }
        catch (JsonException)
        {
            StatusText = "hit_shapes_json inválido nesta skill: a grade de cápsulas ficou vazia.";
        }
    }

    private void AddCapsuleRow(JsonElement c, int step)
    {
        if (c.ValueKind != JsonValueKind.Object) return;
        static (double X, double Y) Pt(JsonElement e, string key)
        {
            if (!e.TryGetProperty(key, out var p) || p.ValueKind != JsonValueKind.Array || p.GetArrayLength() < 2) return (0, 0);
            return (p[0].TryGetDouble(out var x) ? x : 0, p[1].TryGetDouble(out var y) ? y : 0);
        }
        var a = Pt(c, "a");
        var b = Pt(c, "b");
        SkillFormHitCapsules.Add(new HitCapsuleRow
        {
            Step = step,
            StartForward = a.X, StartRight = a.Y, EndForward = b.X, EndRight = b.Y,
            Radius = c.TryGetProperty("r", out var r) && r.TryGetDouble(out var rv) ? rv : 60,
            HalfHeight = c.TryGetProperty("h", out var h) && h.TryGetDouble(out var hv) ? hv : 160
        });
    }

    /// <summary>
    /// Linhas → hit_shapes_json. Todas no golpe 0 = lista simples (vale para todos os golpes); senão uma lista por
    /// golpe (golpe sem linha = [], a zone usa a padrão). Limites iguais aos da zone. Vazio = "" (NULL no banco).
    /// </summary>
    private string BuildHitCapsulesJson()
    {
        if (SkillFormHitCapsules.Count == 0) return "";
        static object Capsule(HitCapsuleRow c) => new Dictionary<string, object>
        {
            ["a"] = new[] { Math.Round(Math.Clamp(c.StartForward, -1500, 1500)), Math.Round(Math.Clamp(c.StartRight, -1500, 1500)) },
            ["b"] = new[] { Math.Round(Math.Clamp(c.EndForward, -1500, 1500)), Math.Round(Math.Clamp(c.EndRight, -1500, 1500)) },
            ["r"] = Math.Round(Math.Clamp(c.Radius, 5, 600)),
            ["h"] = Math.Round(Math.Clamp(c.HalfHeight, 20, 1000))
        };
        if (SkillFormHitCapsules.All(c => c.Step <= 0))
            return JsonSerializer.Serialize(SkillFormHitCapsules.Take(3).Select(Capsule).ToList());
        var maxStep = Math.Min(8, SkillFormHitCapsules.Max(c => Math.Max(1, c.Step)));
        var steps = new List<List<object>>();
        for (var s = 1; s <= maxStep; ++s)
            steps.Add(SkillFormHitCapsules.Where(c => Math.Max(1, c.Step) == s).Take(3).Select(Capsule).ToList());
        return JsonSerializer.Serialize(steps);
    }

    private List<Dictionary<string, object?>> BuildRankScalingsPayload()
    {
        FlushSelectedRankEffects();
        var list = new List<Dictionary<string, object?>>();
        foreach (var rk in SkillRankScalings.Where(x => x.Rank >= 1))
        {
            rk.PushResistIntoExtraJson();
            list.Add(new Dictionary<string, object?>
            {
                ["rank"] = rk.Rank,
                ["power_coef_bonus"] = rk.PowerCoefBonus,
                ["resource_cost_bonus"] = rk.ResourceCostBonus,
                ["cooldown_reduction_ms"] = rk.CooldownReductionMs,
                ["duration_bonus_ms"] = rk.DurationBonusMs,
                ["extra_effects_json"] = string.IsNullOrWhiteSpace(rk.ExtraEffectsJson) ? "[]" : rk.ExtraEffectsJson
            });
        }
        return list;
    }

    [RelayCommand]
    private async Task PreviewSkillRanksAsync() => await RunSkillRankPreviewAsync(showErrors: true);

    /// <summary>
    /// R5: chama o PHP (mesma fórmula da zone) com o formulário atual e preenche a grade.
    /// Retorna os alertas de validação (lista vazia = ok; null = falha na chamada).
    /// </summary>
    private async Task<List<string>?> RunSkillRankPreviewAsync(bool showErrors)
    {
        var payload = new Dictionary<string, object?>
        {
            ["skill"] = new Dictionary<string, object?>
            {
                ["type_id"] = SkillFormTypeId,
                ["max_rank"] = SkillFormMaxRank,
                ["skill_cost"] = SkillFormCost,
                ["required_level"] = SkillFormRequiredLevel,
                ["rank_growth_percent"] = ParseRankGrowthPercent(),
                ["rank_cost_step"] = SkillFormRankCostStep,
                ["rank_level_step"] = SkillFormRankLevelStep,
                ["power_coef"] = SkillFormPowerCoef,
                ["resource_cost"] = SkillFormResourceCost,
                ["cooldown_ms"] = SkillFormCooldownMs,
                ["duration_ms"] = SkillFormDurationMs,
                ["effects_json"] = FlushSkillEffectsJson(),
                ["description"] = SkillFormDescription,
                ["tooltip_template"] = SkillFormTooltipTemplate
            },
            ["rank_scalings"] = BuildRankScalingsPayload()
        };
        var (ok, err, data) = await Php.PreviewSkillRanksAsync(payload);
        if (!ok || data == null)
        {
            if (showErrors) MessageBox.Show(err, "Erro na pré-visualização");
            StatusText = $"Pré-visualização falhou: {err}";
            return null;
        }

        SkillRankPreviews.Clear();
        var warnings = new List<string>();
        if (data.RootElement.TryGetProperty("ranks", out var ranks))
        {
            foreach (var r in ranks.EnumerateArray())
            {
                SkillRankPreviews.Add(new SkillRankPreviewRow
                {
                    Rank = TryGetIntProp(r, "rank"),
                    PointsCost = TryGetIntProp(r, "points_cost"),
                    TotalPoints = TryGetIntProp(r, "total_points"),
                    RequiredLevel = TryGetIntProp(r, "required_level"),
                    PowerCoef = TryGetIntProp(r, "power_coef"),
                    ResourceCost = TryGetIntProp(r, "resource_cost"),
                    CooldownMs = TryGetIntProp(r, "cooldown_ms"),
                    DurationMs = TryGetIntProp(r, "duration_ms"),
                    IsMilestone = TryGetBoolProp(r, "is_milestone"),
                    EffectsSummary = TryGetStringProp(r, "effects_summary")
                });
            }
        }
        if (data.RootElement.TryGetProperty("warnings", out var warr) && warr.ValueKind == JsonValueKind.Array)
        {
            foreach (var w in warr.EnumerateArray())
            {
                var s = w.GetString();
                if (!string.IsNullOrWhiteSpace(s)) warnings.Add(s);
            }
        }
        data.Dispose();
        SkillRankWarningsText = warnings.Count == 0
            ? "Sem alertas."
            : string.Join("\n", warnings.Select(w => "• " + w));
        return warnings;
    }

    [RelayCommand]
    private async Task SaveSkillAsync()
    {
        if (string.IsNullOrWhiteSpace(SkillFormKey) || string.IsNullOrWhiteSpace(SkillFormName))
        {
            MessageBox.Show("Informe skill_key e skill_name.", "Validação");
            return;
        }

        try
        {
            JsonDocument.Parse(string.IsNullOrWhiteSpace(SkillFormEffectsJson) ? "[]" : SkillFormEffectsJson);
        }
        catch (Exception ex)
        {
            MessageBox.Show($"effects_json inválido: {ex.Message}", "Validação");
            return;
        }

        // R5: valida com a mesma fórmula da zone antes de gravar; alerta não bloqueia, só confirma.
        var warnings = await RunSkillRankPreviewAsync(showErrors: false);
        if (warnings is { Count: > 0 })
        {
            var msg = "A validação encontrou alertas:\n\n" + string.Join("\n", warnings.Select(w => "• " + w))
                      + "\n\nSalvar mesmo assim?";
            if (MessageBox.Show(msg, "Validação da skill", MessageBoxButton.YesNo, MessageBoxImage.Warning)
                != MessageBoxResult.Yes)
            {
                StatusText = "Save cancelado: revise os alertas da pré-visualização.";
                return;
            }
        }

        var payload = new Dictionary<string, object?>
        {
            ["skill_key"] = SkillFormKey.Trim(),
            ["skill_name"] = SkillFormName.Trim(),
            ["class_id"] = SkillFormClassId,
            ["skill_order"] = SkillFormOrder,
            ["required_level"] = SkillFormRequiredLevel,
            ["skill_cost"] = SkillFormCost,
            ["max_rank"] = SkillFormMaxRank,
            ["rank_growth_percent"] = ParseRankGrowthPercent(),
            ["rank_cost_step"] = SkillFormRankCostStep < 0 ? 1 : SkillFormRankCostStep,
            ["rank_level_step"] = SkillFormRankLevelStep < 0 ? 4 : SkillFormRankLevelStep,
            ["prereq_skill_id"] = SkillFormPrereqSkillId > 0 ? SkillFormPrereqSkillId : null,
            ["prereq_rank"] = SkillFormPrereqRank <= 0 ? 1 : SkillFormPrereqRank,
            ["tree_row"] = ParseOptionalTreePos(SkillFormTreeRow),
            ["tree_column"] = ParseOptionalTreePos(SkillFormTreeColumn),
            ["type_id"] = SkillFormTypeId,
            ["target_id"] = SkillFormTargetId,
            ["element_id"] = SkillFormElementId,
            ["scaling_stat_id"] = SkillFormScalingStatId,
            ["damage_type"] = SkillFormDamageType is "MAGIC" or "TRUE" ? SkillFormDamageType : "PHYSICAL",
            ["str_scaling"] = SkillFormStrScaling,
            ["dex_scaling"] = SkillFormDexScaling,
            ["vit_scaling"] = SkillFormVitScaling,
            ["int_scaling"] = SkillFormIntScaling,
            ["lck_scaling"] = SkillFormLckScaling,
            ["power_coef"] = SkillFormPowerCoef,
            ["secondary_coef"] = SkillFormSecondaryCoef,
            ["resource_type"] = SkillFormResourceType,
            ["resource_cost"] = SkillFormResourceCost,
            ["resource_cost_percent"] = SkillFormResourceCostPercent,
            ["is_stackable"] = SkillFormIsStackable,
            ["max_stacks"] = SkillFormMaxStacks,
            ["is_interrupt"] = SkillFormIsInterrupt,
            ["can_move_while_casting"] = SkillFormCanMoveWhileCasting,
            ["include_caster"] = SkillFormIncludeCaster,
            ["threat_modifier"] = SkillFormThreatModifier,
            ["pvp_modifier"] = SkillFormPvpModifier,
            ["vfx_key"] = SkillFormVfxKey,
            ["sfx_key"] = SkillFormSfxKey,
            ["sfx_path"] = SkillFormSfxPath,
            ["tooltip_template"] = SkillFormTooltipTemplate,
            ["server_tags"] = SkillFormServerTags.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries),
            ["cooldown_ms"] = SkillFormCooldownMs,
            ["cast_time_ms"] = SkillFormCastTimeMs,
            ["duration_ms"] = SkillFormDurationMs,
            ["range_min"] = SkillFormRangeMin,
            ["range_max"] = SkillFormRangeMax,
            ["area_radius"] = SkillFormAreaRadius,
            ["aim_mode"] = Math.Clamp(SkillFormAimMode, 0, 9),
            ["shape_length"] = Math.Max(0, SkillFormShapeLength),
            ["shape_width"] = Math.Max(0, SkillFormShapeWidth),
            ["shape_angle_deg"] = Math.Clamp(SkillFormShapeAngleDeg, 0, 360),
            ["travel_speed"] = Math.Max(0, SkillFormTravelSpeed),
            ["aim_flags"] = SkillFormProjectilePierce ? 1 : 0,
            ["projectile_vfx_path"] = SkillFormProjectileVfxPath.Trim(),
            ["impact_shake"] = ParseOptionalNumber(SkillFormImpactShake, 5),
            ["hit_stop_ms"] = ParseOptionalNumber(SkillFormHitStopMs, 200) is { } stop ? (int)Math.Round(stop) : null,
            ["hit_window_ms"] = Math.Clamp(SkillFormHitWindowMs, 0, 3000),
            ["link_ms"] = ParseOptionalNumber(SkillFormLinkMs, 5000) is { } link && link > 0 ? (int)Math.Round(link) : null,
            ["cancel_ms"] = ParseOptionalNumber(SkillFormCancelMs, 5000) is { } cancel && cancel > 0 ? (int)Math.Round(cancel) : null,
            ["super_armor"] = SkillFormSuperArmor ? 1 : 0,
            ["poise_damage"] = Math.Clamp(SkillFormPoiseDamage, 0, 10000),
            ["frontal_guard_ms"] = Math.Clamp(SkillFormFrontalGuardMs, 0, 30000),
            ["max_targets"] = Math.Clamp(SkillFormMaxTargets, 0, 50),
            ["frontal_guard_pct"] = Math.Clamp(SkillFormFrontalGuardPct, 0, 100),
            ["iframe_start_ms"] = Math.Clamp(SkillFormIframeStartMs, 0, 10000),
            ["iframe_end_ms"] = Math.Clamp(SkillFormIframeEndMs, 0, 10000),
            ["charge_max_ms"] = Math.Clamp(SkillFormChargeMaxMs, 0, 5000),
            ["charge_damage_pct"] = Math.Clamp(SkillFormChargeDamagePct <= 0 ? 250 : SkillFormChargeDamagePct, 100, 1000),
            ["charge_poise_pct"] = Math.Clamp(SkillFormChargePoisePct <= 0 ? 300 : SkillFormChargePoisePct, 100, 1000),
            ["charge_stamina_per_sec"] = Math.Clamp(SkillFormChargeStaminaPerSec, 0, 1000),
            ["charge_move_speed_pct"] = Math.Clamp(SkillFormChargeMoveSpeedPct, 0, 100),
            ["charge_super_armor_pct"] = Math.Clamp(SkillFormChargeSuperArmorPct, 0, 101),
            ["channel_ms"] = SkillFormChannelMs <= 0 ? 0 : Math.Clamp(SkillFormChannelMs, 300, 10000),
            ["channel_tick_ms"] = SkillFormChannelTickMs <= 0 ? 0 : Math.Clamp(SkillFormChannelTickMs, 100, 2000),
            ["channel_turn_dps"] = SkillFormChannelTurnDps <= 0 ? 0 : Math.Clamp(SkillFormChannelTurnDps, 30, 1440),
            ["channel_move_pct"] = SkillFormChannelMovePct <= 0 ? 0 : Math.Clamp(SkillFormChannelMovePct, 5, 100),
            ["combo_hit_ms"] = SkillFormComboHitMs.Trim(),
            ["leap_takeoff_ms"] = ParseOptionalNumber(SkillFormLeapTakeoffMs, 5000) is { } takeoff && takeoff > 0 ? (int)Math.Round(takeoff) : null,
            ["hit_shapes_json"] = BuildHitCapsulesJson(),
            ["can_crit"] = SkillFormCanCrit,
            ["ignores_defense"] = SkillFormIgnoresDefense,
            ["requires_target"] = SkillFormRequiresTarget,
            ["is_enabled"] = SkillFormIsEnabled,
            ["icon_path"] = SkillFormIconPath,
            ["vfx_path"] = SkillFormVfxPath,
            ["hit_vfx_path"] = SkillFormHitVfxPath,
            ["buff_vfx_path"] = SkillFormBuffVfxPath,
            ["description"] = SkillFormDescription,
            ["effects_json"] = FlushSkillEffectsJson()
        };

        bool ok;
        string err;
        var skillId = EditingSkillId;
        if (EditingSkillId > 0)
        {
            payload["skill_id"] = EditingSkillId;
            (ok, err, _) = await Php.UpdateSkillAsync(payload);
            if (!ok) { MessageBox.Show(err, "Erro ao salvar skill"); return; }
            Audit.Log(AppConfig.Instance.AdminUsername, "update_skill", $"{EditingSkillId}:{SkillFormKey}");
        }
        else
        {
            JsonDocument? created;
            (ok, err, created) = await Php.CreateSkillAsync(payload);
            if (!ok) { MessageBox.Show(err, "Erro ao criar skill"); return; }
            if (created != null && created.RootElement.TryGetProperty("skill_id", out var sid))
                skillId = sid.GetInt32();
            created?.Dispose();
            Audit.Log(AppConfig.Instance.AdminUsername, "create_skill", SkillFormKey);
            EditingSkillId = skillId;
        }

        if (skillId > 0)
        {
            foreach (var rk in SkillRankScalings.Where(x => x.Rank >= 1))
            {
                if (ReferenceEquals(rk, SelectedSkillRank))
                    FlushSelectedRankEffects();
                rk.PushResistIntoExtraJson();
                var (rok, rerr, _) = await Php.UpsertSkillRankScalingAsync(new Dictionary<string, object?>
                {
                    ["skill_id"] = skillId,
                    ["rank"] = rk.Rank,
                    ["power_coef_bonus"] = rk.PowerCoefBonus,
                    ["resource_cost_bonus"] = rk.ResourceCostBonus,
                    ["cooldown_reduction_ms"] = rk.CooldownReductionMs,
                    ["duration_bonus_ms"] = rk.DurationBonusMs,
                    ["extra_effects_json"] = string.IsNullOrWhiteSpace(rk.ExtraEffectsJson) ? "[]" : rk.ExtraEffectsJson
                });
                if (!rok)
                {
                    MessageBox.Show($"Skill salva, mas rank {rk.Rank} falhou: {rerr}", "Aviso");
                    break;
                }
            }
        }

        MarkEditorClean("skill");
        var reloadNote = await ReloadSkillsAfterEditAsync();
        StatusText = $"Skill '{SkillFormName}' salva. {reloadNote}";
        await RefreshSkillsAsync();
        if (skillId > 0)
            await EditSkillAsync(new SkillRow { SkillId = skillId });
    }

    [RelayCommand]
    private async Task DeleteSkillAsync(SkillRow? row)
    {
        if (row == null) return;
        if (MessageBox.Show($"Excluir skill {row.SkillName} (ID {row.SkillId})?", "Confirmar",
                MessageBoxButton.YesNo) != MessageBoxResult.Yes) return;
        var (ok, err, _) = await Php.DeleteSkillAsync(row.SkillId);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "delete_skill", row.SkillId.ToString());
        if (EditingSkillId == row.SkillId)
        {
            MarkEditorClean("skill"); // excluída: não há o que salvar
            await NewSkillAsync();
        }
        var reloadNote = await ReloadSkillsAfterEditAsync();
        await RefreshSkillsAsync();
        StatusText = $"Skill {row.SkillName} excluída. {reloadNote}";
    }

    [RelayCommand]
    private async Task SaveSkillRankRowAsync(SkillRankScalingRow? row)
    {
        if (row == null || EditingSkillId <= 0)
        {
            MessageBox.Show("Salve/edite uma skill antes de gravar ranks.", "Validação");
            return;
        }
        row.SkillId = EditingSkillId;
        if (ReferenceEquals(row, SelectedSkillRank))
            FlushSelectedRankEffects();
        row.PushResistIntoExtraJson();
        var (ok, err, _) = await Php.UpsertSkillRankScalingAsync(new Dictionary<string, object?>
        {
            ["skill_id"] = row.SkillId,
            ["rank"] = row.Rank,
            ["power_coef_bonus"] = row.PowerCoefBonus,
            ["resource_cost_bonus"] = row.ResourceCostBonus,
            ["cooldown_reduction_ms"] = row.CooldownReductionMs,
            ["duration_bonus_ms"] = row.DurationBonusMs,
            ["extra_effects_json"] = string.IsNullOrWhiteSpace(row.ExtraEffectsJson) ? "[]" : row.ExtraEffectsJson
        });
        if (!ok) { MessageBox.Show(err, "Erro rank scaling"); return; }
        Audit.Log(AppConfig.Instance.AdminUsername, "upsert_skill_rank_scaling", $"{row.SkillId}:{row.Rank}");
        StatusText = $"Rank {row.Rank} salvo. {await ReloadSkillsAfterEditAsync()}";
    }

    [RelayCommand]
    private async Task DeleteSkillRankRowAsync(SkillRankScalingRow? row)
    {
        if (row == null || EditingSkillId <= 0) return;
        if (MessageBox.Show($"Remover scaling do rank {row.Rank}?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;
        var (ok, err, _) = await Php.DeleteSkillRankScalingAsync(EditingSkillId, row.Rank, row.ScalingId);
        if (!ok) { MessageBox.Show(err, "Erro"); return; }
        SkillRankScalings.Remove(row);
        Audit.Log(AppConfig.Instance.AdminUsername, "delete_skill_rank_scaling", $"{EditingSkillId}:{row.Rank}");
        StatusText = $"Rank {row.Rank} removido. {await ReloadSkillsAfterEditAsync()}";
    }

    /// <summary>
    /// SkillService guarda skills, ranks e skills de mob em memória: sem reload_skills a edição só valia
    /// após o botão manual ou restart. O reload_skills.php limpa o cache do lado PHP.
    /// </summary>
    private async Task<string> ReloadSkillsAfterEditAsync()
    {
        await Php.ReloadSkillsPhpAsync();
        return await ReloadZonesAfterEditAsync("reload_skills");
    }

    [RelayCommand]
    private async Task ReloadSkillsOnZonesAsync()
    {
        await Php.ReloadSkillsPhpAsync();
        await ReloadOnZonesManualAsync("Reload skills", "PHP sozinho não recarrega o C++.", "reload_skills");
    }

    [RelayCommand]
    private async Task ReloadLootOnZonesAsync()
    {
        await ReloadOnZonesManualAsync("Reload loot", "", "reload_loot");
    }

    private async Task EnsureSkillLookupsAsync(bool force = false)
    {
        if (SkillClassOptions.Count > 0 && force != true) return;
        var (ok, _, data) = await Php.ListSkillLookupsAsync();
        if (!ok || data == null) return;
        if (!data.RootElement.TryGetProperty("lookups", out var lookups))
        {
            data.Dispose();
            return;
        }

        void Fill(string prop, ObservableCollection<SkillLookupOption> target, string idKey, string keyKey, string nameKey)
        {
            target.Clear();
            if (!lookups.TryGetProperty(prop, out var arr)) return;
            foreach (var it in arr.EnumerateArray())
            {
                target.Add(new SkillLookupOption
                {
                    Id = TryGetIntProp(it, idKey),
                    Key = TryGetStringProp(it, keyKey),
                    Name = TryGetStringProp(it, nameKey)
                });
            }
        }

        Fill("classes", SkillClassOptions, "class_id", "class_name", "class_name");
        Fill("types", SkillTypeOptions, "type_id", "type_key", "type_name");
        Fill("targets", SkillTargetOptions, "target_id", "target_key", "target_name");
        Fill("elements", SkillElementOptions, "element_id", "element_key", "element_name");
        Fill("scaling_stats", SkillScalingOptions, "scaling_id", "scaling_key", "scaling_name");
        data.Dispose();
    }

    private static SkillRow ParseSkillListRow(JsonElement s) => new()
    {
        SkillId = TryGetIntProp(s, "skill_id"),
        SkillKey = TryGetStringProp(s, "skill_key"),
        SkillName = TryGetStringProp(s, "skill_name"),
        ClassId = TryGetIntProp(s, "class_id"),
        ClassName = TryGetStringProp(s, "class_name"),
        SkillOrder = TryGetIntProp(s, "skill_order"),
        RequiredLevel = TryGetIntProp(s, "required_level"),
        SkillCost = TryGetIntProp(s, "skill_cost"),
        MaxRank = TryGetIntProp(s, "max_rank"),
        TypeId = TryGetIntProp(s, "type_id"),
        TypeKey = TryGetStringProp(s, "type_key"),
        TypeName = TryGetStringProp(s, "type_name"),
        PowerCoef = TryGetIntProp(s, "power_coef"),
        ResourceType = TryGetStringProp(s, "resource_type"),
        ResourceCost = TryGetIntProp(s, "resource_cost"),
        CooldownMs = TryGetIntProp(s, "cooldown_ms"),
        CastTimeMs = TryGetIntProp(s, "cast_time_ms"),
        DurationMs = TryGetIntProp(s, "duration_ms"),
        RangeMax = TryGetIntProp(s, "range_max"),
        IsEnabled = TryGetBoolProp(s, "is_enabled"),
        IncludeCaster = TryGetBoolProp(s, "include_caster"),
        IconPath = TryGetStringProp(s, "icon_path"),
        VfxPath = TryGetStringProp(s, "vfx_path"),
        HitVfxPath = TryGetStringProp(s, "hit_vfx_path"),
        BuffVfxPath = TryGetStringProp(s, "buff_vfx_path"),
    };
}
