using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Aba Fórmulas de combate: constantes de combat_formula_settings (pontos → % com retorno decrescente).
/// Salvar manda reload_combat_formulas às zones. Padrões = add_combat_formula_settings.sql.
/// </summary>
public partial class MainViewModel
{
    /// <summary>Crítico com 0 pontos (%).</summary>
    [ObservableProperty] private double _cfCritBasePct = 5;
    /// <summary>Quanto os pontos de crítico somam no máximo (%).</summary>
    [ObservableProperty] private double _cfCritBonusMaxPct = 70;
    /// <summary>Pontos de crítico para metade do bônus.</summary>
    [ObservableProperty] private double _cfCritK = 400;
    /// <summary>Pontos de resistência que cortam o crítico pela metade.</summary>
    [ObservableProperty] private double _cfCritResistK = 400;
    [ObservableProperty] private double _cfCritCapPct = 75;
    [ObservableProperty] private double _cfDoubleMaxPct = 60;
    [ObservableProperty] private double _cfDoubleK = 400;
    [ObservableProperty] private double _cfDoubleResistK = 400;
    /// <summary>Golpe extra do duplo (% do golpe).</summary>
    [ObservableProperty] private int _cfDoubleDamagePct = 80;
    [ObservableProperty] private double _cfHitBasePct = 80;
    [ObservableProperty] private double _cfHitAccuracyBonusPct = 15;
    [ObservableProperty] private double _cfHitAccuracyK = 300;
    [ObservableProperty] private double _cfHitDodgeMaxPct = 40;
    [ObservableProperty] private double _cfHitDodgeK = 300;
    [ObservableProperty] private double _cfHitMinPct = 5;
    [ObservableProperty] private double _cfHitMaxPct = 95;
    [ObservableProperty] private double _cfDefenseKBase = 500;
    /// <summary>O K da defesa cresce com o nível do atacante.</summary>
    [ObservableProperty] private double _cfDefenseKPerLevel = 50;
    [ObservableProperty] private double _cfDefenseCapPct = 75;
    [ObservableProperty] private double _cfAttributeScalingK = 300;
    /// <summary>Variação de dano/cura/escudo (±%). 0 = fixo.</summary>
    [ObservableProperty] private double _cfDamageVariancePct = 7;
    // Dash universal (opcode 149): distância (uu), deslize, cooldown e invulnerabilidade contra skill shot (ms).
    [ObservableProperty] private int _cfDashDistance = 450;
    [ObservableProperty] private int _cfDashDurationMs = 200;
    [ObservableProperty] private int _cfDashCooldownMs = 5000;
    [ObservableProperty] private int _cfDashDodgeMs = 200;
    // Sensação de combate (F1, opcode 163): tremor, hit-stop e intensidade dos VFX. % = 100 é o normal.
    [ObservableProperty] private int _cfFeelShakeScalePct = 100;
    /// <summary>Raio (uu) em que quem está perto do golpe também sente o tremor. 0 = só quem bate/apanha.</summary>
    [ObservableProperty] private int _cfFeelNearbyRadius = 1500;
    [ObservableProperty] private int _cfFeelNearbyScalePct = 35;
    [ObservableProperty] private int _cfFeelHitStopScalePct = 100;
    [ObservableProperty] private int _cfFeelCritBonusPct = 50;
    [ObservableProperty] private int _cfFeelVfxIntensityPct = 100;
    /// <summary>Ataque básico dos NPCs (não tem linha de skill): tremor 0–5 e hit-stop (ms).</summary>
    [ObservableProperty] private double _cfFeelNpcBasicShake = 0.3;
    [ObservableProperty] private int _cfFeelNpcBasicHitStopMs = 30;
    // Fases do golpe (F2, opcode 163): fila de comando do cliente e quando o dano do básico sai.
    /// <summary>Comando apertado antes da ligação do golpe espera até ela por até estes ms (0 = sem fila).</summary>
    [ObservableProperty] private int _cfFeelInputBufferMs = 450;
    /// <summary>Ligado: dano do básico no contato do golpe (dash na antecipação cancela). Desligado: no clique.</summary>
    [ObservableProperty] private bool _cfFeelBasicHitAtContact = true;
    /// <summary>F3: sem atacar por mais que isso (ms desde o último básico), o combo volta ao golpe 1.</summary>
    [ObservableProperty] private int _cfFeelComboResetMs = 1600;
    // Combate action (A1, PLANO_COMBATE_ACTION_UE561): cápsulas decididas pela zone, com compensação de latência.
    /// <summary>Teto do recuo no tempo para testar o golpe contra onde o atacante via o alvo (ms; 0 = desligada).</summary>
    [ObservableProperty] private int _cfActionLagCompMaxMs = 200;
    /// <summary>Alvos por golpe do básico action (1–10).</summary>
    [ObservableProperty] private int _cfActionMaxTargets = 3;
    /// <summary>Depuração: o 99 leva as cápsulas e o cliente desenha (umbra.ShowHitCapsules 1).</summary>
    [ObservableProperty] private bool _cfActionDebugShapes;
    // Estamina e guarda (A2/A3, opcodes 164-166): dash e corrida gastam estamina; RMB segurado no modo action ergue a guarda.
    [ObservableProperty] private double _cfStaminaMax = 100;
    [ObservableProperty] private double _cfStaminaRegenPerSec = 20;
    [ObservableProperty] private int _cfStaminaRegenDelayMs = 800;
    [ObservableProperty] private double _cfStaminaDashCost = 25;
    [ObservableProperty] private int _cfDashMinIntervalMs = 350;
    [ObservableProperty] private double _cfStaminaSprintPerSec = 12;
    [ObservableProperty] private double _cfSprintMinStamina = 10;
    [ObservableProperty] private int _cfSprintSpeedPct = 150;
    [ObservableProperty] private double _cfGuardMax = 100;
    [ObservableProperty] private double _cfGuardMinToRaise = 20;
    [ObservableProperty] private double _cfGuardHoldDrainPerSec = 5;
    [ObservableProperty] private int _cfGuardBlockReductionPct = 70;
    [ObservableProperty] private int _cfGuardBlockAngleDeg = 120;
    [ObservableProperty] private int _cfGuardDamageFactorPct = 50;
    [ObservableProperty] private double _cfGuardRegenPerSec = 15;
    [ObservableProperty] private int _cfGuardRegenDelayMs = 1500;
    [ObservableProperty] private int _cfGuardBreakStunMs = 1200;
    [ObservableProperty] private int _cfParryWindowMs = 150;
    [ObservableProperty] private int _cfParryStunMs = 800;
    [ObservableProperty] private int _cfGuardMoveSpeedPct = 50;
    // A8 (esquiva perfeita): golpe nos primeiros ms do dash devolve estamina e dá crítico no próximo golpe.
    [ObservableProperty] private int _cfPerfectDodgeWindowMs = 120;
    [ObservableProperty] private double _cfPerfectDodgeStamina = 25;
    [ObservableProperty] private int _cfPerfectDodgeCritPct = 100;
    [ObservableProperty] private int _cfPerfectDodgeBonusMs = 2000;
    // A6 (costas e flancos): cones do alvo; entre os dois = flanco. Bônus por classe em Classes.
    [ObservableProperty] private int _cfPositionFrontArcDeg = 120;
    [ObservableProperty] private int _cfPositionBackArcDeg = 90;
    // A7 (equilíbrio): recuperação, durações, i-frames ao levantar, dano no chão e PvP.
    [ObservableProperty] private int _cfPoiseRegenPerSec = 25;
    [ObservableProperty] private int _cfPoiseRegenDelayMs = 3000;
    [ObservableProperty] private int _cfPoiseSkillDefault = 20;
    [ObservableProperty] private int _cfPoiseStaggerMs = 500;
    [ObservableProperty] private int _cfPoiseKnockdownMs = 1500;
    [ObservableProperty] private int _cfPoiseGetupIframesMs = 600;
    [ObservableProperty] private int _cfPoiseDownedDamagePct = 70;
    [ObservableProperty] private int _cfPoiseBreakImmunityMs = 1500;
    [ObservableProperty] private bool _cfPoisePvp = true;
    [ObservableProperty] private string _cfStatus = "";

