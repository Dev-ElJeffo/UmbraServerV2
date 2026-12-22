<?php
/**
 * POST /api/admin/list_npc_ai_profiles.php — perfis de IA dos mobs (Manager → NPCs → Perfis de IA).
 * Resposta: has_table, profiles[{profile_id, name, skill_gcd_ms, threat_*, heal_threat_pct, aggro_*,
 * pack_link_radius, kite_*, area_mult_1..3, lead_*, template_count}].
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
require_once __DIR__ . '/npc_ai_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

try {
    $pdo = getConnection();
    if (!npc_ai_has_profiles_table($pdo)) {
        echo json_encode(['success' => true, 'has_table' => false, 'profiles' => []], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $fields = array_keys(npc_ai_profile_fields());
    $cols = implode(', ', array_map(fn($c) => 'p.' . $c, array_merge(['profile_id', 'name'], $fields)));
    $hasCol = (bool)$pdo->query("SHOW COLUMNS FROM npc_templates LIKE 'ai_profile_id'")->fetch();
    $count = $hasCol
        ? '(SELECT COUNT(*) FROM npc_templates t WHERE t.ai_profile_id = p.profile_id)'
        : '0';
    $rows = $pdo->query("SELECT {$cols}, {$count} AS template_count FROM npc_ai_profiles p ORDER BY p.profile_id")
        ->fetchAll(PDO::FETCH_ASSOC);
    foreach ($rows as &$r) {
        foreach (array_merge(['profile_id', 'template_count'], $fields) as $k) {
            $r[$k] = (int)$r[$k];
        }
        $r['name'] = (string)$r['name'];
    }
    unset($r);
    echo json_encode(['success' => true, 'has_table' => true, 'profiles' => $rows, 'total' => count($rows)],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_npc_ai_profiles] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
