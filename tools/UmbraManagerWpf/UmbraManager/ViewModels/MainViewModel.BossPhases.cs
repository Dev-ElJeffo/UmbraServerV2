using System.Collections.ObjectModel;
using System.Text.Json;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Sub-aba Chefe do editor de NPC (etapa 5b): fases por % de vida, skills e adds por fase, enrage e reset.
/// E6b: mecânicas por fase (padrões de áreas com aviso no chão, opcode 162).
/// Config por TEMPLATE (o selecionado na aba Templates). Salvar manda reload_boss_configs às zones.
/// </summary>
public partial class MainViewModel
{
    public ObservableCollection<BossPhaseRow> BossPhases { get; } = new();

    [ObservableProperty] private bool _bossIsEnabled;
    [ObservableProperty] private int _bossEnrageSeconds;
    [ObservableProperty] private double _bossEnrageDamageMult = 2.0;
    [ObservableProperty] private string _bossEnrageText = "";
    [ObservableProperty] private bool _bossResetOnLeash = true;
    [ObservableProperty] private bool _bossShowBar = true;
    [ObservableProperty] private BossPhaseRow? _selectedBossPhase;
    [ObservableProperty] private BossPhaseMechanicRow? _selectedBossMechanic;

    /// <summary>E6b: padrões de mecânica (pattern).</summary>
    public IReadOnlyList<KeyValuePair<int, string>> BossMechanicPatternOptions { get; } = new List<KeyValuePair<int, string>>
    {
        new(1, "1 · Círculo em cada jogador"),
        new(2, "2 · Anel em volta do chefe"),
        new(3, "3 · Linhas em cruz girando"),
        new(4, "4 · Cones girando"),
        new(5, "5 · Chuva de círculos"),
        new(6, "6 · Salão inteiro menos zona segura"),
    };

    /// <summary>E6b: gatilhos (trigger_mode).</summary>
    public IReadOnlyList<KeyValuePair<int, string>> BossMechanicTriggerOptions { get; } = new List<KeyValuePair<int, string>>
    {
        new(0, "A cada intervalo"),
        new(1, "Uma vez ao entrar na fase"),
        new(2, "Uma vez com vida ≤ X%"),
    };

    partial void OnSelectedBossPhaseChanged(BossPhaseRow? value) => SelectedBossMechanic = value?.Mechanics.FirstOrDefault();
    [ObservableProperty] private int _bossTemplateId;
    [ObservableProperty] private string _bossTemplateLabel = "Selecione um template na aba Templates.";

    /// <summary>Chamado ao trocar o template selecionado (aba Templates).</summary>
    private void QueueBossConfigLoad(NpcTemplateRow? row)
    {
        if (row == null || row.Id <= 0) return;
        _ = LoadBossConfigAsync(row.Id, row.Name);
    }

