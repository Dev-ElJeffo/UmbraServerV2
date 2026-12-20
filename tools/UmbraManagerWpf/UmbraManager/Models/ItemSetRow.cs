using System.Collections.ObjectModel;
using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

/// <summary>Conjunto de equipamento (item_sets) com os bônus por quantidade de peças.</summary>
public sealed class ItemSetRow
{
    public int SetId { get; set; }
    public string SetKey { get; set; } = "";
    public string SetName { get; set; } = "";
    public int ClassId { get; set; }
    /// <summary>armor, accessory, weapon ou other.</summary>
    public string SetKind { get; set; } = "";
    public int PieceCount { get; set; }
    /// <summary>Uma peça por linha (#id nome).</summary>
    public string PiecesText { get; set; } = "";
    public ObservableCollection<ItemSetBonusRow> Bonuses { get; } = new();

    public string KindLabel => SetKind switch
    {
        "armor" => "Armadura",
        "accessory" => "Acessórios",
        "weapon" => "Arma",
        _ => "Outro",
    };
}

/// <summary>Bônus de conjunto (item_set_bonuses). Editado direto no formulário da tela Conjuntos.</summary>
public sealed partial class ItemSetBonusRow : ObservableObject
{
    public int BonusId { get; init; }

    [ObservableProperty] private int _piecesRequired = 2;
    /// <summary>Soma fixa, ex.: {"critical": 60}.</summary>
    [ObservableProperty] private string _statsJson = "";
    /// <summary>% no valor final, ex.: {"attack": 6}.</summary>
    [ObservableProperty] private string _statsPercentJson = "";
    [ObservableProperty] private string _description = "";
    [ObservableProperty] private string _triggerType = "NONE";
    [ObservableProperty] private int _chancePercent;
    [ObservableProperty] private int _cooldownMs;
    [ObservableProperty] private int _healthThresholdPercent = 35;
    [ObservableProperty] private string _effectType = "NONE";
    [ObservableProperty] private string _effectTarget = "TARGET";
    [ObservableProperty] private string _onlyVs = "ANY";
    [ObservableProperty] private string _effectStat = "";
    [ObservableProperty] private int _valueFlat;
    [ObservableProperty] private int _valuePercent;
    [ObservableProperty] private int _radius;
    [ObservableProperty] private int _durationMs;
    [ObservableProperty] private int _tickIntervalMs = 1000;
    [ObservableProperty] private int _elementId = 1;
    [ObservableProperty] private string _vfxPath = "";
    [ObservableProperty] private int _vfxScalePercent = 100;
    [ObservableProperty] private bool _isActive = true;
}

/// <summary>Opção de ComboBox: valor gravado no banco e texto em pt-BR.</summary>
public sealed record ItemSetOption(object Value, string Label);
