namespace UmbraManager.Models;

/// <summary>Linha da auditoria de ouro da arena (etapa E): aposta (arena_wagers) ou ingresso (arena_tickets).</summary>
public sealed class ArenaWagerRow
{
    /// <summary>"Aposta" ou "Ingresso".</summary>
    public string KindText { get; set; } = "";
    public int MatchId { get; set; }
    public int PlayerId { get; set; }
    public string PlayerText { get; set; } = "";
    /// <summary>Time A/B na aposta; vazio no ingresso.</summary>
    public string TeamText { get; set; } = "";
    /// <summary>Valor pago (aposta ou ingresso).</summary>
    public long Amount { get; set; }
    /// <summary>Quanto voltou ao jogador no acerto (prêmio ou devolução); 0 até acertar.</summary>
    public long Payout { get; set; }
    /// <summary>escrowed (retido) · paid · lost · refunded.</summary>
    public string StateText { get; set; } = "";
    public string MatchStatusText { get; set; } = "";
    public string ModeText { get; set; } = "";
    public string CreatedText { get; set; } = "";
    public string SettledText { get; set; } = "";
}