    private async Task LoadBossConfigAsync(int templateId, string templateName)
    {
        BossTemplateId = templateId;
        BossTemplateLabel = $"Chefe: {templateName} (#{templateId})";
        BossPhases.Clear();
        SelectedBossPhase = null;
        var (ok, err, data) = await Php.GetBossConfigAsync(templateId);
        if (!ok || data == null)
        {
            BossIsEnabled = false;
            BossTemplateLabel += $" — erro ao carregar: {err}";
            return;
        }
        var root = data.RootElement;
        BossIsEnabled = TryGetBoolProp(root, "is_boss");
        if (BossIsEnabled && root.TryGetProperty("config", out var cfg) && cfg.ValueKind == JsonValueKind.Object)
        {
            BossEnrageSeconds = TryGetIntProp(cfg, "enrage_seconds");
            BossEnrageDamageMult = TryGetDoubleProp(cfg, "enrage_damage_mult");
            BossEnrageText = TryGetStringProp(cfg, "enrage_text");
            BossResetOnLeash = TryGetBoolProp(cfg, "reset_on_leash");
            BossShowBar = TryGetBoolProp(cfg, "show_boss_bar");
        }
        else
        {
            BossEnrageSeconds = 0;
            BossEnrageDamageMult = 2.0;
            BossEnrageText = "";
            BossResetOnLeash = true;
            BossShowBar = true;
        }
        if (root.TryGetProperty("phases", out var arr) && arr.ValueKind == JsonValueKind.Array)
        {
            foreach (var el in arr.EnumerateArray())
            {
                var ph = new BossPhaseRow
                {
                    PhaseOrder = TryGetIntProp(el, "phase_order"),
                    Name = TryGetStringProp(el, "name"),
                    HpThresholdPct = TryGetIntProp(el, "hp_threshold_pct"),
                    DamageMult = TryGetDoubleProp(el, "damage_mult"),
                    SpeedMult = TryGetDoubleProp(el, "speed_mult"),
                    AttackCooldownMult = TryGetDoubleProp(el, "attack_cooldown_mult"),
                    InvulnerableMs = TryGetIntProp(el, "invulnerable_ms"),
                    AnnounceText = TryGetStringProp(el, "announce_text"),
                    TransitionAnimPath = TryGetStringProp(el, "transition_anim_path"),
                    TransitionVfxPath = TryGetStringProp(el, "transition_vfx_path"),
                };
                if (el.TryGetProperty("skills", out var sk) && sk.ValueKind == JsonValueKind.Array)
                {
                    foreach (var s in sk.EnumerateArray())
                    {
                        ph.Skills.Add(new BossPhaseSkillRow
                        {
                            NpcSkillId = TryGetIntProp(s, "npc_skill_id"),
                            SkillName = TryGetStringProp(s, "skill_name"),
                            SkillRank = TryGetIntProp(s, "skill_rank"),
                            Weight = TryGetIntProp(s, "weight"),
                            CooldownOverrideMs = TryGetIntProp(s, "cooldown_override_ms"),
                        });
                    }
                }
                if (el.TryGetProperty("mechanics", out var mc) && mc.ValueKind == JsonValueKind.Array)
                {
                    foreach (var m in mc.EnumerateArray())
                    {
                        var flags = TryGetIntProp(m, "flags");
                        ph.Mechanics.Add(new BossPhaseMechanicRow
                        {
                            Name = TryGetStringProp(m, "name"),
                            NpcSkillId = TryGetIntProp(m, "npc_skill_id"),
                            SkillName = TryGetStringProp(m, "skill_name"),
                            SkillRank = TryGetIntProp(m, "skill_rank"),
                            Pattern = TryGetIntProp(m, "pattern"),
                            TriggerMode = TryGetIntProp(m, "trigger_mode"),
                            IntervalMs = TryGetIntProp(m, "interval_ms"),
                            FirstDelayMs = TryGetIntProp(m, "first_delay_ms"),
                            TriggerHpPct = TryGetIntProp(m, "trigger_hp_pct"),
                            TelegraphMs = TryGetIntProp(m, "telegraph_ms"),
                            Waves = TryGetIntProp(m, "waves"),
                            WaveIntervalMs = TryGetIntProp(m, "wave_interval_ms"),
                            WaveStep = TryGetDoubleProp(m, "wave_step"),
                            Count = TryGetIntProp(m, "count"),
                            Radius = TryGetDoubleProp(m, "radius"),
                            InnerRadius = TryGetDoubleProp(m, "inner_radius"),
                            Length = TryGetDoubleProp(m, "length"),
                            Width = TryGetDoubleProp(m, "width"),
                            AngleDeg = TryGetDoubleProp(m, "angle_deg"),
                            AreaRadius = TryGetDoubleProp(m, "area_radius"),
                            LockBoss = (flags & 1) != 0,
                            BossLeaps = (flags & 2) != 0,
                            AnnounceText = TryGetStringProp(m, "announce_text"),
                            HitVfxPath = TryGetStringProp(m, "hit_vfx_path"),
                        });
                    }
                }
                if (el.TryGetProperty("adds", out var ad) && ad.ValueKind == JsonValueKind.Array)
                {
                    foreach (var a in ad.EnumerateArray())
                    {
                        ph.Adds.Add(new BossPhaseAddRow
                        {
                            NpcTemplateId = TryGetIntProp(a, "npc_template_id"),
                            NpcName = TryGetStringProp(a, "npc_name"),
                            Count = TryGetIntProp(a, "count"),
                            Radius = TryGetDoubleProp(a, "radius"),
                        });
                    }
                }
                BossPhases.Add(ph);
            }
        }
        data.Dispose();
        SelectedBossPhase = BossPhases.FirstOrDefault();
    }

    [RelayCommand]
    private async Task ReloadBossConfigAsync()
    {
        if (BossTemplateId <= 0)
        {
            MessageBox.Show("Selecione um template na aba Templates.", "Chefe");
            return;
        }
        await LoadBossConfigAsync(BossTemplateId, SelectedNpcTemplate?.Name ?? "");
    }