    /// <summary>Mapa coluna ↔ propriedade (uma lista só para carregar e salvar).</summary>
    private IEnumerable<(string Key, Func<double> Get, Action<double> Set)> CombatFormulaFields()
    {
        yield return ("crit_base_pct", () => CfCritBasePct, v => CfCritBasePct = v);
        yield return ("crit_bonus_max_pct", () => CfCritBonusMaxPct, v => CfCritBonusMaxPct = v);
        yield return ("crit_k", () => CfCritK, v => CfCritK = v);
        yield return ("crit_resist_k", () => CfCritResistK, v => CfCritResistK = v);
        yield return ("crit_cap_pct", () => CfCritCapPct, v => CfCritCapPct = v);
        yield return ("double_max_pct", () => CfDoubleMaxPct, v => CfDoubleMaxPct = v);
        yield return ("double_k", () => CfDoubleK, v => CfDoubleK = v);
        yield return ("double_resist_k", () => CfDoubleResistK, v => CfDoubleResistK = v);
        yield return ("double_damage_pct", () => CfDoubleDamagePct, v => CfDoubleDamagePct = (int)Math.Round(v));
        yield return ("hit_base_pct", () => CfHitBasePct, v => CfHitBasePct = v);
        yield return ("hit_accuracy_bonus_pct", () => CfHitAccuracyBonusPct, v => CfHitAccuracyBonusPct = v);
        yield return ("hit_accuracy_k", () => CfHitAccuracyK, v => CfHitAccuracyK = v);
        yield return ("hit_dodge_max_pct", () => CfHitDodgeMaxPct, v => CfHitDodgeMaxPct = v);
        yield return ("hit_dodge_k", () => CfHitDodgeK, v => CfHitDodgeK = v);
        yield return ("hit_min_pct", () => CfHitMinPct, v => CfHitMinPct = v);
        yield return ("hit_max_pct", () => CfHitMaxPct, v => CfHitMaxPct = v);
        yield return ("defense_k_base", () => CfDefenseKBase, v => CfDefenseKBase = v);
        yield return ("defense_k_per_level", () => CfDefenseKPerLevel, v => CfDefenseKPerLevel = v);
        yield return ("defense_cap_pct", () => CfDefenseCapPct, v => CfDefenseCapPct = v);
        yield return ("attribute_scaling_k", () => CfAttributeScalingK, v => CfAttributeScalingK = v);
        yield return ("damage_variance_pct", () => CfDamageVariancePct, v => CfDamageVariancePct = v);
        yield return ("dash_distance", () => CfDashDistance, v => CfDashDistance = (int)Math.Round(v));
        yield return ("dash_duration_ms", () => CfDashDurationMs, v => CfDashDurationMs = (int)Math.Round(v));
        yield return ("dash_cooldown_ms", () => CfDashCooldownMs, v => CfDashCooldownMs = (int)Math.Round(v));
        yield return ("dash_dodge_ms", () => CfDashDodgeMs, v => CfDashDodgeMs = (int)Math.Round(v));
        yield return ("feel_shake_scale_pct", () => CfFeelShakeScalePct, v => CfFeelShakeScalePct = (int)Math.Round(v));
        yield return ("feel_nearby_radius", () => CfFeelNearbyRadius, v => CfFeelNearbyRadius = (int)Math.Round(v));
        yield return ("feel_nearby_scale_pct", () => CfFeelNearbyScalePct, v => CfFeelNearbyScalePct = (int)Math.Round(v));
        yield return ("feel_hit_stop_scale_pct", () => CfFeelHitStopScalePct, v => CfFeelHitStopScalePct = (int)Math.Round(v));
        yield return ("feel_crit_bonus_pct", () => CfFeelCritBonusPct, v => CfFeelCritBonusPct = (int)Math.Round(v));
        yield return ("feel_vfx_intensity_pct", () => CfFeelVfxIntensityPct, v => CfFeelVfxIntensityPct = (int)Math.Round(v));
        yield return ("feel_npc_basic_shake", () => CfFeelNpcBasicShake, v => CfFeelNpcBasicShake = Math.Round(v, 1));
        yield return ("feel_npc_basic_hit_stop_ms", () => CfFeelNpcBasicHitStopMs, v => CfFeelNpcBasicHitStopMs = (int)Math.Round(v));
        yield return ("feel_input_buffer_ms", () => CfFeelInputBufferMs, v => CfFeelInputBufferMs = (int)Math.Round(v));
        yield return ("feel_basic_hit_at_contact", () => CfFeelBasicHitAtContact ? 1 : 0, v => CfFeelBasicHitAtContact = v >= 0.5);
        yield return ("feel_combo_reset_ms", () => CfFeelComboResetMs, v => CfFeelComboResetMs = (int)Math.Round(v));
        yield return ("action_lagcomp_max_ms", () => CfActionLagCompMaxMs, v => CfActionLagCompMaxMs = (int)Math.Round(v));
        yield return ("action_max_targets", () => CfActionMaxTargets, v => CfActionMaxTargets = (int)Math.Round(v));
        yield return ("action_debug_shapes", () => CfActionDebugShapes ? 1 : 0, v => CfActionDebugShapes = v >= 0.5);
        yield return ("stamina_max", () => CfStaminaMax, v => CfStaminaMax = Math.Round(v, 1));
        yield return ("stamina_regen_per_sec", () => CfStaminaRegenPerSec, v => CfStaminaRegenPerSec = Math.Round(v, 1));
        yield return ("stamina_regen_delay_ms", () => CfStaminaRegenDelayMs, v => CfStaminaRegenDelayMs = (int)Math.Round(v));
        yield return ("stamina_dash_cost", () => CfStaminaDashCost, v => CfStaminaDashCost = Math.Round(v, 1));
        yield return ("dash_min_interval_ms", () => CfDashMinIntervalMs, v => CfDashMinIntervalMs = (int)Math.Round(v));
        yield return ("stamina_sprint_per_sec", () => CfStaminaSprintPerSec, v => CfStaminaSprintPerSec = Math.Round(v, 1));
        yield return ("sprint_min_stamina", () => CfSprintMinStamina, v => CfSprintMinStamina = Math.Round(v, 1));
        yield return ("sprint_speed_pct", () => CfSprintSpeedPct, v => CfSprintSpeedPct = (int)Math.Round(v));
        yield return ("guard_max", () => CfGuardMax, v => CfGuardMax = Math.Round(v, 1));
        yield return ("guard_min_to_raise", () => CfGuardMinToRaise, v => CfGuardMinToRaise = Math.Round(v, 1));
        yield return ("guard_hold_drain_per_sec", () => CfGuardHoldDrainPerSec, v => CfGuardHoldDrainPerSec = Math.Round(v, 1));
        yield return ("guard_block_reduction_pct", () => CfGuardBlockReductionPct, v => CfGuardBlockReductionPct = (int)Math.Round(v));
        yield return ("guard_block_angle_deg", () => CfGuardBlockAngleDeg, v => CfGuardBlockAngleDeg = (int)Math.Round(v));
        yield return ("guard_damage_factor_pct", () => CfGuardDamageFactorPct, v => CfGuardDamageFactorPct = (int)Math.Round(v));
        yield return ("guard_regen_per_sec", () => CfGuardRegenPerSec, v => CfGuardRegenPerSec = Math.Round(v, 1));
        yield return ("guard_regen_delay_ms", () => CfGuardRegenDelayMs, v => CfGuardRegenDelayMs = (int)Math.Round(v));
        yield return ("guard_break_stun_ms", () => CfGuardBreakStunMs, v => CfGuardBreakStunMs = (int)Math.Round(v));
        yield return ("parry_window_ms", () => CfParryWindowMs, v => CfParryWindowMs = (int)Math.Round(v));
        yield return ("parry_stun_ms", () => CfParryStunMs, v => CfParryStunMs = (int)Math.Round(v));
        yield return ("guard_move_speed_pct", () => CfGuardMoveSpeedPct, v => CfGuardMoveSpeedPct = (int)Math.Round(v));
        yield return ("perfect_dodge_window_ms", () => CfPerfectDodgeWindowMs, v => CfPerfectDodgeWindowMs = (int)Math.Round(v));
        yield return ("perfect_dodge_stamina", () => CfPerfectDodgeStamina, v => CfPerfectDodgeStamina = Math.Round(v, 1));
        yield return ("perfect_dodge_crit_pct", () => CfPerfectDodgeCritPct, v => CfPerfectDodgeCritPct = (int)Math.Round(v));
        yield return ("perfect_dodge_bonus_ms", () => CfPerfectDodgeBonusMs, v => CfPerfectDodgeBonusMs = (int)Math.Round(v));
        yield return ("position_front_arc_deg", () => CfPositionFrontArcDeg, v => CfPositionFrontArcDeg = (int)Math.Round(v));
        yield return ("position_back_arc_deg", () => CfPositionBackArcDeg, v => CfPositionBackArcDeg = (int)Math.Round(v));
        yield return ("poise_regen_per_sec", () => CfPoiseRegenPerSec, v => CfPoiseRegenPerSec = (int)Math.Round(v));
        yield return ("poise_regen_delay_ms", () => CfPoiseRegenDelayMs, v => CfPoiseRegenDelayMs = (int)Math.Round(v));
        yield return ("poise_skill_default", () => CfPoiseSkillDefault, v => CfPoiseSkillDefault = (int)Math.Round(v));
        yield return ("poise_stagger_ms", () => CfPoiseStaggerMs, v => CfPoiseStaggerMs = (int)Math.Round(v));
        yield return ("poise_knockdown_ms", () => CfPoiseKnockdownMs, v => CfPoiseKnockdownMs = (int)Math.Round(v));
        yield return ("poise_getup_iframes_ms", () => CfPoiseGetupIframesMs, v => CfPoiseGetupIframesMs = (int)Math.Round(v));
        yield return ("poise_downed_damage_pct", () => CfPoiseDownedDamagePct, v => CfPoiseDownedDamagePct = (int)Math.Round(v));
        yield return ("poise_break_immunity_ms", () => CfPoiseBreakImmunityMs, v => CfPoiseBreakImmunityMs = (int)Math.Round(v));
        yield return ("poise_pvp", () => CfPoisePvp ? 1 : 0, v => CfPoisePvp = v >= 0.5);
    }

