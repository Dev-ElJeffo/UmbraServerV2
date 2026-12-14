namespace UmbraManager.Models;

/// <summary>Partida da arena: ao vivo (list_arena_matches da zone) ou histórico (arena_matches).</summary>
public sealed class ArenaMatchRow
{
    public int MatchId { get; set; }
    /// <summary>Service id da zone que roda a partida (vazio no histórico).</summary>
    public string ZoneService { get; set; } = "";
    public string ModeText { get; set; } = "";
    public string WinMode { get; set; } = "";
    /// <summary>Fase (ao vivo) ou status (histórico), já em pt-BR.</summary>
    public string StateText { get; set; } = "";
    public string ScoreText { get; set; } = "";
    public string TeamAText { get; set; } = "";
    public string TeamBText { get; set; } = "";
    public string ResultText { get; set; } = "";
    public string WhenText { get; set; } = "";
    public bool IsTest { get; set; }
    public int TemplateId { get; set; }
}
