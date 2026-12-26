namespace UmbraManager.Models;

/// <summary>Linha de instance_templates (instâncias lógicas da zone, etapa 4).</summary>
public sealed class InstanceTemplateRow
{
    public int InstanceTemplateId { get; set; }
    public string Code { get; set; } = "";
    public string Name { get; set; } = "";
    public string Description { get; set; } = "";
    /// <summary>0 = qualquer zone.</summary>
    public int ZoneId { get; set; }
    /// <summary>Soft path do level do UE: /Game/Maps/Instances/Lvl_X.Lvl_X.</summary>
    public string MapPath { get; set; } = "";
    /// <summary>Origem da cópia 0 (onde o cliente carrega o level). Dentro de ±1.000.000.</summary>
    public double OriginX { get; set; } = 600000;
    public double OriginY { get; set; } = -900000;
    public double OriginZ { get; set; }
    /// <summary>Distância entre cópias no eixo Y (maior que o level + 30000).</summary>
    public double SlotSpacing { get; set; } = 150000;
    /// <summary>Ponto de entrada LOCAL do level (coordenadas do Editor).</summary>
    public double EntryX { get; set; }
    public double EntryY { get; set; }
    public double EntryZ { get; set; } = 100;
    public double EntryYaw { get; set; }
    public int MinLevel { get; set; } = 1;
    public int MaxPlayers { get; set; } = 5;
    public bool PartyRequired { get; set; }
    /// <summary>0 = sem limite.</summary>
    public int TimeLimitMinutes { get; set; }
    /// <summary>Fecha a cópia vazia depois de N segundos.</summary>
    public int EmptyCloseSeconds { get; set; } = 120;
    public int MaxCopies { get; set; } = 12;
    public bool IsActive { get; set; } = true;
    /// <summary>NPCs do molde (npc_instances.instance_template_id).</summary>
    public int NpcCount { get; set; }

    // --- Dungeon (etapa 5) ---
    public bool IsDungeon { get; set; }
    /// <summary>final_boss (chefe final conclui) ou all_bosses (todos os chefes).</summary>
    public string CompletionMode { get; set; } = "final_boss";
    /// <summary>EXP e ouro de conclusão (x multiplicador da dificuldade).</summary>
    public int RewardExp { get; set; }
    public int RewardGold { get; set; }
    /// <summary>none, daily ou weekly: recompensa de conclusão 1x por período.</summary>
    public string LockoutReset { get; set; } = "daily";
    /// <summary>Fecha a cópia N s depois de concluir.</summary>
    public int CompletionCloseSeconds { get; set; } = 300;
    /// <summary>Vida dos inimigos pelo tamanho do grupo: "1.0,1.7,2.3" (1, 2, 3 jogadores...). Vazio = sem escala.</summary>
    public string PartyHpScale { get; set; } = "";
    // --- Céu da instância (add_instance_templates_sky.sql) ---
    /// <summary>Esfera do céu da cópia (/Game/...Mesh.Mesh); vazio = céu do mundo acompanha a cópia; "none" = sem esfera.</summary>
    public string SkyMeshPath { get; set; } = "";
    /// <summary>Material da esfera (/Game/...Material.Material); vazio = o da própria mesh.</summary>
    public string SkyMaterialPath { get; set; } = "";
    /// <summary>Escala uniforme da esfera; 0 = padrão 100.</summary>
    public double SkyScale { get; set; }
    /// <summary>Altura do centro da esfera acima da origem da cópia (uu).</summary>
    public double SkyOffsetZ { get; set; }
    /// <summary>NPCs do molde marcados como chefe ou chefe final.</summary>
    public int BossCount { get; set; }

    // --- Arena (etapa B) ---
    /// <summary>Mapa de arena: só partidas da arena abrem cópias dele (portal e lobby recusam).</summary>
    public bool IsArena { get; set; }
    /// <summary>Modos aceitos, ex.: "1,3,5".</summary>
    public string ArenaModes { get; set; } = "1,3,5";
    /// <summary>JSON [{x,y,z,yaw}] em coordenadas LOCAIS do level (até 10 pontos); vazio = entrada ±600 em X.</summary>
    public string TeamASpawnsJson { get; set; } = "";
    public string TeamBSpawnsJson { get; set; } = "";
    /// <summary>Arquibancada (etapa E2): JSON [{x,y,z,yaw}] locais, até 10 pontos; vazio = sem espectadores no molde.</summary>
    public string SpectatorSpawnsJson { get; set; } = "";
    /// <summary>Raio (uu) em volta de cada ponto da arquibancada em que o espectador fica preso.</summary>
    public double SpectatorRadius { get; set; } = 1200;
    /// <summary>Nome do mapa na tela da arena (fase F3); vazio = nome do molde.</summary>
    public string ArenaDisplayName { get; set; } = "";
    /// <summary>Imagem do mapa na escolha (/Game/...Asset.Asset); vazio = sem imagem.</summary>
    public string ArenaThumbPath { get; set; } = "";
    /// <summary>O mapa entra no sorteio da fila (salas, treino e desafio podem escolher qualquer mapa ativo).</summary>
    public bool ArenaInRotation { get; set; } = true;
    /// <summary>Raio (uu) da coleira em preparação/contagem.</summary>
    public double SpawnRadius { get; set; } = 600;
    public double FloorZ { get; set; }
    /// <summary>JSON [{x,y,r}] para os bots (etapa D).</summary>
    public string ObstaclesJson { get; set; } = "";
}
