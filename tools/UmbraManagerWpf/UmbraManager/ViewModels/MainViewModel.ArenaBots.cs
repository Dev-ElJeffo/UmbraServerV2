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
/// Arena, etapa D3 (PLANO_ARENA_BOTS_UE561.md): perfis de bot (arena_bot_profiles), kit por faixa de nível
/// (arena_bot_kits), prioridade de skills com condições (arena_bot_skill_rules), predefinições
/// Fácil/Normal/Difícil e "Gerar bots" (personagens na conta umbra_bots). Salvar ou gerar manda reload_arena,
/// que também recarrega o pool de bots da zone. Status do pool: arena_bots_status (admin TCP).
/// </summary>
public partial class MainViewModel
{
    public ObservableCollection<ArenaBotProfileRow> ArenaBotProfiles { get; } = new();
    public ObservableCollection<ArenaBotClassOption> ArenaBotClasses { get; } = new();
    public IReadOnlyList<string> ArenaBotLevelModes { get; } = new List<string> { "mirror", "fixed" };
    public IReadOnlyList<string> ArenaBotTargetPolicies { get; } =
        new List<string> { "nearest", "lowest_hp", "healer_first", "threat" };
    public IReadOnlyList<string> ArenaBotRoles { get; } = new List<string> { "auto", "melee", "ranged", "support" };
    public IReadOnlyList<string> ArenaBotDifficulties { get; } = new List<string> { "easy", "normal", "hard", "custom" };
    /// <summary>Grupos de perfil: "" = normal, "elite" = Elite.</summary>
    public IReadOnlyList<string> ArenaBotPoolTags { get; } = new List<string> { "", "elite" };

    [ObservableProperty] private ArenaBotProfileRow? _selectedArenaBotProfile;
    [ObservableProperty] private ArenaBotKitRow? _selectedArenaBotKit;
    [ObservableProperty] private ArenaBotRuleRow? _selectedArenaBotRule;
    [ObservableProperty] private int _arenaBotGenerateCount = 10;
    [ObservableProperty] private string _arenaBotsStatus = "Clique em \"Atualizar\" para carregar os perfis.";
    [ObservableProperty] private string _arenaBotPoolText = "";

    // ---------------- Carga ----------------

    [RelayCommand]
    private async Task RefreshArenaBotProfilesAsync()
    {
        var keepId = SelectedArenaBotProfile?.ProfileId ?? 0;
        var (ok, err, data) = await Php.ListArenaBotProfilesAsync();
        if (!ok || data == null)
        {
            data?.Dispose();
            ArenaBotsStatus = "Falha ao carregar os perfis: " + err;
            StatusText = ArenaBotsStatus;
            return;
        }
        using (data)
        {
            var root = data.RootElement;
            ArenaBotClasses.Clear();
            if (root.TryGetProperty("classes", out var cls) && cls.ValueKind == JsonValueKind.Array)
            {
                foreach (var c in cls.EnumerateArray())
                    ArenaBotClasses.Add(new ArenaBotClassOption(TryGetIntProp(c, "class_id"), TryGetStringProp(c, "class_name")));
            }
            ArenaBotProfiles.Clear();
            if (!TryGetBoolProp(root, "has_tables"))
            {
                ArenaBotsStatus = "Tabelas de bots ausentes: rode create_arena_bots.sql.";
                StatusText = ArenaBotsStatus;
                return;
            }
            if (root.TryGetProperty("profiles", out var arr) && arr.ValueKind == JsonValueKind.Array)
            {
                foreach (var el in arr.EnumerateArray())
                    ArenaBotProfiles.Add(ParseArenaBotProfile(el));
            }
        }
        SelectedArenaBotProfile = ArenaBotProfiles.FirstOrDefault(p => p.ProfileId == keepId) ?? ArenaBotProfiles.FirstOrDefault();
        ArenaBotsStatus = $"{ArenaBotProfiles.Count} perfil(is), {ArenaBotProfiles.Sum(p => p.BotCount)} bot(s) no pool · {DateTime.Now:HH:mm:ss}";
        StatusText = ArenaBotsStatus;
    }

