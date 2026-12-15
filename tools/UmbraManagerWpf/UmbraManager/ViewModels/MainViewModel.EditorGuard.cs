using System.Globalization;
using System.Reflection;
using System.Text.Json;
using System.Windows;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Proteção contra perder alterações não salvas, um snapshot por editor.
/// Cada editor é descrito pelos prefixos das suas propriedades de formulário ([ObservableProperty]);
/// os valores são lidos por reflexão, então campo novo com o mesmo prefixo entra sozinho.
/// Fluxo: ConfirmDiscardChanges(chave) antes de carregar/limpar o form; MarkEditorClean(chave) depois
/// de carregar ou salvar (ou "using var _ = EditorLoadScope(chave)" no início do método de carga).
/// </summary>
public partial class MainViewModel
{
    private sealed record EditorTrack(string Title, string[] Prefixes, Func<MainViewModel, object?>? Extra = null);

    private static readonly Dictionary<string, EditorTrack> EditorTracks = new()
    {
        ["item"] = new("Item", new[] { "EditingItemId", "NewItem" },
            vm => new object?[]
            {
                StructuredJsonSerializer.SerializeItemStats(vm.ItemStatFields),
                vm.BuildVisualMeshesPayload(),
                vm.BuildAllowedClassIdsPayload(),
            }),
        ["skill"] = new("Skill", new[] { "EditingSkillId", "SkillForm" },
            vm => new object?[]
            {
                StructuredJsonSerializer.SerializeEffects(vm.SkillFormEffects),
                vm.SkillRankScalings,
            }),
        ["npcskill"] = new("Skill de mob", new[] { "EditingNpcSkillId", "NpcSkillForm" },
            vm => StructuredJsonSerializer.SerializeEffects(vm.NpcSkillFormEffects)),
        ["npc"] = new("Template de NPC", new[] { "EditingNpcTemplateId", "NewNpc" }),
        ["class"] = new("Classe", new[] { "EditingClassId", "ClassForm", "ClassAnim" }),
        ["craft"] = new("Receita de craft", new[] { "EditingCraftRecipeId", "CraftForm" },
            vm => vm.BuildCraftIngredientsPayload()),
        ["companion"] = new("Companheiro", new[] { "EditingCompanionId", "CompanionForm" }),
        ["guildmission"] = new("Missão de guilda", new[] { "EditingGuildMissionId", "GuildMissionForm" }),
        ["instance"] = new("Instância", new[] { "EditingInstanceTemplateId", "InstanceForm" }),
        ["appearance"] = new("Parte de aparência", new[] { "EditingAppearancePartId", "AppearancePartForm" }),
        ["vendorstock"] = new("Estoque do vendedor", new[] { "EditingVendorStockId", "VendorStock" }),
        ["quest"] = new("Quest", new[] { "EditingQuestId", "Quest" }),
    };

    private static readonly Dictionary<string, PropertyInfo[]> EditorPropsCache = new();
    private readonly Dictionary<string, string> _editorSnapshots = new();

    /// <summary>Algum editor tem alteração não salva (usado pelo fechamento da janela e pelos VMs de domínio).</summary>
    public bool IsEditorDirty => EditorTracks.Keys.Any(IsEditorKeyDirty);

    public IReadOnlyList<string> DirtyEditorTitles() =>
        EditorTracks.Where(kv => IsEditorKeyDirty(kv.Key)).Select(kv => kv.Value.Title).ToList();

    public bool IsEditorKeyDirty(string editor) =>
        _editorSnapshots.TryGetValue(editor, out var snap) && snap != CaptureEditorSnapshot(editor);

    public bool ConfirmDiscardChanges(string editor)
    {
        if (!IsEditorKeyDirty(editor)) return true;
        var title = EditorTracks.TryGetValue(editor, out var t) ? t.Title : editor;
        return MessageBox.Show(
            $"{title}: há alterações não salvas. Descartar e continuar?",
            "Alterações não salvas",
            MessageBoxButton.YesNo,
            MessageBoxImage.Warning) == MessageBoxResult.Yes;
    }

    public void MarkEditorClean(string editor) => _editorSnapshots[editor] = CaptureEditorSnapshot(editor);

    /// <summary>Marca o editor como limpo quando o método de carga termina (inclusive em async).</summary>
    private IDisposable EditorLoadScope(string editor) => new EditorCleanOnDispose(this, editor);

    /// <summary>
    /// Primeiro baseline de cada editor: tirado ao navegar, antes de o usuário poder digitar na tela.
    /// Editor sem baseline nunca é considerado sujo.
    /// </summary>
    private void EnsureEditorBaselines()
    {
        foreach (var key in EditorTracks.Keys)
            if (!_editorSnapshots.ContainsKey(key))
                MarkEditorClean(key);
    }

    private string CaptureEditorSnapshot(string editor)
    {
        if (!EditorTracks.TryGetValue(editor, out var track)) return "";
        var props = GetEditorProps(editor, track);
        var parts = new List<string>(props.Length + 1);
        foreach (var p in props)
            parts.Add(Convert.ToString(p.GetValue(this), CultureInfo.InvariantCulture) ?? "");
        if (track.Extra != null)
        {
            try { parts.Add(JsonSerializer.Serialize(track.Extra(this))); }
            catch (Exception ex) when (ex is NotSupportedException or InvalidOperationException or JsonException)
            {
                // Extra não serializável não deve travar o editor: fica só com os campos simples.
            }
        }
        return string.Join('\u001f', parts);
    }

    private static PropertyInfo[] GetEditorProps(string editor, EditorTrack track)
    {
        lock (EditorPropsCache)
        {
            if (EditorPropsCache.TryGetValue(editor, out var cached)) return cached;
            var props = typeof(MainViewModel)
                .GetProperties(BindingFlags.Instance | BindingFlags.Public)
                .Where(p => p.CanRead && p.CanWrite && p.GetIndexParameters().Length == 0
                            && IsSnapshotType(p.PropertyType)
                            && track.Prefixes.Any(px => p.Name.StartsWith(px, StringComparison.Ordinal)))
                .OrderBy(p => p.Name, StringComparer.Ordinal)
                .ToArray();
            EditorPropsCache[editor] = props;
            return props;
        }
    }

    private static bool IsSnapshotType(Type t)
    {
        t = Nullable.GetUnderlyingType(t) ?? t;
        return t.IsPrimitive || t.IsEnum || t == typeof(string) || t == typeof(decimal);
    }

    private bool _revertingSelection;

    /// <summary>
    /// Usuário recusou descartar ao trocar a seleção de uma lista: volta a seleção anterior depois que o
    /// controle termina de processar o clique (senão o ListBox reaplica o item novo).
    /// </summary>
    private void RevertSelection(Action restore)
    {
        var app = Application.Current;
        if (app == null || app.Dispatcher.HasShutdownStarted) return;
        app.Dispatcher.BeginInvoke(() =>
        {
            _revertingSelection = true;
            try { restore(); }
            finally { _revertingSelection = false; }
        });
    }

    private sealed class EditorCleanOnDispose : IDisposable
    {
        private readonly MainViewModel _vm;
        private readonly string _editor;
        public EditorCleanOnDispose(MainViewModel vm, string editor) { _vm = vm; _editor = editor; }
        public void Dispose() => _vm.MarkEditorClean(_editor);
    }
}
