using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;

namespace UmbraManager.ViewModels;

public partial class MainViewModel
{
    public ObservableCollection<ClassRow> GameClasses { get; } = new();
    public ObservableCollection<ClassSkillAnimRow> ClassSkillAnims { get; } = new();

    [ObservableProperty] private ClassRow? _selectedGameClass;
    [ObservableProperty] private int _editingClassId;
    [ObservableProperty] private string _classFormName = "";
    [ObservableProperty] private string _classFormDescription = "";
    [ObservableProperty] private int _classFormStrength = 10;
    [ObservableProperty] private int _classFormDexterity = 10;
    [ObservableProperty] private int _classFormIntelligence = 10;
    [ObservableProperty] private int _classFormVitality = 10;
    [ObservableProperty] private int _classFormLuck = 10;
    [ObservableProperty] private int _classFormHealth = 100;
    [ObservableProperty] private int _classFormMana = 50;
    [ObservableProperty] private int _classFormStamina = 100;
    [ObservableProperty] private int _classFormPhysicalAttack;
    [ObservableProperty] private int _classFormMagicAttack;
    [ObservableProperty] private string _classFormDamageType = "PHYSICAL";
    [ObservableProperty] private int _classFormPhysicalDefense;

    public string[] ClassDamageTypeOptions { get; } = ["PHYSICAL", "MAGIC", "TRUE"];
    [ObservableProperty] private int _classFormMagicDefense;
    [ObservableProperty] private int _classFormAccuracy;
    [ObservableProperty] private int _classFormDodge;
    [ObservableProperty] private int _classFormCritical;
    [ObservableProperty] private int _classFormMovement;
    [ObservableProperty] private int _classFormCriticalResistance;
    [ObservableProperty] private int _classFormDoubleAttackResistance;
    [ObservableProperty] private int _classFormDoubleAttackRate;
    // A6 (costas e flancos): bônus por classe; a zone limita dano a 50–300% e crítico a 0–100.
    [ObservableProperty] private int _classFormBackDamagePct = 110;
    [ObservableProperty] private int _classFormBackCritPct;
    [ObservableProperty] private int _classFormFlankDamagePct = 100;
    [ObservableProperty] private int _classFormFlankCritPct;
    [ObservableProperty] private int _classFormPoiseMax = 100;
    [ObservableProperty] private int _classFormBasicPoiseDamage = 10;
    // A10 (fúria): a zone limita como o PHP (class_fury_ranges).
    [ObservableProperty] private bool _classFormFuryEnabled;
    [ObservableProperty] private int _classFormFuryMax = 100;
    [ObservableProperty] private double _classFormFuryPerBlock = 4;
    [ObservableProperty] private double _classFormFuryPerParry = 20;
    [ObservableProperty] private double _classFormFuryPerHitTaken = 2;
    [ObservableProperty] private double _classFormFuryDecayPerSec = 8;
    [ObservableProperty] private int _classFormFuryDecayDelayMs = 4000;
    [ObservableProperty] private int _classFormFuryDamagePct = 15;
    [ObservableProperty] private int _classFormFuryChargeBonusPct = 50;
    // A10 (Templar/Martial): guarda e parry da classe (add_action_class_guard.sql).
    [ObservableProperty] private int _classFormGuardMoveSpeedPct;
    [ObservableProperty] private int _classFormBlockReductionBonusPct;
    [ObservableProperty] private int _classFormParryWindowBonusMs;
    [ObservableProperty] private int _classFormParryCounterMs;
    [ObservableProperty] private int _classFormParryCounterCritPct;
    [ObservableProperty] private bool _classFormParryComboSkip;
    // A10 (Assassin): esquiva perfeita e emboscada (add_action_class_ambush.sql).
    [ObservableProperty] private int _classFormPerfectDodgeBonusMs;
    [ObservableProperty] private int _classFormAmbushMs;
    [ObservableProperty] private int _classFormAmbushCritPct;
    [ObservableProperty] private int _classFormAmbushBackDamagePct;

    [ObservableProperty] private string _classAnimIdlePath = "";
    [ObservableProperty] private string _classAnimWalkPath = "";
    [ObservableProperty] private string _classAnimWalkFwdPath = "";
    [ObservableProperty] private string _classAnimWalkBwdPath = "";
    [ObservableProperty] private string _classAnimWalkLeftPath = "";
    [ObservableProperty] private string _classAnimWalkRightPath = "";
    [ObservableProperty] private string _classAnimRunFwdPath = "";
    [ObservableProperty] private string _classAnimRunBwdPath = "";
    [ObservableProperty] private string _classAnimRunLeftPath = "";
    [ObservableProperty] private string _classAnimRunRightPath = "";
    [ObservableProperty] private string _classAnimHitsCsv = "";
    [ObservableProperty] private string _classAnimBuffsCsv = "";
    [ObservableProperty] private string _classAnimDeathPath = "";
    [ObservableProperty] private int _classAnimDeathMs = 1500;

    // Pulo (ABP_PlayerHumanoid): jump_start / fall_loop / land. Vazio = MM_Jump / MM_Fall_Loop / MM_Land.
    [ObservableProperty] private string _classAnimJumpStartPath = "";
    [ObservableProperty] private string _classAnimFallLoopPath = "";
    [ObservableProperty] private string _classAnimLandPath = "";
    // Atordoado em loop (opcode 118): stun. Vazio = fica no idle.
    [ObservableProperty] private string _classAnimStunPath = "";
    // CC/status (ABP_PlayerHumanoid): vazio = padrao do Manequim (HitReact / idle).
    [ObservableProperty] private string _classAnimRootedPath = "";
    [ObservableProperty] private string _classAnimKnockbackPath = "";
    [ObservableProperty] private string _classAnimPulledPath = "";
    [ObservableProperty] private string _classAnimInterruptedPath = "";
    [ObservableProperty] private string _classAnimHitHeavyPath = "";
    // Dash universal (opcode 149 / 147 kind 4): esquiva por direção; vazio = dodge_fwd, sem nenhum = MM_Dash.
    [ObservableProperty] private string _classAnimDodgeFwdPath = "";
    [ObservableProperty] private string _classAnimDodgeBwdPath = "";
    [ObservableProperty] private string _classAnimDodgeLeftPath = "";
    [ObservableProperty] private string _classAnimDodgeRightPath = "";

