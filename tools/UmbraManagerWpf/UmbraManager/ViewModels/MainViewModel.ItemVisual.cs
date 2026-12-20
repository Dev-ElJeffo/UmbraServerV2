using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json.Nodes;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;

namespace UmbraManager.ViewModels;

/// <summary>
/// Editor de peças visuais do item (visual_meshes_json): lista padrão + override por classe.
/// Um item pode ter várias peças no mesmo slot (até 6), ex.: peitoral = parte de cima + de baixo.
/// </summary>
public partial class MainViewModel
{
    public const int MaxVisualPartsPerSlot = 6;

    /// <summary>Limite do path do material no opcode 117 (bytes).</summary>
    public const int MaxVisualMaterialPathBytes = 256;

    /// <summary>Slots com mesh visual no cliente (valor gravado + rótulo).</summary>
    public IReadOnlyList<ItemSlotOption> ItemVisualSlotOptions { get; } = new[]
    {
        new ItemSlotOption("head", "Elmo"),
        new ItemSlotOption("chest", "Peitoral"),
        new ItemSlotOption("hands", "Luvas"),
        new ItemSlotOption("feet", "Botas"),
        new ItemSlotOption("legs", "Pernas"),
        new ItemSlotOption("main_hand", "Mão principal"),
        new ItemSlotOption("off_hand", "Mão secundária"),
    };

    private HashSet<string> ValidVisualSlots =>
        ItemVisualSlotOptions.Select(o => o.Value).ToHashSet(StringComparer.OrdinalIgnoreCase);

    public ObservableCollection<ItemVisualMeshRow> ItemDefaultVisualMeshes { get; } = new();
    public ObservableCollection<ItemVisualMeshRow> ItemClassVisualMeshes { get; } = new();

    /// <summary>Classes no combo do override, com "(N peças)" quando já têm override.</summary>
    public ObservableCollection<VisualOverrideClassOption> VisualOverrideClassOptions { get; } = new();

    [ObservableProperty] private int _selectedVisualOverrideClassId;

    private readonly Dictionary<int, List<ItemVisualMeshRow>> _itemClassVisualOverrides = new();

    partial void OnSelectedVisualOverrideClassIdChanged(int oldValue, int newValue)
    {
        if (oldValue > 0)
        {
            StoreClassOverride(oldValue);
        }
        LoadClassVisualMeshesForSelection(newValue);
    }

    /// <summary>Slot padrão de uma peça nova: o slot do item (se tiver visual), senão Peitoral.</summary>
    private string DefaultPartSlot() =>
        ValidVisualSlots.Contains(NewItemSlot ?? "") ? NewItemSlot! : "chest";

    [RelayCommand]
    private void AddDefaultVisualMeshRow()
    {
        ItemDefaultVisualMeshes.Add(new ItemVisualMeshRow { Slot = DefaultPartSlot() });
    }

    [RelayCommand]
    private void RemoveDefaultVisualMeshRow(ItemVisualMeshRow? row)
    {
        if (row != null) ItemDefaultVisualMeshes.Remove(row);
    }

    [RelayCommand]
    private void AddClassVisualMeshRow()
    {
        if (SelectedVisualOverrideClassId <= 0)
        {
            MessageBox.Show("Selecione uma classe para o override visual.", "Validação");
            return;
        }
        ItemClassVisualMeshes.Add(new ItemVisualMeshRow { Slot = DefaultPartSlot() });
        StoreClassOverride(SelectedVisualOverrideClassId);
    }

    [RelayCommand]
    private void RemoveClassVisualMeshRow(ItemVisualMeshRow? row)
    {
        if (row == null) return;
        ItemClassVisualMeshes.Remove(row);
        StoreClassOverride(SelectedVisualOverrideClassId);
    }

