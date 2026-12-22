<?php
/**
 * POST /api/admin/save_npc_ai_profile.php — cria, grava ou exclui um perfil de IA dos mobs.
 * Body: action = "save" (padrão) | "delete";
 *   save: profile{profile_id (0 = novo), name, skill_gcd_ms, threat_melee_pct, threat_ranged_pct,
 *         heal_threat_pct, aggro_los, aggro_max_dz, pack_link_radius, kite_mode, kite_burst_ms,
 *         kite_cooldown_ms, kite_max_leash_pct, area_mult_1..3, lead_ground_aim, lead_cap_pct}.
 *         Campo fora da faixa é cortado para o limite (npc_ai_admin_helpers.php).
 *   delete: profile_id. Os templates que usavam o perfil voltam para 0 (padrão pelo papel).
 * Depois: reload_npc_ai, que o Manager faz sozinho.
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
require_once __DIR__ . '/npc_ai_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

function npc_ai_fail(int $code, string $message): void
{
    http_response_code($code);
    echo json_encode(['success' => false, 'message' => $message], JSON_UNESCAPED_UNICODE);
    exit;
}

$action = strtolower(trim((string)($data['action'] ?? 'save')));
if (!in_array($action, ['save', 'delete'], true)) {
    npc_ai_fail(400, 'action: use save ou delete');
}

try {
    $pdo = getConnection();
    if (!npc_ai_has_profiles_table($pdo)) {
        npc_ai_fail(409, 'Tabela npc_ai_profiles ausente: rode create_npc_ai_profiles.sql');
    }

    if ($action === 'delete') {
        $profileId = (int)($data['profile_id'] ?? 0);
        if ($profileId <= 0) {
            npc_ai_fail(400, 'profile_id obrigatório');
        }
        $pdo->beginTransaction();
        $pdo->prepare('UPDATE npc_templates SET ai_profile_id = 0 WHERE ai_profile_id = ?')->execute([$profileId]);
        $del = $pdo->prepare('DELETE FROM npc_ai_profiles WHERE profile_id = ?');
        $del->execute([$profileId]);
        if ($del->rowCount() === 0) {
            $pdo->rollBack();
            npc_ai_fail(404, 'Perfil não encontrado');
        }
        $pdo->commit();
        auditAdminWrite('delete_npc_ai_profile', "profile_id={$profileId}", 'npc_ai_profile', $profileId);
        echo json_encode(['success' => true, 'message' => 'Perfil excluído', 'profile_id' => $profileId],
            JSON_UNESCAPED_UNICODE);
        exit;
    }

    $in = is_array($data['profile'] ?? null) ? $data['profile'] : [];
    try {
        $profile = npc_ai_normalize_profile($in);
    } catch (InvalidArgumentException $e) {
        npc_ai_fail(400, $e->getMessage());
    }
    $profileId = max(0, (int)($in['profile_id'] ?? 0));
    $cols = array_keys($profile);
    $params = [];
    foreach ($profile as $k => $v) {
        $params[':' . $k] = $v;
    }

    if ($profileId > 0) {
        $cur = $pdo->prepare('SELECT profile_id FROM npc_ai_profiles WHERE profile_id = ?');
        $cur->execute([$profileId]);
        if ($cur->fetchColumn() === false) {
            npc_ai_fail(404, 'Perfil não encontrado');
        }
        $sets = implode(', ', array_map(fn($c) => "{$c} = :{$c}", $cols));
        $params[':id'] = $profileId;
        $pdo->prepare("UPDATE npc_ai_profiles SET {$sets} WHERE profile_id = :id")->execute($params);
        auditAdminWrite('update_npc_ai_profile', "profile_id={$profileId}", 'npc_ai_profile', $profileId);
        $message = 'Perfil gravado';
    } else {
        $names = implode(', ', $cols);
        $holders = implode(', ', array_map(fn($c) => ':' . $c, $cols));
        $pdo->prepare("INSERT INTO npc_ai_profiles ({$names}) VALUES ({$holders})")->execute($params);
        $profileId = (int)$pdo->lastInsertId();
        auditAdminWrite('create_npc_ai_profile', "profile_id={$profileId}", 'npc_ai_profile', $profileId);
        $message = 'Perfil criado';
    }
    echo json_encode(['success' => true, 'message' => $message, 'profile_id' => $profileId],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[admin/save_npc_ai_profile] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
