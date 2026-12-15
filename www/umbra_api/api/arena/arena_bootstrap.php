<?php
/**
 * Dependências comuns de api/arena/*.php (etapa C): banco, JWT e posse do personagem.
 * Endpoints só de leitura; a fila em si é pelo WebSocket da zone (opcode 151).
 */
$umbraApiRoot = dirname(__DIR__, 2);
foreach (['config/database.php', 'helpers/jwt_helper.php', 'helpers/personal_shop_helper.php'] as $rel) {
    $path = $umbraApiRoot . DIRECTORY_SEPARATOR . str_replace('/', DIRECTORY_SEPARATOR, $rel);
    if (!is_readable($path)) {
        header('Content-Type: application/json; charset=utf-8');
        http_response_code(500);
        echo json_encode(['success' => false, 'message' => 'Servidor incompleto']);
        exit;
    }
    require_once $path;
}

/** Corpo JSON (POST) ou query (GET); token também pelo header Authorization. */
function arena_request_data(): array
{
    $data = [];
    if ($_SERVER['REQUEST_METHOD'] === 'POST') {
        $raw = file_get_contents('php://input');
        $decoded = json_decode($raw === false ? '' : $raw, true);
        if (is_array($decoded)) {
            $data = $decoded;
        }
    }
    foreach (['token', 'mode', 'season_id', 'limit'] as $k) {
        if (!isset($data[$k]) && isset($_GET[$k])) {
            $data[$k] = $_GET[$k];
        }
    }
    return $data;
}

/** Valida o JWT e a posse do personagem; encerra com 401/403 se falhar. Retorna player_id. */
function arena_require_player(PDO $pdo, array $data): int
{
    $validation = validateJWTRequest($data, $_SERVER);
    if (!$validation['valid']) {
        http_response_code(401);
        echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado'],
            JSON_UNESCAPED_UNICODE);
        exit;
    }
    $accountId = (int)($validation['payload']['account_id'] ?? 0);
    $playerId = (int)($validation['payload']['player_id'] ?? 0);
    if ($playerId <= 0 || $accountId <= 0) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => 'Token sem personagem ativo.'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    if (!assertPlayerBelongsToAccount($pdo, $playerId, $accountId)) {
        http_response_code(403);
        echo json_encode(['success' => false, 'message' => 'Personagem do token não pertence à conta.'],
            JSON_UNESCAPED_UNICODE);
        exit;
    }
    return $playerId;
}

/** Temporada ativa (0 = nenhuma ou tabelas ausentes). */
function arena_active_season(PDO $pdo): array
{
    if (!$pdo->query("SHOW TABLES LIKE 'arena_seasons'")->fetch()) {
        return ['season_id' => 0, 'name' => ''];
    }
    $r = $pdo->query(
        'SELECT season_id, name FROM arena_seasons WHERE is_active = 1 ORDER BY season_id DESC LIMIT 1'
    )->fetch(PDO::FETCH_ASSOC);
    return $r ? ['season_id' => (int)$r['season_id'], 'name' => (string)$r['name']] : ['season_id' => 0, 'name' => ''];
}
