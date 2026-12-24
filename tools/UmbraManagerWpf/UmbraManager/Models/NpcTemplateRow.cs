namespace UmbraManager.Models;

public sealed class NpcTemplateRow
{
    public int Id { get; set; }
    public string Name { get; set; } = "";
    public int Level { get; set; }
    public int MaxHealth { get; set; }
    public int MaxMana { get; set; }
    public int Strength { get; set; }
    public int Dexterity { get; set; }
    public int Vitality { get; set; }
    public int Intelligence { get; set; }
    public int Luck { get; set; }
    public int PhysicalAttack { get; set; }
    public int MagicAttack { get; set; }
    public string DamageType { get; set; } = "PHYSICAL";
    public int BasicPowerCoef { get; set; } = 100;
    public int PhysicalDefense { get; set; }
    public int MagicDefense { get; set; }
    public int Accuracy { get; set; }
    public int Dodge { get; set; }
    public int Critical { get; set; }
    public int CriticalResistance { get; set; }
    public int DoubleAttackRate { get; set; }
    public int DoubleAttackResistance { get; set; }
    /// <summary>R5: resistências de CC (0–100, % de chance de anular).</summary>
    public int StunResist { get; set; }
    public int SilenceResist { get; set; }
    public int RootResist { get; set; }
    public int SlowResist { get; set; }
    /// <summary>Resistência à derrubada (KNOCKDOWN), 0–100 (npc_templates.knockdown_resist).</summary>
    public int KnockdownResist { get; set; }
    /// <summary>Resistência a empurrão (KNOCKBACK), 0–100 (npc_templates.knockback_resist).</summary>
    public int KnockbackResist { get; set; }
    /// <summary>Resistência a puxão (KNOCKBACK negativo), 0–100 (npc_templates.pull_resist).</summary>
    public int PullResist { get; set; }
    /// <summary>Resistência a provocar (TAUNT), 0–100 (npc_templates.taunt_resist).</summary>
    public int TauntResist { get; set; }
    /// <summary>Resistência a interromper (INTERRUPT), 0–100 (npc_templates.interrupt_resist).</summary>
    public int InterruptResist { get; set; }
    /// <summary>R5: chefe imune a STUN/SILENCE/ROOT/SLOW (coluna cc_immune, R3).</summary>
    public bool CcImmune { get; set; }
    /// <summary>E5: cérebro novo dos mobs (coluna ai_brain): ameaça, aggro com linha de visão, pack e skill por situação.</summary>
    public bool AiBrain { get; set; }
    /// <summary>Perfil de IA (npc_ai_profiles; coluna ai_profile_id). 0 = padrão pelo papel (chefe ou comum).</summary>
    public int AiProfileId { get; set; }
    public string SkeletalMeshPath { get; set; } = "";
    public string AnimBlueprintPath { get; set; } = "";
    /** JSON string ou paths CSV montados no ViewModel. */
    public string AnimStatesJson { get; set; } = "";
    public string RightHandMeshPath { get; set; } = "";
    public string LeftHandMeshPath { get; set; } = "";
    public float RightHandRelX { get; set; }
    public float RightHandRelY { get; set; }
    public float RightHandRelZ { get; set; }
    /** Relative Rotation X/Y/Z do Details UE (= Roll/Pitch/Yaw). */
    public float RightHandRelRotX { get; set; }
    public float RightHandRelRotY { get; set; }
    public float RightHandRelRotZ { get; set; }
    public float RightHandRelScale { get; set; } = 1f;
    public float LeftHandRelX { get; set; }
    public float LeftHandRelY { get; set; }
    public float LeftHandRelZ { get; set; }
    public float LeftHandRelRotX { get; set; }
    public float LeftHandRelRotY { get; set; }
    public float LeftHandRelRotZ { get; set; }
    public float LeftHandRelScale { get; set; } = 1f;
    public float MeshScale { get; set; } = 1f;
    public bool IsEditable { get; set; } = true;
    public bool IsAttackable { get; set; } = true;
    public float InteractionRadius { get; set; } = 300f;
    public float CollisionRadius { get; set; } = 45f;
    public float NameplateRadius { get; set; } = 2000f;
    public bool HasVendor { get; set; }
    public int VendorId { get; set; }
    public bool HasQuestDialog { get; set; }
    public string DialogTitle { get; set; } = "";
    public string DialogText { get; set; } = "";
    public int RespawnSeconds { get; set; } = 30;
    public int KillExp { get; set; }
    /// <summary>Trava de loot por conta (canais, C08): janela em horas. 0 = sem trava.</summary>
    public int LootLockoutHours { get; set; }
    /// <summary>Quantos loots por conta dentro da janela (padrão 1).</summary>
    public int LootLockoutMaxKills { get; set; } = 1;
    public float AggroRadius { get; set; }
    public float LeashRadius { get; set; }
    public float AttackRange { get; set; } = 150f;
    /** 0 = usa AttackRange. Distância para parar o chase e atacar. */
    public float CombatStopRange { get; set; }
    public int AttackCooldownMs { get; set; } = 1500;
    public float MoveSpeed { get; set; } = 200f;
    /** Multiplicador de MoveSpeed no Chase (aggro). */
    public float ChaseSpeedMult { get; set; } = 1.5f;
    /** Multiplicador de MoveSpeed ao afastar do player (recuo/kite). 1.0 = roam. */
    public float KiteSpeedMult { get; set; } = 1f;
    public float RoamRadius { get; set; }
    public bool IsHostile { get; set; } = true;
    public string BasicVfxPath { get; set; } = "";
    public string BasicHitVfxPath { get; set; } = "";
    public string Summary =>
        $"Lv {Level} | HP {MaxHealth} | PA {PhysicalAttack} | Roam {RoamRadius:0} | Aggro {AggroRadius:0} | " +
        $"Stop {CombatStopRange:0} | AtkR {AttackRange:0} | Chase×{ChaseSpeedMult:0.##} | Kite×{KiteSpeedMult:0.##} | Hostil {(IsHostile ? "Sim" : "Nao")} | Resp {RespawnSeconds}s";
}
