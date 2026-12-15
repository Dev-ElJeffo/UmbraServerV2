namespace UmbraManager.Models;

/// <summary>Temporada da arena (arena_seasons, etapa C). Só uma fica ativa.</summary>
public sealed class ArenaSeasonRow
{
    public int SeasonId { get; set; }
    public string Name { get; set; } = "";
    public string StartsAt { get; set; } = "";
    public string EndsAt { get; set; } = "";
    public bool IsActive { get; set; }
    /// <summary>Ao começar: rating = inicial + (anterior - inicial) * % / 100.</summary>
    public int SoftResetPercent { get; set; } = 50;
    /// <summary>Personagens com rating na temporada (todos os modos).</summary>
    public int Players { get; set; }
    public string Label => $"#{SeasonId} {Name}{(IsActive ? " (ativa)" : "")}";
}
