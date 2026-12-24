using System.Collections.ObjectModel;
using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

/// <summary>
/// Perfil de bot da arena (arena_bot_profiles, etapa D3). Observável porque os botões Fácil/Normal/Difícil
/// mudam os campos de comportamento com o formulário aberto. Limites iguais ao arena_admin_helpers.php e ao
/// clamp do BotService (reação 50-3000 ms, mira 0-45° e 0-600 uu, chances 0-1).
/// </summary>
public sealed partial class ArenaBotProfileRow : ObservableObject
{
    /// <summary>0 = perfil novo (ainda não salvo).</summary>
    [ObservableProperty] private int _profileId;
    [ObservableProperty] private string _name = "Novo perfil";
    [ObservableProperty] private int _classId = 1;
    [ObservableProperty] private string _className = "";
    [ObservableProperty] private bool _enabled = true;
    /// <summary>Prefixo do nome no "Gerar bots" (vazio = Bot&lt;Classe&gt;). Até 17 letras/números.</summary>
    [ObservableProperty] private string _namePattern = "";
    /// <summary>Grupo (pool_tag): "" = normal (fila e treino padrão), "elite" = Elite (treino Elite e testes).</summary>
    [ObservableProperty] private string _poolTag = "";
    /// <summary>easy, normal, hard ou custom (só rótulo: os valores ficam nos campos abaixo).</summary>
    [ObservableProperty] private string _difficulty = "normal";
    /// <summary>mirror = média dos jogadores + LevelOffset; fixed = FixedLevel.</summary>
    [ObservableProperty] private string _levelMode = "mirror";
    [ObservableProperty] private int _fixedLevel = 20;
    [ObservableProperty] private int _levelOffset;
    // Pesos dos pontos de atributo (todos 0 = divisão igual).
    [ObservableProperty] private int _statStr;
    [ObservableProperty] private int _statDex;
    [ObservableProperty] private int _statInt;
    [ObservableProperty] private int _statVit;
    [ObservableProperty] private int _statLuck;
    // Comportamento (cérebro do bot, etapa D2).
    [ObservableProperty] private int _reactionMs = 400;
    [ObservableProperty] private double _aimErrorDeg = 9;
    [ObservableProperty] private int _aimErrorUu = 60;
    [ObservableProperty] private double _dodgeChance = 0.35;
    /// <summary>A12: chance de erguer a guarda contra golpe anunciado (0-1).</summary>
    [ObservableProperty] private double _guardChance = 0.4;
    /// <summary>A12: das guardas, chance de cronometrar o parry (0-1).</summary>
    [ObservableProperty] private double _parryChance = 0.2;
    [ObservableProperty] private double _skillUsageRate = 0.8;
    [ObservableProperty] private double _focusDiscipline = 0.6;
    /// <summary>nearest, lowest_hp, healer_first ou threat.</summary>
    [ObservableProperty] private string _targetPolicy = "nearest";
    /// <summary>auto (deduz pelas skills), melee, ranged ou support.</summary>
    [ObservableProperty] private string _role = "auto";
    /// <summary>Distância de kite do ranged (0 = automática).</summary>
    [ObservableProperty] private int _preferredRange;
    [ObservableProperty] private int _healAllyBelowPct = 50;
    /// <summary>Bots no pool (arena_bots) com este perfil.</summary>
    [ObservableProperty] private int _botCount;

    public ObservableCollection<ArenaBotKitRow> Kits { get; } = new();
    /// <summary>Ordem da lista = prioridade (a de cima tenta primeiro). Vazio = ordem automática.</summary>
    public ObservableCollection<ArenaBotRuleRow> Rules { get; } = new();

    public string Title => ProfileId > 0 ? $"#{ProfileId} {Name}" : $"(novo) {Name}";

    partial void OnNameChanged(string value) => OnPropertyChanged(nameof(Title));
    partial void OnProfileIdChanged(int value) => OnPropertyChanged(nameof(Title));
}

/// <summary>Item do kit por faixa de nível (arena_bot_kits). O slot é o equipment_slot do item.</summary>
public sealed class ArenaBotKitRow
{
    public int LevelMin { get; set; } = 1;
    public int LevelMax { get; set; } = 999;
    public int ItemTemplateId { get; set; }
    public string ItemName { get; set; } = "";
    public string EquipmentSlot { get; set; } = "";
    /// <summary>Refino visual 0-12 (sem bônus sorteado).</summary>
    public int RefineLevel { get; set; }
}

/// <summary>Regra de skill (arena_bot_skill_rules). Condições em 0 = ignoradas.</summary>
public sealed class ArenaBotRuleRow
{
    public int SkillId { get; set; }
    public string SkillName { get; set; } = "";
    /// <summary>0 = rank automático pelo nível.</summary>
    public int SkillRank { get; set; }
    /// <summary>0 = required_level da skill.</summary>
    public int MinLevel { get; set; }
    public int CondTargetHpBelow { get; set; }
    public int CondSelfHpBelow { get; set; }
    public int CondAllyHpBelow { get; set; }
    public int CondEnemiesInRadius { get; set; }
    /// <summary>0 = area_radius da skill.</summary>
    public int CondRadius { get; set; }
    public bool CondTargetCasting { get; set; }
    /// <summary>Gravado para a próxima versão do cérebro (a D2 ainda não lê).</summary>
    public string NotIfTargetHasBuff { get; set; } = "";
    public bool Enabled { get; set; } = true;
}

/// <summary>Classe para o ComboBox do perfil.</summary>
public sealed record ArenaBotClassOption(int ClassId, string ClassName)
{
    public override string ToString() => $"{ClassId} · {ClassName}";
}
