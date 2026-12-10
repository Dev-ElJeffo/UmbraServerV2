<?php
/**
 * POST /api/zone/upsert_exp_zone.php
 * Cria ou atualiza uma linha em exp_zones (editor UE → Sync To Database).
 *
 * Body JSON:
 * {
 *   "token": "<jwt opcional em dev>",
 *   "zone_id": 0,
 *   "name": "training_area",
 *   "center_x": 0, "center_y": 0, "center_z": 0,
 *   "radius": 1500,
 *   "exp_per_tick": 50,
 *   "tick_interval_sec": 5.0,
 *   "min_player_level": 0,
 *   "max_player_level": 0,
 *   "enabled": true
 * }
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
require_once __DIR__ . '/../admin/require_admin_auth.php';

$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

// Segurança (E03, PLANO_CANAIS_WORLD.md §8.1): antes o token era opcional e qualquer
// pessoa criava zonas de EXP. Agora: admin do UmbraManager, ou o botão "Sync To Database"
// do editor UE numa máquina de desenvolvimento (requisição local e fora de produção).
$remoteAddr = (string)($_SERVER['REMOTE_ADDR'] ?? '');
$isLocalRequest = in_array($remoteAddr, ['127.0.0.1', '::1'], true);
// Rodada 16 (Z1): antes valia "fora de produção" = env UMBRA_ENVIRONMENT diferente de 'production',
// variável que nenhum deploy define: a liberação local ficava ligada em produção (e atrás de um
// proxy toda requisição é local). Agora só com ambiente 'development' explícito (UMBRA_ENV ou
// environment do server.json; sem nada, umbra_environment() assume production).
$isDevelopment = umbra_environment() === 'development';
$adminAuth = authenticateAdminRequest($data);
if (empty($adminAuth['ok']) && !($isLocalRequest && $isDevelopment)) {
    http_response_code(403);
    echo json_encode(['success' => false, 'message' => 'Apenas administradores'], JSON_UNESCAPED_UNICODE);
    exit;
}
if (!empty($adminAuth['ok'])) {
    $GLOBALS['umbra_admin'] = $adminAuth['admin'];
}

$zone_id = isset($data['zone_id']) ? (int)$data['zone_id'] : 0;
$name = isset($data['name']) ? trim((string)$data['name']) : '';
if ($name === '') {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'name obrigatório']);
    exit;
}

$center_x = (float)($data['center_x'] ?? 0);
$center_y = (float)($data['center_y'] ?? 0);
$center_z = (float)($data['center_z'] ?? 0);
$radius = (float)($data['radius'] ?? 1000);
$exp_per_tick = (int)($data['exp_per_tick'] ?? 50);
$tick_interval_sec = (float)($data['tick_interval_sec'] ?? 5.0);
$min_player_level = (int)($data['min_player_level'] ?? 0);
$max_player_level = (int)($data['max_player_level'] ?? 0);
$enabled = !empty($data['enabled']) ? 1 : 0;

if ($radius <= 0 || $exp_per_tick <= 0 || $tick_interval_sec <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'radius, exp_per_tick e tick_interval_sec devem ser positivos']);
    exit;
}

try {
    $pdo = getConnection();

    $stmt = $pdo->prepare('SELECT exp_zone_id FROM exp_zones WHERE zone_id = :zid AND name = :name LIMIT 1');
    $stmt->execute([':zid' => $zone_id, ':name' => $name]);
    $existing = $stmt->fetch(PDO::FETCH_ASSOC);

    if ($existing) {
        $upd = $pdo->prepare('
            UPDATE exp_zones SET
                center_x = :cx, center_y = :cy, center_z = :cz,
                radius = :radius, exp_per_tick = :ept, tick_interval_sec = :tis,
                min_player_level = :minl, max_player_level = :maxl, enabled = :en
            WHERE exp_zone_id = :id
        ');
        $upd->execute([
            ':cx' => $center_x, ':cy' => $center_y, ':cz' => $center_z,
            ':radius' => $radius, ':ept' => $exp_per_tick, ':tis' => $tick_interval_sec,
            ':minl' => $min_player_level, ':maxl' => $max_player_level, ':en' => $enabled,
            ':id' => (int)$existing['exp_zone_id'],
        ]);
        $exp_zone_id = (int)$existing['exp_zone_id'];
        $action = 'updated';
    } else {
        $ins = $pdo->prepare('
            INSERT INTO exp_zones (
                zone_id, name, center_x, center_y, center_z, radius,
                exp_per_tick, tick_interval_sec, min_player_level, max_player_level, enabled
            ) VALUES (
                :zid, :name, :cx, :cy, :cz, :radius,
                :ept, :tis, :minl, :maxl, :en
            )
        ');
        $ins->execute([
            ':zid' => $zone_id, ':name' => $name,
            ':cx' => $center_x, ':cy' => $center_y, ':cz' => $center_z,
            ':radius' => $radius, ':ept' => $exp_per_tick, ':tis' => $tick_interval_sec,
            ':minl' => $min_player_level, ':maxl' => $max_player_level, ':en' => $enabled,
        ]);
        $exp_zone_id = (int)$pdo->lastInsertId();
        $action = 'inserted';
    }

    echo json_encode([
        'success' => true,
        'action' => $action,
        'exp_zone_id' => $exp_zone_id,
        'zone_id' => $zone_id,
        'name' => $name,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno']);
}
