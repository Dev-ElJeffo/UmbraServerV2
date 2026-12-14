namespace UmbraManager.Models;

/// <summary>Linha do ranking da arena (arena_ratings, etapa C).</summary>
public sealed class ArenaRatingRow
{
    public int Position { get; set; }
    public int PlayerId { get; set; }
    public string Name { get; set; } = "";
    public int Level { get; set; }
    public int Rating { get; set; }
    public int Wins { get; set; }
    public int Losses { get; set; }
    public int Draws { get; set; }
    public int Games { get; set; }
    /// <summary>Vitórias / partidas, em %.</summary>
    public double WinRate { get; set; }
    public string UpdatedAt { get; set; } = "";
}
