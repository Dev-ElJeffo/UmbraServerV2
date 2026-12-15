namespace UmbraManager.Models;

/// <summary>
/// Linha de arena_settings (uma por modo: 1 = 1x1, 3 = 3x3, 5 = 5x5). Limites iguais aos do
/// ArenaRules::clampSettings e do arena_admin_helpers.php.
/// </summary>
public sealed class ArenaModeSettingsRow
{
    public int Mode { get; set; } = 1;
    public string Title => $"{Mode}x{Mode}";
    public bool Enabled { get; set; } = true;
    /// <summary>rounds (melhor de N rodadas) ou points (pontos por abate).</summary>
    public string WinMode { get; set; } = "rounds";
    public int MinLevel { get; set; } = 20;
    /// <summary>Espera pelos jogadores antes de cancelar (s).</summary>
    public int WaitPlayersSeconds { get; set; } = 60;
    /// <summary>Preparação no spawn, presos ao raio (s).</summary>
    public int PrepSeconds { get; set; } = 15;
    public int CountdownSeconds { get; set; } = 5;
    // --- Rodadas ---
    public int RoundsToWin { get; set; } = 2;
    public int RoundTimeSeconds { get; set; } = 120;
    public int RoundEndSeconds { get; set; } = 4;
    /// <summary>hp_percent (vence o time com mais HP%) ou draw.</summary>
    public string TimeoutRule { get; set; } = "hp_percent";
    public bool ResetCooldownsEachRound { get; set; } = true;
    // --- Pontos ---
    public int MatchTimeSeconds { get; set; } = 600;
    public int PointsPerKill { get; set; } = 1;
    public int PointsPerAssist { get; set; }
    public int ScoreToWin { get; set; } = 10;
    public int RespawnSeconds { get; set; } = 5;
    /// <summary>Pontos: invulnerável por X s ao renascer (0 = desligado, máx. 30). Atacar encerra antes.</summary>
    public int RespawnProtectSeconds { get; set; } = 3;
    /// <summary>draw ou sudden_death (próximo abate vence).</summary>
    public string TieRule { get; set; } = "sudden_death";
    public int SuddenDeathSeconds { get; set; } = 60;
    // --- Comum ---
    public int AssistWindowSeconds { get; set; } = 10;
    public int ResultScreenSeconds { get; set; } = 10;
    // --- Fila e rating (etapa C; create_arena_queue.sql) ---
    /// <summary>Mestre da Arena aceita fila neste modo.</summary>
    public bool QueueEnabled { get; set; } = true;
    /// <summary>Tempo para todos aceitarem a partida encontrada (5-120 s).</summary>
    public int ReadyCheckSeconds { get; set; } = 20;
    /// <summary>Bloqueio de fila de quem recusa ou deixa o tempo acabar (0-3600 s).</summary>
    public int DeclinePenaltySeconds { get; set; } = 120;
    public int RatingInitial { get; set; } = 1500;
    /// <summary>Fator K do Elo (1-200): quanto o rating anda por partida.</summary>
    public int KFactor { get; set; } = 32;
    /// <summary>Diferença de rating aceita no começo da espera (0-5000).</summary>
    public int RatingWindow { get; set; } = 100;
    /// <summary>Quanto a janela abre a cada RatingWindowGrowthSeconds (0-1000).</summary>
    public int RatingWindowGrowth { get; set; } = 50;
    public int RatingWindowGrowthSeconds { get; set; } = 30;
    // --- Honra (só partidas da fila) ---
    public int HonorWin { get; set; } = 20;
    public int HonorLoss { get; set; } = 5;
    public int HonorPerKill { get; set; } = 2;
    /// <summary>Teto de honra da arena por dia e personagem (0 = sem teto).</summary>
    public int HonorDailyCap { get; set; } = 500;
    // --- Bots (etapa D; create_arena_bots.sql) ---
    public bool BotsEnabled { get; set; } = true;
    /// <summary>Fila sem par completa com bots depois desse tempo (0-3600 s; 0 = não completa).</summary>
    public int BotsFillAfterSeconds { get; set; } = 60;
    /// <summary>Partida com bot mexe no rating.</summary>
    public bool RatingWithBots { get; set; }
    /// <summary>Título [BOT] sobre o bot.</summary>
    public bool ShowBotTag { get; set; } = true;
    /// <summary>Treino contra bots pelo Mestre da Arena (etapa D4).</summary>
    public bool TrainingEnabled { get; set; } = true;
    // --- Salas personalizadas (create_arena_rooms.sql) ---
    /// <summary>Jogadores podem abrir salas neste modo (nunca valem rating nem honra).</summary>
    public bool RoomsEnabled { get; set; } = true;
    /// <summary>Tempo máximo que o dono da sala escolhe (rodada ou partida), em minutos (1-120).</summary>
    public int RoomMaxMinutes { get; set; } = 30;
    /// <summary>Pontos máximos para vencer que o dono escolhe no modo Pontos (1-1000).</summary>
    public int RoomMaxScore { get; set; } = 50;
    // --- Aposta (etapa E1; add_arena_wagers.sql) ---
    /// <summary>Fila com aposta e desafio valendo ouro neste modo (desafio com valor 0 é sempre amistoso).</summary>
    public bool WagerEnabled { get; set; }
    /// <summary>Nível mínimo para apostar (1-1000).</summary>
    public int WagerMinLevel { get; set; } = 30;
    /// <summary>Aposta mínima por jogador, em ouro (o cliente pede confirmação acima de 10x esse valor).</summary>
    public long WagerMin { get; set; } = 1000;
    /// <summary>Aposta máxima por jogador, em ouro (até 100 bi).</summary>
    public long WagerMax { get; set; } = 1_000_000_000;
    /// <summary>Taxa da casa sobre o pote (0-50%); o resto da divisão também fica com a casa.</summary>
    public int WagerTaxPct { get; set; } = 5;
    /// <summary>Honra da partida com aposta em % da normal (aposta nunca mexe no rating).</summary>
    public int WagerHonorMultPct { get; set; } = 100;
    /// <summary>A fila com aposta completa com bots (o bot não paga nem recebe).</summary>
    public bool WagerAllowBots { get; set; }
    /// <summary>Mesmo IP em times opostos não aposta. Desligar só para teste local (2 clientes na mesma máquina).</summary>
    public bool WagerBlockSameIp { get; set; } = true;
    // --- Bilheteria e espectadores (etapa E2; add_arena_spectators.sql) ---
    /// <summary>Ingresso mínimo que quem desafia pode cobrar.</summary>
    public long TicketMin { get; set; } = 100;
    /// <summary>Ingresso máximo (0 = bilheteria desligada no modo).</summary>
    public long TicketMax { get; set; } = 10_000_000;
    /// <summary>Taxa da casa sobre a bilheteria (0-50%); o resto vai para os combatentes que terminaram.</summary>
    public int TicketTaxPct { get; set; } = 10;
    /// <summary>Espectadores por partida (0-100).</summary>
    public int SpectatorMax { get; set; } = 20;
    // --- Espectador em partida normal (fase F1; add_arena_spectate_maps.sql) ---
    /// <summary>Partidas da fila e do treino aceitam espectadores (o mapa precisa de arquibancada).</summary>
    public bool SpectateOpen { get; set; } = true;
    /// <summary>Ingresso dessas partidas: 0 = grátis; senão entre o ingresso mínimo e o máximo.</summary>
    public long SpectateTicket { get; set; }
}