    /// <summary>Copia as peças padrão para o override da classe selecionada (para ajustar só o que muda).</summary>
    [RelayCommand]
    private void CopyDefaultVisualToClass()
    {
        if (SelectedVisualOverrideClassId <= 0)
        {
            MessageBox.Show("Selecione uma classe para o override visual.", "Validação");
            return;
        }
        if (ItemClassVisualMeshes.Count > 0 &&
            MessageBox.Show("Substituir as peças desta classe pelas peças padrão?", "Copiar do padrão",
                MessageBoxButton.YesNo) != MessageBoxResult.Yes)
        {
            return;
        }
        ItemClassVisualMeshes.Clear();
        foreach (var r in ItemDefaultVisualMeshes) ItemClassVisualMeshes.Add(r.Clone());
        StoreClassOverride(SelectedVisualOverrideClassId);
    }

    /// <summary>Remove o override da classe selecionada (ela volta a usar as peças padrão).</summary>
    [RelayCommand]
    private void ClearClassVisualOverride()
    {
        if (SelectedVisualOverrideClassId <= 0) return;
        ItemClassVisualMeshes.Clear();
        _itemClassVisualOverrides.Remove(SelectedVisualOverrideClassId);
        RefreshVisualOverrideClassOptions();
    }

    private void StoreClassOverride(int classId)
    {
        if (classId <= 0) return;
        if (ItemClassVisualMeshes.Count == 0)
        {
            _itemClassVisualOverrides.Remove(classId);
        }
        else
        {
            _itemClassVisualOverrides[classId] = ItemClassVisualMeshes.Select(r => r.Clone()).ToList();
        }
        RefreshVisualOverrideClassOptions();
    }

    private void RefreshVisualOverrideClassOptions()
    {
        string LabelFor(ClassRow c)
        {
            var n = _itemClassVisualOverrides.TryGetValue(c.ClassId, out var rows) ? rows.Count : 0;
            return n > 0 ? $"{c.ClassName} ({n} peça{(n > 1 ? "s" : "")})" : c.ClassName;
        }

        // Mesma lista de classes: só atualiza os rótulos (recriar a lista faria o combo perder a seleção).
        if (VisualOverrideClassOptions.Select(o => o.ClassId).SequenceEqual(GameClasses.Select(c => c.ClassId)))
        {
            for (var i = 0; i < GameClasses.Count; i++)
            {
                VisualOverrideClassOptions[i].Label = LabelFor(GameClasses[i]);
            }
            return;
        }
        VisualOverrideClassOptions.Clear();
        foreach (var c in GameClasses)
        {
            VisualOverrideClassOptions.Add(new VisualOverrideClassOption(c.ClassId, LabelFor(c)));
        }
    }

    private static Dictionary<string, object> VisualRowToDict(ItemVisualMeshRow r)
    {
        var d = new Dictionary<string, object>
        {
            ["slot"] = r.Slot,
            ["path"] = NormalizeAssetPath(r.Path)
        };
        var material = NormalizeAssetPath(r.Material);
        if (material.Length > 0) d["material"] = material;
        if (r.HideHair && r.IsHelmet) d["hide_hair"] = true;
        var hide = r.HideBodySlots;
        if (!string.IsNullOrEmpty(hide)) d["hide_body_slots"] = hide;
        if (!string.IsNullOrWhiteSpace(r.Part)) d["part"] = r.Part.Trim();
        return d;
    }

    /// <summary>
    /// "/Game/X/SK_A" → "/Game/X/SK_A.SK_A" (formato de objeto que o UE carrega). Aceita também o texto do
    /// "Copy Reference" do editor: "/Script/Engine.MaterialInstanceConstant'/Game/X/MI_A.MI_A'".
    /// </summary>
    public static string NormalizeAssetPath(string? raw)
    {
        var p = (raw ?? "").Trim().Trim('"', '\'');
        var quote = p.IndexOf('\'');
        if (quote >= 0) p = p[(quote + 1)..].Trim('"', '\'');
        if (p.Length == 0) return p;
        var lastSlash = p.LastIndexOf('/');
        var name = lastSlash >= 0 ? p[(lastSlash + 1)..] : p;
        return name.Contains('.') ? p : $"{p}.{name}";
    }

