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

/// <summary>Estados de animação do template de NPC (anim_states_json) ↔ campos do formulário.</summary>
public partial class MainViewModel
{
    private static string TryGetAnimStatesJsonRaw(JsonElement obj)
    {
        if (!obj.TryGetProperty("anim_states_json", out var v)) return "";
        return v.ValueKind switch
        {
            JsonValueKind.String => v.GetString() ?? "",
            JsonValueKind.Object or JsonValueKind.Array => v.GetRawText(),
            JsonValueKind.Null => "",
            _ => ""
        };
    }

    private static List<string> SplitAnimPathCsv(string? csv)
    {
        var list = new List<string>();
        if (string.IsNullOrWhiteSpace(csv)) return list;
        foreach (var part in csv.Replace('\n', ';').Replace('\r', ';').Split(';', StringSplitOptions.RemoveEmptyEntries))
        {
            var t = part.Trim();
            if (!string.IsNullOrEmpty(t)) list.Add(t);
        }
        return list;
    }

    private static string JoinAnimPathCsv(IEnumerable<string>? paths) =>
        paths == null ? "" : string.Join(";", paths.Where(p => !string.IsNullOrWhiteSpace(p)).Select(p => p.Trim()));

    private object? BuildAnimStatesJsonObject()
    {
        var attacks = SplitAnimPathCsv(NewNpcAnimAttacksCsv);
        var hits = SplitAnimPathCsv(NewNpcAnimHitsCsv);
        var death = (NewNpcAnimDeathPath ?? "").Trim();
        var skill = (NewNpcAnimSkillPath ?? "").Trim();
        var idle = (NewNpcAnimIdlePath ?? "").Trim();
        var walk = (NewNpcAnimWalkPath ?? "").Trim();
        var walkFwd = (NewNpcAnimWalkFwdPath ?? "").Trim();
        var walkBwd = (NewNpcAnimWalkBwdPath ?? "").Trim();
        var walkLeft = (NewNpcAnimWalkLeftPath ?? "").Trim();
        var walkRight = (NewNpcAnimWalkRightPath ?? "").Trim();
        var runFwd = (NewNpcAnimRunFwdPath ?? "").Trim();
        var runBwd = (NewNpcAnimRunBwdPath ?? "").Trim();
        var runLeft = (NewNpcAnimRunLeftPath ?? "").Trim();
        var runRight = (NewNpcAnimRunRightPath ?? "").Trim();
        var casts = SplitAnimPathCsv(NewNpcAnimCastsCsv);
        var buffs = SplitAnimPathCsv(NewNpcAnimBuffsCsv);
        if (attacks.Count == 0 && hits.Count == 0 && death.Length == 0 && skill.Length == 0
            && idle.Length == 0 && walk.Length == 0
            && walkFwd.Length == 0 && walkBwd.Length == 0 && walkLeft.Length == 0 && walkRight.Length == 0
            && runFwd.Length == 0 && runBwd.Length == 0 && runLeft.Length == 0 && runRight.Length == 0
            && casts.Count == 0 && buffs.Count == 0)
        {
            return null;
        }

