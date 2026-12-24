<?php
require_once __DIR__ . '/skill_admin_helpers.php';

function npc_skill_payload_fields(array $data, bool $forUpdate = false): array
{
    $defs = [
        'skill_key' => ['trim', ''],
        'skill_name' => ['trim', ''],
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
        'resource_type' => ['resource', 'NONE'],
        'resource_cost' => ['int', 0],
        'resource_cost_percent' => ['int', 0],
        'cooldown_ms' => ['int', 4000],
        'cast_time_ms' => ['int', 0],
        'duration_ms' => ['int', 0],
        'range_min' => ['int', 0],
        'range_max' => ['int', 200],
        'area_radius' => ['int', 0],
        // Telegraph (add_skills_aim_shape.sql): 0 alvo, 1 círculo no player, 2 no NPC, 3 linha, 5 cone;
        // E6a: 4 investida, 6 projétil, 7 salto.
        'aim_mode' => ['npc_aim_mode', 0],
        'shape_length' => ['uint16', 0],
        'shape_width' => ['uint16', 0],
        'shape_angle_deg' => ['angle', 0],
        // E6a (add_npc_skills_projectile.sql): viagem da investida/salto/projétil.
        'travel_speed' => ['uint16', 0],
        'aim_flags' => ['uint8', 0],
        'projectile_vfx_path' => ['raw', null],
        // Sensação de impacto (add_combat_impact_feel.sql): vazio = automático pelo tipo.
        'impact_shake' => ['impact_shake', null],
        'hit_stop_ms' => ['hit_stop', null],
        // A5 (add_npc_strike_readability.sql): bit0 imbloqueável, bit1 inaparável.
        'guard_flags' => ['guard_flags', 0],
        // A7 (add_action_poise.sql): equilíbrio tirado do player (0 = padrão das Fórmulas). Só cambaleia;
        // a derrubada é o efeito KNOCKDOWN no effects_json.
        'poise_damage' => ['uint16', 0],
        'can_crit' => ['bool', 1],
        'ignores_defense' => ['bool', 0],
        'requires_target' => ['bool', 1],
        'effects_json' => ['json', null, ['effects']],
        'icon_path' => ['raw', null],
        'cast_anim_path' => ['raw', null],
        'vfx_key' => ['raw', null],
        'vfx_path' => ['raw', null],
        'hit_vfx_path' => ['raw', null],
        'sfx_key' => ['raw', null],
        'sfx_path' => ['raw', null],
        'description' => ['raw', null],
        'is_enabled' => ['bool', 1],
    ];

    $fields = [];
    foreach ($defs as $col => $spec) {
        $kind = $spec[0];
        $default = $spec[1];
        $aliases = $spec[2] ?? [];
        $optionalSchema = in_array($col, ['sfx_path', 'cast_anim_path',
            'aim_mode', 'shape_length', 'shape_width', 'shape_angle_deg',
            'travel_speed', 'aim_flags', 'projectile_vfx_path', 'impact_shake', 'hit_stop_ms',
            'guard_flags', 'poise_damage'], true);
        if (($forUpdate || $optionalSchema) && !skill_has_input($data, $col, $aliases)) {
            continue;
        }
        $raw = skill_has_input($data, $col, $aliases) ? skill_input_value($data, $col, $aliases) : $default;
        switch ($kind) {
            case 'trim':
                $fields[$col] = trim((string)($raw ?? ''));
                break;
            case 'int':
                $fields[$col] = (int)$raw;
                break;
            case 'bool':
                $fields[$col] = skill_bool_int($raw ?? 0);
                break;
            case 'npc_aim_mode':
                // NPC: círculo, linha, cone e (E6a) investida, projétil e salto; o resto vira alvo único.
                $mode = (int)($raw ?? 0);
                $fields[$col] = in_array($mode, [1, 2, 3, 4, 5, 6, 7], true) ? $mode : 0;
                break;
            case 'uint8':
                $fields[$col] = max(0, min(255, (int)($raw ?? 0)));
                break;
            case 'guard_flags':
                $fields[$col] = max(0, min(3, (int)($raw ?? 0)));
                break;
            case 'uint16':
                $fields[$col] = max(0, min(65535, (int)($raw ?? 0)));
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
            case 'resource':
                $rt = strtoupper((string)($raw ?? 'NONE'));
                $fields[$col] = in_array($rt, ['MANA', 'HEALTH', 'STAMINA', 'NONE'], true) ? $rt : 'NONE';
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

    if (!$forUpdate) {
        if (($fields['skill_key'] ?? '') === '' || ($fields['skill_name'] ?? '') === '') {
            throw new InvalidArgumentException('skill_key e skill_name sao obrigatorios');
        }
    } else {
        if (array_key_exists('skill_key', $fields) && $fields['skill_key'] === '') {
            unset($fields['skill_key']);
        }
        if (array_key_exists('skill_name', $fields) && $fields['skill_name'] === '') {
            unset($fields['skill_name']);
        }
    }
    return $fields;
}

/** Tira do payload as colunas do telegraph e da viagem se as migrations ainda não rodaram. */
function npc_skill_aim_sanitize(PDO $pdo, array $fields): array
{
    $stmt = $pdo->prepare(
        "SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
         WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_skills' AND COLUMN_NAME = ?"
    );
    foreach (['aim_mode', 'shape_length', 'shape_width', 'shape_angle_deg',
              'travel_speed', 'aim_flags', 'projectile_vfx_path', 'impact_shake', 'hit_stop_ms',
              'guard_flags', 'poise_damage'] as $col) {
        if (!array_key_exists($col, $fields)) {
            continue;
        }
        $stmt->execute([$col]);
        if ($stmt->fetch() === false) {
            unset($fields[$col]);
        }
    }
    return $fields;
}

function npc_skill_row_normalize(array $row): array
{
    $ints = [
        'npc_skill_id', 'type_id', 'target_id', 'element_id', 'scaling_stat_id',
        'str_scaling', 'dex_scaling', 'vit_scaling', 'int_scaling', 'lck_scaling',
        'power_coef', 'secondary_coef', 'resource_cost', 'resource_cost_percent',
        'cooldown_ms', 'cast_time_ms', 'duration_ms', 'range_min', 'range_max', 'area_radius',
        'can_crit', 'ignores_defense', 'requires_target', 'is_enabled',
        'aim_mode', 'shape_length', 'shape_width', 'shape_angle_deg', 'travel_speed', 'aim_flags',
        'guard_flags', 'poise_damage',
    ];
    foreach ($ints as $k) {
        if (array_key_exists($k, $row)) {
            $row[$k] = (int)$row[$k];
        }
    }
    if (array_key_exists('impact_shake', $row)) {
        $row['impact_shake'] = $row['impact_shake'] === null ? null : (float)$row['impact_shake'];
    }
    if (array_key_exists('hit_stop_ms', $row)) {
        $row['hit_stop_ms'] = $row['hit_stop_ms'] === null ? null : (int)$row['hit_stop_ms'];
    }
    $row['effects'] = json_decode($row['effects_json'] ?? '[]', true) ?: [];
    return $row;
}