    private static ArenaBotProfileRow ParseArenaBotProfile(JsonElement el)
    {
        static string OneOf(string v, string def, params string[] allowed) => allowed.Contains(v) ? v : def;
        var row = new ArenaBotProfileRow
        {
            ProfileId = TryGetIntProp(el, "profile_id"),
            Name = TryGetStringProp(el, "name"),
            ClassId = Math.Max(1, TryGetIntProp(el, "class_id")),
            ClassName = TryGetStringProp(el, "class_name"),
            Enabled = TryGetBoolProp(el, "enabled"),
            NamePattern = TryGetStringProp(el, "name_pattern"),
            PoolTag = TryGetStringProp(el, "pool_tag") == "elite" ? "elite" : "",
            Difficulty = OneOf(TryGetStringProp(el, "difficulty"), "normal", "easy", "normal", "hard", "custom"),
            LevelMode = OneOf(TryGetStringProp(el, "level_mode"), "mirror", "mirror", "fixed"),
            FixedLevel = Math.Max(1, TryGetIntProp(el, "fixed_level")),
            LevelOffset = TryGetIntProp(el, "level_offset"),
            StatStr = TryGetIntProp(el, "stat_str"),
            StatDex = TryGetIntProp(el, "stat_dex"),
            StatInt = TryGetIntProp(el, "stat_int"),
            StatVit = TryGetIntProp(el, "stat_vit"),
            StatLuck = TryGetIntProp(el, "stat_luck"),
            ReactionMs = IntOr(el, "reaction_ms", 400),
            AimErrorDeg = TryGetDoubleProp(el, "aim_error_deg"),
            AimErrorUu = IntOr(el, "aim_error_uu", 60),
            DodgeChance = TryGetDoubleProp(el, "dodge_chance"),
            GuardChance = TryGetDoubleProp(el, "guard_chance"),
            ParryChance = TryGetDoubleProp(el, "parry_chance"),
            SkillUsageRate = TryGetDoubleProp(el, "skill_usage_rate"),
            FocusDiscipline = TryGetDoubleProp(el, "focus_discipline"),
            TargetPolicy = OneOf(TryGetStringProp(el, "target_policy"), "nearest", "nearest", "lowest_hp", "healer_first", "threat"),
            Role = OneOf(TryGetStringProp(el, "role"), "auto", "auto", "melee", "ranged", "support"),
            PreferredRange = TryGetIntProp(el, "preferred_range"),
            HealAllyBelowPct = IntOr(el, "heal_ally_below_pct", 50),
            BotCount = TryGetIntProp(el, "bot_count"),
        };
        if (el.TryGetProperty("kits", out var kits) && kits.ValueKind == JsonValueKind.Array)
        {
            foreach (var k in kits.EnumerateArray())
            {
                row.Kits.Add(new ArenaBotKitRow
                {
                    LevelMin = Math.Max(1, TryGetIntProp(k, "level_min")),
                    LevelMax = Math.Max(1, TryGetIntProp(k, "level_max")),
                    ItemTemplateId = TryGetIntProp(k, "item_template_id"),
                    ItemName = TryGetStringProp(k, "item_name"),
                    EquipmentSlot = TryGetStringProp(k, "equipment_slot"),
                    RefineLevel = TryGetIntProp(k, "refine_level"),
                });
            }
        }
        if (el.TryGetProperty("rules", out var rules) && rules.ValueKind == JsonValueKind.Array)
        {
            foreach (var r in rules.EnumerateArray())
            {
                row.Rules.Add(new ArenaBotRuleRow
                {
                    SkillId = TryGetIntProp(r, "skill_id"),
                    SkillName = TryGetStringProp(r, "skill_name"),
                    SkillRank = TryGetIntProp(r, "skill_rank"),
                    MinLevel = TryGetIntProp(r, "min_level"),
                    CondTargetHpBelow = TryGetIntProp(r, "cond_target_hp_below"),
                    CondSelfHpBelow = TryGetIntProp(r, "cond_self_hp_below"),
                    CondAllyHpBelow = TryGetIntProp(r, "cond_ally_hp_below"),
                    CondEnemiesInRadius = TryGetIntProp(r, "cond_enemies_in_radius"),
                    CondRadius = TryGetIntProp(r, "cond_radius"),
                    CondTargetCasting = TryGetBoolProp(r, "cond_target_casting"),
                    NotIfTargetHasBuff = TryGetStringProp(r, "not_if_target_has_buff"),
                    Enabled = TryGetBoolProp(r, "enabled"),
                });
            }
        }
        return row;
    }