    // Modo combate (opcode 119): conjunto de combate + sacar/guardar. Vazio = usa o conjunto normal / sem anim.
    [ObservableProperty] private string _classAnimCombatIdlePath = "";
    [ObservableProperty] private string _classAnimCombatWalkFwdPath = "";
    [ObservableProperty] private string _classAnimCombatWalkBwdPath = "";
    [ObservableProperty] private string _classAnimCombatWalkLeftPath = "";
    [ObservableProperty] private string _classAnimCombatWalkRightPath = "";
    [ObservableProperty] private string _classAnimCombatRunFwdPath = "";
    [ObservableProperty] private string _classAnimCombatRunBwdPath = "";
    [ObservableProperty] private string _classAnimCombatRunLeftPath = "";
    [ObservableProperty] private string _classAnimCombatRunRightPath = "";
    /** Anim de sacar a arma (costas -> mãos). */
    [ObservableProperty] private string _classAnimDrawPath = "";
    /** Anim de guardar a arma (mãos -> costas). */
    [ObservableProperty] private string _classAnimSheathePath = "";
    /** Ms da anim de sacar em que a arma passa para a mão (0 = no início). */
    [ObservableProperty] private int _classAnimDrawSwapMs;
    /** Ms da anim de guardar em que a arma passa para as costas (0 = no início). */
    [ObservableProperty] private int _classAnimSheatheSwapMs;
    // Sockets de arma da classe (anim_set_json.sockets). Vazio = padrão (HandGrip_R, WeaponBack, HandGrip_L).
    [ObservableProperty] private string _classSocketMainHand = "";
    [ObservableProperty] private string _classSocketMainSheath = "";
    /** Arma principal não é guardada (fica na mão também no relaxado, ex.: cestus). */
    [ObservableProperty]
    [NotifyPropertyChangedFor(nameof(ClassSocketMainSheathEnabled))]
    private bool _classSocketMainStaysInHand;
    [ObservableProperty] private string _classSocketOffHand = "";
    [ObservableProperty] private string _classSocketOffSheath = "";
    /** Arma secundária não é guardada (padrão: sem socket de guardar, fica na mão). */
    [ObservableProperty]
    [NotifyPropertyChangedFor(nameof(ClassSocketOffSheathEnabled))]
    private bool _classSocketOffStaysInHand;
    public bool ClassSocketMainSheathEnabled => !ClassSocketMainStaysInHand;
    public bool ClassSocketOffSheathEnabled => !ClassSocketOffStaysInHand;
    [ObservableProperty] private string _classFormSkeletalMeshPath = "";
    [ObservableProperty] private string _classFormAnimBlueprintPath = "";
    // F5: palco de seleção/criação (animação + falas).
    [ObservableProperty] private string _classFormShowcaseAnimPath = "";
    [ObservableProperty] private string _classFormSelectionVoicePath = "";
    [ObservableProperty] private string _classFormCreationVoicePath = "";
    /// <summary>Conjunto que a classe veste na fila da criação (classes.showcase_set; vazio = sem armadura).</summary>
    [ObservableProperty] private string _classFormShowcaseSet = "";
    /// <summary>Opções do combo "Conjunto na vitrine" (chaves da marca [conjunto:...] dos itens).</summary>
    public string[] ShowcaseSetOptions { get; } = ["", "offense", "defense", "pvp", "pve"];
    /// <summary>Body da classe (gravado em torso_mesh_path); equipamentos vêm por cima dele.</summary>
    [ObservableProperty] private string _classFormBodyMeshPath = "";
    [ObservableProperty] private string _classFormMainHandMeshPath = "";
    [ObservableProperty] private string _classFormOffHandMeshPath = "";

    public string ClassFormTitle => EditingClassId > 0 ? $"Editar classe #{EditingClassId}" : "Nova classe";
    public string ClassSaveButtonText => EditingClassId > 0 ? "Salvar classe" : "Criar classe";

    partial void OnEditingClassIdChanged(int value)
    {
        OnPropertyChanged(nameof(ClassFormTitle));
        OnPropertyChanged(nameof(ClassSaveButtonText));
    }

    partial void OnSelectedGameClassChanged(ClassRow? oldValue, ClassRow? newValue)
    {
        if (newValue == null || _revertingSelection) return;
        if (!ConfirmDiscardChanges("class"))
        {
            RevertSelection(() => SelectedGameClass = oldValue);
            return;
        }
        LoadClassFormFromRow(newValue);
        MarkEditorClean("class");
        _ = RefreshClassSkillAnimsAsync();
    }

    [RelayCommand]
    private async Task RefreshGameClassesAsync()
    {
        var (ok, err, data) = await Php.ListClassesAsync();
        if (!ok || data == null)
        {
            MessageBox.Show(err, "Erro ao listar classes");
            return;
        }
        var previousId = EditingClassId;
        GameClasses.Clear();
        if (data.RootElement.TryGetProperty("classes", out var arr))
        {
            foreach (var el in arr.EnumerateArray())
            {
                GameClasses.Add(ParseClassRow(el));
            }
        }
        data.Dispose();
        StatusText = $"{GameClasses.Count} classe(s).";
        if (previousId > 0)
        {
            SelectedGameClass = GameClasses.FirstOrDefault(c => c.ClassId == previousId);
        }
    }

