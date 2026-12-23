using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

/// <summary>
/// Mecânica de uma fase do chefe (npc_boss_phase_mechanics, E6b). O dano e os efeitos vêm da skill de NPC;
/// a forma e o ritmo vêm daqui. Limites iguais ao boss_mechanic_admin_helpers.php e ao clampMechanic da
/// zone (BossMechanicRules.hpp). Tempos em ms, distâncias em cm.
/// </summary>
public sealed partial class BossPhaseMechanicRow : ObservableObject
{
    [ObservableProperty] private string _name = "Nova mecânica";
    /// <summary>Skill de NPC do acerto (dano e efeitos).</summary>
    [ObservableProperty] private int _npcSkillId;
    /// <summary>Só leitura (npc_skills.skill_name).</summary>
    [ObservableProperty] private string _skillName = "";
    [ObservableProperty] private int _skillRank = 1;
    /// <summary>1 jogadores, 2 anel, 3 cruz, 4 cones, 5 chuva, 6 salão menos zona segura.</summary>
    [ObservableProperty] private int _pattern = 1;
    /// <summary>0 a cada intervalo, 1 ao entrar na fase, 2 com vida ≤ X%.</summary>
    [ObservableProperty] private int _triggerMode;
    /// <summary>Gatilho 0: entre um início e o próximo (3000-600000).</summary>
    [ObservableProperty] private int _intervalMs = 20000;
    /// <summary>Espera depois de entrar na fase (0-600000).</summary>
    [ObservableProperty] private int _firstDelayMs = 5000;
    /// <summary>Gatilho 2: vida do chefe ≤ X% (1-99).</summary>
    [ObservableProperty] private int _triggerHpPct;
    /// <summary>Aviso no chão até o acerto, por onda (300-10000).</summary>
    [ObservableProperty] private int _telegraphMs = 1500;
    [ObservableProperty] private int _waves = 1;
    /// <summary>Entre o início de uma onda e o da próxima (200-10000).</summary>
    [ObservableProperty] private int _waveIntervalMs = 1000;
    /// <summary>Por onda: graus (cruz/cones giram) ou cm (anel expande). Aceita negativo.</summary>
    [ObservableProperty] private double _waveStep;
    /// <summary>Jogadores (0 = todos), linhas, cones, círculos da chuva ou zonas seguras (0-32).</summary>
    [ObservableProperty] private int _count;
    /// <summary>Círculo, borda externa do anel ou zona segura (50-3000).</summary>
    [ObservableProperty] private double _radius = 300;
    /// <summary>Anel: borda interna (dentro é seguro).</summary>
    [ObservableProperty] private double _innerRadius;
    /// <summary>Linha/cone: alcance a partir do chefe (100-5000).</summary>
    [ObservableProperty] private double _length = 1200;
    /// <summary>Linha: largura total (50-2000).</summary>
    [ObservableProperty] private double _width = 200;
    /// <summary>Cone: abertura total em graus (10-360).</summary>
    [ObservableProperty] private double _angleDeg = 60;
    /// <summary>Chuva/salão: raio da sala em volta do chefe (200-6000).</summary>
    [ObservableProperty] private double _areaRadius = 1500;
    /// <summary>Flag 1: o chefe não anda nem ataca durante a mecânica.</summary>
    [ObservableProperty] private bool _lockBoss;
    /// <summary>Flag 2 (padrão 1): uma onda por jogador, o chefe salta em cada círculo.</summary>
    [ObservableProperty] private bool _bossLeaps;
    [ObservableProperty] private string _announceText = "";
    /// <summary>Niagara no centro de cada área no acerto (/Game/...NS.NS).</summary>
    [ObservableProperty] private string _hitVfxPath = "";

    public int Flags => (LockBoss ? 1 : 0) | (BossLeaps ? 2 : 0);
}