    [RelayCommand]
    private async Task RefreshCombatFormulasAsync()
    {
        var (ok, err, data) = await Php.GetCombatFormulasAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            CfStatus = "Falha ao carregar: " + err;
            StatusText = CfStatus;
            return;
        }
        using (data)
        {
            if (!data.RootElement.TryGetProperty("settings", out var s)) return;
            foreach (var (key, _, set) in CombatFormulaFields())
            {
                if (s.TryGetProperty(key, out _)) set(TryGetDoubleProp(s, key));
            }
        }
        CfStatus = $"Carregado {DateTime.Now:HH:mm:ss}";
    }

    [RelayCommand]
    private void ResetCombatFormulaDefaults()
    {
        CfCritBasePct = 5; CfCritBonusMaxPct = 70; CfCritK = 400; CfCritResistK = 400; CfCritCapPct = 75;
        CfDoubleMaxPct = 60; CfDoubleK = 400; CfDoubleResistK = 400; CfDoubleDamagePct = 80;
        CfHitBasePct = 80; CfHitAccuracyBonusPct = 15; CfHitAccuracyK = 300; CfHitDodgeMaxPct = 40;
        CfHitDodgeK = 300; CfHitMinPct = 5; CfHitMaxPct = 95;
        CfDefenseKBase = 500; CfDefenseKPerLevel = 50; CfDefenseCapPct = 75;
        CfAttributeScalingK = 300; CfDamageVariancePct = 7;
        CfDashDistance = 450; CfDashDurationMs = 200; CfDashCooldownMs = 5000; CfDashDodgeMs = 200;
        CfFeelShakeScalePct = 100; CfFeelNearbyRadius = 1500; CfFeelNearbyScalePct = 35; CfFeelHitStopScalePct = 100;
        CfFeelCritBonusPct = 50; CfFeelVfxIntensityPct = 100; CfFeelNpcBasicShake = 0.3; CfFeelNpcBasicHitStopMs = 30;
        CfFeelInputBufferMs = 450; CfFeelBasicHitAtContact = true; CfFeelComboResetMs = 1600;
        CfActionLagCompMaxMs = 200; CfActionMaxTargets = 3; CfActionDebugShapes = false;
        CfStaminaMax = 100; CfStaminaRegenPerSec = 20; CfStaminaRegenDelayMs = 800; CfStaminaDashCost = 25; CfDashMinIntervalMs = 350; CfStaminaSprintPerSec = 12; CfSprintMinStamina = 10; CfSprintSpeedPct = 150; CfGuardMax = 100; CfGuardMinToRaise = 20; CfGuardHoldDrainPerSec = 5; CfGuardBlockReductionPct = 70; CfGuardBlockAngleDeg = 120; CfGuardDamageFactorPct = 50; CfGuardRegenPerSec = 15; CfGuardRegenDelayMs = 1500; CfGuardBreakStunMs = 1200; CfParryWindowMs = 150; CfParryStunMs = 800; CfGuardMoveSpeedPct = 50;
        CfPerfectDodgeWindowMs = 120; CfPerfectDodgeStamina = 25; CfPerfectDodgeCritPct = 100; CfPerfectDodgeBonusMs = 2000;
        CfPositionFrontArcDeg = 120; CfPositionBackArcDeg = 90;
        CfPoiseRegenPerSec = 25; CfPoiseRegenDelayMs = 3000; CfPoiseSkillDefault = 20; CfPoiseStaggerMs = 500; CfPoiseKnockdownMs = 1500; CfPoiseGetupIframesMs = 600; CfPoiseDownedDamagePct = 70; CfPoiseBreakImmunityMs = 1500; CfPoisePvp = true;
        CfStatus = "Padrões preenchidos (ainda não salvos).";
    }

    [RelayCommand]
    private async Task SaveCombatFormulasAsync()
    {
        var settings = new Dictionary<string, object?>();
        foreach (var (key, get, _) in CombatFormulaFields())
        {
            settings[key] = get();
        }
        var (ok, err, data) = await Php.SaveCombatFormulasAsync(settings);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar fórmulas de combate");
            StatusText = "Falha ao salvar fórmulas: " + err;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "save_combat_formulas",
            $"crit_k={CfCritK};def_k_lvl={CfDefenseKPerLevel};var={CfDamageVariancePct}");
        CfStatus = $"Salvo {DateTime.Now:HH:mm:ss}. {await ReloadZonesAfterEditAsync("reload_combat_formulas")}";
        StatusText = CfStatus;
    }
}
