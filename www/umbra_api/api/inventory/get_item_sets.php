<?php
/**
 * GET /api/inventory/get_item_sets.php — conjuntos de equipamento ativos, para o tooltip do cliente.
 * Autenticação: JWT (token na query ou Authorization). Dado igual para todos: o cliente chama uma vez.
 *
 * Resposta: sets[{set_id, name, kind, class_id, pieces[{item_id, name}], bonuses[{pieces, description}]}]
 */

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: GET');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';

$data = [];
if (!empty($_GET['token'])) {
    $data['token'] = $_GET['token'];
}
$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado'],
        JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();
    $sets = [];
    $rows = $pdo->query('SELECT set_id, set_name, set_kind, class_id FROM item_sets WHERE is_active = 1 ORDER BY set_id');
    foreach ($rows as $r) {
        $sets[(int)$r['set_id']] = [
            'set_id' => (int)$r['set_id'],
            'name' => (string)$r['set_name'],
            'kind' => (string)$r['set_kind'],
            'class_id' => (int)($r['class_id'] ?? 0),
            'pieces' => [],
            'bonuses' => [],
        ];
    }
    $rows = $pdo->query('SELECT i.set_id, i.item_template_id, t.item_name FROM item_set_items i
                         INNER JOIN item_templates t ON t.item_id = i.item_template_id
                         ORDER BY i.set_id, i.item_template_id');
    foreach ($rows as $r) {
        if (isset($sets[(int)$r['set_id']])) {
            $sets[(int)$r['set_id']]['pieces'][] = [
                'item_id' => (int)$r['item_template_id'],
                'name' => (string)$r['item_name'],
            ];
        }
    }
    $rows = $pdo->query('SELECT set_id, pieces_required, description FROM item_set_bonuses
                         WHERE is_active = 1 ORDER BY set_id, pieces_required, bonus_id');
    foreach ($rows as $r) {
        if (isset($sets[(int)$r['set_id']])) {
            $sets[(int)$r['set_id']]['bonuses'][] = [
                'pieces' => (int)$r['pieces_required'],
                'description' => (string)$r['description'],
            ];
        }
    }
    echo json_encode(['success' => true, 'sets' => array_values($sets)], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if ($e instanceof PDOException && $e->getCode() === '42S02') {
        // add_item_sets.sql ainda não rodou: sem conjuntos, sem erro no cliente.
        echo json_encode(['success' => true, 'sets' => []]);
        exit;
    }
    error_log('[inventory/get_item_sets] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno']);
}
