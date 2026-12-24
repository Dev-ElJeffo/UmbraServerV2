using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

public sealed class ClassRow
{
    public int ClassId { get; set; }
    public string ClassName { get; set; } = "";
    public string ClassDescription { get; set; } = "";
    public int BaseStrength { get; set; }
    public int BaseDexterity { get; set; }
    public int BaseIntelligence { get; set; }
    public int BaseVitality { get; set; }
    public int BaseLuck { get; set; }
    public int BaseHealth { get; set; }
    public int BaseMana { get; set; }
    public int BaseStamina { get; set; }
    public int BasePhysicalAttack { get; set; }
    public int BaseMagicAttack { get; set; }
    /** PHYSICAL ou MAGIC — school do basic / dano base da classe. */
    public string DamageType { get; set; } = "PHYSICAL";
    public int BasePhysicalDefense { get; set; }
    public int BaseMagicDefense { get; set; }
    public int BaseAccuracy { get; set; }
    public int BaseDodge { get; set; }
    public int BaseCritical { get; set; }
    public int BaseMovement { get; set; }
    public int BaseCriticalResistance { get; set; }
    public int BaseDoubleAttackResistance { get; set; }
    public int BaseDoubleAttackRate { get; set; }
    /// <summary>A6: dano pelas costas em % (100 = sem bônus).</summary>
    public int BackDamagePct { get; set; } = 110;
    /// <summary>A6: crítico extra pelas costas (pontos de %).</summary>
    public int BackCritPct { get; set; }
    /// <summary>A6: dano pelo flanco em % (100 = sem bônus).</summary>
    public int FlankDamagePct { get; set; } = 100;
    /// <summary>A6: crítico extra pelo flanco (pontos de %).</summary>
    public int FlankCritPct { get; set; }
    /// <summary>A7: equilíbrio máximo do player da classe (0 = nunca cambaleia).</summary>
    public int PoiseMax { get; set; } = 100;
    /// <summary>A7: quanto o básico da classe tira do equilíbrio do alvo.</summary>
    public int BasicPoiseDamage { get; set; } = 10;
    /// <summary>A10: a classe tem fúria (barra no HUD).</summary>
    public bool FuryEnabled { get; set; }
    /// <summary>A10: fúria máxima.</summary>
    public int FuryMax { get; set; } = 100;
    /// <summary>A10: fúria por 10 pontos de guarda gastos no bloqueio.</summary>
    public double FuryPerBlock { get; set; } = 4;
    /// <summary>A10: fúria por parry.</summary>
    public double FuryPerParry { get; set; } = 20;
    /// <summary>A10: fúria por golpe recebido.</summary>
    public double FuryPerHitTaken { get; set; } = 2;
    /// <summary>A10: fúria perdida por segundo depois do atraso.</summary>
    public double FuryDecayPerSec { get; set; } = 8;
    /// <summary>A10: ms sem ganhar fúria até ela começar a cair.</summary>
    public int FuryDecayDelayMs { get; set; } = 4000;
    /// <summary>A10: dano extra com a fúria cheia (pontos de %).</summary>
    public int FuryDamagePct { get; set; } = 15;
    /// <summary>A10: golpe carregado no máximo consome a fúria: dano extra com ela cheia (%).</summary>
    public int FuryChargeBonusPct { get; set; } = 50;
    /// <summary>A10 (Templar): velocidade andando com a guarda (%, 0 = Fórmulas).</summary>
    public int GuardMoveSpeedPct { get; set; }
    /// <summary>A10: redução extra do bloqueio (pontos de %).</summary>
    public int BlockReductionBonusPct { get; set; }
    /// <summary>A10: janela de parry a mais (ms).</summary>
    public int ParryWindowBonusMs { get; set; }
    /// <summary>A10: janela do contra-golpe depois do parry (ms, 0 = sem).</summary>
    public int ParryCounterMs { get; set; }
    /// <summary>A10: crítico extra do contra-golpe (%).</summary>
    public int ParryCounterCritPct { get; set; }
    /// <summary>A10 (Martial): depois do parry, o próximo básico pula para a última etapa do combo.</summary>
    public bool ParryComboSkip { get; set; }
    /// <summary>A10 (Assassin): janela da esquiva perfeita a mais (ms).</summary>
    public int PerfectDodgeBonusMs { get; set; }
    /// <summary>A10 (Assassin): janela da emboscada depois de atacar saindo da furtividade (ms, 0 = sem).</summary>
    public int AmbushMs { get; set; }
    /// <summary>A10 (Assassin): crítico extra na emboscada (%, 100 = garantido).</summary>
    public int AmbushCritPct { get; set; }
    /// <summary>A10 (Assassin): dano a mais na emboscada pelas costas (%).</summary>
    public int AmbushBackDamagePct { get; set; }
    public string AnimSetJsonRaw { get; set; } = "";
    public string SkeletalMeshPath { get; set; } = "";
    public string AnimBlueprintPath { get; set; } = "";
    /// <summary>F5: montage/sequence tocada no palco de seleção e criação (vazio = nenhuma).</summary>
    public string ShowcaseAnimPath { get; set; } = "";
    /// <summary>F5: fala (SoundBase) ao mostrar o personagem na seleção.</summary>
    public string SelectionVoicePath { get; set; } = "";
    /// <summary>F5: fala (SoundBase) ao escolher a classe na criação.</summary>
    public string CreationVoicePath { get; set; } = "";
    /// <summary>Conjunto nível 50 da fila do palco da criação: offense|defense|pvp|pve (vazio = sem armadura).</summary>
    public string ShowcaseSet { get; set; } = "";
    /// <summary>Corpo da classe (coluna torso_mesh_path). Arms/legs/feet legados não são mais usados.</summary>
    public string BodyMeshPath { get; set; } = "";
    public string MainHandMeshPath { get; set; } = "";
    public string OffHandMeshPath { get; set; } = "";
}

public partial class ClassSkillAnimRow : ObservableObject
{
    public int SkillId { get; set; }
    public string SkillKey { get; set; } = "";
    public string SkillName { get; set; } = "";
    public int SkillOrder { get; set; }
    public bool IsBasicAttack { get; set; }

    [ObservableProperty] private string _castAnimPath = "";
}

public partial class ProgressionRow : ObservableObject
{
    public int Level { get; set; }

    [ObservableProperty] private int _expRequired;
    [ObservableProperty] private int _expForNextLevel;
    [ObservableProperty] private int _statPointsGained;
    [ObservableProperty] private int _skillPointsGranted;
    [ObservableProperty] private int _hpGain;
    [ObservableProperty] private int _mpGain;
    [ObservableProperty] private int _physAtkGain;
    [ObservableProperty] private int _magAtkGain;
    [ObservableProperty] private int _physDefGain;
    [ObservableProperty] private int _magDefGain;
}
