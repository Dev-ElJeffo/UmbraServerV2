<?php
/**
 * Helpers CRUD admin da tabela classes.
 */

function class_has_anim_set_column(PDO $pdo): bool
{
    static $cached = null;
    if ($cached !== null) {
        return $cached;
    }
    try {
        $stmt = $pdo->query("SHOW COLUMNS FROM classes LIKE 'anim_set_json'");
        $cached = $stmt && $stmt->rowCount() > 0;
    } catch (Throwable $e) {
        $cached = false;
    }
    return $cached;
}

function class_has_mesh_path_columns(PDO $pdo): bool
{
    static $cached = null;
    if ($cached !== null) {
        return $cached;
    }
    try {
        $stmt = $pdo->query("SHOW COLUMNS FROM classes LIKE 'skeletal_mesh_path'");
        $cached = $stmt && $stmt->rowCount() > 0;
    } catch (Throwable $e) {
        $cached = false;
    }
    return $cached;
}

function class_modular_mesh_columns(): array
{
    return [
        'torso_mesh_path',
        'arms_mesh_path',
        'legs_mesh_path',
        'feet_mesh_path',
        'main_hand_mesh_path',
        'off_hand_mesh_path',
    ];
}

/** F5: animação e falas do palco de seleção/criação (scripts/add_class_showcase_paths.sql). */
function class_showcase_columns(): array
{
    // showcase_set: conjunto nível 50 da fila da criação (scripts/add_classes_showcase_set.sql)
    return ['showcase_anim_path', 'selection_voice_path', 'creation_voice_path', 'showcase_set'];
}

/** Colunas F5 que existem no schema atual (antes da migration: nenhuma). */
function class_showcase_columns_for_db(PDO $pdo): array
{
    $cols = [];
    foreach (class_showcase_columns() as $col) {
        if (class_column_exists($pdo, $col)) {
            $cols[] = $col;
        }
    }
    return $cols;
}

function class_showcase_select_sql(PDO $pdo): string
{
    $cols = class_showcase_columns_for_db($pdo);
    return empty($cols) ? '' : ', ' . implode(', ', $cols);
}

function class_legacy_hand_mesh_columns(): array
{
    return ['left_hand_mesh_path', 'right_hand_mesh_path'];
}

function class_table_columns(PDO $pdo): array
{
    static $cache = [];
    $key = spl_object_hash($pdo);
    if (isset($cache[$key])) {
        return $cache[$key];
    }
    $cols = [];
    try {
        $stmt = $pdo->query('SHOW COLUMNS FROM classes');
        if ($stmt) {
            while ($row = $stmt->fetch(PDO::FETCH_ASSOC)) {
                if (!empty($row['Field'])) {
                    $cols[(string)$row['Field']] = true;
                }
            }
        }
    } catch (Throwable $e) {
        // ignore
    }
    $cache[$key] = $cols;
    return $cols;
}

/** A6: colunas de posicionamento => [mín, máx, padrão] (iguais ao PositionBonus::clampBonus). */
function class_position_ranges(): array
{
    return [
        'back_damage_pct' => [50, 300, 110],
        'back_crit_pct' => [0, 100, 0],
        'flank_damage_pct' => [50, 300, 100],
        'flank_crit_pct' => [0, 100, 0],
    ];
}

/** A7: colunas de equilíbrio => [mín, máx, padrão] (iguais ao Poise::clampMax/clampDamage da zone). */
function class_poise_ranges(): array
{
    return [
        'poise_max' => [0, 10000, 100],
        'basic_poise_damage' => [0, 10000, 10],
    ];
}

/**
 * A10 (add_action_charge_fury.sql): fúria da classe => [mín, máx, padrão] (iguais ao clamp do loadClassFury da zone).
 * As de class_fury_decimal_columns() aceitam uma casa decimal.
 */
function class_fury_ranges(): array
{
    return [
        'fury_enabled' => [0, 1, 0],
        'fury_max' => [1, 1000, 100],
        'fury_per_block' => [0, 1000, 4],
        'fury_per_parry' => [0, 1000, 20],
        'fury_per_hit_taken' => [0, 1000, 2],
        'fury_decay_per_sec' => [0, 1000, 8],
        'fury_decay_delay_ms' => [0, 60000, 4000],
        'fury_damage_pct' => [0, 200, 15],
        'fury_charge_bonus_pct' => [0, 500, 50],
    ];
}

