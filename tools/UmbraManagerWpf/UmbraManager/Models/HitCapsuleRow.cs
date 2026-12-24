using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

/// <summary>
/// Cápsula de acerto de um golpe do combate action (skills.hit_shapes_json, PLANO_COMBATE_ACTION_UE561 A1).
/// Espaço do atacante, em uu (cm): Frente = para onde a mira aponta, Direita = lado direito dele.
/// Limites iguais à zone (StrikeHitShapes.hpp): alcance ±1500, raio 5–600, altura 20–1000; até 3 por golpe.
/// </summary>
public sealed partial class HitCapsuleRow : ObservableObject
{
    /// <summary>Golpe do combo (1–8, na ordem dos clipes do Caminho da animação). 0 = todos os golpes.</summary>
    [ObservableProperty] private int _step = 1;
    [ObservableProperty] private double _startForward = 30;
    [ObservableProperty] private double _startRight;
    [ObservableProperty] private double _endForward = 180;
    [ObservableProperty] private double _endRight;
    /// <summary>Espessura da cápsula (somada ao raio do corpo do alvo).</summary>
    [ObservableProperty] private double _radius = 60;
    /// <summary>Diferença de altura máxima entre o pé do atacante e o do alvo.</summary>
    [ObservableProperty] private double _halfHeight = 160;
}