        var root = new JsonObject();
        if (attacks.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in attacks) arr.Add(p);
            root["attacks"] = arr;
        }
        if (hits.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in hits) arr.Add(p);
            root["hits"] = arr;
        }
        if (death.Length > 0) root["death"] = death;
        if (skill.Length > 0) root["skill"] = skill;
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
        if (casts.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in casts) arr.Add(p);
            root["casts"] = arr;
        }
        if (buffs.Count > 0)
        {
            var arr = new JsonArray();
            foreach (var p in buffs) arr.Add(p);
            root["buffs"] = arr;
        }
        if (death.Length > 0 || NewNpcAnimDeathMs > 0)
        {
            root["death_ms"] = NewNpcAnimDeathMs <= 0 ? 1500 : NewNpcAnimDeathMs;
        }
        return root;
    }

    private void ApplyAnimStatesJsonToForm(string? json)
    {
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
        if (string.IsNullOrWhiteSpace(json)) return;
        try
        {
            using var doc = JsonDocument.Parse(json);
            var root = doc.RootElement;
            NewNpcAnimAttacksCsv = JoinAnimPathCsv(ReadAnimPathList(root, "attacks", "attack"));
            NewNpcAnimHitsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "hits", "hit"));
            NewNpcAnimDeathPath = ReadAnimPathScalar(root, "death");
            NewNpcAnimSkillPath = ReadAnimPathScalar(root, "skill");
            NewNpcAnimIdlePath = ReadAnimPathScalar(root, "idle");
            ReadDirPaths(root, "walk", out var wFwd, out var wBwd, out var wLeft, out var wRight, out var wLegacy);
            NewNpcAnimWalkPath = wLegacy;
            NewNpcAnimWalkFwdPath = wFwd;
            NewNpcAnimWalkBwdPath = wBwd;
            NewNpcAnimWalkLeftPath = wLeft;
            NewNpcAnimWalkRightPath = wRight;
            ReadDirPaths(root, "run", out var rFwd, out var rBwd, out var rLeft, out var rRight, out _);
            NewNpcAnimRunFwdPath = rFwd;
            NewNpcAnimRunBwdPath = rBwd;
            NewNpcAnimRunLeftPath = rLeft;
            NewNpcAnimRunRightPath = rRight;
            NewNpcAnimCastsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "casts", "cast"));
            NewNpcAnimBuffsCsv = JoinAnimPathCsv(ReadAnimPathList(root, "buffs", "buff"));
            if (root.TryGetProperty("death_ms", out var ms))
            {
                if (ms.ValueKind == JsonValueKind.Number && ms.TryGetInt32(out var n) && n > 0)
                    NewNpcAnimDeathMs = n;
                else if (ms.ValueKind == JsonValueKind.String && int.TryParse(ms.GetString(), out var ns) && ns > 0)
                    NewNpcAnimDeathMs = ns;
            }
        }
        catch
        {
            // ignore invalid JSON from DB
        }
    }

    private static List<string> ReadAnimPathList(JsonElement root, string pluralKey, string singularKey)
    {
        var list = new List<string>();
        if (root.TryGetProperty(pluralKey, out var arr) && arr.ValueKind == JsonValueKind.Array)
        {
            foreach (var el in arr.EnumerateArray())
            {
                if (el.ValueKind == JsonValueKind.String)
                {
                    var s = (el.GetString() ?? "").Trim();
                    if (s.Length > 0) list.Add(s);
                }
            }
            return list;
        }
        var one = ReadAnimPathScalar(root, singularKey);
        if (one.Length > 0) list.Add(one);
        return list;
    }

    private static void ReadDirPaths(JsonElement root, string key,
        out string fwd, out string bwd, out string left, out string right, out string legacy)
    {
        fwd = bwd = left = right = legacy = "";
        if (!root.TryGetProperty(key, out var node)) return;
        if (node.ValueKind == JsonValueKind.String)
        {
            legacy = (node.GetString() ?? "").Trim();
            fwd = legacy;
            return;
        }
        if (node.ValueKind != JsonValueKind.Object) return;
        string Pick(params string[] keys)
        {
            foreach (var k in keys)
            {
                if (node.TryGetProperty(k, out var el) && el.ValueKind == JsonValueKind.String)
                {
                    var s = (el.GetString() ?? "").Trim();
                    if (s.Length > 0) return s;
                }
            }
            return "";
        }
        fwd = Pick("fwd", "f", "forward");
        bwd = Pick("bwd", "b", "back", "backward");
        left = Pick("left", "l");
        right = Pick("right", "r");
        legacy = fwd;
    }

    private static string ReadAnimPathScalar(JsonElement root, string key)
    {
        if (!root.TryGetProperty(key, out var v) || v.ValueKind != JsonValueKind.String) return "";
        return (v.GetString() ?? "").Trim();
    }
}
