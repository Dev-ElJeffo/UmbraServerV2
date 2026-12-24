<?php
/**
 * Helpers compartilhados para CRUD admin de skills.
 */
require_once __DIR__ . '/skill_effect_schema_helpers.php';

function skill_bool_int($v): int
{
    if (is_bool($v)) return $v ? 1 : 0;
    return ((int)$v) ? 1 : 0;
}

function skill_json_or_null($v): ?string
{
    if ($v === null || $v === '') return null;
    if (is_array($v) || is_object($v)) {
        return json_encode($v, JSON_UNESCAPED_UNICODE);
    }
    $s = trim((string)$v);
    if ($s === '' || strtolower($s) === 'null') return null;
    json_decode($s);
    if (json_last_error() !== JSON_ERROR_NONE) {
        throw new InvalidArgumentException('JSON inválido: ' . json_last_error_msg());
    }
    return $s;
}

function skill_has_input(array $data, string $key, array $aliases = []): bool
{
    if (array_key_exists($key, $data)) return true;
    foreach ($aliases as $alias) {
        if (array_key_exists($alias, $data)) return true;
    }
    return false;
}

function skill_input_value(array $data, string $key, array $aliases = [])
{
    if (array_key_exists($key, $data)) return $data[$key];
    foreach ($aliases as $alias) {
        if (array_key_exists($alias, $data)) return $data[$alias];
    }
    return null;
}

