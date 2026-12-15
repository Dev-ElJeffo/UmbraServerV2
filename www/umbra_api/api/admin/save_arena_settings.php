<?php
/**
 * POST /api/admin/save_arena_settings.php — grava as regras da arena (etapa B).
 * Body: modes[{mode: 1|3|5, enabled, win_mode, min_level, wait_players_seconds, prep_seconds, countdown_seconds,
 *       rounds_to_win, round_time_seconds, round_end_seconds, timeout_rule, reset_cooldowns_each_round,
 *       match_time_seconds, points_per_kill, points_per_assist, score_to_win, respawn_seconds, tie_rule,
 *       sudden_death_seconds, assist_window_seconds, result_screen_seconds,
 *       etapa C: queue_enabled, ready_check_seconds, decline_penalty_seconds, rating_initial, k_factor,
 *       rating_window, rating_window_growth, rating_window_growth_seconds, honor_win, honor_loss,
 *       honor_per_kill, honor_daily_cap}]. Colunas que ainda não existem no banco ficam de fora.
 * Valores fora da faixa são recusados (nada é gravado). Depois: reload_arena. Partidas em andamento
 * seguem com as regras do início.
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
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Method Not Allowed']);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
require_once __DIR__ . '/arena_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

$in = is_array($data['modes'] ?? null) ? $data['modes'] : [];
if (empty($in) || count($in) > 3) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Envie de 1 a 3 modos em modes[]'], JSON_UNESCAPED_UNICODE);
    exit;
}

$rows = [];
try {
    foreach ($in as $raw) {
        if (!is_array($raw)) {
            throw new InvalidArgumentException('modes[]: cada item precisa ser um objeto');
        }
        $row = arena_settings_normalize_row($raw);
        if (isset($rows[$row['mode']])) {
            throw new InvalidArgumentException("Modo {$row['mode']} repetido");
        }
        $rows[$row['mode']] = $row;
    }
} catch (InvalidArgumentException $e) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();
    if (!$pdo->query("SHOW TABLES LIKE 'arena_settings'")->fetch()) {
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Tabela arena_settings ausente: rode create_arena.sql'],
            JSON_UNESCAPED_UNICODE);
        exit;
    }
    $existing = arena_settings_existing_columns($pdo);
    $cols = array_values(array_filter(
        array_merge(['mode'], array_keys(arena_settings_int_fields()), array_keys(arena_settings_enum_fields())),
        fn($c) => isset($existing[$c])
    ));
    $placeholders = array_map(fn($c) => ':' . $c, $cols);
    $updates = array_map(fn($c) => "{$c} = VALUES({$c})", array_slice($cols, 1));
    $stmt = $pdo->prepare(
        'INSERT INTO arena_settings (' . implode(', ', $cols) . ') VALUES (' . implode(', ', $placeholders) . ')
         ON DUPLICATE KEY UPDATE ' . implode(', ', $updates)
    );
    $pdo->beginTransaction();
    foreach ($rows as $row) {
        $params = [];
        foreach ($cols as $c) {
            $params[':' . $c] = $row[$c];
        }
        $stmt->execute($params);
    }
    $pdo->commit();
    auditAdminWrite('save_arena_settings', 'modes=' . implode(',', array_keys($rows)), 'arena_settings', 0,
        array_values($rows));
    echo json_encode(['success' => true, 'message' => 'Regras da arena salvas', 'modes' => array_values($rows)],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[admin/save_arena_settings] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
