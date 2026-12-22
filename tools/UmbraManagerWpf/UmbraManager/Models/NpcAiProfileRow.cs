using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

/// <summary>
/// Perfil de IA dos mobs (npc_ai_profiles). Vale para os templates com ai_profile_id apontando para ele.
/// Limites iguais ao npc_ai_admin_helpers.php e ao clampProfile da zone (MobBrainRules.hpp).
/// Tempos em ms, distâncias em cm, porcentagens inteiras.
/// </summary>
public sealed partial class NpcAiProfileRow : ObservableObject
{
    /// <summary>0 = perfil novo (ainda não salvo).</summary>
    [ObservableProperty] private int _profileId;
    [ObservableProperty] private string _name = "Novo perfil";
    /// <summary>Intervalo mínimo entre duas skills (300-60000). O básico usa o attack_cooldown_ms do template.</summary>
    [ObservableProperty] private int _skillGcdMs = 3000;
    /// <summary>Ameaça (% da do alvo atual) para outro jogador tomar o alvo no corpo a corpo (100-500).</summary>
    [ObservableProperty] private int _threatMeleePct = 110;
    /// <summary>Mesma regra para quem está longe (100-500).</summary>
    [ObservableProperty] private int _threatRangedPct = 130;
    /// <summary>% da cura efetiva que vira ameaça, dividida entre os mobs em combate (0-500).</summary>
    [ObservableProperty] private int _healThreatPct = 50;
    /// <summary>Aggro de proximidade só com linha de visão pela navmesh.</summary>
    [ObservableProperty] private bool _aggroLos = true;
    /// <summary>Diferença máxima de altura no aggro de proximidade (50-5000 cm).</summary>
    [ObservableProperty] private int _aggroMaxDz = 400;
    /// <summary>Raio em que o pack vem junto (0-20000 cm; 0 = só o mesmo grupo sem limite de distância).</summary>
    [ObservableProperty] private int _packLinkRadius = 3000;
    /// <summary>Recua em rajadas (mob à distância com combat_stop_range). Desligado = nunca recua.</summary>
    [ObservableProperty] private bool _kiteEnabled = true;
    /// <summary>Duração máxima de uma rajada de recuo (100-20000 ms).</summary>
    [ObservableProperty] private int _kiteBurstMs = 1500;
    /// <summary>Intervalo entre duas rajadas (0-60000 ms).</summary>
    [ObservableProperty] private int _kiteCooldownMs = 4000;
    /// <summary>Só recua enquanto estiver a menos desta % do leash longe do spawn (5-100).</summary>
    [ObservableProperty] private int _kiteMaxLeashPct = 50;
    /// <summary>Peso (%) da skill de área com 1, 2 e 3+ jogadores dentro (0-1000).</summary>
    [ObservableProperty] private int _areaMult1 = 30;
    [ObservableProperty] private int _areaMult2 = 200;
    [ObservableProperty] private int _areaMult3 = 250;
    /// <summary>Círculo no chão mira onde o alvo vai estar no fim do cast.</summary>
    [ObservableProperty] private bool _leadGroundAim = true;
    /// <summary>Avanço máximo da mira prevista (% do raio da área, 0-200).</summary>
    [ObservableProperty] private int _leadCapPct = 75;
    /// <summary>Quantos templates usam o perfil (só leitura).</summary>
    [ObservableProperty] private int _templateCount;
}

/// <summary>Opção do ComboBox "Perfil de IA" no template (0 = padrão pelo papel).</summary>
public sealed record NpcAiProfileChoice(int Id, string Label);