/** @return array{0:array,1:array} [columns => values] for INSERT/UPDATE */
function skill_payload_fields(array $data, bool $forUpdate = false): array
{
    $defs = [
        'skill_key' => ['trim', ''],
        'skill_name' => ['trim', ''],
        'class_id' => ['int', 0],
        'skill_order' => ['int', 1],
        'required_level' => ['int', 1],
        'skill_cost' => ['int', 1],
        'max_rank' => ['int', 5],
        // R5: progressão por rank (colunas opcionais; só grava se vier no payload).
        'rank_growth_percent' => ['growth', null],
        'rank_cost_step' => ['int', 1],
        'rank_level_step' => ['int', 4],
        // Árvore de skills (add_skills_tree_fields.sql; colunas opcionais, só grava se vier no payload).
        'prereq_skill_id' => ['nullable_id', null],
        'prereq_rank' => ['int', 1],
        'tree_row' => ['nullable_pos', null],
        'tree_column' => ['nullable_pos', null],
        'type_id' => ['int', 1],
        'target_id' => ['int', 2],
        'element_id' => ['int', 1],
        'scaling_stat_id' => ['int', 1],
        'damage_type' => ['damage_type', 'PHYSICAL'],
        'str_scaling' => ['int', 0],
        'dex_scaling' => ['int', 0],
        'vit_scaling' => ['int', 0],
        'int_scaling' => ['int', 0],
        'lck_scaling' => ['int', 0],
        'power_coef' => ['int', 100],
        'secondary_coef' => ['int', 0],
        'resource_type' => ['resource', 'MANA'],
        'resource_cost' => ['int', 0],
        'resource_cost_percent' => ['int', 0],
        'cooldown_ms' => ['int', 0],
        'cast_time_ms' => ['int', 0],
        'duration_ms' => ['int', 0],
        'range_min' => ['int', 0],
        'range_max' => ['int', 100],
        'area_radius' => ['int', 0],
        // Skill shot (add_skills_aim_shape.sql; colunas opcionais, só grava se vier no payload).
        'aim_mode' => ['aim_mode', 0],
        'shape_length' => ['uint16', 0],
        'shape_width' => ['uint16', 0],
        'shape_angle_deg' => ['angle', 0],
        'travel_speed' => ['uint16', 0],
        'aim_flags' => ['uint8', 0],
        'projectile_vfx_path' => ['raw', null],
        'is_stackable' => ['bool', 0],
        'max_stacks' => ['int', 1],
        'can_crit' => ['bool', 1],
        'ignores_defense' => ['bool', 0],
        'is_interrupt' => ['bool', 0],
        'requires_target' => ['bool', 1],
        'can_move_while_casting' => ['bool', 0],
        'include_caster' => ['bool', 0],
        'threat_modifier' => ['int', 100],
        'pvp_modifier' => ['int', 100],
        'icon_path' => ['raw', null],
        'vfx_key' => ['raw', null],
        'vfx_path' => ['raw', null],
        'hit_vfx_path' => ['raw', null],
        'buff_vfx_path' => ['raw', null],
        'sfx_key' => ['raw', null],
        'sfx_path' => ['raw', null],
        'cast_anim_path' => ['raw', null],
        'hit_window_ms' => ['int', null],
        // Sensação de impacto (add_combat_impact_feel.sql): vazio = automático pelo tipo.
        'impact_shake' => ['impact_shake', null],
        'hit_stop_ms' => ['hit_stop', null],
        // Fases do golpe (add_strike_phases.sql): vazio = automático (marca do clipe ou padrão do cliente).
        'link_ms' => ['strike_ms', null],
        'cancel_ms' => ['strike_ms', null],
        'super_armor' => ['bool', 0],
        // A7 (add_action_poise.sql): equilíbrio tirado do alvo (0 = padrão das Fórmulas). Só cambaleia;
        // a derrubada é o efeito KNOCKDOWN no effects_json (a coluna knockdown não é mais usada).
        'poise_damage' => ['int', 0],
        // A8 (add_action_defense.sql): guarda frontal e i-frames da skill, em ms do início do cast.
        'frontal_guard_ms' => ['int', 0],
        'frontal_guard_pct' => ['int', 0],
        'iframe_start_ms' => ['int', 0],
        'iframe_end_ms' => ['int', 0],
        // A9 (add_skill_max_targets.sql): limite de alvos da forma (0 = 10; 1 = só o primeiro).
        'max_targets' => ['int', 0],
        // A10 (add_action_charge_fury.sql): golpe carregado do básico (charge_max_ms 0 = não carrega).
        'charge_max_ms' => ['charge', 0],
        'charge_damage_pct' => ['charge', 250],
        'charge_poise_pct' => ['charge', 300],
        'charge_stamina_per_sec' => ['charge', 10],
        'charge_move_speed_pct' => ['charge', 40],
        'charge_super_armor_pct' => ['charge', 100],
        // A10 (add_skills_channel_beam.sql): feixe canalizado (aim_mode 9). 0 = padrão da zone.
        'channel_ms' => ['channel', 0],
        'channel_tick_ms' => ['channel', 0],
        'channel_turn_dps' => ['channel', 0],
        'channel_move_pct' => ['channel', 0],
        // Salto (add_skills_leap_takeoff_ms.sql): ms em que os pés saem do chão; vazio = 1/4 do cast.
        'leap_takeoff_ms' => ['strike_ms', null],
        // Combo do básico (add_basic_combo.sql): contato por etapa, "380,330,..."; vazio = hit_window_ms.
        'combo_hit_ms' => ['combo_list', null],
        // Combate action (add_action_combat.sql): cápsulas de acerto por golpe; vazio = padrão pelo alcance.
        'hit_shapes_json' => ['hit_shapes', null],
        'description' => ['raw', null],
        'tooltip_template' => ['raw', null],
        'server_tags' => ['json', null],
        'effects_json' => ['json', null, ['effects']],
        'is_enabled' => ['bool', 1],
        'is_basic_attack' => ['bool', 0],
    ];

    $fields = [];
    foreach ($defs as $col => $spec) {
        $kind = $spec[0];
        $default = $spec[1];
        $aliases = $spec[2] ?? [];
        $optionalSchema = in_array($col, ['sfx_path', 'cast_anim_path', 'hit_window_ms', 'is_basic_attack', 'buff_vfx_path',
            'rank_growth_percent', 'rank_cost_step', 'rank_level_step',
            'prereq_skill_id', 'prereq_rank', 'tree_row', 'tree_column',
            'aim_mode', 'shape_length', 'shape_width', 'shape_angle_deg', 'travel_speed', 'aim_flags',
            'projectile_vfx_path', 'impact_shake', 'hit_stop_ms', 'link_ms', 'cancel_ms', 'super_armor',
            'combo_hit_ms', 'leap_takeoff_ms', 'hit_shapes_json', 'poise_damage',
            'frontal_guard_ms', 'frontal_guard_pct', 'iframe_start_ms', 'iframe_end_ms', 'max_targets',
            'charge_max_ms', 'charge_damage_pct', 'charge_poise_pct', 'charge_stamina_per_sec',
            'charge_move_speed_pct', 'charge_super_armor_pct',
            'channel_ms', 'channel_tick_ms', 'channel_turn_dps', 'channel_move_pct'], true);
        if (($forUpdate || $optionalSchema) && !skill_has_input($data, $col, $aliases)) {
            continue;
        }
        $raw = skill_has_input($data, $col, $aliases) ? skill_input_value($data, $col, $aliases) : $default;
        switch ($kind) {
            case 'trim':
                $fields[$col] = trim((string)($raw ?? ''));
                break;
            case 'int':
                $fields[$col] = $raw === null ? null : (int)$raw;
                break;
            case 'charge':
                // A10: faixas iguais às da zone; vazio/inválido = padrão.
                $ranges = [
                    'charge_max_ms' => [0, 5000],
                    'charge_damage_pct' => [100, 1000],
                    'charge_poise_pct' => [100, 1000],
                    'charge_stamina_per_sec' => [0, 1000],
                    'charge_move_speed_pct' => [0, 100],
                    'charge_super_armor_pct' => [0, 101],
                ];
                [$lo, $hi] = $ranges[$col];
                $num = ($raw === null || $raw === '' || !is_numeric($raw)) ? $default : $raw;
                $fields[$col] = $col === 'charge_stamina_per_sec'
                    ? round(max($lo, min($hi, (float)$num)), 1)
                    : max($lo, min($hi, (int)$num));
                break;
            case 'channel':
                // A10: 0 = padrão da zone (2500 ms, 250 ms, 360°/s, 40%); faixas iguais às da zone.
                $ranges = [
                    'channel_ms' => [300, 10000],
                    'channel_tick_ms' => [100, 2000],
                    'channel_turn_dps' => [30, 1440],
                    'channel_move_pct' => [5, 100],
                ];
                [$lo, $hi] = $ranges[$col];
                $num = ($raw === null || $raw === '' || !is_numeric($raw)) ? 0 : (int)$raw;
                $fields[$col] = $num <= 0 ? 0 : max($lo, min($hi, $num));
                break;
            case 'bool':
                $fields[$col] = skill_bool_int($raw ?? 0);
                break;
            case 'growth':
                // Vazio ou negativo = NULL (padrão por tipo de efeito); 0 = não escala; teto 100%.
                if ($raw === null || $raw === '' || !is_numeric($raw) || (float)$raw < 0) {
                    $fields[$col] = null;
                } else {
                    $fields[$col] = min(100.0, round((float)$raw, 2));
                }
                break;
            case 'nullable_id':
                // Vazio, 0 ou negativo = sem pré-requisito (NULL).
                $fields[$col] = ($raw === null || $raw === '' || (int)$raw <= 0) ? null : (int)$raw;
                break;
            case 'nullable_pos':
                // Vazio ou negativo = posição automática (NULL); teto 50.
                $fields[$col] = ($raw === null || $raw === '' || !is_numeric($raw) || (int)$raw < 0)
                    ? null : min(50, (int)$raw);
                break;
            case 'aim_mode':
                // 0 alvo .. 7 salto (PLANO_SKILL_SHOT.md §3), 8 arremesso e 9 feixe (A10); fora da faixa = 0.
                $mode = (int)($raw ?? 0);
                $fields[$col] = ($mode >= 0 && $mode <= 9) ? $mode : 0;
                break;
            case 'uint16':
                $fields[$col] = max(0, min(65535, (int)($raw ?? 0)));
                break;
            case 'uint8':
                $fields[$col] = max(0, min(255, (int)($raw ?? 0)));
                break;
            case 'angle':
                $fields[$col] = max(0, min(360, (int)($raw ?? 0)));
                break;
            case 'impact_shake':
                // Vazio ou negativo = NULL (automático); teto 5,0.
                $fields[$col] = ($raw === null || $raw === '' || !is_numeric($raw) || (float)$raw < 0)
                    ? null : min(5.0, round((float)$raw, 1));
                break;
            case 'hit_stop':
                // Vazio ou negativo = NULL (automático); teto 200 ms.
                $fields[$col] = ($raw === null || $raw === '' || !is_numeric($raw) || (int)$raw < 0)
                    ? null : min(200, (int)$raw);
                break;
            case 'strike_ms':
                // Vazio, 0 ou negativo = NULL (automático); teto 5000 ms.
                $fields[$col] = ($raw === null || $raw === '' || !is_numeric($raw) || (int)$raw <= 0)
                    ? null : min(5000, (int)$raw);
                break;
            case 'combo_list':
                // Até 8 números (ms, teto 3000) separados por vírgula; item vazio/inválido = 0 (usa o
                // hit_window_ms naquela etapa); tudo vazio = NULL.
                $items = preg_split('/[;,]/', (string)($raw ?? ''));
                $vals = [];
                foreach ($items as $it) {
                    $it = trim($it);
                    $vals[] = ($it !== '' && ctype_digit($it)) ? min(3000, (int)$it) : 0;
                }
                $vals = array_slice($vals, 0, 8);
                while ($vals !== [] && end($vals) === 0) {
                    array_pop($vals);   // 0 no fim = padrão; não precisa gravar
                }
                $fields[$col] = array_sum($vals) > 0 ? implode(',', $vals) : null;
                break;
            case 'hit_shapes':
                // JSON de cápsulas (lista de golpes ou lista simples); a zone valida cada campo e limita.
                $txt = trim((string)($raw ?? ''));
                if ($txt === '' || strtolower($txt) === 'null') {
                    $fields[$col] = null;
                    break;
                }
                if (strlen($txt) > 4000) {
                    throw new InvalidArgumentException('Cápsulas do golpe: JSON grande demais (máx. 4000 caracteres)');
                }
                $decoded = json_decode($txt, true);
                if (json_last_error() !== JSON_ERROR_NONE || !is_array($decoded)) {
                    throw new InvalidArgumentException('Cápsulas do golpe: JSON inválido');
                }
                $fields[$col] = json_encode($decoded, JSON_UNESCAPED_UNICODE);
                break;
            case 'resource':
                $rt = strtoupper((string)($raw ?? 'MANA'));
                $fields[$col] = in_array($rt, ['MANA', 'HEALTH', 'STAMINA', 'NONE'], true) ? $rt : 'MANA';
                break;
            case 'damage_type':
                $dt = strtoupper(trim((string)($raw ?? 'PHYSICAL')));
                $fields[$col] = in_array($dt, ['MAGIC', 'TRUE'], true) ? $dt : 'PHYSICAL';
                break;
            case 'json':
                if ($col === 'effects_json' && $raw !== null && $raw !== '') {
                    $normalized = skill_normalize_effects($raw);
                    $fields[$col] = json_encode($normalized, JSON_UNESCAPED_UNICODE);
                    break;
                }
                $fields[$col] = skill_json_or_null($raw);
                break;
            default:
                $fields[$col] = $raw;
        }
    }

    if (isset($fields['max_rank'])) {
        $fields['max_rank'] = max(1, (int)$fields['max_rank']);
    }
    if (isset($fields['max_stacks'])) {
        $fields['max_stacks'] = max(1, (int)$fields['max_stacks']);
    }
    if (array_key_exists('prereq_rank', $fields)) {
        $fields['prereq_rank'] = max(1, min(20, (int)$fields['prereq_rank']));
    }
    foreach (['rank_cost_step', 'rank_level_step'] as $stepCol) {
        if (array_key_exists($stepCol, $fields)) {
            $fields[$stepCol] = max(0, min(20, (int)$fields[$stepCol]));
        }
    }

    if (!$forUpdate) {
        if (($fields['skill_key'] ?? '') === '' || ($fields['skill_name'] ?? '') === '' || (int)($fields['class_id'] ?? 0) <= 0) {
            throw new InvalidArgumentException('skill_key, skill_name e class_id são obrigatórios');
        }
    } else {
        if (array_key_exists('skill_key', $fields) && $fields['skill_key'] === '') unset($fields['skill_key']);
        if (array_key_exists('skill_name', $fields) && $fields['skill_name'] === '') unset($fields['skill_name']);
        if (array_key_exists('class_id', $fields) && (int)$fields['class_id'] <= 0) unset($fields['class_id']);
    }

    return $fields;
}

