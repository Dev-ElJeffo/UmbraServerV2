<?php
/**
 * POST /api/admin/get_arena_settings.php — regras da arena por modo (etapa B, Manager → Arena → Modos).
 * Resposta: has_table, has_queue_columns, has_bot_columns (etapa D), modes[{mode, enabled, win_mode, min_level, ... result_screen_seconds,
 * queue_enabled ... honor_daily_cap}] (1, 3 e 5; modo sem linha ou coluna ausente volta com os padrões).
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
    $hasTable = (bool)$pdo->query("SHOW TABLES LIKE 'arena_settings'")->fetch();
    $byMode = [];
    $hasQueueColumns = false;
    $hasBotColumns = false;
    if ($hasTable) {
        $existing = arena_settings_existing_columns($pdo);
        $hasQueueColumns = isset($existing['queue_enabled']);
        $hasBotColumns = isset($existing['bots_enabled']);
        $cols = array_values(array_filter(
            array_merge(['mode'], array_keys(arena_settings_int_fields()), array_keys(arena_settings_enum_fields())),
            fn($c) => isset($existing[$c])
        ));
        $stmt = $pdo->query('SELECT ' . implode(', ', $cols) . ' FROM arena_settings');
        foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
            $byMode[(int)$r['mode']] = $r;
        }
    }
    $modes = [];
    foreach (arena_modes() as $mode) {
        $src = $byMode[$mode] ?? [];
        $row = ['mode' => $mode];
        foreach (arena_settings_int_fields() as $field => [$min, $max, $def]) {
            $row[$field] = isset($src[$field]) ? (int)$src[$field] : $def;
        }
        foreach (arena_settings_enum_fields() as $field => [$values, $def]) {
            $row[$field] = isset($src[$field]) ? (string)$src[$field] : $def;
        }
        if (!isset($byMode[$mode]) && $mode === 5) {
            $row['win_mode'] = 'points';
            $row['score_to_win'] = 30;
        }
        $modes[] = $row;
    }
    echo json_encode(['success' => true, 'has_table' => $hasTable, 'has_queue_columns' => $hasQueueColumns,
        'has_bot_columns' => $hasBotColumns, 'modes' => $modes], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/get_arena_settings] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