function class_fury_decimal_columns(): array
{
    return ['fury_per_block', 'fury_per_parry', 'fury_per_hit_taken', 'fury_decay_per_sec'];
}

/**
 * A10 (add_action_class_guard.sql): guarda e parry da classe (Templar/Martial) => [mín, máx, padrão],
 * iguais ao clamp do loadClassFury da zone. 0 = usa as Fórmulas.
 */
function class_guard_ranges(): array
{
    return [
        'guard_move_speed_pct' => [0, 100, 0],
        'block_reduction_bonus_pct' => [0, 100, 0],
        'parry_window_bonus_ms' => [0, 1000, 0],
        'parry_counter_ms' => [0, 10000, 0],
        'parry_counter_crit_pct' => [0, 100, 0],
        'parry_combo_skip' => [0, 1, 0],
        // Assassin (add_action_class_ambush.sql).
        'perfect_dodge_bonus_ms' => [0, 1000, 0],
        'ambush_ms' => [0, 10000, 0],
        'ambush_crit_pct' => [0, 100, 0],
        'ambush_back_damage_pct' => [0, 500, 0],
    ];
}

/** Todas as colunas do combate action na classe (posição, equilíbrio, fúria, guarda). */
function class_action_ranges(): array
{
    return class_position_ranges() + class_poise_ranges() + class_fury_ranges() + class_guard_ranges();
}

/** ", back_damage_pct, ..., poise_max, ..., fury_*" só com as colunas que existem (list_classes). */
function class_position_select_sql(PDO $pdo): string
{
    $all = array_keys(class_action_ranges());
    $cols = array_values(array_filter($all, static fn($c) => class_column_exists($pdo, $c)));
    return empty($cols) ? '' : ', ' . implode(', ', $cols);
}

function class_column_exists(PDO $pdo, string $column): bool
{
    $cols = class_table_columns($pdo);
    return isset($cols[$column]);
}

/** Colunas modulares que existem de fato no schema atual (inclui legacy left/right). */
function class_modular_mesh_columns_for_db(PDO $pdo): array
{
    $cols = [];
    foreach (class_modular_mesh_columns() as $col) {
        if (class_column_exists($pdo, $col)) {
            $cols[] = $col;
        }
    }
    foreach (class_legacy_hand_mesh_columns() as $legacy) {
        if (class_column_exists($pdo, $legacy)) {
            $cols[] = $legacy;
        }
    }
    return $cols;
}

function class_has_modular_mesh_columns(PDO $pdo): bool
{
    return count(class_modular_mesh_columns_for_db($pdo)) > 0;
}

function class_modular_mesh_select_sql(PDO $pdo): string
{
    $cols = class_modular_mesh_columns_for_db($pdo);
    if (empty($cols)) {
        return '';
    }
    return ', ' . implode(', ', $cols);
}

function class_apply_modular_mesh_payload(PDO $pdo, array $data, array &$fields, bool $forUpdate): void
{
    $available = array_flip(class_modular_mesh_columns_for_db($pdo));
    foreach (class_modular_mesh_columns() as $meshCol) {
        if ($forUpdate && !array_key_exists($meshCol, $data)) {
            continue;
        }
        if (!$forUpdate && !array_key_exists($meshCol, $data)) {
            continue;
        }
        $val = $data[$meshCol] ?? null;
        $normalized = ($val === null || $val === '') ? null : trim((string)$val);
        if (isset($available[$meshCol])) {
            $fields[$meshCol] = $normalized;
            continue;
        }
        if ($meshCol === 'arms_mesh_path' && $normalized !== null) {
            if (isset($available['left_hand_mesh_path'])) {
                $fields['left_hand_mesh_path'] = $normalized;
            }
            if (isset($available['right_hand_mesh_path'])) {
                $fields['right_hand_mesh_path'] = $normalized;
            }
        }
    }
}

function class_encode_anim_json($value): ?string
{
    if ($value === null || $value === '') {
        return null;
    }
    if (is_array($value) || is_object($value)) {
        $json = json_encode($value, JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES);
        return $json === false ? null : $json;
    }
    $raw = trim((string)$value);
    if ($raw === '' || strtolower($raw) === 'null') {
        return null;
    }
    json_decode($raw, true);
    return json_last_error() === JSON_ERROR_NONE ? $raw : null;
}