/**
 * Árvore de skills: tira do payload as colunas da árvore se a migration ainda não rodou
 * e impede pré-requisito em si mesma ou em ciclo (A → B → A).
 */
function skill_tree_sanitize_fields(PDO $pdo, array $fields, int $skillId = 0): array
{
    // Também tira as colunas do skill shot se add_skills_aim_shape.sql ainda não rodou.
    foreach (['prereq_skill_id', 'prereq_rank', 'tree_row', 'tree_column',
              'aim_mode', 'shape_length', 'shape_width', 'shape_angle_deg', 'travel_speed', 'aim_flags',
              'projectile_vfx_path', 'impact_shake', 'hit_stop_ms', 'link_ms', 'cancel_ms', 'super_armor',
              'combo_hit_ms', 'leap_takeoff_ms', 'hit_shapes_json', 'poise_damage',
            'frontal_guard_ms', 'frontal_guard_pct', 'iframe_start_ms', 'iframe_end_ms', 'max_targets',
            'charge_max_ms', 'charge_damage_pct', 'charge_poise_pct', 'charge_stamina_per_sec',
            'charge_move_speed_pct', 'charge_super_armor_pct',
            'channel_ms', 'channel_tick_ms', 'channel_turn_dps', 'channel_move_pct'] as $col) {
        if (!array_key_exists($col, $fields)) {
            continue;
        }
        $stmt = $pdo->prepare(
            "SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
             WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = ?"
        );
        $stmt->execute([$col]);
        if ($stmt->fetch() === false) {
            unset($fields[$col]);
        }
    }
    $prereq = $fields['prereq_skill_id'] ?? null;
    if ($prereq !== null && $skillId > 0) {
        if ((int)$prereq === $skillId) {
            throw new InvalidArgumentException('A skill não pode ser pré-requisito de si mesma');
        }
        // Sobe a cadeia de pré-requisitos a partir do novo pai: se voltar nesta skill, é ciclo.
        $stmt = $pdo->prepare('SELECT prereq_skill_id FROM skills WHERE skill_id = ?');
        $cursor = (int)$prereq;
        for ($depth = 0; $cursor > 0 && $depth < 32; ++$depth) {
            if ($cursor === $skillId) {
                throw new InvalidArgumentException('Pré-requisito em ciclo: a skill escolhida depende desta');
            }
            $stmt->execute([$cursor]);
            $next = $stmt->fetchColumn();
            $cursor = ($next === false || $next === null) ? 0 : (int)$next;
        }
    }
    return $fields;
}

