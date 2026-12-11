<?php
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');
if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') { http_response_code(200); exit; }
require_once __DIR__ . '/require_admin_auth.php';
$data = admin_decode_json_body();
require_once __DIR__ . '/npc_skill_admin_helpers.php';
requireAdminAuth($data);
$id = (int)($data['npc_skill_id'] ?? 0);
if ($id <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'npc_skill_id obrigatorio'], JSON_UNESCAPED_UNICODE);
    exit;
}
try {
    $fields = npc_skill_payload_fields($data, true);
    if (empty($fields)) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => 'Nenhum campo para atualizar'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $pdo = getConnection();
    $fields = npc_skill_aim_sanitize($pdo, $fields);
    $sets = [];
    foreach (array_keys($fields) as $col) {
        $sets[] = "$col = :$col";
    }
    $stmt = $pdo->prepare('UPDATE npc_skills SET ' . implode(', ', $sets) . ' WHERE npc_skill_id = :id');
    foreach ($fields as $k => $v) {
        $stmt->bindValue(':' . $k, $v);
    }
    $stmt->bindValue(':id', $id, PDO::PARAM_INT);
    $stmt->execute();
    echo json_encode(['success' => true, 'message' => 'Skill de mob atualizada', 'npc_skill_id' => $id], JSON_UNESCAPED_UNICODE);
} catch (InvalidArgumentException $e) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/update_npc_skill] ' . $e->getMessage());
    http_response_code(500);
    $msg = 'Erro ao atualizar skill de mob';
    if (stripos($e->getMessage(), 'Data too long') !== false) {
        $msg = 'Path de animação/VFX grande demais para a coluna (máx. 512 caracteres)';
    }
    echo json_encode(['success' => false, 'message' => $msg], JSON_UNESCAPED_UNICODE);
}