    private static ItemVisualMeshRow ParseVisualRow(JsonObject obj)
    {
        var slot = obj["slot"]?.GetValue<string>() ?? obj["equipment_slot"]?.GetValue<string>() ?? "chest";
        var path = obj["path"]?.GetValue<string>() ?? obj["skeletal_mesh_path"]?.GetValue<string>() ?? "";
        var hideHair = false;
        if (obj["hide_hair"] is JsonValue hv)
        {
            try { hideHair = hv.GetValue<bool>(); }
            catch
            {
                try { hideHair = hv.GetValue<int>() != 0; }
                catch { /* ignore */ }
            }
        }
        var hideBody = "";
        if (obj["hide_body_slots"] is JsonValue hb)
        {
            try { hideBody = hb.GetValue<string>(); }
            catch { /* ignore */ }
        }
        var material = "";
        if (obj["material"] is JsonValue mv)
        {
            try { material = mv.GetValue<string>(); }
            catch { /* ignore */ }
        }
        var part = "";
        if (obj["part"] is JsonValue pv)
        {
            try { part = pv.GetValue<string>(); }
            catch { /* ignore */ }
        }
        return new ItemVisualMeshRow
        {
            Slot = slot, Path = path, Material = material, HideHair = hideHair, HideBodySlots = hideBody, Part = part
        };
    }

    private void ClearItemVisualMeshEditor()
    {
        ItemDefaultVisualMeshes.Clear();
        ItemClassVisualMeshes.Clear();
        _itemClassVisualOverrides.Clear();
        RefreshVisualOverrideClassOptions();
        SelectedVisualOverrideClassId = GameClasses.FirstOrDefault()?.ClassId ?? 0;
    }

    private void LoadClassVisualMeshesForSelection(int classId)
    {
        ItemClassVisualMeshes.Clear();
        if (classId <= 0) return;
        if (!_itemClassVisualOverrides.TryGetValue(classId, out var rows)) return;
        foreach (var row in rows)
        {
            ItemClassVisualMeshes.Add(row.Clone());
        }
    }

    private void LoadItemVisualMeshesFromJson(string? json)
    {
        ClearItemVisualMeshEditor();
        if (string.IsNullOrWhiteSpace(json)) return;

        try
        {
            var root = JsonNode.Parse(json)?.AsObject();
            if (root == null) return;

            if (root["default"] is JsonArray defaultArr)
            {
                foreach (var node in defaultArr)
                {
                    if (node is not JsonObject obj) continue;
                    var row = ParseVisualRow(obj);
                    if (string.IsNullOrWhiteSpace(row.Path)) continue;
                    ItemDefaultVisualMeshes.Add(row);
                }
            }

            if (root["by_class"] is JsonObject byClass)
            {
                foreach (var kv in byClass)
                {
                    if (!int.TryParse(kv.Key, out var classId) || classId <= 0) continue;
                    if (kv.Value is not JsonArray arr) continue;
                    var list = new List<ItemVisualMeshRow>();
                    foreach (var node in arr)
                    {
                        if (node is not JsonObject obj) continue;
                        var row = ParseVisualRow(obj);
                        if (string.IsNullOrWhiteSpace(row.Path)) continue;
                        list.Add(row);
                    }
                    if (list.Count > 0) _itemClassVisualOverrides[classId] = list;
                }
            }

            RefreshVisualOverrideClassOptions();
            LoadClassVisualMeshesForSelection(SelectedVisualOverrideClassId);
        }
        catch (Exception ex)
        {
            MessageBox.Show($"visual_meshes_json inválido: {ex.Message}", "Aviso");
        }
    }

