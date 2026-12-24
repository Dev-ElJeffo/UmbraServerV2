<?php
/**
 * Mapa canônico target_stat → stat (espelha src/services/StatKeyMapping.hpp).
 */

function map_target_stat_to_canonical(string $raw): string
{
    if ($raw === '') {
        return $raw;
    }
    static $map = [
        'physical_attack' => 'attack',
        'physicalAttack' => 'attack',
        'phys_atk' => 'attack',
        'atk' => 'attack',
        'attack' => 'attack',
        'physical_defense' => 'defense',
        'physicalDefense' => 'defense',
        'phys_def' => 'defense',
        'def' => 'defense',
        'defense' => 'defense',
        'magicAttack' => 'magic_attack',
        'mag_atk' => 'magic_attack',
        'matk' => 'magic_attack',
        'magicDefense' => 'magic_defense',
        'mag_def' => 'magic_defense',
        'mdef' => 'magic_defense',
        'movement_speed' => 'movement',
        'stunResist' => 'stun_resist',
        'silenceResist' => 'silence_resist',
        'rootResist' => 'root_resist',
        'slowResist' => 'slow_resist',
        'knockdownResist' => 'knockdown_resist',
        'knockbackResist' => 'knockback_resist',
        'pullResist' => 'pull_resist',
        'tauntResist' => 'taunt_resist',
        'interruptResist' => 'interrupt_resist',
        'physical_defense' => 'defense',
        'movement_speed' => 'movement',
        'critical_chance' => 'critical',
        'critical_resistance' => 'resistance',
        'double_attack_chance' => 'double_attack_rate',
        'max_health' => 'health_bonus',
        'max_mana' => 'mana_bonus',
        'health' => 'health_bonus',
        'mana' => 'mana_bonus',
        'damage_reduction' => 'damage_reduction',
        'damage_reduction_pct' => 'damage_reduction_percent',
        'pvpDamage' => 'pvp_damage',
        'pvp_damage_percent' => 'pvp_damage',
        'pvpDefense' => 'pvp_defense',
        'pvp_defense_percent' => 'pvp_defense',
        'pveDamage' => 'pve_damage',
        'pve_damage_percent' => 'pve_damage',
        // Resistências elementais (antes all_resistance virava resistência a crítico, diferente da zone).
        'all_resist' => 'all_resistance',
        'physical_resist' => 'physical_resistance',
        'shadow_resist' => 'shadow_resistance',
        'fire_resist' => 'fire_resistance',
        'holy_resist' => 'holy_resistance',
        'poison_resist' => 'poison_resistance',
        'ice_resist' => 'ice_resistance',
        'lightning_resist' => 'lightning_resistance',
        'arcane_resist' => 'arcane_resistance',
        'stunChance' => 'stun_chance',
        'silenceChance' => 'silence_chance',
        'rootChance' => 'root_chance',
        'slowChance' => 'slow_chance',
        'knockdownChance' => 'knockdown_chance',
        'knockbackChance' => 'knockback_chance',
        'pullChance' => 'pull_chance',
        'tauntChance' => 'taunt_chance',
        'interruptChance' => 'interrupt_chance',
        'ignoreDodge' => 'ignore_dodge',
        'buffDuration' => 'buff_duration',
        'life_steal' => 'lifesteal',
        'lifesteal_percent' => 'lifesteal',
    ];
    return $map[$raw] ?? $raw;
}

/** Atributos que já são pontos percentuais: value_percent soma pontos (espelha isPointPercentKey). */
function is_point_percent_key(string $canonicalKey): bool
{
    return in_array($canonicalKey, [
        'ignore_dodge', 'buff_duration', 'lifesteal', 'damage_reduction_percent',
        'pvp_damage', 'pvp_defense', 'pve_damage',
    ], true);
}

/**
 * Passa um mapa de atributos para as chaves canônicas, só com inteiros diferentes de zero.
 * $sum true = soma os sinônimos (stats_json do item); false = vale o maior em módulo (bônus de refino,
 * que já foi gravado em dobro com "attack" e "physical_attack"). Mesma regra do CharacterStateLoader.
 */
function canonicalize_stat_map(array $stats, bool $sum = true): array
{
    $out = [];
    foreach ($stats as $key => $value) {
        if (!is_numeric($value) || (int)$value === 0) {
            continue;
        }
        $canon = map_target_stat_to_canonical((string)$key);
        $v = (int)$value;
        if (!isset($out[$canon])) {
            $out[$canon] = $v;
        } elseif ($sum) {
            $out[$canon] += $v;
        } elseif (abs($v) > abs($out[$canon])) {
            $out[$canon] = $v;
        }
    }
    return $out;
}

function apply_flat_to_totals(string $canonicalKey, int $flat, array &$totals): void
{
    if ($flat === 0 || $canonicalKey === '') {
        return;
    }
    if (!isset($totals[$canonicalKey])) {
        $totals[$canonicalKey] = 0;
    }
    $totals[$canonicalKey] += $flat;
}

function apply_percent_to_totals(string $canonicalKey, int $pct, array &$totals): void
{
    if ($pct === 0 || $canonicalKey === '' || !isset($totals[$canonicalKey])) {
        return;
    }
    $totals[$canonicalKey] += (int)floor($totals[$canonicalKey] * $pct / 100);
}

function apply_percent_to_combat_stats(string $canonicalKey, int $pct, array &$combat): void
{
    if ($pct === 0 || $canonicalKey === '') {
        return;
    }
    if ($canonicalKey === 'damage_reduction') {
        $canonicalKey = 'damage_reduction_percent';
    }
    if (is_point_percent_key($canonicalKey)) {
        $combat[$canonicalKey] = (int)($combat[$canonicalKey] ?? 0) + $pct;
        return;
    }
    static $combatKeys = [
        'attack' => 'physical_attack',
        'magic_attack' => 'magic_attack',
        'defense' => 'physical_defense',
        'magic_defense' => 'magic_defense',
        'accuracy' => 'accuracy',
        'dodge' => 'dodge',
        'critical' => 'critical',
        'resistance' => 'critical_resistance',
        'double_attack_rate' => 'double_attack_rate',
        'double_attack_resistance' => 'double_attack_resistance',
        'movement' => 'movement',
        'stun_chance' => 'stun_chance',
        'silence_chance' => 'silence_chance',
        'root_chance' => 'root_chance',
        'slow_chance' => 'slow_chance',
        'knockdown_chance' => 'knockdown_chance',
        'knockback_chance' => 'knockback_chance',
        'pull_chance' => 'pull_chance',
        'taunt_chance' => 'taunt_chance',
        'interrupt_chance' => 'interrupt_chance',
        'stun_resist' => 'stun_resist',
        'silence_resist' => 'silence_resist',
        'root_resist' => 'root_resist',
        'slow_resist' => 'slow_resist',
        'knockdown_resist' => 'knockdown_resist',
        'knockback_resist' => 'knockback_resist',
        'pull_resist' => 'pull_resist',
        'taunt_resist' => 'taunt_resist',
        'interrupt_resist' => 'interrupt_resist',
    ];
    if (!isset($combatKeys[$canonicalKey])) {
        return;
    }
    $field = $combatKeys[$canonicalKey];
    if (!isset($combat[$field])) {
        $combat[$field] = 0;
    }
    $combat[$field] += (int)floor($combat[$field] * $pct / 100);
}

function is_totals_percent_key(string $canonicalKey): bool
{
    return in_array($canonicalKey, [
        'health_bonus', 'mana_bonus', 'strength', 'dexterity',
        'intelligence', 'vitality', 'luck',
    ], true);
}