    [RelayCommand]
    private void AddBossPhase()
    {
        var n = BossPhases.Count;
        var row = n == 0
            ? new BossPhaseRow { PhaseOrder = 1, Name = "Fase 1", HpThresholdPct = 100 }
            : new BossPhaseRow
            {
                PhaseOrder = n + 1,
                Name = $"Fase {n + 1}",
                HpThresholdPct = Math.Max(1, (BossPhases[n - 1].HpThresholdPct > 0 ? BossPhases[n - 1].HpThresholdPct : 100) - 30),
                DamageMult = 1.2,
                InvulnerableMs = 2000,
            };
        BossPhases.Add(row);
        SelectedBossPhase = row;
        BossIsEnabled = true;
    }

    [RelayCommand]
    private void RemoveBossPhase(BossPhaseRow? row)
    {
        row ??= SelectedBossPhase;
        if (row == null) return;
        BossPhases.Remove(row);
        for (var i = 0; i < BossPhases.Count; i++) BossPhases[i].PhaseOrder = i + 1;
        SelectedBossPhase = BossPhases.FirstOrDefault();
    }

    [RelayCommand]
    private void AddBossPhaseSkill() => SelectedBossPhase?.Skills.Add(new BossPhaseSkillRow());

    [RelayCommand]
    private void RemoveBossPhaseSkill(BossPhaseSkillRow? row)
    {
        if (row != null) SelectedBossPhase?.Skills.Remove(row);
    }

    [RelayCommand]
    private void AddBossPhaseMechanic()
    {
        if (SelectedBossPhase == null) return;
        var row = new BossPhaseMechanicRow { Name = $"Mecânica {SelectedBossPhase.Mechanics.Count + 1}" };
        SelectedBossPhase.Mechanics.Add(row);
        SelectedBossMechanic = row;
    }

    [RelayCommand]
    private void RemoveBossPhaseMechanic(BossPhaseMechanicRow? row)
    {
        row ??= SelectedBossMechanic;
        if (row == null || SelectedBossPhase == null) return;
        SelectedBossPhase.Mechanics.Remove(row);
        SelectedBossMechanic = SelectedBossPhase.Mechanics.FirstOrDefault();
    }

    [RelayCommand]
    private void AddBossPhaseAdd() => SelectedBossPhase?.Adds.Add(new BossPhaseAddRow());

    [RelayCommand]
    private void RemoveBossPhaseAdd(BossPhaseAddRow? row)
    {
        if (row != null) SelectedBossPhase?.Adds.Remove(row);
    }

