<?php
/**
 * POST /api/character/grant_experience.php
 * Concede EXP ao jogador (quests, admin, testes).
 *
 * Body JSON: { "token": "...", "player_id": 1, "amount": 500, "source": "quest:example" }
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
require_once __DIR__ . '/../../helpers/experience_helper.php';

$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

// Segurança (E02, PLANO_CANAIS_WORLD.md §8.1): antes qualquer jogador dava EXP a si mesmo.
// EXP de jogo vem da zone (ExperienceService); este endpoint é ferramenta do UmbraManager.
require_once __DIR__ . '/../admin/require_admin_auth.php';
requireAdminAuth($data, ['super']);

$player_id = (int)($data['player_id'] ?? 0);
if ($player_id <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'player_id obrigatório'], JSON_UNESCAPED_UNICODE);
    exit;
}

$amount = isset($data['amount']) ? (int)$data['amount'] : 0;
$source = isset($data['source']) ? trim((string)$data['source']) : 'admin:grant_experience';
$source = mb_substr($source, 0, 64);

// Teto por chamada: protege contra erro de digitação no painel.
if ($amount <= 0 || $amount > 100000000) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'amount deve estar entre 1 e 100000000'], JSON_UNESCAPED_UNICODE);
    exit;
}

auditAdminWrite('grant_experience', "player_id={$player_id};amount={$amount};source={$source}", 'player', $player_id);

$pdo = getConnection();
$result = umbra_grant_experience($pdo, $player_id, $amount, $source);

if (!$result) {
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Falha ao conceder EXP']);
    exit;
}

echo json_encode($result, JSON_UNESCAPED_UNICODE);