function skill_row_normalize(array $row): array
{
    $ints = [
        'skill_id', 'class_id', 'skill_order', 'required_level', 'skill_cost', 'max_rank',
        'type_id', 'target_id', 'element_id', 'scaling_stat_id',
        'str_scaling', 'dex_scaling', 'vit_scaling', 'int_scaling', 'lck_scaling',
        'power_coef', 'secondary_coef', 'resource_cost', 'resource_cost_percent',
        'cooldown_ms', 'cast_time_ms', 'duration_ms', 'range_min', 'range_max', 'area_radius',
        'max_stacks', 'threat_modifier', 'pvp_modifier', 'is_enabled',
        'is_stackable', 'can_crit', 'ignores_defense', 'is_interrupt', 'requires_target',
        'can_move_while_casting', 'include_caster', 'rank_cost_step', 'rank_level_step',
        'aim_mode', 'shape_length', 'shape_width', 'shape_angle_deg', 'travel_speed', 'aim_flags',
    ];
    foreach ($ints as $k) {
        if (array_key_exists($k, $row)) {
            $row[$k] = (int)$row[$k];
        }
    }
    if (array_key_exists('prereq_rank', $row)) {
        $row['prereq_rank'] = (int)$row['prereq_rank'];
    }
    foreach (['prereq_skill_id', 'tree_row', 'tree_column'] as $k) {
        if (array_key_exists($k, $row)) {
            $row[$k] = $row[$k] === null ? null : (int)$row[$k];
        }
    }
    if (array_key_exists('rank_growth_percent', $row)) {
        $row['rank_growth_percent'] = $row['rank_growth_percent'] === null ? null : (float)$row['rank_growth_percent'];
    }
    if (array_key_exists('impact_shake', $row)) {
        $row['impact_shake'] = $row['impact_shake'] === null ? null : (float)$row['impact_shake'];
    }
    if (array_key_exists('super_armor', $row)) {
        $row['super_armor'] = (int)$row['super_armor'];
    }
    if (array_key_exists('charge_stamina_per_sec', $row)) {  // A10
        $row['charge_stamina_per_sec'] = (float)$row['charge_stamina_per_sec'];
    }
    foreach (['poise_damage', 'frontal_guard_ms', 'frontal_guard_pct', 'iframe_start_ms',
              'iframe_end_ms', 'max_targets', 'charge_max_ms', 'charge_damage_pct', 'charge_poise_pct',
              'charge_move_speed_pct', 'charge_super_armor_pct',
              'channel_ms', 'channel_tick_ms', 'channel_turn_dps', 'channel_move_pct'] as $k) {  // A7 / A8 / A9 / A10
        if (array_key_exists($k, $row)) {
            $row[$k] = (int)$row[$k];
        }
    }
    foreach (['hit_stop_ms', 'hit_window_ms', 'link_ms', 'cancel_ms', 'leap_takeoff_ms'] as $k) {
        if (array_key_exists($k, $row)) {
            $row[$k] = $row[$k] === null ? null : (int)$row[$k];
        }
    }
    $row['effects'] = json_decode($row['effects_json'] ?? '[]', true) ?: [];
    $row['server_tags_decoded'] = json_decode($row['server_tags'] ?? '[]', true) ?: [];
    return $row;
}
