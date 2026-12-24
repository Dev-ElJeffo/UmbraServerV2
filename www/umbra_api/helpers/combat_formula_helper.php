<?php
/**
 * Fórmulas de combate (combat_formula_settings): leitura com padrões e as mesmas conversões
 * pontos → % da zone (src/services/CombatFormulas.hpp). Usado pela ficha e pelo admin.
 */

/** Padrões = add_combat_formula_settings.sql / CombatFormulaSettings. */
function combat_formula_defaults(): array
{
    return [
        'crit_base_pct' => 5.0,
        'crit_bonus_max_pct' => 70.0,
        'crit_k' => 400.0,
        'crit_resist_k' => 400.0,
        'crit_cap_pct' => 75.0,
        'double_max_pct' => 60.0,
        'double_k' => 400.0,
        'double_resist_k' => 400.0,
        'double_damage_pct' => 80,
        'hit_base_pct' => 80.0,
        'hit_accuracy_bonus_pct' => 15.0,
        'hit_accuracy_k' => 300.0,
        'hit_dodge_max_pct' => 40.0,
        'hit_dodge_k' => 300.0,
        'hit_min_pct' => 5.0,
        'hit_max_pct' => 95.0,
        'defense_k_base' => 500.0,
        'defense_k_per_level' => 50.0,
        'defense_cap_pct' => 75.0,
        'attribute_scaling_k' => 300.0,
        'damage_variance_pct' => 7.0,
    ];
}

/** Dash universal (opcode 149): padrões = add_combat_formula_settings_dash.sql / DashTuning da zone. */
function combat_formula_dash_defaults(): array
{
    return [
        'dash_distance' => 450,
        'dash_duration_ms' => 200,
        'dash_cooldown_ms' => 5000,
        'dash_dodge_ms' => 200,
    ];
}

/**
 * Sensação de combate (F1, PLANO_FLUIDEZ_COMBATE_UE561): padrões = add_combat_impact_feel.sql /
 * FeelTuning da zone. Chave => [padrão, mínimo, máximo, rótulo] (mesmos limites da zone).
 */
function combat_formula_feel_ranges(): array
{
    return [
        'feel_shake_scale_pct' => [100, 0, 300, 'Tremor: multiplicador global (%)'],
        'feel_nearby_radius' => [1500, 0, 10000, 'Tremor: raio de quem está perto (uu)'],
        'feel_nearby_scale_pct' => [35, 0, 200, 'Tremor: força para quem está perto (%)'],
        'feel_hit_stop_scale_pct' => [100, 0, 300, 'Hit-stop: multiplicador global (%)'],
        'feel_crit_bonus_pct' => [50, 0, 300, 'Tremor extra no crítico (%)'],
        'feel_vfx_intensity_pct' => [100, 0, 300, 'Intensidade global dos VFX (%)'],
        'feel_npc_basic_shake' => [0.3, 0, 5, 'Tremor do básico de NPC (0-5)'],
        'feel_npc_basic_hit_stop_ms' => [30, 0, 200, 'Hit-stop do básico de NPC (ms)'],
    ];
}

/**
 * Fases do golpe (F2, PLANO_FLUIDEZ_COMBATE_UE561 §7): padrões = add_strike_phases.sql / FeelTuning da zone.
 * Chave => [padrão, mínimo, máximo, rótulo].
 */
function combat_formula_strike_ranges(): array
{
    return [
        'feel_input_buffer_ms' => [450, 0, 1500, 'Fila de comando (ms)'],
        'feel_basic_hit_at_contact' => [1, 0, 1, 'Dano do básico no contato (0/1)'],
    ];
}

/**
 * Combo do básico (F3, PLANO_FLUIDEZ_COMBATE_UE561 §7.5): padrão = add_basic_combo.sql / FeelTuning da zone.
 * Chave => [padrão, mínimo, máximo, rótulo].
 */
function combat_formula_combo_ranges(): array
{
    return [
        'feel_combo_reset_ms' => [1600, 300, 10000, 'Combo volta ao golpe 1 depois de (ms)'],
    ];
}

