<?php
/**
 * POST /api/admin/update_instance_template.php
 * Atualiza os campos enviados (whitelist em instance_admin_helpers.php). Cópias já abertas mantêm
 * origem e NPCs; as próximas usam os valores novos. Depois: reload_instances.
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

$templateId = (int)($data['instance_template_id'] ?? 0);
if ($templateId <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'instance_template_id é obrigatório'], JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();
    $cur = $pdo->prepare('SELECT instance_template_id FROM instance_templates WHERE instance_template_id = ?');
    $cur->execute([$templateId]);
    if (!$cur->fetchColumn()) {
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Instância não encontrada'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $sets = [];
    $params = [':id' => $templateId];
    try {
        foreach (instance_template_columns() as $field) {
            if (array_key_exists($field, $data)) {
                $sets[] = "{$field} = :{$field}";
                $params[':' . $field] = instance_template_normalize_field($field, $data[$field]);
            }
        }
        // Vida por tamanho do grupo: só com add_instance_templates_party_hp_scale.sql aplicado.
        if (array_key_exists('party_hp_scale', $data) && instance_template_has_party_hp_scale($pdo)) {
            $sets[] = 'party_hp_scale = :party_hp_scale';
            $params[':party_hp_scale'] = instance_template_party_hp_scale($data['party_hp_scale']);
        }
        // Céu por instância (add_instance_templates_sky.sql).
        if (instance_template_has_sky_columns($pdo)) {
            foreach (instance_template_sky_columns() as $field) {
                if (array_key_exists($field, $data)) {
                    $sets[] = "{$field} = :{$field}";
                    $params[':' . $field] = instance_template_normalize_sky_field($field, $data[$field]);
                }
            }
        }
        // Arena (etapa B): só com add_instance_templates_arena.sql aplicado.
        if (instance_template_has_arena_columns($pdo)) {
            foreach (instance_template_arena_columns() as $field) {
                if (array_key_exists($field, $data)) {
                    $sets[] = "{$field} = :{$field}";
                    $params[':' . $field] = instance_template_normalize_arena_field($field, $data[$field]);
                }
            }
            // Etapa E2: arquibancada (add_arena_spectators.sql).
            if (instance_template_has_spectator_columns($pdo)) {
                foreach (instance_template_spectator_columns() as $field) {
                    if (array_key_exists($field, $data)) {
                        $sets[] = "{$field} = :{$field}";
                        $params[':' . $field] = instance_template_normalize_arena_field($field, $data[$field]);
                    }
                }
            }
            // Fase F3: catálogo de mapas (add_arena_spectate_maps.sql).
            if (instance_template_has_map_columns($pdo)) {
                foreach (instance_template_map_columns() as $field) {
                    if (array_key_exists($field, $data)) {
                        $sets[] = "{$field} = :{$field}";
                        $params[':' . $field] = instance_template_normalize_arena_field($field, $data[$field]);
                    }
                }
            }
        }
    } catch (InvalidArgumentException $e) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
        exit;
    }
    if (empty($sets)) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => 'Nenhum campo para atualizar'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    if (isset($params[':code'])) {
        $dup = $pdo->prepare('SELECT instance_template_id FROM instance_templates WHERE code = :k AND instance_template_id <> :id LIMIT 1');
        $dup->execute([':k' => $params[':code'], ':id' => $templateId]);
        if ($dup->fetchColumn()) {
            http_response_code(409);
            echo json_encode(['success' => false, 'message' => 'code já existe'], JSON_UNESCAPED_UNICODE);
            exit;
        }
    }
    $pdo->prepare('UPDATE instance_templates SET ' . implode(', ', $sets) . ' WHERE instance_template_id = :id')
        ->execute($params);
    auditAdminWrite('update_instance_template', "instance_template_id={$templateId}", 'instance_template', $templateId);
    echo json_encode(['success' => true, 'message' => 'Instância atualizada', 'instance_template_id' => $templateId],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/update_instance_template] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