    // ---------------- Perfil ----------------

    [RelayCommand]
    private void NewArenaBotProfile()
    {
        var cls = ArenaBotClasses.FirstOrDefault();
        var row = new ArenaBotProfileRow
        {
            ClassId = cls?.ClassId ?? 1,
            ClassName = cls?.ClassName ?? "",
            Name = cls != null ? $"{cls.ClassName} Normal" : "Novo perfil",
            StatVit = 30,
            StatLuck = 10,
        };
        ArenaBotProfiles.Add(row);
        SelectedArenaBotProfile = row;
        ArenaBotsStatus = "Perfil novo: escolha a classe, ajuste e clique em Salvar perfil.";
    }

    [RelayCommand]
    private void DuplicateArenaBotProfile()
    {
        var src = SelectedArenaBotProfile;
        if (src == null) return;
        var copy = new ArenaBotProfileRow
        {
            Name = (src.Name + " (cópia)").Length > 50 ? src.Name : src.Name + " (cópia)",
            ClassId = src.ClassId, ClassName = src.ClassName, Enabled = src.Enabled, NamePattern = "", PoolTag = src.PoolTag,
            Difficulty = src.Difficulty, LevelMode = src.LevelMode, FixedLevel = src.FixedLevel, LevelOffset = src.LevelOffset,
            StatStr = src.StatStr, StatDex = src.StatDex, StatInt = src.StatInt, StatVit = src.StatVit, StatLuck = src.StatLuck,
            ReactionMs = src.ReactionMs, AimErrorDeg = src.AimErrorDeg, AimErrorUu = src.AimErrorUu,
            DodgeChance = src.DodgeChance, GuardChance = src.GuardChance, ParryChance = src.ParryChance,
            SkillUsageRate = src.SkillUsageRate, FocusDiscipline = src.FocusDiscipline,
            TargetPolicy = src.TargetPolicy, Role = src.Role, PreferredRange = src.PreferredRange,
            HealAllyBelowPct = src.HealAllyBelowPct,
        };
        foreach (var k in src.Kits)
            copy.Kits.Add(new ArenaBotKitRow
            {
                LevelMin = k.LevelMin, LevelMax = k.LevelMax, ItemTemplateId = k.ItemTemplateId,
                ItemName = k.ItemName, EquipmentSlot = k.EquipmentSlot, RefineLevel = k.RefineLevel,
            });
        foreach (var r in src.Rules)
            copy.Rules.Add(new ArenaBotRuleRow
            {
                SkillId = r.SkillId, SkillName = r.SkillName, SkillRank = r.SkillRank, MinLevel = r.MinLevel,
                CondTargetHpBelow = r.CondTargetHpBelow, CondSelfHpBelow = r.CondSelfHpBelow,
                CondAllyHpBelow = r.CondAllyHpBelow, CondEnemiesInRadius = r.CondEnemiesInRadius,
                CondRadius = r.CondRadius, CondTargetCasting = r.CondTargetCasting,
                NotIfTargetHasBuff = r.NotIfTargetHasBuff, Enabled = r.Enabled,
            });
        ArenaBotProfiles.Add(copy);
        SelectedArenaBotProfile = copy;
        ArenaBotsStatus = "Cópia criada (ainda não salva).";
    }

    /// <summary>Predefinições: easy, normal e hard. Só mudam reação, mira, desvio, uso de skill, foco, guarda e parry.</summary>
    [RelayCommand]
    private void ApplyArenaBotPreset(string? preset)
    {
        var p = SelectedArenaBotProfile;
        if (p == null) return;
        (int reaction, double aimDeg, int aimUu, double dodge, double usage, double focus, double guard, double parry) v =
            preset switch
            {
                "easy" => (700, 18, 120, 0.10, 0.50, 0.30, 0.15, 0.05),
                "hard" => (200, 3, 20, 0.70, 1.00, 0.90, 0.75, 0.45),
                _ => (400, 9, 60, 0.35, 0.80, 0.60, 0.40, 0.20),
            };
        p.ReactionMs = v.reaction;
        p.AimErrorDeg = v.aimDeg;
        p.AimErrorUu = v.aimUu;
        p.DodgeChance = v.dodge;
        p.GuardChance = v.guard;
        p.ParryChance = v.parry;
        p.SkillUsageRate = v.usage;
        p.FocusDiscipline = v.focus;
        p.Difficulty = preset is "easy" or "hard" ? preset : "normal";
    }

