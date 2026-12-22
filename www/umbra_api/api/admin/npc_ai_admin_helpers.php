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
    ];
}

/** True se a tabela npc_ai_profiles existe. */
function npc_ai_has_profiles_table(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW TABLES LIKE 'npc_ai_profiles'");
        $has = $stmt && $stmt->fetch() !== false;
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