function class_payload_fields(array $data, bool $forUpdate, bool $includeAnim, ?PDO $pdo = null): array
{
    $fields = [];
    $map = [
        'class_name' => 'string',
        'class_description' => 'string',
        'base_strength' => 'int',
        'base_dexterity' => 'int',
        'base_intelligence' => 'int',
        'base_vitality' => 'int',
        'base_luck' => 'int',
        'base_health' => 'int',
        'base_mana' => 'int',
        'base_stamina' => 'int',
        'base_physical_attack' => 'int',
        'base_magic_attack' => 'int',
        'damage_type' => 'damage_type',
        'base_physical_defense' => 'int',
        'base_magic_defense' => 'int',
        'base_accuracy' => 'int',
        'base_dodge' => 'int',
        'base_critical' => 'int',
        'base_movement' => 'int',
        'base_critical_resistance' => 'int',
        'base_double_attack_resistance' => 'int',
        'base_double_attack_rate' => 'int',
    ];
    foreach ($map as $col => $type) {
        if ($col === 'damage_type' && $pdo instanceof PDO && !class_column_exists($pdo, 'damage_type')) {
            continue;
        }
        if ($forUpdate && !array_key_exists($col, $data)) {
            continue;
        }
        if ($type === 'int') {
            $fields[$col] = (int)($data[$col] ?? 0);
        } elseif ($type === 'damage_type') {
            $dt = strtoupper(trim((string)($data[$col] ?? 'PHYSICAL')));
            $fields[$col] = in_array($dt, ['MAGIC', 'TRUE'], true) ? $dt : 'PHYSICAL';
        } else {
            $val = $data[$col] ?? '';
            $fields[$col] = $val === null ? null : (string)$val;
        }
    }
    if ($includeAnim && (!$forUpdate || array_key_exists('anim_set_json', $data))) {
        $fields['anim_set_json'] = class_encode_anim_json($data['anim_set_json'] ?? null);
    }
    foreach (['skeletal_mesh_path', 'anim_blueprint_path'] as $meshCol) {
        if ($forUpdate && !array_key_exists($meshCol, $data)) {
            continue;
        }
        if (!$forUpdate && !array_key_exists($meshCol, $data)) {
            continue;
        }
        $val = $data[$meshCol] ?? null;
        $fields[$meshCol] = ($val === null || $val === '') ? null : trim((string)$val);
    }
    if ($pdo instanceof PDO) {
        class_apply_modular_mesh_payload($pdo, $data, $fields, $forUpdate);
        // F5: paths do palco (só se a coluna existir; vazio = NULL).
        foreach (class_showcase_columns_for_db($pdo) as $showcaseCol) {
            if (!array_key_exists($showcaseCol, $data)) {
                continue;
            }
            $val = $data[$showcaseCol];
            $fields[$showcaseCol] = ($val === null || trim((string)$val) === '') ? null : trim((string)$val);
        }
    } else {
        foreach (class_modular_mesh_columns() as $meshCol) {
            if ($forUpdate && !array_key_exists($meshCol, $data)) {
                continue;
            }
            if (!$forUpdate && !array_key_exists($meshCol, $data)) {
                continue;
            }
            $val = $data[$meshCol] ?? null;
            $fields[$meshCol] = ($val === null || $val === '') ? null : trim((string)$val);
        }
    }
    // A6 (add_action_position_bonus.sql): bônus pelas costas e pelos flancos, com o clamp da zone.
    if ($pdo instanceof PDO) {
        // A7 (add_action_poise.sql): equilíbrio da classe, mesmo tratamento. A10: fúria também.
        foreach (class_action_ranges() as $posCol => [$min, $max, $def]) {
            if (!class_column_exists($pdo, $posCol)) {
                continue;
            }
            if (!array_key_exists($posCol, $data)) {
                if ($forUpdate) {
                    continue;
                }
                $fields[$posCol] = $def;
                continue;
            }
            $fields[$posCol] = in_array($posCol, class_fury_decimal_columns(), true)
                ? round(max($min, min($max, (float)$data[$posCol])), 1)
                : max($min, min($max, (int)$data[$posCol]));
        }
    }
    if (!$forUpdate) {
        $name = trim((string)($fields['class_name'] ?? ''));
        if ($name === '') {
            throw new InvalidArgumentException('class_name é obrigatório');
        }
        $fields['class_name'] = $name;
    }
    return $fields;
}