    private static Dictionary<string, object?> BuildArenaBotProfilePayload(ArenaBotProfileRow p) => new()
    {
        ["profile_id"] = Math.Max(0, p.ProfileId),
        ["name"] = (p.Name ?? "").Trim(),
        ["class_id"] = Math.Max(1, p.ClassId),
        ["enabled"] = p.Enabled ? 1 : 0,
        ["name_pattern"] = (p.NamePattern ?? "").Trim(),
        ["pool_tag"] = p.PoolTag == "elite" ? "elite" : "",
        ["difficulty"] = p.Difficulty,
        ["level_mode"] = p.LevelMode == "fixed" ? "fixed" : "mirror",
        ["fixed_level"] = Math.Clamp(p.FixedLevel, 1, 200),
        ["level_offset"] = Math.Clamp(p.LevelOffset, -100, 100),
        ["stat_str"] = Math.Clamp(p.StatStr, 0, 100),
        ["stat_dex"] = Math.Clamp(p.StatDex, 0, 100),
        ["stat_int"] = Math.Clamp(p.StatInt, 0, 100),
        ["stat_vit"] = Math.Clamp(p.StatVit, 0, 100),
        ["stat_luck"] = Math.Clamp(p.StatLuck, 0, 100),
        ["reaction_ms"] = Math.Clamp(p.ReactionMs, 50, 3000),
        ["aim_error_deg"] = Math.Round(Math.Clamp(p.AimErrorDeg, 0, 45), 2),
        ["aim_error_uu"] = Math.Clamp(p.AimErrorUu, 0, 600),
        ["dodge_chance"] = Math.Round(Math.Clamp(p.DodgeChance, 0, 1), 3),
        ["guard_chance"] = Math.Round(Math.Clamp(p.GuardChance, 0, 1), 3),
        ["parry_chance"] = Math.Round(Math.Clamp(p.ParryChance, 0, 1), 3),
        ["skill_usage_rate"] = Math.Round(Math.Clamp(p.SkillUsageRate, 0, 1), 3),
        ["focus_discipline"] = Math.Round(Math.Clamp(p.FocusDiscipline, 0, 1), 3),
        ["target_policy"] = p.TargetPolicy,
        ["role"] = p.Role,
        ["preferred_range"] = Math.Clamp(p.PreferredRange, 0, 5000),
        ["heal_ally_below_pct"] = Math.Clamp(p.HealAllyBelowPct, 0, 100),
    };

