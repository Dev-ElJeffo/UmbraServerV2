using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

/// <summary>
/// Uma peça visual de um item (SKM/SM). Um item pode ter várias peças no mesmo slot
/// (ex.: peitoral = parte de cima + parte de baixo); o jogo mostra todas (até 6 por slot).
/// </summary>
public sealed partial class ItemVisualMeshRow : ObservableObject
{
    /// <summary>Slots de material do body que podem ser escondidos (nomes exatos do SKM do body).</summary>
    public static readonly string[] BodySlotNames = { "Torso", "Arms", "Hands", "Legs", "Feet" };

    [ObservableProperty]
    [NotifyPropertyChangedFor(nameof(IsHelmet))]
    private string _slot = "chest";

    [ObservableProperty] private string _path = "";

    /// <summary>Material que troca o da malha (cor do conjunto). Vazio = o material da própria malha.</summary>
    [ObservableProperty] private string _material = "";

    /// <summary>Nome livre da peça, só para organização (ex.: "Parte de cima").</summary>
    [ObservableProperty] private string _part = "";

    [ObservableProperty] private bool _hideHair;

    [ObservableProperty] private bool _hideTorso;
    [ObservableProperty] private bool _hideArms;
    [ObservableProperty] private bool _hideHands;
    [ObservableProperty] private bool _hideLegs;
    [ObservableProperty] private bool _hideFeet;

    /// <summary>"Esconder cabelo" só faz sentido no elmo.</summary>
    public bool IsHelmet => Slot == "head";

    /// <summary>Slots de material do body escondidos com esta peça (ex.: "Hands,Feet"). Vazio = nenhum.</summary>
    public string HideBodySlots
    {
        get
        {
            var names = new List<string>();
            if (HideTorso) names.Add("Torso");
            if (HideArms) names.Add("Arms");
            if (HideHands) names.Add("Hands");
            if (HideLegs) names.Add("Legs");
            if (HideFeet) names.Add("Feet");
            return string.Join(",", names);
        }
        set
        {
            var set = new HashSet<string>(
                (value ?? "").Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries),
                StringComparer.OrdinalIgnoreCase);
            HideTorso = set.Contains("Torso");
            HideArms = set.Contains("Arms");
            HideHands = set.Contains("Hands");
            HideLegs = set.Contains("Legs");
            HideFeet = set.Contains("Feet");
        }
    }

    public ItemVisualMeshRow Clone() => new()
    {
        Slot = Slot, Path = Path, Material = Material, Part = Part, HideHair = HideHair, HideBodySlots = HideBodySlots
    };
}

/// <summary>Valor gravado no banco + rótulo mostrado no Manager.</summary>
public sealed record ItemSlotOption(string Value, string Label);

/// <summary>Classe no combo do override visual, com a contagem de peças já cadastradas (rótulo muda no lugar).</summary>
public sealed partial class VisualOverrideClassOption : ObservableObject
{
    public VisualOverrideClassOption(int classId, string label)
    {
        ClassId = classId;
        _label = label;
    }

    public int ClassId { get; }

    [ObservableProperty] private string _label;
}