    [RelayCommand]
    private void NewGameClass()
    {
        if (!ConfirmDiscardChanges("class")) return;
        using var editorScope = EditorLoadScope("class");
        EditingClassId = 0;
        SelectedGameClass = null;
        ClassFormName = "";
        ClassFormDescription = "";
        ClassFormStrength = 10;
        ClassFormDexterity = 10;
        ClassFormIntelligence = 10;
        ClassFormVitality = 10;
        ClassFormLuck = 10;
        ClassFormHealth = 100;
        ClassFormMana = 50;
        ClassFormStamina = 100;
        ClassFormPhysicalAttack = 0;
        ClassFormMagicAttack = 0;
        ClassFormDamageType = "PHYSICAL";
        ClassFormPhysicalDefense = 0;
        ClassFormMagicDefense = 0;
        ClassFormAccuracy = 0;
        ClassFormDodge = 0;
        ClassFormCritical = 0;
        ClassFormMovement = 0;
        ClassFormCriticalResistance = 0;
        ClassFormDoubleAttackResistance = 0;
        ClassFormDoubleAttackRate = 0;
        ClassFormBackDamagePct = 110;
        ClassFormBackCritPct = 0;
        ClassFormFlankDamagePct = 100;
        ClassFormFlankCritPct = 0;
        ClassFormPoiseMax = 100;
        ClassFormBasicPoiseDamage = 10;
        ClassFormFuryEnabled = false;
        ClassFormFuryMax = 100;
        ClassFormFuryPerBlock = 4;
        ClassFormFuryPerParry = 20;
        ClassFormFuryPerHitTaken = 2;
        ClassFormFuryDecayPerSec = 8;
        ClassFormFuryDecayDelayMs = 4000;
        ClassFormFuryDamagePct = 15;
        ClassFormFuryChargeBonusPct = 50;
        ClassFormGuardMoveSpeedPct = 0;
        ClassFormBlockReductionBonusPct = 0;
        ClassFormParryWindowBonusMs = 0;
        ClassFormParryCounterMs = 0;
        ClassFormParryCounterCritPct = 0;
        ClassFormParryComboSkip = false;
        ClassFormPerfectDodgeBonusMs = 0;
        ClassFormAmbushMs = 0;
        ClassFormAmbushCritPct = 0;
        ClassFormAmbushBackDamagePct = 0;
        ClassFormSkeletalMeshPath = "";
        ClassFormAnimBlueprintPath = "";
        ClassFormShowcaseAnimPath = "";
        ClassFormSelectionVoicePath = "";
        ClassFormCreationVoicePath = "";
        ClassFormShowcaseSet = "";
        ClassFormBodyMeshPath = "";
        ClassFormMainHandMeshPath = "";
        ClassFormOffHandMeshPath = "";
        ClearClassAnimForm();
        ClassSkillAnims.Clear();
    }

