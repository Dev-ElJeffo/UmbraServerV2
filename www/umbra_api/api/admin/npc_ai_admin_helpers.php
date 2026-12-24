<?php
/**
 * Perfis de IA dos mobs (npc_ai_profiles, create_npc_ai_profiles.sql): campos editáveis e faixas.
 * As faixas são as mesmas do clampProfile da zone (src/zone/MobBrainRules.hpp).
 * Depois de salvar: admin TCP reload_npc_ai (o Manager faz sozinho).
 */

/** Campo => [mínimo, máximo, padrão]. */
function npc_ai_profile_fields(): array
{
    return [
        'skill_gcd_ms' => [300, 60000, 3000],
        'threat_melee_pct' => [100, 500, 110],
        'threat_ranged_pct' => [100, 500, 130],
        'heal_threat_pct' => [0, 500, 50],
        'aggro_los' => [0, 1, 1],
        'aggro_max_dz' => [50, 5000, 400],
        'pack_link_radius' => [0, 20000, 3000],
        'kite_mode' => [0, 1, 1],
        'kite_burst_ms' => [100, 20000, 1500],
        'kite_cooldown_ms' => [0, 60000, 4000],
        'kite_max_leash_pct' => [5, 100, 50],
        'area_mult_1' => [0, 1000, 30],
        'area_mult_2' => [0, 1000, 200],
        'area_mult_3' => [0, 1000, 250],
        'lead_ground_aim' => [0, 1, 1],
        'lead_cap_pct' => [0, 200, 75],
    ] + (npc_ai_strike_columns_present() ? npc_ai_strike_fields() : [])
        + (npc_ai_position_column_present() ? ['back_protected' => [0, 1, 0]] : [])
        + (npc_ai_poise_columns_present() ? [
            // A7 (add_action_poise.sql): equilíbrio do mob e quanto o golpe básico dele tira do player.
            // Ataque básico não derruba (knockdown_pct não é mais usado): derrubada só por skill (KNOCKDOWN).
            'poise_max' => [0, 10000, 60],
            'basic_poise_damage' => [0, 10000, 15],
        ] : []);
}

/** A7 (add_action_poise.sql): colunas de equilíbrio do perfil. Detectada uma vez. */
function npc_ai_poise_columns_present(?PDO $pdo = null): bool
{
    static $has = null;
    if ($pdo !== null && $has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM npc_ai_profiles LIKE 'poise_max'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return (bool)$has;
}

/** A6 (add_action_position_bonus.sql): coluna back_protected (costas protegidas). Detectada uma vez. */
function npc_ai_position_column_present(?PDO $pdo = null): bool
{
    static $has = null;
    if ($pdo !== null && $has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM npc_ai_profiles LIKE 'back_protected'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return (bool)$has;
}

/**
 * A5 (NPCs legíveis, add_npc_strike_readability.sql): ritmo do golpe do mob e teste no impacto.
 * Faixas iguais ao clampProfile da zone.
 */
function npc_ai_strike_fields(): array
{
    return [
        'strike_windup_ms' => [0, 3000, 450],
        'strike_arc_deg' => [10, 360, 120],
        'strike_reach_slack' => [0, 300, 40],
        'unblockable_pct' => [0, 100, 0],
        'skill_end_range_pct' => [100, 300, 120],
        'skill_melee_range' => [0, 2000, 400],
        'skill_melee_arc_deg' => [10, 360, 120],
        'instant_skill_windup' => [0, 1, 1],
    ];
}

/**
 * True se a migration A5 foi aplicada. Com $pdo detecta (uma vez por requisição); sem, devolve o
 * que já foi detectado (npc_ai_has_profiles_table chama com $pdo antes dos campos serem usados).
 */
function npc_ai_strike_columns_present(?PDO $pdo = null): bool
{
    static $has = null;
    if ($pdo !== null && $has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM npc_ai_profiles LIKE 'instant_skill_windup'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return (bool)$has;
}

/** True se a tabela npc_ai_profiles existe. */
function npc_ai_has_profiles_table(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW TABLES LIKE 'npc_ai_profiles'");
        $has = $stmt && $stmt->fetch() !== false;
        if ($has) {
            npc_ai_strike_columns_present($pdo);
            npc_ai_position_column_present($pdo);
            npc_ai_poise_columns_present($pdo);
        }
    }
    return $has;
}

/** Normaliza o perfil recebido; lança InvalidArgumentException (pt-BR) se inválido. */
function npc_ai_normalize_profile(array $in): array
{
    $name = trim((string)($in['name'] ?? ''));
    if ($name === '' || mb_strlen($name) > 64) {
        throw new InvalidArgumentException('name: obrigatório, até 64 caracteres');
    }
    $out = ['name' => $name];
    foreach (npc_ai_profile_fields() as $field => [$min, $max, $def]) {
        $v = array_key_exists($field, $in) ? (int)$in[$field] : $def;
        $out[$field] = max($min, min($max, $v));
    }
    return $out;
}