    /// <summary>
    /// Confere as peças antes de salvar. Retorna a mensagem de erro (bloqueia) ou null;
    /// avisos (path duplicado) só aparecem no StatusText.
    /// </summary>
    private string? ValidateVisualParts()
    {
        StoreClassOverride(SelectedVisualOverrideClassId);
        var groups = new List<(string Label, IEnumerable<ItemVisualMeshRow> Rows)>
        {
            ("padrão", ItemDefaultVisualMeshes)
        };
        foreach (var kv in _itemClassVisualOverrides)
        {
            var name = GameClasses.FirstOrDefault(c => c.ClassId == kv.Key)?.ClassName ?? $"classe {kv.Key}";
            groups.Add((name, kv.Value));
        }

        var warnings = new List<string>();
        foreach (var (label, rows) in groups)
        {
            var filled = rows.Where(r => !string.IsNullOrWhiteSpace(r.Path)).ToList();
            foreach (var g in filled.GroupBy(r => r.Slot))
            {
                if (g.Count() > MaxVisualPartsPerSlot)
                {
                    return $"Peças {label}: o slot '{g.Key}' tem {g.Count()} peças (máximo {MaxVisualPartsPerSlot}).";
                }
            }
            foreach (var r in filled)
            {
                if (!NormalizeAssetPath(r.Path).StartsWith("/Game/", StringComparison.OrdinalIgnoreCase))
                {
                    return $"Peças {label}: path inválido '{r.Path}' (precisa começar com /Game/).";
                }
                var material = NormalizeAssetPath(r.Material);
                if (material.Length == 0) continue;
                if (!System.Text.RegularExpressions.Regex.IsMatch(material, @"^/Game/[A-Za-z0-9_/\-]+\.[A-Za-z0-9_\-]+$"))
                {
                    return $"Peças {label}: material inválido '{r.Material}' (use /Game/.../MI_Nome, sem espaço ou acento).";
                }
                if (System.Text.Encoding.UTF8.GetByteCount(material) > MaxVisualMaterialPathBytes)
                {
                    return $"Peças {label}: o path do material passa de {MaxVisualMaterialPathBytes} caracteres.";
                }
            }
            foreach (var d in filled.GroupBy(r => NormalizeAssetPath(r.Path), StringComparer.OrdinalIgnoreCase)
                         .Where(g => g.Count() > 1))
            {
                warnings.Add($"{label}: peça repetida {d.Key}");
            }
        }
        if (warnings.Count > 0)
        {
            StatusText = "Aviso — " + string.Join("; ", warnings);
        }
        return null;
    }

    private object? BuildVisualMeshesPayload()
    {
        var valid = ValidVisualSlots;

        var defaultEntries = ItemDefaultVisualMeshes
            .Where(r => !string.IsNullOrWhiteSpace(r.Path) && valid.Contains(r.Slot))
            .Select(VisualRowToDict)
            .ToList();

        StoreClassOverride(SelectedVisualOverrideClassId);

        var byClass = new Dictionary<string, object>();
        foreach (var kv in _itemClassVisualOverrides.OrderBy(k => k.Key))
        {
            var entries = kv.Value
                .Where(r => !string.IsNullOrWhiteSpace(r.Path) && valid.Contains(r.Slot))
                .Select(VisualRowToDict)
                .ToList();
            if (entries.Count > 0) byClass[kv.Key.ToString()] = entries;
        }

        if (EditingItemId > 0 || defaultEntries.Count > 0 || byClass.Count > 0)
        {
            return new Dictionary<string, object>
            {
                ["default"] = defaultEntries,
                ["by_class"] = byClass
            };
        }

        return null;
    }

    private void SeedDefaultVisualFromLegacyPath()
    {
        if (ItemDefaultVisualMeshes.Count > 0) return;
        if (string.IsNullOrWhiteSpace(NewItemSkeletalMeshPath)) return;
        var slot = DefaultPartSlot();
        ItemDefaultVisualMeshes.Add(new ItemVisualMeshRow { Slot = slot, Path = NewItemSkeletalMeshPath.Trim() });
    }
}
