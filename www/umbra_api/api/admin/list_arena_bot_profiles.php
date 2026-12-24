<?php
/**
 * POST /api/admin/list_arena_bot_profiles.php — perfis de bot da arena (etapa D3, Manager → Arena → Bots).
 * Resposta: has_tables, profiles[{profile_id, name, class_id, class_name, ... campos do perfil,
 * bot_count, kits[{kit_id, level_min, level_max, item_template_id, item_name, equipment_slot, refine_level}],
 * rules[{rule_id, priority, skill_id, skill_name, skill_rank, min_level, cond_*, not_if_target_has_buff, enabled}]}],
 * classes[{class_id, class_name}].
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
require_once __DIR__ . '/arena_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

try {
    $pdo = getConnection();
    $classes = $pdo->query('SELECT class_id, class_name FROM classes ORDER BY class_id')->fetchAll(PDO::FETCH_ASSOC);
    $classes = array_map(fn($c) => ['class_id' => (int)$c['class_id'], 'class_name' => (string)$c['class_name']],
        $classes);
    if (!arena_has_bot_tables($pdo)) {
        echo json_encode(['success' => true, 'has_tables' => false, 'profiles' => [], 'classes' => $classes],
            JSON_UNESCAPED_UNICODE);
        exit;
    }

    $intFields = array_keys(arena_bot_profile_int_fields());
    $floatFields = array_keys(arena_bot_profile_float_fields());
    $enumFields = array_keys(arena_bot_profile_enum_fields());
    $cols = array_map(fn($c) => 'p.' . $c, array_merge(['profile_id', 'name', 'name_pattern'], $intFields,
        $floatFields, $enumFields));
    $poolTagSql = arena_bot_has_pool_tag($pdo) ? 'COALESCE(p.pool_tag, \'\')' : '\'\'';
    // A12: guarda/parry (add_arena_bot_guard.sql); sem as colunas, os padrões.
    $guardSql = arena_bot_has_guard_cols($pdo) ? 'p.guard_chance, p.parry_chance' : '0.4 AS guard_chance, 0.2 AS parry_chance';
    $rows = $pdo->query(
        'SELECT ' . implode(', ', $cols) . ', ' . $guardSql . ', ' . $poolTagSql . ' AS pool_tag,
                COALESCE(c.class_name, \'\') AS class_name,
                (SELECT COUNT(*) FROM arena_bots ab WHERE ab.profile_id = p.profile_id) AS bot_count
         FROM arena_bot_profiles p
         LEFT JOIN classes c ON c.class_id = p.class_id
         ORDER BY p.class_id, p.profile_id'
    )->fetchAll(PDO::FETCH_ASSOC);

    $profiles = [];
    foreach ($rows as $r) {
        $p = [
            'profile_id' => (int)$r['profile_id'],
            'name' => (string)$r['name'],
            'name_pattern' => (string)$r['name_pattern'],
            'pool_tag' => (string)$r['pool_tag'],
            'class_name' => (string)$r['class_name'],
            'bot_count' => (int)$r['bot_count'],
            'kits' => [],
            'rules' => [],
        ];
        foreach ($intFields as $f) {
            $p[$f] = (int)$r[$f];
        }
        foreach ($floatFields as $f) {
            $p[$f] = (float)$r[$f];
        }
        $p['guard_chance'] = (float)$r['guard_chance'];
        $p['parry_chance'] = (float)$r['parry_chance'];
        foreach ($enumFields as $f) {
            $p[$f] = (string)$r[$f];
        }
        $profiles[$p['profile_id']] = $p;
    }

    if (!empty($profiles)) {
        $kits = $pdo->query(
            'SELECT k.kit_id, k.profile_id, k.level_min, k.level_max, k.item_template_id, k.refine_level,
                    COALESCE(it.item_name, \'\') AS item_name, COALESCE(it.equipment_slot, \'\') AS equipment_slot
             FROM arena_bot_kits k
             LEFT JOIN item_templates it ON it.item_id = k.item_template_id
             ORDER BY k.profile_id, k.level_min, k.kit_id'
        )->fetchAll(PDO::FETCH_ASSOC);
        foreach ($kits as $k) {
            $pid = (int)$k['profile_id'];
            if (!isset($profiles[$pid])) {
                continue;
            }
            $profiles[$pid]['kits'][] = [
                'kit_id' => (int)$k['kit_id'],
                'level_min' => (int)$k['level_min'],
                'level_max' => (int)$k['level_max'],
                'item_template_id' => (int)$k['item_template_id'],
                'item_name' => (string)$k['item_name'],
                'equipment_slot' => (string)$k['equipment_slot'],
                'refine_level' => (int)$k['refine_level'],
            ];
        }

        $ruleInts = array_keys(arena_bot_rule_int_fields());
        $rules = $pdo->query(
            'SELECT r.rule_id, r.profile_id, ' . implode(', ', array_map(fn($c) => 'r.' . $c, $ruleInts)) . ',
                    r.not_if_target_has_buff, COALESCE(s.skill_name, \'\') AS skill_name
             FROM arena_bot_skill_rules r
             LEFT JOIN skills s ON s.skill_id = r.skill_id
             ORDER BY r.profile_id, r.priority, r.rule_id'
        )->fetchAll(PDO::FETCH_ASSOC);
        foreach ($rules as $r) {
            $pid = (int)$r['profile_id'];
            if (!isset($profiles[$pid])) {
                continue;
            }
            $rule = ['rule_id' => (int)$r['rule_id'], 'skill_name' => (string)$r['skill_name'],
                'not_if_target_has_buff' => (string)$r['not_if_target_has_buff']];
            foreach ($ruleInts as $f) {
                $rule[$f] = (int)$r[$f];
            }
            $profiles[$pid]['rules'][] = $rule;
        }
    }

    echo json_encode(['success' => true, 'has_tables' => true, 'profiles' => array_values($profiles),
        'classes' => $classes], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_arena_bot_profiles] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
