using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Threading.Tasks;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Perfis de IA dos mobs (npc_ai_profiles, GUIA_IA_MOBS_UE561.md): ritmo das skills, troca de alvo por ameaça,
/// aggro, pack, recuo em rajadas, peso das skills de área e mira prevista. Cada template aponta para um perfil
/// (Templates → IA e interação → Perfil de IA); 0 = padrão pelo papel. Salvar manda reload_npc_ai.
/// </summary>
public partial class MainViewModel
{
    public ObservableCollection<NpcAiProfileRow> NpcAiProfiles { get; } = new();
    /// <summary>ComboBox do template: 0 = padrão pelo papel + os perfis gravados.</summary>
    public ObservableCollection<NpcAiProfileChoice> NpcAiProfileChoices { get; } =
        new() { new NpcAiProfileChoice(0, "Padrão pelo papel (chefe ou comum)") };

    [ObservableProperty] private NpcAiProfileRow? _selectedNpcAiProfile;
    [ObservableProperty] private string _npcAiProfilesStatus = "Clique em \"Atualizar\" para carregar os perfis.";

    [RelayCommand]
    private async Task RefreshNpcAiProfilesAsync()
    {
        var keepId = SelectedNpcAiProfile?.ProfileId ?? 0;
        var (ok, err, data) = await Php.ListNpcAiProfilesAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            NpcAiProfilesStatus = "Falha ao carregar os perfis: " + err;
            StatusText = NpcAiProfilesStatus;
            return;
        }
        using (data)
        {
            var root = data.RootElement;
            NpcAiProfiles.Clear();
            if (!TryGetBoolProp(root, "has_table"))
            {
                RebuildNpcAiProfileChoices();
                NpcAiProfilesStatus = "Tabela npc_ai_profiles ausente: rode create_npc_ai_profiles.sql.";
                StatusText = NpcAiProfilesStatus;
                return;
            }
            if (root.TryGetProperty("profiles", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var el in arr.EnumerateArray())
                    NpcAiProfiles.Add(ParseNpcAiProfile(el));
            }
        }
        RebuildNpcAiProfileChoices();
        SelectedNpcAiProfile = NpcAiProfiles.FirstOrDefault(p => p.ProfileId == keepId) ?? NpcAiProfiles.FirstOrDefault();
        NpcAiProfilesStatus = $"{NpcAiProfiles.Count} perfil(is) · {DateTime.Now:HH:mm:ss}";
        StatusText = NpcAiProfilesStatus;
    }

    /// <summary>Carrega os perfis uma vez, para o ComboBox do template (chamado ao listar os templates).</summary>
    private async Task EnsureNpcAiProfileChoicesAsync()
    {
        if (NpcAiProfileChoices.Count > 1) return;
        await RefreshNpcAiProfilesAsync();
    }

    private void RebuildNpcAiProfileChoices()
    {
        // Guarda a escolha do formulário: limpar a lista zera o SelectedValue do ComboBox.
        var keep = NewNpcAiProfileId;
        NpcAiProfileChoices.Clear();
        NpcAiProfileChoices.Add(new NpcAiProfileChoice(0, "Padrão pelo papel (chefe ou comum)"));
        foreach (var p in NpcAiProfiles.Where(p => p.ProfileId > 0))
            NpcAiProfileChoices.Add(new NpcAiProfileChoice(p.ProfileId, $"#{p.ProfileId} {p.Name}"));
        NewNpcAiProfileId = keep;
    }

    private static NpcAiProfileRow ParseNpcAiProfile(JsonElement el) => new()
    {
        ProfileId = TryGetIntProp(el, "profile_id"),
        Name = TryGetStringProp(el, "name"),
        SkillGcdMs = IntOr(el, "skill_gcd_ms", 3000),
        ThreatMeleePct = IntOr(el, "threat_melee_pct", 110),
        ThreatRangedPct = IntOr(el, "threat_ranged_pct", 130),
        HealThreatPct = IntOr(el, "heal_threat_pct", 50),
        AggroLos = IntOr(el, "aggro_los", 1) != 0,
        AggroMaxDz = IntOr(el, "aggro_max_dz", 400),
        PackLinkRadius = IntOr(el, "pack_link_radius", 3000),
        KiteEnabled = IntOr(el, "kite_mode", 1) != 0,
        KiteBurstMs = IntOr(el, "kite_burst_ms", 1500),
        KiteCooldownMs = IntOr(el, "kite_cooldown_ms", 4000),
        KiteMaxLeashPct = IntOr(el, "kite_max_leash_pct", 50),
        AreaMult1 = IntOr(el, "area_mult_1", 30),
        AreaMult2 = IntOr(el, "area_mult_2", 200),
        AreaMult3 = IntOr(el, "area_mult_3", 250),
        LeadGroundAim = IntOr(el, "lead_ground_aim", 1) != 0,
        LeadCapPct = IntOr(el, "lead_cap_pct", 75),
        StrikeWindupMs = IntOr(el, "strike_windup_ms", 450),
        StrikeArcDeg = IntOr(el, "strike_arc_deg", 120),
        StrikeReachSlack = IntOr(el, "strike_reach_slack", 40),
        UnblockablePct = IntOr(el, "unblockable_pct", 0),
        SkillEndRangePct = IntOr(el, "skill_end_range_pct", 120),
        SkillMeleeRange = IntOr(el, "skill_melee_range", 400),
        SkillMeleeArcDeg = IntOr(el, "skill_melee_arc_deg", 120),
        InstantSkillWindup = IntOr(el, "instant_skill_windup", 1) != 0,
        BackProtected = IntOr(el, "back_protected", 0) != 0,
        PoiseMax = IntOr(el, "poise_max", 60),
        BasicPoiseDamage = IntOr(el, "basic_poise_damage", 15),
        TemplateCount = TryGetIntProp(el, "template_count"),
    };

    private static Dictionary<string, object?> BuildNpcAiProfilePayload(NpcAiProfileRow p) => new()
    {
        ["profile_id"] = Math.Max(0, p.ProfileId),
        ["name"] = (p.Name ?? "").Trim(),
        ["skill_gcd_ms"] = Math.Clamp(p.SkillGcdMs, 300, 60000),
        ["threat_melee_pct"] = Math.Clamp(p.ThreatMeleePct, 100, 500),
        ["threat_ranged_pct"] = Math.Clamp(p.ThreatRangedPct, 100, 500),
        ["heal_threat_pct"] = Math.Clamp(p.HealThreatPct, 0, 500),
        ["aggro_los"] = p.AggroLos ? 1 : 0,
        ["aggro_max_dz"] = Math.Clamp(p.AggroMaxDz, 50, 5000),
        ["pack_link_radius"] = Math.Clamp(p.PackLinkRadius, 0, 20000),
        ["kite_mode"] = p.KiteEnabled ? 1 : 0,
        ["kite_burst_ms"] = Math.Clamp(p.KiteBurstMs, 100, 20000),
        ["kite_cooldown_ms"] = Math.Clamp(p.KiteCooldownMs, 0, 60000),
        ["kite_max_leash_pct"] = Math.Clamp(p.KiteMaxLeashPct, 5, 100),
        ["area_mult_1"] = Math.Clamp(p.AreaMult1, 0, 1000),
        ["area_mult_2"] = Math.Clamp(p.AreaMult2, 0, 1000),
        ["area_mult_3"] = Math.Clamp(p.AreaMult3, 0, 1000),
        ["lead_ground_aim"] = p.LeadGroundAim ? 1 : 0,
        ["lead_cap_pct"] = Math.Clamp(p.LeadCapPct, 0, 200),
        // A5 (golpe legível): o PHP ignora se a migration não rodou.
        ["strike_windup_ms"] = Math.Clamp(p.StrikeWindupMs, 0, 3000),
        ["strike_arc_deg"] = Math.Clamp(p.StrikeArcDeg, 10, 360),
        ["strike_reach_slack"] = Math.Clamp(p.StrikeReachSlack, 0, 300),
        ["unblockable_pct"] = Math.Clamp(p.UnblockablePct, 0, 100),
        ["skill_end_range_pct"] = Math.Clamp(p.SkillEndRangePct, 100, 300),
        ["skill_melee_range"] = Math.Clamp(p.SkillMeleeRange, 0, 2000),
        ["skill_melee_arc_deg"] = Math.Clamp(p.SkillMeleeArcDeg, 10, 360),
        ["instant_skill_windup"] = p.InstantSkillWindup ? 1 : 0,
        ["back_protected"] = p.BackProtected ? 1 : 0,
        ["poise_max"] = Math.Clamp(p.PoiseMax, 0, 10000),
        ["basic_poise_damage"] = Math.Clamp(p.BasicPoiseDamage, 0, 10000),
    };

    [RelayCommand]
    private void NewNpcAiProfile()
    {
        var row = new NpcAiProfileRow();
        NpcAiProfiles.Add(row);
        SelectedNpcAiProfile = row;
        NpcAiProfilesStatus = "Perfil novo: ajuste e clique em Salvar perfil.";
    }

    [RelayCommand]
    private void DuplicateNpcAiProfile()
    {
        var s = SelectedNpcAiProfile;
        if (s == null) return;
        var copy = new NpcAiProfileRow
        {
            Name = (s.Name + " (cópia)").Length > 64 ? s.Name : s.Name + " (cópia)",
            SkillGcdMs = s.SkillGcdMs, ThreatMeleePct = s.ThreatMeleePct, ThreatRangedPct = s.ThreatRangedPct,
            HealThreatPct = s.HealThreatPct, AggroLos = s.AggroLos, AggroMaxDz = s.AggroMaxDz,
            PackLinkRadius = s.PackLinkRadius, KiteEnabled = s.KiteEnabled, KiteBurstMs = s.KiteBurstMs,
            KiteCooldownMs = s.KiteCooldownMs, KiteMaxLeashPct = s.KiteMaxLeashPct, AreaMult1 = s.AreaMult1,
            AreaMult2 = s.AreaMult2, AreaMult3 = s.AreaMult3, LeadGroundAim = s.LeadGroundAim, LeadCapPct = s.LeadCapPct,
            StrikeWindupMs = s.StrikeWindupMs, StrikeArcDeg = s.StrikeArcDeg, StrikeReachSlack = s.StrikeReachSlack,
            UnblockablePct = s.UnblockablePct, SkillEndRangePct = s.SkillEndRangePct, SkillMeleeRange = s.SkillMeleeRange,
            SkillMeleeArcDeg = s.SkillMeleeArcDeg, InstantSkillWindup = s.InstantSkillWindup,
            BackProtected = s.BackProtected,
            PoiseMax = s.PoiseMax, BasicPoiseDamage = s.BasicPoiseDamage,
        };
        NpcAiProfiles.Add(copy);
        SelectedNpcAiProfile = copy;
        NpcAiProfilesStatus = "Cópia criada (ainda não salva).";
    }

    [RelayCommand]
    private async Task SaveNpcAiProfileAsync()
    {
        var p = SelectedNpcAiProfile;
        if (p == null)
        {
            MessageBox.Show("Selecione ou crie um perfil.", "Perfis de IA");
            return;
        }
        if (string.IsNullOrWhiteSpace(p.Name))
        {
            MessageBox.Show("Dê um nome ao perfil.", "Perfis de IA");
            return;
        }
        var (ok, err, data) = await Php.SaveNpcAiProfileAsync(BuildNpcAiProfilePayload(p));
        var newId = data != null ? TryGetIntProp(data.RootElement, "profile_id") : 0;
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar o perfil");
            NpcAiProfilesStatus = "Falha ao salvar: " + err;
            StatusText = NpcAiProfilesStatus;
            return;
        }
        if (newId > 0) p.ProfileId = newId;
        Audit.Log(AppConfig.Instance.AdminUsername, "save_npc_ai_profile", $"id={p.ProfileId}");
        var reload = await ReloadZonesAfterEditAsync("reload_npc_ai");
        await RefreshNpcAiProfilesAsync();
        NpcAiProfilesStatus = $"Perfil #{p.ProfileId} salvo {DateTime.Now:HH:mm:ss}. Vale na hora, sem respawn. {reload}";
        StatusText = NpcAiProfilesStatus;
    }

    [RelayCommand]
    private async Task DeleteNpcAiProfileAsync()
    {
        var p = SelectedNpcAiProfile;
        if (p == null) return;
        if (p.ProfileId <= 0)
        {
            NpcAiProfiles.Remove(p);
            SelectedNpcAiProfile = NpcAiProfiles.FirstOrDefault();
            return;
        }
        var uso = p.TemplateCount > 0 ? $"\n{p.TemplateCount} template(s) voltam para o padrão pelo papel." : "";
        if (MessageBox.Show($"Excluir o perfil #{p.ProfileId} ({p.Name})?{uso}",
                "Excluir perfil", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
            return;
        var (ok, err, data) = await Php.DeleteNpcAiProfileAsync(p.ProfileId);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao excluir o perfil");
            NpcAiProfilesStatus = "Falha ao excluir: " + err;
            StatusText = NpcAiProfilesStatus;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "delete_npc_ai_profile", $"id={p.ProfileId}");
        var reload = await ReloadZonesAfterEditAsync("reload_npc_ai");
        SelectedNpcAiProfile = null;
        await RefreshNpcAiProfilesAsync();
        NpcAiProfilesStatus = $"Perfil excluído. {reload}";
        StatusText = NpcAiProfilesStatus;
    }
}