/**
 * Combate action (A1, PLANO_COMBATE_ACTION_UE561): padrões = add_action_combat.sql / FeelTuning da zone.
 * Chave => [padrão, mínimo, máximo, rótulo].
 */
function combat_formula_action_ranges(): array
{
    return [
        'action_lagcomp_max_ms' => [200, 0, 400, 'Compensação de latência máxima (ms)'],
        'action_max_targets' => [3, 1, 10, 'Alvos por golpe action'],
        'action_debug_shapes' => [0, 0, 1, 'Desenhar cápsulas (0/1)'],
    ];
}

/** Colunas do combate action em consulta própria (banco sem add_action_combat.sql = padrões). */
function combat_formula_action_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_action_ranges() as $k => [$def]) {
        $out[$k] = $def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach ($out as $k => $def) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] combate action: ' . $e->getMessage());
    }
    return $out;
}

/**
 * Estamina e guarda (A2/A3): chave => [padrão, mín, máx, rótulo, decimal].
 * Mesmos limites do clamp da zone (CombatCoreEngine::loadActionVitalsTuning).
 */
function combat_formula_vitals_ranges(): array
{
    return [
        'stamina_max' => [100, 1, 1000, 'Estamina máxima', true],
        'stamina_regen_per_sec' => [20, 0, 1000, 'Regeneração da estamina (/s)', true],
        'stamina_regen_delay_ms' => [800, 0, 10000, 'Pausa antes da regeneração da estamina (ms)', false],
        'stamina_dash_cost' => [25, 0, 1000, 'Custo do dash', true],
        'dash_min_interval_ms' => [350, 150, 10000, 'Intervalo mínimo entre dashes (ms)', false],
        'stamina_sprint_per_sec' => [12, 0, 1000, 'Gasto da corrida (/s)', true],
        'sprint_min_stamina' => [10, 0, 1000, 'Estamina mínima para correr', true],
        'sprint_speed_pct' => [150, 100, 300, 'Velocidade da corrida (%)', false],
        'guard_max' => [100, 1, 1000, 'Guarda máxima', true],
        'guard_min_to_raise' => [20, 0, 1000, 'Guarda mínima para erguer', true],
        'guard_hold_drain_per_sec' => [5, 0, 1000, 'Gasto da guarda erguida (/s)', true],
        'guard_block_reduction_pct' => [70, 0, 100, 'Redução do dano bloqueado (%)', false],
        'guard_block_angle_deg' => [120, 10, 360, 'Cone do bloqueio (graus)', false],
        'guard_damage_factor_pct' => [50, 0, 1000, 'Guarda gasta por dano segurado (%)', false],
        'guard_regen_per_sec' => [15, 0, 1000, 'Regeneração da guarda (/s)', true],
        'guard_regen_delay_ms' => [1500, 0, 20000, 'Pausa antes da regeneração da guarda (ms)', false],
        'guard_break_stun_ms' => [1200, 0, 10000, 'Atordoamento da quebra de guarda (ms)', false],
        'parry_window_ms' => [150, 0, 1000, 'Janela do parry (ms)', false],
        'parry_stun_ms' => [800, 0, 10000, 'Atordoamento do parry (ms)', false],
        'guard_move_speed_pct' => [50, 10, 100, 'Velocidade andando em guarda (%)', false],
    ];
}

/** Colunas de estamina/guarda em consulta própria (banco sem add_action_stamina_guard.sql = padrões). */
function combat_formula_vitals_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_vitals_ranges() as $k => [$def, , , , $isFloat]) {
        $out[$k] = $isFloat ? (float)$def : (int)$def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach (combat_formula_vitals_ranges() as $k => [, , , , $isFloat]) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = $isFloat ? (float)$row[$k] : (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] estamina/guarda: ' . $e->getMessage());
    }
    return $out;
}

/**
 * Posicionamento (A6): cones de frente e de costas do alvo. chave => [padrão, mín, máx, rótulo].
 * Mesmos limites do PositionBonus::clampArcs da zone (frente + costas ≤ 360).
 */
