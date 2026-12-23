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
