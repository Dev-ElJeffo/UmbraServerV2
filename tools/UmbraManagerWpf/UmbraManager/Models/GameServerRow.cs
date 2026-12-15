using CommunityToolkit.Mvvm.ComponentModel;

namespace UmbraManager.Models;

/// <summary>Canal (linha de game_servers). Estado e CCU vêm da zone; lotação e "esvaziar" são editáveis.</summary>
public sealed partial class GameServerRow : ObservableObject
{
    public int ServerId { get; set; }
    public int MapId { get; set; }
    public int ChannelNo { get; set; }
    public string PublicUrl { get; set; } = "";
    public string InternalHost { get; set; } = "";
    public int WsPort { get; set; }
    public int AdminPort { get; set; }
    /// <summary>starting / online / draining / offline.</summary>
    public string State { get; set; } = "offline";
    public int Ccu { get; set; }
    public string BuildVersion { get; set; } = "";
    public string LastHeartbeat { get; set; } = "";
    /// <summary>Heartbeat nos últimos 15 s.</summary>
    public bool Alive { get; set; }

    /// <summary>Acima disso só entra com grupo/guilda/amigo no canal.</summary>
    [ObservableProperty] private int _softCap = 60;
    /// <summary>Acima disso ninguém entra.</summary>
    [ObservableProperty] private int _hardCap = 80;
    /// <summary>Desligado = a zone desse mapa/canal não sobe (vale no próximo start).</summary>
    [ObservableProperty] private bool _enabled = true;
    /// <summary>Processo zone_server deste canal rodando nesta máquina (detectado pelo Manager).</summary>
    [ObservableProperty] private bool _isProcessRunning;
    /// <summary>"rodando (PID n)" / "parado" / "—" (outra máquina).</summary>
    [ObservableProperty] private string _processLabel = "—";

    // ---- Viagem entre mapas (arena, etapa A). Valem para o mapa inteiro (todos os canais). ----
    /// <summary>Level aberto pelo cliente ao chegar de outro mapa (/Game/...). Vazio = sem viagem.</summary>
    [ObservableProperty] private string _levelPath = "";
    /// <summary>Ponto de chegada de quem vem de outro mapa (uu); 0,0,0 = posição gravada.</summary>
    [ObservableProperty] private double _arrivalX;
    [ObservableProperty] private double _arrivalY;
    [ObservableProperty] private double _arrivalZ;
    [ObservableProperty] private double _arrivalYaw;
    /// <summary>Servidor de arena: só entra com ticket de viagem e não grava posição.</summary>
    [ObservableProperty] private bool _isArenaHost;

    public string Label => $"Mapa {MapId} · Canal {ChannelNo}";
    public string ArenaLabel => IsArenaHost ? "arena" : "";
    public string StateLabel => Alive ? State : (State == "offline" ? "offline" : $"{State} (sem heartbeat)");
    public bool IsDraining => State == "draining";
}

/// <summary>Linha de security_events (aba Segurança).</summary>
public sealed class SecurityEventRow
{
    public long Id { get; set; }
    public string CreatedAt { get; set; } = "";
    public string Kind { get; set; } = "";
    public int AccountId { get; set; }
    public int PlayerId { get; set; }
    public int ServerId { get; set; }
    public string Detail { get; set; } = "";
    public string Ip { get; set; } = "";
}