function combat_formula_position_ranges(): array
{
    return [
        'position_front_arc_deg' => [120, 0, 300, 'Cone da frente (graus)'],
        'position_back_arc_deg' => [90, 0, 300, 'Cone das costas (graus)'],
    ];
}

/** Cones em consulta própria (banco sem add_action_position_bonus.sql = padrões). */
function combat_formula_position_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_position_ranges() as $k => [$def]) {
        $out[$k] = (int)$def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach (array_keys($out) as $k) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] posicionamento: ' . $e->getMessage());
    }
    return $out;
}

/**
 * Equilíbrio (A7): recuperação, durações, i-frames, dano no chão e PvP. chave => [padrão, mín, máx, rótulo].
 * Mesmos limites do Poise::clampConfig da zone.
 */
function combat_formula_poise_ranges(): array
{
    return [
        'poise_regen_per_sec' => [25, 0, 1000, 'Recuperação do equilíbrio por segundo'],
        'poise_regen_delay_ms' => [3000, 0, 30000, 'Atraso da recuperação (ms)'],
        'poise_skill_default' => [20, 0, 10000, 'Equilíbrio padrão das skills'],
        'poise_stagger_ms' => [500, 100, 3000, 'Duração do cambaleio (ms)'],
        'poise_knockdown_ms' => [1500, 300, 6000, 'Tempo no chão (ms)'],
        'poise_getup_iframes_ms' => [600, 0, 3000, 'I-frames ao levantar (ms)'],
        'poise_downed_damage_pct' => [70, 0, 200, 'Dano recebido no chão (%)'],
        'poise_break_immunity_ms' => [1500, 0, 10000, 'Imunidade depois de quebrar (ms)'],
        'poise_pvp' => [1, 0, 1, 'Equilíbrio no PvP'],
    ];
}

/** Equilíbrio em consulta própria (banco sem add_action_poise.sql = padrões). */
function combat_formula_poise_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_poise_ranges() as $k => [$def]) {
        $out[$k] = (int)$def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach (array_keys($out) as $k) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] equilíbrio: ' . $e->getMessage());
    }
    return $out;
}

/**
 * Esquiva perfeita (A8): janela, estamina devolvida e crítico do contra-ataque. chave => [padrão, mín, máx,
 * rótulo, decimal]. Mesmos limites do clamp da zone (CombatCoreEngine::loadActionVitalsTuning).
 */
function combat_formula_defense_ranges(): array
{
    return [
        'perfect_dodge_window_ms' => [120, 0, 1000, 'Janela da esquiva perfeita (ms)', false],
        'perfect_dodge_stamina' => [25, 0, 1000, 'Estamina devolvida na esquiva perfeita', true],
        'perfect_dodge_crit_pct' => [100, 0, 100, 'Crítico do contra-ataque (%)', false],
        'perfect_dodge_bonus_ms' => [2000, 0, 10000, 'Tempo para usar o contra-ataque (ms)', false],
    ];
}

/** Esquiva perfeita em consulta própria (banco sem add_action_defense.sql = padrões). */
function combat_formula_defense_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_defense_ranges() as $k => [$def, , , , $isFloat]) {
        $out[$k] = $isFloat ? (float)$def : (int)$def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach (combat_formula_defense_ranges() as $k => [, , , , $isFloat]) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = $isFloat ? (float)$row[$k] : (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] esquiva perfeita: ' . $e->getMessage());
    }
    return $out;
}

/** Coluna do combo em consulta própria (banco sem add_basic_combo.sql = padrão). */
function combat_formula_combo_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_combo_ranges() as $k => [$def]) {
        $out[$k] = $def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach ($out as $k => $def) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] combo do básico: ' . $e->getMessage());
    }
    return $out;
}

/** Colunas das fases do golpe em consulta própria (banco sem add_strike_phases.sql = padrões). */
function combat_formula_strike_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_strike_ranges() as $k => [$def]) {
        $out[$k] = $def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach ($out as $k => $def) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] fases do golpe: ' . $e->getMessage());
    }
    return $out;
}

