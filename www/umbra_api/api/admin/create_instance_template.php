<?php
/**
 * POST /api/admin/create_instance_template.php
 * Obrigatórios: code, name, map_path. Demais campos têm default no banco.
 * Depois: admin TCP reload_instances (o Manager faz sozinho).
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
require_once __DIR__ . '/instance_admin_helpers.php';
require_once __DIR__ . '/arena_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

foreach (['code', 'name', 'map_path'] as $required) {
    if (!isset($data[$required]) || trim((string)$data[$required]) === '') {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => "{$required} é obrigatório"], JSON_UNESCAPED_UNICODE);
        exit;
    }
}

$cols = [];
$params = [];
try {
    foreach (instance_template_columns() as $field) {
        if (array_key_exists($field, $data)) {
            $cols[] = $field;
            $params[':' . $field] = instance_template_normalize_field($field, $data[$field]);
        }
    }
} catch (InvalidArgumentException $e) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();
    // Arena (etapa B): só com add_instance_templates_arena.sql aplicado.
    if (instance_template_has_arena_columns($pdo)) {
        try {
            foreach (instance_template_arena_columns() as $field) {
                if (array_key_exists($field, $data)) {
                    $cols[] = $field;
                    $params[':' . $field] = instance_template_normalize_arena_field($field, $data[$field]);
                }
            }
            // Etapa E2: arquibancada (add_arena_spectators.sql).
            if (instance_template_has_spectator_columns($pdo)) {
                foreach (instance_template_spectator_columns() as $field) {
                    if (array_key_exists($field, $data)) {
                        $cols[] = $field;
                        $params[':' . $field] = instance_template_normalize_arena_field($field, $data[$field]);
                    }
                }
            }
            // Fase F3: catálogo de mapas (add_arena_spectate_maps.sql).
            if (instance_template_has_map_columns($pdo)) {
                foreach (instance_template_map_columns() as $field) {
                    if (array_key_exists($field, $data)) {
                        $cols[] = $field;
                        $params[':' . $field] = instance_template_normalize_arena_field($field, $data[$field]);
                    }
                }
            }
        } catch (InvalidArgumentException $e) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
            exit;
        }
    }
    // Céu por instância (add_instance_templates_sky.sql).
    if (instance_template_has_sky_columns($pdo)) {
        try {
            foreach (instance_template_sky_columns() as $field) {
                if (array_key_exists($field, $data)) {
                    $cols[] = $field;
                    $params[':' . $field] = instance_template_normalize_sky_field($field, $data[$field]);
                }
            }
        } catch (InvalidArgumentException $e) {
            http_response_code(400);
            echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
            exit;
        }
    }
    $dup = $pdo->prepare('SELECT instance_template_id FROM instance_templates WHERE code = :k LIMIT 1');
    $dup->execute([':k' => $params[':code']]);
    if ($dup->fetchColumn()) {
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'code já existe'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $placeholders = array_map(fn($c) => ':' . $c, $cols);
    $pdo->prepare('INSERT INTO instance_templates (' . implode(', ', $cols) . ') VALUES (' . implode(', ', $placeholders) . ')')
        ->execute($params);
    $id = (int)$pdo->lastInsertId();
    auditAdminWrite('create_instance_template', "instance_template_id={$id}", 'instance_template', $id);
    echo json_encode(['success' => true, 'message' => 'Instância criada', 'instance_template_id' => $id],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/create_instance_template] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
