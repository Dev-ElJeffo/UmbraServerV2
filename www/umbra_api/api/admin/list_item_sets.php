<?php
/**
 * POST /api/admin/list_item_sets.php — conjuntos de equipamento com peças e bônus (tela Conjuntos do Manager).
 * Resposta: sets[{set_id, set_key, set_name, class_id, set_kind, is_active, pieces_text, piece_count, bonuses[...]}]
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
$data = admin_decode_json_body();
requireAdminAuth($data);

try {
    $pdo = getConnection();
    $sets = [];
    $rows = $pdo->query('SELECT set_id, set_key, set_name, class_id, set_kind, is_active FROM item_sets ORDER BY class_id, set_id');
    foreach ($rows as $r) {
        $sets[(int)$r['set_id']] = [
            'set_id' => (int)$r['set_id'],
            'set_key' => $r['set_key'],
            'set_name' => $r['set_name'],
            'class_id' => (int)($r['class_id'] ?? 0),
            'set_kind' => $r['set_kind'],
            'is_active' => (int)$r['is_active'],
            'piece_count' => 0,
            'pieces_text' => '',
            'bonuses' => [],
        ];
    }
    $rows = $pdo->query('SELECT i.set_id, i.item_template_id, t.item_name FROM item_set_items i
                         INNER JOIN item_templates t ON t.item_id = i.item_template_id
                         ORDER BY i.set_id, i.item_template_id');
    foreach ($rows as $r) {
        $set = &$sets[(int)$r['set_id']];
        $set['piece_count']++;
        $set['pieces_text'] .= ($set['pieces_text'] === '' ? '' : "\n") . "#{$r['item_template_id']} {$r['item_name']}";
        unset($set);
    }
    $ints = ['bonus_id', 'set_id', 'pieces_required', 'chance_percent', 'cooldown_ms', 'health_threshold_percent',
        'value_flat', 'value_percent', 'radius', 'duration_ms', 'tick_interval_ms', 'element_id',
        'vfx_scale_percent', 'is_active'];
    $rows = $pdo->query('SELECT bonus_id, set_id, pieces_required, stats_json, stats_percent_json, description,
                                trigger_type, chance_percent, cooldown_ms, health_threshold_percent, effect_type,
                                effect_target, only_vs, effect_stat, value_flat, value_percent, radius, duration_ms,
                                tick_interval_ms, element_id, vfx_path, vfx_scale_percent, is_active
                         FROM item_set_bonuses ORDER BY set_id, pieces_required, bonus_id');
    foreach ($rows as $r) {
        foreach ($ints as $k) {
            $r[$k] = (int)$r[$k];
        }
        foreach (['stats_json', 'stats_percent_json', 'effect_stat', 'vfx_path'] as $k) {
            $r[$k] = (string)($r[$k] ?? '');
        }
        $sets[$r['set_id']]['bonuses'][] = $r;
    }
    echo json_encode(['success' => true, 'sets' => array_values($sets)], JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES);
} catch (Throwable $e) {
    if ($e instanceof PDOException && $e->getCode() === '42S02') {
        http_response_code(409);
        echo json_encode(['success' => false,
            'message' => 'Faltam as tabelas de conjuntos: rode www/umbra_api/scripts/add_item_sets.sql'],
            JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES);
        exit;
    }
    error_log('[admin/list_item_sets] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