    [RelayCommand]
    private async Task SaveGameClassAsync()
    {
        if (string.IsNullOrWhiteSpace(ClassFormName))
        {
            MessageBox.Show("Informe o nome da classe.", "Validação");
            return;
        }
        var payload = BuildClassPayload();
        bool ok;
        string err;
        if (EditingClassId > 0)
        {
            payload["class_id"] = EditingClassId;
            (ok, err, _) = await Php.UpdateClassAsync(payload);
        }
        else
        {
            JsonDocument? created;
            (ok, err, created) = await Php.CreateClassAsync(payload);
            if (ok && created != null)
            {
                EditingClassId = TryGetIntProp(created.RootElement, "class_id");
                created.Dispose();
            }
        }
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar classe");
            return;
        }
        // A zone lê os atributos ao carregar o personagem (próximo login). O posicionamento (A6)
        // recarrega na hora pelo reload_combat_formulas.
        MarkEditorClean("class");
        var reloadNote = await ReloadZonesAfterEditAsync("reload_combat_formulas");
        StatusText = $"Classe '{ClassFormName}' salva. Atributos valem no próximo login. {reloadNote}";
        await RefreshGameClassesAsync();
    }

    [RelayCommand]
    private async Task DeleteGameClassAsync()
    {
        if (EditingClassId <= 0)
        {
            MessageBox.Show("Selecione uma classe.", "Excluir");
            return;
        }
        if (MessageBox.Show($"Excluir classe #{EditingClassId} ({ClassFormName})?", "Confirmar",
                MessageBoxButton.YesNo) != MessageBoxResult.Yes)
        {
            return;
        }
        var (ok, err, _) = await Php.DeleteClassAsync(EditingClassId);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao excluir");
            return;
        }
        MarkEditorClean("class");
        NewGameClass();
        await RefreshGameClassesAsync();
    }

    [RelayCommand]
    private async Task RefreshClassSkillAnimsAsync()
    {
        ClassSkillAnims.Clear();
        if (EditingClassId <= 0) return;
        var (ok, err, data) = await Php.ListClassSkillsAsync(EditingClassId);
        if (!ok || data == null)
        {
            MessageBox.Show(err, "Erro ao listar skills da classe");
            return;
        }
        if (data.RootElement.TryGetProperty("skills", out var arr))
        {
            foreach (var el in arr.EnumerateArray())
            {
                ClassSkillAnims.Add(new ClassSkillAnimRow
                {
                    SkillId = TryGetIntProp(el, "skill_id"),
                    SkillKey = TryGetStringProp(el, "skill_key"),
                    SkillName = TryGetStringProp(el, "skill_name"),
                    SkillOrder = TryGetIntProp(el, "skill_order"),
                    IsBasicAttack = TryGetIntProp(el, "is_basic_attack") != 0,
                    CastAnimPath = TryGetStringProp(el, "cast_anim_path"),
                });
            }
        }
        data.Dispose();
    }

    [RelayCommand]
    private async Task SaveClassSkillAnimsAsync()
    {
        if (EditingClassId <= 0)
        {
            MessageBox.Show("Salve a classe antes de gravar animações das skills.", "Validação");
            return;
        }
        var payload = new Dictionary<string, object?>
        {
            ["class_id"] = EditingClassId,
            ["skills"] = ClassSkillAnims.Select(s => new
            {
                skill_id = s.SkillId,
                cast_anim_path = s.CastAnimPath ?? "",
            }).ToList(),
        };
        var (ok, err, _) = await Php.UpsertClassSkillAnimsAsync(payload);
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar anims");
            return;
        }
        StatusText = $"Anims de {ClassSkillAnims.Count} skill(s) salvas.";
    }

    private void LoadClassFormFromRow(ClassRow row)
    {
        EditingClassId = row.ClassId;
        ClassFormName = row.ClassName;
        ClassFormDescription = row.ClassDescription;
        ClassFormStrength = row.BaseStrength;
        ClassFormDexterity = row.BaseDexterity;
        ClassFormIntelligence = row.BaseIntelligence;
        ClassFormVitality = row.BaseVitality;
        ClassFormLuck = row.BaseLuck;
        ClassFormHealth = row.BaseHealth;
        ClassFormMana = row.BaseMana;
        ClassFormStamina = row.BaseStamina;
        ClassFormPhysicalAttack = row.BasePhysicalAttack;
        ClassFormMagicAttack = row.BaseMagicAttack;
        ClassFormDamageType = string.IsNullOrWhiteSpace(row.DamageType) ? "PHYSICAL" : row.DamageType;
        ClassFormPhysicalDefense = row.BasePhysicalDefense;
        ClassFormMagicDefense = row.BaseMagicDefense;
        ClassFormAccuracy = row.BaseAccuracy;
        ClassFormDodge = row.BaseDodge;
        ClassFormCritical = row.BaseCritical;
        ClassFormMovement = row.BaseMovement;
        ClassFormCriticalResistance = row.BaseCriticalResistance;
        ClassFormDoubleAttackResistance = row.BaseDoubleAttackResistance;
        ClassFormDoubleAttackRate = row.BaseDoubleAttackRate;
        ClassFormBackDamagePct = row.BackDamagePct;
        ClassFormBackCritPct = row.BackCritPct;
        ClassFormFlankDamagePct = row.FlankDamagePct;
        ClassFormFlankCritPct = row.FlankCritPct;
        ClassFormPoiseMax = row.PoiseMax;
        ClassFormBasicPoiseDamage = row.BasicPoiseDamage;
        ClassFormFuryEnabled = row.FuryEnabled;
        ClassFormFuryMax = row.FuryMax;
        ClassFormFuryPerBlock = row.FuryPerBlock;
        ClassFormFuryPerParry = row.FuryPerParry;
        ClassFormFuryPerHitTaken = row.FuryPerHitTaken;
        ClassFormFuryDecayPerSec = row.FuryDecayPerSec;
        ClassFormFuryDecayDelayMs = row.FuryDecayDelayMs;
        ClassFormFuryDamagePct = row.FuryDamagePct;
        ClassFormFuryChargeBonusPct = row.FuryChargeBonusPct;
        ClassFormGuardMoveSpeedPct = row.GuardMoveSpeedPct;
        ClassFormBlockReductionBonusPct = row.BlockReductionBonusPct;
        ClassFormParryWindowBonusMs = row.ParryWindowBonusMs;
        ClassFormParryCounterMs = row.ParryCounterMs;
        ClassFormParryCounterCritPct = row.ParryCounterCritPct;
        ClassFormParryComboSkip = row.ParryComboSkip;
        ClassFormPerfectDodgeBonusMs = row.PerfectDodgeBonusMs;
        ClassFormAmbushMs = row.AmbushMs;
        ClassFormAmbushCritPct = row.AmbushCritPct;
        ClassFormAmbushBackDamagePct = row.AmbushBackDamagePct;
        ClassFormSkeletalMeshPath = row.SkeletalMeshPath;
        ClassFormAnimBlueprintPath = row.AnimBlueprintPath;
        ClassFormShowcaseAnimPath = row.ShowcaseAnimPath;
        ClassFormSelectionVoicePath = row.SelectionVoicePath;
        ClassFormCreationVoicePath = row.CreationVoicePath;
        ClassFormShowcaseSet = row.ShowcaseSet;
        ClassFormBodyMeshPath = row.BodyMeshPath;
        ClassFormMainHandMeshPath = row.MainHandMeshPath;
        ClassFormOffHandMeshPath = row.OffHandMeshPath;
        ApplyClassAnimJsonToForm(row.AnimSetJsonRaw);
    }

    private Dictionary<string, object?> BuildClassPayload()
    {
        return new Dictionary<string, object?>
        {
            ["class_name"] = ClassFormName.Trim(),
            ["class_description"] = ClassFormDescription,
            ["base_strength"] = ClassFormStrength,
            ["base_dexterity"] = ClassFormDexterity,
            ["base_intelligence"] = ClassFormIntelligence,
            ["base_vitality"] = ClassFormVitality,
            ["base_luck"] = ClassFormLuck,
            ["base_health"] = ClassFormHealth,
            ["base_mana"] = ClassFormMana,
            ["base_stamina"] = ClassFormStamina,
            ["base_physical_attack"] = ClassFormPhysicalAttack,
            ["base_magic_attack"] = ClassFormMagicAttack,
            ["damage_type"] = ClassFormDamageType is "MAGIC" or "TRUE" ? ClassFormDamageType : "PHYSICAL",
            ["base_physical_defense"] = ClassFormPhysicalDefense,
            ["base_magic_defense"] = ClassFormMagicDefense,
            ["base_accuracy"] = ClassFormAccuracy,
            ["base_dodge"] = ClassFormDodge,
            ["base_critical"] = ClassFormCritical,
            ["base_movement"] = ClassFormMovement,
            ["base_critical_resistance"] = ClassFormCriticalResistance,
            ["base_double_attack_resistance"] = ClassFormDoubleAttackResistance,
            ["base_double_attack_rate"] = ClassFormDoubleAttackRate,
            ["back_damage_pct"] = Math.Clamp(ClassFormBackDamagePct <= 0 ? 110 : ClassFormBackDamagePct, 50, 300),
            ["back_crit_pct"] = Math.Clamp(ClassFormBackCritPct, 0, 100),
            ["flank_damage_pct"] = Math.Clamp(ClassFormFlankDamagePct <= 0 ? 100 : ClassFormFlankDamagePct, 50, 300),
            ["flank_crit_pct"] = Math.Clamp(ClassFormFlankCritPct, 0, 100),
            ["poise_max"] = Math.Clamp(ClassFormPoiseMax, 0, 10000),
            ["basic_poise_damage"] = Math.Clamp(ClassFormBasicPoiseDamage, 0, 10000),
            ["fury_enabled"] = ClassFormFuryEnabled ? 1 : 0,
            ["fury_max"] = Math.Clamp(ClassFormFuryMax <= 0 ? 100 : ClassFormFuryMax, 1, 1000),
            ["fury_per_block"] = Math.Clamp(ClassFormFuryPerBlock, 0, 1000),
            ["fury_per_parry"] = Math.Clamp(ClassFormFuryPerParry, 0, 1000),
            ["fury_per_hit_taken"] = Math.Clamp(ClassFormFuryPerHitTaken, 0, 1000),
            ["fury_decay_per_sec"] = Math.Clamp(ClassFormFuryDecayPerSec, 0, 1000),
            ["fury_decay_delay_ms"] = Math.Clamp(ClassFormFuryDecayDelayMs, 0, 60000),
            ["fury_damage_pct"] = Math.Clamp(ClassFormFuryDamagePct, 0, 200),
            ["fury_charge_bonus_pct"] = Math.Clamp(ClassFormFuryChargeBonusPct, 0, 500),
            ["guard_move_speed_pct"] = Math.Clamp(ClassFormGuardMoveSpeedPct, 0, 100),
            ["block_reduction_bonus_pct"] = Math.Clamp(ClassFormBlockReductionBonusPct, 0, 100),
            ["parry_window_bonus_ms"] = Math.Clamp(ClassFormParryWindowBonusMs, 0, 1000),
            ["parry_counter_ms"] = Math.Clamp(ClassFormParryCounterMs, 0, 10000),
            ["parry_counter_crit_pct"] = Math.Clamp(ClassFormParryCounterCritPct, 0, 100),
            ["parry_combo_skip"] = ClassFormParryComboSkip ? 1 : 0,
            ["perfect_dodge_bonus_ms"] = Math.Clamp(ClassFormPerfectDodgeBonusMs, 0, 1000),
            ["ambush_ms"] = Math.Clamp(ClassFormAmbushMs, 0, 10000),
            ["ambush_crit_pct"] = Math.Clamp(ClassFormAmbushCritPct, 0, 100),
            ["ambush_back_damage_pct"] = Math.Clamp(ClassFormAmbushBackDamagePct, 0, 500),
            ["anim_set_json"] = BuildClassAnimSetJson(),
            ["skeletal_mesh_path"] = string.IsNullOrWhiteSpace(ClassFormSkeletalMeshPath) ? null : ClassFormSkeletalMeshPath.Trim(),
            ["anim_blueprint_path"] = string.IsNullOrWhiteSpace(ClassFormAnimBlueprintPath) ? null : ClassFormAnimBlueprintPath.Trim(),
            ["showcase_anim_path"] = string.IsNullOrWhiteSpace(ClassFormShowcaseAnimPath) ? null : ClassFormShowcaseAnimPath.Trim(),
            ["selection_voice_path"] = string.IsNullOrWhiteSpace(ClassFormSelectionVoicePath) ? null : ClassFormSelectionVoicePath.Trim(),
            ["creation_voice_path"] = string.IsNullOrWhiteSpace(ClassFormCreationVoicePath) ? null : ClassFormCreationVoicePath.Trim(),
            ["showcase_set"] = string.IsNullOrWhiteSpace(ClassFormShowcaseSet) ? null : ClassFormShowcaseSet.Trim(),
            // Body grava em torso_mesh_path; arms/legs/feet não são enviados (valores no banco preservados).
            ["torso_mesh_path"] = string.IsNullOrWhiteSpace(ClassFormBodyMeshPath) ? null : ClassFormBodyMeshPath.Trim(),
            ["main_hand_mesh_path"] = string.IsNullOrWhiteSpace(ClassFormMainHandMeshPath) ? null : ClassFormMainHandMeshPath.Trim(),
            ["off_hand_mesh_path"] = string.IsNullOrWhiteSpace(ClassFormOffHandMeshPath) ? null : ClassFormOffHandMeshPath.Trim(),
        };
    }

    private object? BuildClassAnimSetJson()
    {
        var hits = SplitAnimPathCsv(ClassAnimHitsCsv);
        var buffs = SplitAnimPathCsv(ClassAnimBuffsCsv);
        var death = (ClassAnimDeathPath ?? "").Trim();
        var idle = (ClassAnimIdlePath ?? "").Trim();
        var walk = (ClassAnimWalkPath ?? "").Trim();
        var walkFwd = (ClassAnimWalkFwdPath ?? "").Trim();
        var walkBwd = (ClassAnimWalkBwdPath ?? "").Trim();
        var walkLeft = (ClassAnimWalkLeftPath ?? "").Trim();
        var walkRight = (ClassAnimWalkRightPath ?? "").Trim();
        var runFwd = (ClassAnimRunFwdPath ?? "").Trim();
        var runBwd = (ClassAnimRunBwdPath ?? "").Trim();
        var runLeft = (ClassAnimRunLeftPath ?? "").Trim();
        var runRight = (ClassAnimRunRightPath ?? "").Trim();
        var combatIdle = (ClassAnimCombatIdlePath ?? "").Trim();
        var cWalk = new[] { ClassAnimCombatWalkFwdPath, ClassAnimCombatWalkBwdPath, ClassAnimCombatWalkLeftPath, ClassAnimCombatWalkRightPath }
            .Select(s => (s ?? "").Trim()).ToArray();
        var cRun = new[] { ClassAnimCombatRunFwdPath, ClassAnimCombatRunBwdPath, ClassAnimCombatRunLeftPath, ClassAnimCombatRunRightPath }
            .Select(s => (s ?? "").Trim()).ToArray();
        var draw = (ClassAnimDrawPath ?? "").Trim();
        var sheathe = (ClassAnimSheathePath ?? "").Trim();
        var sockets = BuildClassSocketsJson();
        var jumpStart = (ClassAnimJumpStartPath ?? "").Trim();
        var fallLoop = (ClassAnimFallLoopPath ?? "").Trim();
        var land = (ClassAnimLandPath ?? "").Trim();
        var stun = (ClassAnimStunPath ?? "").Trim();
        var ccPaths = new (string Key, string Path)[]
        {
            ("rooted", (ClassAnimRootedPath ?? "").Trim()),
            ("knockback", (ClassAnimKnockbackPath ?? "").Trim()),
            ("pulled", (ClassAnimPulledPath ?? "").Trim()),
            ("interrupted", (ClassAnimInterruptedPath ?? "").Trim()),
            ("hit_heavy", (ClassAnimHitHeavyPath ?? "").Trim()),
            ("dodge_fwd", (ClassAnimDodgeFwdPath ?? "").Trim()),
            ("dodge_bwd", (ClassAnimDodgeBwdPath ?? "").Trim()),
            ("dodge_left", (ClassAnimDodgeLeftPath ?? "").Trim()),
            ("dodge_right", (ClassAnimDodgeRightPath ?? "").Trim()),
        };
        var hasCombat = combatIdle.Length > 0 || cWalk.Any(s => s.Length > 0) || cRun.Any(s => s.Length > 0)
            || draw.Length > 0 || sheathe.Length > 0 || sockets != null
            || jumpStart.Length > 0 || fallLoop.Length > 0 || land.Length > 0 || stun.Length > 0
            || ccPaths.Any(c => c.Path.Length > 0);
        if (hits.Count == 0 && buffs.Count == 0 && death.Length == 0 && idle.Length == 0 && walk.Length == 0
            && walkFwd.Length == 0 && walkBwd.Length == 0 && walkLeft.Length == 0 && walkRight.Length == 0
            && runFwd.Length == 0 && runBwd.Length == 0 && runLeft.Length == 0 && runRight.Length == 0
            && !hasCombat)
        {
            return null;
        }
        var root = new JsonObject();
        // Modo combate (opcode 119)
        if (sockets != null) root["sockets"] = sockets;
        if (combatIdle.Length > 0) root["combat_idle"] = combatIdle;
        if (jumpStart.Length > 0) root["jump_start"] = jumpStart;
        if (fallLoop.Length > 0) root["fall_loop"] = fallLoop;
        if (land.Length > 0) root["land"] = land;
        if (stun.Length > 0) root["stun"] = stun;
        foreach (var (key, path) in ccPaths)
        {
            if (path.Length > 0) root[key] = path;
        }
        static JsonObject? DirObj(string[] v)
        {
            if (v.All(s => s.Length == 0)) return null;
            var o = new JsonObject();
            if (v[0].Length > 0) o["fwd"] = v[0];
            if (v[1].Length > 0) o["bwd"] = v[1];
            if (v[2].Length > 0) o["left"] = v[2];
            if (v[3].Length > 0) o["right"] = v[3];
            return o;
        }
        if (DirObj(cWalk) is { } cw) root["combat_walk"] = cw;
        if (DirObj(cRun) is { } cr) root["combat_run"] = cr;
        if (draw.Length > 0) root["draw"] = draw;
        if (sheathe.Length > 0) root["sheathe"] = sheathe;
        if (draw.Length > 0) root["draw_swap_ms"] = ClassAnimDrawSwapMs <= 0 ? 0 : ClassAnimDrawSwapMs;
        if (sheathe.Length > 0) root["sheathe_swap_ms"] = ClassAnimSheatheSwapMs <= 0 ? 0 : ClassAnimSheatheSwapMs;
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
        if (hits.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in hits) arr.Add(p);
            root["hits"] = arr;
        }
        if (buffs.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in buffs) arr.Add(p);
            root["buffs"] = arr;
        }
        if (death.Length > 0) root["death"] = death;
        if (death.Length > 0 || ClassAnimDeathMs > 0)
        {
            root["death_ms"] = ClassAnimDeathMs <= 0 ? 1500 : ClassAnimDeathMs;
        }
        return root;
    }

    private void ClearClassAnimForm()
    {
        ClassAnimIdlePath = "";
        ClassAnimWalkPath = "";
        ClassAnimWalkFwdPath = "";
        ClassAnimWalkBwdPath = "";
        ClassAnimWalkLeftPath = "";
        ClassAnimWalkRightPath = "";
        ClassAnimRunFwdPath = "";
        ClassAnimRunBwdPath = "";
        ClassAnimRunLeftPath = "";
        ClassAnimRunRightPath = "";
        ClassAnimHitsCsv = "";
        ClassAnimBuffsCsv = "";
        ClassAnimDeathPath = "";
        ClassAnimDeathMs = 1500;
        ClassAnimCombatIdlePath = "";
        ClassAnimJumpStartPath = "";
        ClassAnimFallLoopPath = "";
        ClassAnimLandPath = "";
        ClassAnimStunPath = "";
        ClassAnimRootedPath = "";
        ClassAnimKnockbackPath = "";
        ClassAnimPulledPath = "";
        ClassAnimInterruptedPath = "";
        ClassAnimHitHeavyPath = "";
        ClassAnimDodgeFwdPath = "";
        ClassAnimDodgeBwdPath = "";
        ClassAnimDodgeLeftPath = "";
        ClassAnimDodgeRightPath = "";
        ClassAnimCombatWalkFwdPath = "";
        ClassAnimCombatWalkBwdPath = "";
        ClassAnimCombatWalkLeftPath = "";
        ClassAnimCombatWalkRightPath = "";
        ClassAnimCombatRunFwdPath = "";
        ClassAnimCombatRunBwdPath = "";
        ClassAnimCombatRunLeftPath = "";
        ClassAnimCombatRunRightPath = "";
        ClassAnimDrawPath = "";
        ClassAnimSheathePath = "";
        ClassAnimDrawSwapMs = 0;
        ClassAnimSheatheSwapMs = 0;
        ClassSocketMainHand = "";
        ClassSocketMainSheath = "";
        ClassSocketMainStaysInHand = false;
        ClassSocketOffHand = "";
        ClassSocketOffSheath = "";
        ClassSocketOffStaysInHand = false;
    }

    /// <summary>
    /// Bloco anim_set_json.sockets. Chave omitida = padrão do cliente; *_sheath = "" = a arma fica na mão.
    /// Null se nada foi preenchido (classe usa os sockets padrão).
    /// </summary>
    private JsonObject? BuildClassSocketsJson()
    {
        var o = new JsonObject();
        if (ClassSocketMainHand.Trim().Length > 0) o["main_hand"] = ClassSocketMainHand.Trim();
        if (ClassSocketMainStaysInHand) o["main_sheath"] = "";
        else if (ClassSocketMainSheath.Trim().Length > 0) o["main_sheath"] = ClassSocketMainSheath.Trim();
        if (ClassSocketOffHand.Trim().Length > 0) o["off_hand"] = ClassSocketOffHand.Trim();
        if (ClassSocketOffStaysInHand) o["off_sheath"] = "";
        else if (ClassSocketOffSheath.Trim().Length > 0) o["off_sheath"] = ClassSocketOffSheath.Trim();
        return o.Count > 0 ? o : null;
    }

    private void ReadClassSocketsJson(JsonElement root)
    {
        if (!root.TryGetProperty("sockets", out var s) || s.ValueKind != JsonValueKind.Object) return;
        static string? Str(JsonElement o, string k) =>
            o.TryGetProperty(k, out var v) && v.ValueKind == JsonValueKind.String ? v.GetString() ?? "" : null;
        ClassSocketMainHand = Str(s, "main_hand") ?? "";
        var ms = Str(s, "main_sheath");
        ClassSocketMainStaysInHand = ms != null && ms.Length == 0;
        ClassSocketMainSheath = ms ?? "";
        ClassSocketOffHand = Str(s, "off_hand") ?? "";
        var os = Str(s, "off_sheath");
        ClassSocketOffStaysInHand = os != null && os.Length == 0;
        ClassSocketOffSheath = os ?? "";
    }

    private void ApplyClassAnimJsonToForm(string? json)
    {
        ClearClassAnimForm();
        if (string.IsNullOrWhiteSpace(json)) return;
        try
        {
            using var doc = JsonDocument.Parse(json);
            var root = doc.RootElement;
            ClassAnimIdlePath = ReadAnimPathScalar(root, "idle");
            ReadDirPaths(root, "walk", out var wFwd, out var wBwd, out var wLeft, out var wRight, out var wLegacy);
            ClassAnimWalkPath = wLegacy;
            ClassAnimWalkFwdPath = wFwd;
            ClassAnimWalkBwdPath = wBwd;
            ClassAnimWalkLeftPath = wLeft;
            ClassAnimWalkRightPath = wRight;
            ReadDirPaths(root, "run", out var rFwd, out var rBwd, out var rLeft, out var rRight, out _);
            ClassAnimRunFwdPath = rFwd;
            ClassAnimRunBwdPath = rBwd;
            ClassAnimRunLeftPath = rLeft;
            ClassAnimRunRightPath = rRight;
            ClassAnimHitsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "hits", "hit"));
            ClassAnimBuffsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "buffs", "buff"));
            ClassAnimDeathPath = ReadAnimPathScalar(root, "death");
            if (root.TryGetProperty("death_ms", out var ms))
            {
                if (ms.ValueKind == JsonValueKind.Number && ms.TryGetInt32(out var n) && n > 0)
                    ClassAnimDeathMs = n;
            }
            // Modo combate (opcode 119)
            ClassAnimCombatIdlePath = ReadAnimPathScalar(root, "combat_idle");
            ClassAnimJumpStartPath = ReadAnimPathScalar(root, "jump_start");
            ClassAnimFallLoopPath = ReadAnimPathScalar(root, "fall_loop");
            ClassAnimLandPath = ReadAnimPathScalar(root, "land");
            ClassAnimStunPath = ReadAnimPathScalar(root, "stun");
            ClassAnimRootedPath = ReadAnimPathScalar(root, "rooted");
            ClassAnimKnockbackPath = ReadAnimPathScalar(root, "knockback");
            ClassAnimPulledPath = ReadAnimPathScalar(root, "pulled");
            ClassAnimInterruptedPath = ReadAnimPathScalar(root, "interrupted");
            ClassAnimHitHeavyPath = ReadAnimPathScalar(root, "hit_heavy");
            ClassAnimDodgeFwdPath = ReadAnimPathScalar(root, "dodge_fwd");
            ClassAnimDodgeBwdPath = ReadAnimPathScalar(root, "dodge_bwd");
            ClassAnimDodgeLeftPath = ReadAnimPathScalar(root, "dodge_left");
            ClassAnimDodgeRightPath = ReadAnimPathScalar(root, "dodge_right");
            ReadDirPaths(root, "combat_walk", out var cwF, out var cwB, out var cwL, out var cwR, out _);
            ClassAnimCombatWalkFwdPath = cwF;
            ClassAnimCombatWalkBwdPath = cwB;
            ClassAnimCombatWalkLeftPath = cwL;
            ClassAnimCombatWalkRightPath = cwR;
            ReadDirPaths(root, "combat_run", out var crF, out var crB, out var crL, out var crR, out _);
            ClassAnimCombatRunFwdPath = crF;
            ClassAnimCombatRunBwdPath = crB;
            ClassAnimCombatRunLeftPath = crL;
            ClassAnimCombatRunRightPath = crR;
            ClassAnimDrawPath = ReadAnimPathScalar(root, "draw");
            ClassAnimSheathePath = ReadAnimPathScalar(root, "sheathe");
            if (root.TryGetProperty("draw_swap_ms", out var dms) && dms.ValueKind == JsonValueKind.Number
                && dms.TryGetInt32(out var dv) && dv > 0)
                ClassAnimDrawSwapMs = dv;
            if (root.TryGetProperty("sheathe_swap_ms", out var sms) && sms.ValueKind == JsonValueKind.Number
                && sms.TryGetInt32(out var sv) && sv > 0)
                ClassAnimSheatheSwapMs = sv;
            ReadClassSocketsJson(root);
        }
        catch
        {
            // ignore
        }
    }

    private static ClassRow ParseClassRow(JsonElement el)
    {
        string animRaw = "";
        if (el.TryGetProperty("anim_set_json", out var anim))
        {
            animRaw = anim.ValueKind switch
            {
                JsonValueKind.String => anim.GetString() ?? "",
                JsonValueKind.Object or JsonValueKind.Array => anim.GetRawText(),
                _ => "",
            };
        }
        var row = new ClassRow
        {
            ClassId = TryGetIntProp(el, "class_id"),
            ClassName = TryGetStringProp(el, "class_name"),
            ClassDescription = TryGetStringProp(el, "class_description"),
            BaseStrength = TryGetIntProp(el, "base_strength"),
            BaseDexterity = TryGetIntProp(el, "base_dexterity"),
            BaseIntelligence = TryGetIntProp(el, "base_intelligence"),
            BaseVitality = TryGetIntProp(el, "base_vitality"),
            BaseLuck = TryGetIntProp(el, "base_luck"),
            BaseHealth = TryGetIntProp(el, "base_health"),
            BaseMana = TryGetIntProp(el, "base_mana"),
            BaseStamina = TryGetIntProp(el, "base_stamina"),
            BasePhysicalAttack = TryGetIntProp(el, "base_physical_attack"),
            BaseMagicAttack = TryGetIntProp(el, "base_magic_attack"),
            DamageType = TryGetStringProp(el, "damage_type") is { Length: > 0 } dt ? dt.ToUpperInvariant() : "PHYSICAL",
            BasePhysicalDefense = TryGetIntProp(el, "base_physical_defense"),
            BaseMagicDefense = TryGetIntProp(el, "base_magic_defense"),
            BaseAccuracy = TryGetIntProp(el, "base_accuracy"),
            BaseDodge = TryGetIntProp(el, "base_dodge"),
            BaseCritical = TryGetIntProp(el, "base_critical"),
            BaseMovement = TryGetIntProp(el, "base_movement"),
            BaseCriticalResistance = TryGetIntProp(el, "base_critical_resistance"),
            BaseDoubleAttackResistance = TryGetIntProp(el, "base_double_attack_resistance"),
            BaseDoubleAttackRate = TryGetIntProp(el, "base_double_attack_rate"),
            // A6: banco sem add_action_position_bonus.sql não manda as colunas (fica o padrão).
            BackDamagePct = TryGetIntProp(el, "back_damage_pct") is var bd && bd > 0 ? bd : 110,
            BackCritPct = TryGetIntProp(el, "back_crit_pct"),
            FlankDamagePct = TryGetIntProp(el, "flank_damage_pct") is var fd && fd > 0 ? fd : 100,
            FlankCritPct = TryGetIntProp(el, "flank_crit_pct"),
            // A7: sem add_action_poise.sql a coluna não vem (fica o padrão); 0 é valor válido (imune).
            PoiseMax = el.TryGetProperty("poise_max", out _) ? TryGetIntProp(el, "poise_max") : 100,
            BasicPoiseDamage = el.TryGetProperty("basic_poise_damage", out _) ? TryGetIntProp(el, "basic_poise_damage") : 10,
            // A10: sem add_action_charge_fury.sql as colunas não vêm (ficam os padrões).
            FuryEnabled = TryGetIntProp(el, "fury_enabled") != 0,
            FuryMax = el.TryGetProperty("fury_max", out _) ? TryGetIntProp(el, "fury_max") : 100,
            FuryPerBlock = el.TryGetProperty("fury_per_block", out _) ? TryGetDoubleProp(el, "fury_per_block") : 4,
            FuryPerParry = el.TryGetProperty("fury_per_parry", out _) ? TryGetDoubleProp(el, "fury_per_parry") : 20,
            FuryPerHitTaken = el.TryGetProperty("fury_per_hit_taken", out _) ? TryGetDoubleProp(el, "fury_per_hit_taken") : 2,
            FuryDecayPerSec = el.TryGetProperty("fury_decay_per_sec", out _) ? TryGetDoubleProp(el, "fury_decay_per_sec") : 8,
            FuryDecayDelayMs = el.TryGetProperty("fury_decay_delay_ms", out _) ? TryGetIntProp(el, "fury_decay_delay_ms") : 4000,
            FuryDamagePct = el.TryGetProperty("fury_damage_pct", out _) ? TryGetIntProp(el, "fury_damage_pct") : 15,
            FuryChargeBonusPct = el.TryGetProperty("fury_charge_bonus_pct", out _) ? TryGetIntProp(el, "fury_charge_bonus_pct") : 50,
            GuardMoveSpeedPct = TryGetIntProp(el, "guard_move_speed_pct"),
            BlockReductionBonusPct = TryGetIntProp(el, "block_reduction_bonus_pct"),
            ParryWindowBonusMs = TryGetIntProp(el, "parry_window_bonus_ms"),
            ParryCounterMs = TryGetIntProp(el, "parry_counter_ms"),
            ParryCounterCritPct = TryGetIntProp(el, "parry_counter_crit_pct"),
            ParryComboSkip = TryGetIntProp(el, "parry_combo_skip") != 0,
            PerfectDodgeBonusMs = TryGetIntProp(el, "perfect_dodge_bonus_ms"),
            AmbushMs = TryGetIntProp(el, "ambush_ms"),
            AmbushCritPct = TryGetIntProp(el, "ambush_crit_pct"),
            AmbushBackDamagePct = TryGetIntProp(el, "ambush_back_damage_pct"),
            AnimSetJsonRaw = animRaw,
            SkeletalMeshPath = TryGetStringProp(el, "skeletal_mesh_path"),
            AnimBlueprintPath = TryGetStringProp(el, "anim_blueprint_path"),
            ShowcaseAnimPath = TryGetStringProp(el, "showcase_anim_path"),
            SelectionVoicePath = TryGetStringProp(el, "selection_voice_path"),
            CreationVoicePath = TryGetStringProp(el, "creation_voice_path"),
            ShowcaseSet = TryGetStringProp(el, "showcase_set"),
            BodyMeshPath = TryGetStringProp(el, "torso_mesh_path"),
            MainHandMeshPath = TryGetStringProp(el, "main_hand_mesh_path"),
            OffHandMeshPath = TryGetStringProp(el, "off_hand_mesh_path"),
        };
        return row;
    }
}