/** Colunas da sensação em consulta própria (banco sem add_combat_impact_feel.sql = padrões). */
function combat_formula_feel_load(PDO $pdo): array
{
    $out = [];
    foreach (combat_formula_feel_ranges() as $k => [$def]) {
        $out[$k] = $def;
    }
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach ($out as $k => $def) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = $k === 'feel_npc_basic_shake' ? (float)$row[$k] : (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] sensação: ' . $e->getMessage());
    }
    return $out;
}

/** Colunas do dash em consulta própria: banco sem o SQL novo não derruba as fórmulas. */
function combat_formula_dash_load(PDO $pdo): array
{
    $out = combat_formula_dash_defaults();
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach ($out as $k => $def) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = (int)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] dash: ' . $e->getMessage());
    }
    return $out;
}

/** Linha id = 1 com padrões para o que faltar (tabela ausente = só padrões). */
function combat_formula_load(PDO $pdo): array
{
    $out = combat_formula_defaults();
    try {
        $cols = implode(', ', array_keys($out));
        $row = $pdo->query("SELECT {$cols} FROM combat_formula_settings WHERE id = 1")->fetch(PDO::FETCH_ASSOC);
        if (is_array($row)) {
            foreach ($out as $k => $def) {
                if (isset($row[$k]) && $row[$k] !== null) {
                    $out[$k] = $k === 'double_damage_pct' ? (int)$row[$k] : (float)$row[$k];
                }
            }
        }
    } catch (Throwable $e) {
        error_log('[combat_formula_helper] ' . $e->getMessage());
    }
    return $out + combat_formula_dash_load($pdo) + combat_formula_feel_load($pdo) + combat_formula_strike_load($pdo)
        + combat_formula_combo_load($pdo) + combat_formula_action_load($pdo) + combat_formula_vitals_load($pdo)
        + combat_formula_position_load($pdo) + combat_formula_poise_load($pdo) + combat_formula_defense_load($pdo);
}

function combat_formula_ratio(float $points, float $k): float
{
    if ($points <= 0 || $k <= 0) {
        return 0.0;
    }
    return $points / ($points + $k);
}

/** % efetivos do próprio personagem (contra alvo sem resistência / atacante do mesmo nível). */
function combat_formula_effective(array $f, array $combat, int $level): array
{
    $crit = $f['crit_base_pct'] + $f['crit_bonus_max_pct'] * combat_formula_ratio((float)($combat['critical'] ?? 0), $f['crit_k']);
    $double = $f['double_max_pct'] * combat_formula_ratio((float)($combat['double_attack_rate'] ?? 0), $f['double_k']);
    $defK = $f['defense_k_base'] + $f['defense_k_per_level'] * max(1, $level);
    $defCap = $f['defense_cap_pct'] / 100.0;
    return [
        'critical_pct' => round(min($crit, $f['crit_cap_pct']), 1),
        'double_attack_pct' => round(min($double, 100), 1),
        'accuracy_bonus_pct' => round($f['hit_accuracy_bonus_pct'] * combat_formula_ratio((float)($combat['accuracy'] ?? 0), $f['hit_accuracy_k']), 1),
        'dodge_pct' => round($f['hit_dodge_max_pct'] * combat_formula_ratio((float)($combat['dodge'] ?? 0), $f['hit_dodge_k']), 1),
        'critical_resistance_pct' => round(100 * combat_formula_ratio((float)($combat['critical_resistance'] ?? 0), $f['crit_resist_k']), 1),
        'double_attack_resistance_pct' => round(100 * combat_formula_ratio((float)($combat['double_attack_resistance'] ?? 0), $f['double_resist_k']), 1),
        'physical_defense_pct' => round(100 * min(combat_formula_ratio((float)($combat['physical_defense'] ?? 0), $defK), $defCap), 1),
        'magic_defense_pct' => round(100 * min(combat_formula_ratio((float)($combat['magic_defense'] ?? 0), $defK), $defCap), 1),
    ];
}
