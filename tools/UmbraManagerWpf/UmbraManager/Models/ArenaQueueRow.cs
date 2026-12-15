namespace UmbraManager.Models;

/// <summary>Entrada na fila da arena agora (arena_queue, etapa C): solo ou grupo.</summary>
public sealed class ArenaQueueRow
{
    public long QueueId { get; set; }
    public string ModeText { get; set; } = "";
    public string LeaderText { get; set; } = "";
    public int MemberCount { get; set; }
    public int AvgRating { get; set; }
    /// <summary>waiting = na fila · matched = no ready check da partida MatchId.</summary>
    public string StateText { get; set; } = "";
    public int MatchId { get; set; }
    public string WaitedText { get; set; } = "";
    /// <summary>Membros "Nome (rating) @canal".</summary>
    public string MembersText { get; set; } = "";
}