    [RelayCommand]
    private async Task SaveBossConfigAsync()
    {
        if (System.Windows.Input.Keyboard.FocusedElement is System.Windows.Controls.TextBox tb)
            tb.GetBindingExpression(System.Windows.Controls.TextBox.TextProperty)?.UpdateSource();
        if (BossTemplateId <= 0)
        {
            MessageBox.Show("Selecione um template na aba Templates.", "Chefe");
            return;
        }
        if (BossIsEnabled && BossPhases.Count == 0)
        {
            MessageBox.Show("Cadastre ao menos a fase 1 (+ Fase).", "Validação");
            return;
        }
        foreach (var ph in BossPhases)
        {
            var bad = ph.Mechanics.FirstOrDefault(m => m.NpcSkillId <= 0 || (m.TriggerMode == 2 && (m.TriggerHpPct < 1 || m.TriggerHpPct > 99)));
            if (bad != null)
            {
                MessageBox.Show($"Fase {ph.PhaseOrder}, mecânica \"{bad.Name}\": informe a skill de NPC e, no gatilho por vida, um % entre 1 e 99.", "Validação");
                return;
            }
        }
        var phases = BossPhases.Select((p, i) => (object)new Dictionary<string, object?>
        {
            ["phase_order"] = i + 1,
            ["name"] = (p.Name ?? "").Trim(),
            ["hp_threshold_pct"] = i == 0 ? 100 : p.HpThresholdPct,
            ["damage_mult"] = p.DamageMult <= 0 ? 1.0 : p.DamageMult,
            ["speed_mult"] = p.SpeedMult <= 0 ? 1.0 : p.SpeedMult,
            ["attack_cooldown_mult"] = p.AttackCooldownMult <= 0 ? 1.0 : p.AttackCooldownMult,
            ["invulnerable_ms"] = Math.Max(0, p.InvulnerableMs),
            ["announce_text"] = (p.AnnounceText ?? "").Trim(),
            ["transition_anim_path"] = (p.TransitionAnimPath ?? "").Trim(),
            ["transition_vfx_path"] = (p.TransitionVfxPath ?? "").Trim(),
            ["skills"] = p.Skills.Where(s => s.NpcSkillId > 0).Select(s => (object)new Dictionary<string, object?>
            {
                ["npc_skill_id"] = s.NpcSkillId,
                ["skill_rank"] = s.SkillRank <= 0 ? 1 : s.SkillRank,
                ["weight"] = Math.Max(0, s.Weight),
                ["cooldown_override_ms"] = Math.Max(0, s.CooldownOverrideMs),
            }).ToList(),
            ["adds"] = p.Adds.Where(a => a.NpcTemplateId > 0).Select(a => (object)new Dictionary<string, object?>
            {
                ["npc_template_id"] = a.NpcTemplateId,
                ["count"] = a.Count <= 0 ? 1 : a.Count,
                ["radius"] = a.Radius <= 0 ? 400 : a.Radius,
            }).ToList(),
            ["mechanics"] = p.Mechanics.Select(m => (object)new Dictionary<string, object?>
            {
                ["name"] = (m.Name ?? "").Trim(),
                ["npc_skill_id"] = m.NpcSkillId,
                ["skill_rank"] = m.SkillRank <= 0 ? 1 : m.SkillRank,
                ["pattern"] = m.Pattern <= 0 ? 1 : m.Pattern,
                ["trigger_mode"] = Math.Clamp(m.TriggerMode, 0, 2),
                ["interval_ms"] = m.IntervalMs <= 0 ? 20000 : m.IntervalMs,
                ["first_delay_ms"] = Math.Max(0, m.FirstDelayMs),
                ["trigger_hp_pct"] = Math.Max(0, m.TriggerHpPct),
                ["telegraph_ms"] = m.TelegraphMs <= 0 ? 1500 : m.TelegraphMs,
                ["waves"] = m.Waves <= 0 ? 1 : m.Waves,
                ["wave_interval_ms"] = m.WaveIntervalMs <= 0 ? 1000 : m.WaveIntervalMs,
                ["wave_step"] = m.WaveStep,
                ["count"] = Math.Max(0, m.Count),
                ["radius"] = m.Radius <= 0 ? 300 : m.Radius,
                ["inner_radius"] = Math.Max(0, m.InnerRadius),
                ["length"] = m.Length <= 0 ? 1200 : m.Length,
                ["width"] = m.Width <= 0 ? 200 : m.Width,
                ["angle_deg"] = m.AngleDeg <= 0 ? 60 : m.AngleDeg,
                ["area_radius"] = m.AreaRadius <= 0 ? 1500 : m.AreaRadius,
                ["flags"] = m.Flags,
                ["announce_text"] = (m.AnnounceText ?? "").Trim(),
                ["hit_vfx_path"] = (m.HitVfxPath ?? "").Trim(),
            }).ToList(),
        }).ToList();
        var payload = new Dictionary<string, object?>
        {
            ["npc_template_id"] = BossTemplateId,
            ["is_boss"] = BossIsEnabled ? 1 : 0,
            ["config"] = new Dictionary<string, object?>
            {
                ["enrage_seconds"] = Math.Max(0, BossEnrageSeconds),
                ["enrage_damage_mult"] = BossEnrageDamageMult < 1 ? 1.0 : BossEnrageDamageMult,
                ["enrage_text"] = (BossEnrageText ?? "").Trim(),
                ["reset_on_leash"] = BossResetOnLeash ? 1 : 0,
                ["show_boss_bar"] = BossShowBar ? 1 : 0,
            },
            ["phases"] = phases,
        };
        var (ok, err, data) = await Php.SaveBossConfigAsync(payload);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar chefe");
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "save_boss_config",
            $"tpl={BossTemplateId} boss={BossIsEnabled} fases={phases.Count}");
        var note = await ReloadZonesAfterEditAsync("reload_boss_configs");
        StatusText = BossIsEnabled
            ? $"Chefe salvo ({phases.Count} fase(s)). {note}"
            : $"Config de chefe removida. {note}";
        await LoadBossConfigAsync(BossTemplateId, SelectedNpcTemplate?.Name ?? "");
    }
}