    [RelayCommand]
    private async Task SaveArenaBotProfileAsync()
    {
        var p = SelectedArenaBotProfile;
        if (p == null)
        {
            MessageBox.Show("Selecione ou crie um perfil.", "Bots da arena");
            return;
        }
        var kits = p.Kits.Where(k => k.ItemTemplateId > 0).Select(k => (IDictionary<string, object?>)new Dictionary<string, object?>
        {
            ["level_min"] = Math.Max(1, k.LevelMin),
            ["level_max"] = Math.Max(Math.Max(1, k.LevelMin), k.LevelMax),
            ["item_template_id"] = k.ItemTemplateId,
            ["refine_level"] = Math.Clamp(k.RefineLevel, 0, 12),
        }).ToList();
        // Ordem da lista = prioridade (10, 20, 30...): a de cima tenta primeiro.
        var rules = p.Rules.Where(r => r.SkillId > 0).Select((r, i) => (IDictionary<string, object?>)new Dictionary<string, object?>
        {
            ["priority"] = (i + 1) * 10,
            ["skill_id"] = r.SkillId,
            ["skill_rank"] = Math.Clamp(r.SkillRank, 0, 255),
            ["min_level"] = Math.Clamp(r.MinLevel, 0, 1000),
            ["cond_target_hp_below"] = Math.Clamp(r.CondTargetHpBelow, 0, 100),
            ["cond_self_hp_below"] = Math.Clamp(r.CondSelfHpBelow, 0, 100),
            ["cond_ally_hp_below"] = Math.Clamp(r.CondAllyHpBelow, 0, 100),
            ["cond_enemies_in_radius"] = Math.Clamp(r.CondEnemiesInRadius, 0, 10),
            ["cond_radius"] = Math.Clamp(r.CondRadius, 0, 10000),
            ["cond_target_casting"] = r.CondTargetCasting ? 1 : 0,
            ["not_if_target_has_buff"] = (r.NotIfTargetHasBuff ?? "").Trim(),
            ["enabled"] = r.Enabled ? 1 : 0,
        }).ToList();
        var (ok, err, data) = await Php.SaveArenaBotProfileAsync(BuildArenaBotProfilePayload(p), kits, rules);
        var newId = data != null ? TryGetIntProp(data.RootElement, "profile_id") : 0;
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao salvar o perfil");
            ArenaBotsStatus = "Falha ao salvar: " + err;
            StatusText = ArenaBotsStatus;
            return;
        }
        if (newId > 0) p.ProfileId = newId;
        Audit.Log(AppConfig.Instance.AdminUsername, "save_arena_bot_profile",
            $"id={p.ProfileId};class={p.ClassId};kits={kits.Count};rules={rules.Count}");
        var reload = await ReloadZonesAfterEditAsync("reload_arena");
        await RefreshArenaBotProfilesAsync();
        ArenaBotsStatus = $"Perfil #{p.ProfileId} salvo {DateTime.Now:HH:mm:ss}. Vale na próxima reserva de bot. {reload}";
        StatusText = ArenaBotsStatus;
    }

    [RelayCommand]
    private async Task DeleteArenaBotProfileAsync()
    {
        var p = SelectedArenaBotProfile;
        if (p == null) return;
        if (p.ProfileId <= 0)
        {
            ArenaBotProfiles.Remove(p);
            SelectedArenaBotProfile = ArenaBotProfiles.FirstOrDefault();
            return;
        }
        if (MessageBox.Show($"Excluir o perfil #{p.ProfileId} ({p.Name})?\nKits e regras dele também saem.",
                "Excluir perfil", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
            return;
        var (ok, err, data) = await Php.DeleteArenaBotProfileAsync(p.ProfileId);
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao excluir o perfil");
            ArenaBotsStatus = "Falha ao excluir: " + err;
            StatusText = ArenaBotsStatus;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "delete_arena_bot_profile", $"id={p.ProfileId}");
        var reload = await ReloadZonesAfterEditAsync("reload_arena");
        await RefreshArenaBotProfilesAsync();
        ArenaBotsStatus = $"Perfil excluído. {reload}";
        StatusText = ArenaBotsStatus;
    }

    // ---------------- Kit e regras ----------------

    [RelayCommand]
    private void AddArenaBotKit()
    {
        var p = SelectedArenaBotProfile;
        if (p == null) return;
        var row = new ArenaBotKitRow { LevelMin = 1, LevelMax = 999 };
        p.Kits.Add(row);
        SelectedArenaBotKit = row;
    }

    [RelayCommand]
    private void RemoveArenaBotKit()
    {
        if (SelectedArenaBotProfile == null || SelectedArenaBotKit == null) return;
        SelectedArenaBotProfile.Kits.Remove(SelectedArenaBotKit);
        SelectedArenaBotKit = null;
    }

    [RelayCommand]
    private void AddArenaBotRule()
    {
        var p = SelectedArenaBotProfile;
        if (p == null) return;
        var row = new ArenaBotRuleRow();
        p.Rules.Add(row);
        SelectedArenaBotRule = row;
    }

    [RelayCommand]
    private void RemoveArenaBotRule()
    {
        if (SelectedArenaBotProfile == null || SelectedArenaBotRule == null) return;
        SelectedArenaBotProfile.Rules.Remove(SelectedArenaBotRule);
        SelectedArenaBotRule = null;
    }

    [RelayCommand]
    private void MoveArenaBotRuleUp() => MoveArenaBotRule(-1);

    [RelayCommand]
    private void MoveArenaBotRuleDown() => MoveArenaBotRule(+1);

    private void MoveArenaBotRule(int delta)
    {
        var p = SelectedArenaBotProfile;
        var r = SelectedArenaBotRule;
        if (p == null || r == null) return;
        var i = p.Rules.IndexOf(r);
        var j = i + delta;
        if (i < 0 || j < 0 || j >= p.Rules.Count) return;
        p.Rules.Move(i, j);
        SelectedArenaBotRule = r;
    }

    // ---------------- Gerar bots e pool ----------------

    [RelayCommand]
    private async Task GenerateArenaBotsAsync()
    {
        var p = SelectedArenaBotProfile;
        if (p == null || p.ProfileId <= 0)
        {
            MessageBox.Show("Salve o perfil antes de gerar bots.", "Bots da arena");
            return;
        }
        var count = Math.Clamp(ArenaBotGenerateCount, 1, 50);
        if (MessageBox.Show($"Criar {count} personagem(ns) bot da classe {p.ClassName} para o perfil #{p.ProfileId}?",
                "Gerar bots", MessageBoxButton.YesNo, MessageBoxImage.Question) != MessageBoxResult.Yes)
            return;
        var (ok, err, data) = await Php.GenerateArenaBotsAsync(p.ProfileId, count);
        var names = new List<string>();
        if (data != null && data.RootElement.TryGetProperty("bots", out var arr) && arr.ValueKind == JsonValueKind.Array)
            names.AddRange(arr.EnumerateArray().Select(b => TryGetStringProp(b, "name")));
        data?.Dispose();
        if (!ok)
        {
            MessageBox.Show(err, "Erro ao gerar bots");
            ArenaBotsStatus = "Falha ao gerar: " + err;
            StatusText = ArenaBotsStatus;
            return;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "generate_arena_bots", $"profile={p.ProfileId};count={names.Count}");
        var reload = await ReloadZonesAfterEditAsync("reload_arena");
        await RefreshArenaBotProfilesAsync();
        var shown = names.Count > 4 ? $"{names[0]} … {names[^1]}" : string.Join(", ", names);
        ArenaBotsStatus = $"{names.Count} bot(s) criado(s): {shown}. {reload}";
        StatusText = ArenaBotsStatus;
    }

    /// <summary>arena_bots_status em cada zone autenticada (o pool só existe no servidor de arena).</summary>
    [RelayCommand]
    private async Task RefreshArenaBotPoolAsync()
    {
        var zones = GetAuthenticatedZoneServices();
        if (zones.Count == 0)
        {
            ArenaBotPoolText = "Nenhuma zone autenticada no AdminHub.";
            return;
        }
        var lines = new List<string>();
        foreach (var z in zones)
        {
            var (got, resp) = await AdminHub.SendCommandAndWaitAsync(z, "arena_bots_status", null, 5000);
            if (!got || resp == null || !resp.Value.TryGetProperty("data", out var d)
                || !d.TryGetProperty("bots", out var b) || b.ValueKind != JsonValueKind.Object)
            {
                lines.Add($"{z}: sem resposta");
                continue;
            }
            if (!TryGetBoolProp(b, "tables_ready"))
            {
                lines.Add($"{z}: sem tabelas de bot");
                continue;
            }
            var byClass = new List<string>();
            if (b.TryGetProperty("by_class", out var bc) && bc.ValueKind == JsonValueKind.Array)
            {
                foreach (var c in bc.EnumerateArray())
                {
                    var id = TryGetIntProp(c, "class_id");
                    var name = ArenaBotClasses.FirstOrDefault(x => x.ClassId == id)?.ClassName ?? $"classe {id}";
                    byClass.Add($"{name} {TryGetIntProp(c, "free")} livre(s)/{TryGetIntProp(c, "in_use")} em uso");
                }
            }
            lines.Add($"{z}: {TryGetIntProp(b, "total")} bot(s), {TryGetIntProp(b, "in_use")} em uso, "
                      + $"{TryGetIntProp(b, "profiles")} perfil(is)" + (byClass.Count > 0 ? " · " + string.Join(" · ", byClass) : ""));
        }
        ArenaBotPoolText = string.Join(Environment.NewLine, lines);
    }
}
