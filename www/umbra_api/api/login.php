<?php
/**
 * POST /api/login.php — login do cliente UE.
 * Body JSON: { "username": "...", "password": "..." }
 *
 * Segurança (E05 em docs_main/PLANO_CANAIS_WORLD.md §8.1):
 * - limite de tentativas por IP, por usuário+IP e por usuário (helpers/rate_limit_helper.php);
 * - mensagem única para usuário inexistente e senha errada (sem enumeração de contas),
 *   e o tempo de resposta é parecido nos dois casos (password_verify com hash fictício);
 * - banimento só é revelado depois da senha correta;
 * - sem token "fallback": sem o helper JWT, o login falha com erro interno;
 * - erro interno não vaza detalhes (vai para o error_log);
 * - sem CORS (o cliente nativo não precisa).
 */
header('Content-Type: application/json; charset=utf-8');

require_once __DIR__ . '/../config/database.php';
require_once __DIR__ . '/../helpers/rate_limit_helper.php';

function login_respond(int $http, array $body): void
{
    http_response_code($http);
    echo json_encode($body, JSON_UNESCAPED_UNICODE);
    exit;
}

if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    login_respond(405, ['success' => false, 'message' => 'Método não permitido. Use POST']);
}

$jwtHelper = __DIR__ . '/common/jwt_helper.php';
if (!is_file($jwtHelper)) {
    error_log('[login] api/common/jwt_helper.php ausente');
    login_respond(500, ['success' => false, 'message' => 'Erro interno']);
}
require_once $jwtHelper;

$data = json_decode((string)file_get_contents('php://input'), true);
$username = is_array($data) && is_string($data['username'] ?? null) ? trim($data['username']) : '';
$password = is_array($data) && is_string($data['password'] ?? null) ? $data['password'] : '';

if ($username === '' || $password === '') {
    login_respond(400, ['success' => false, 'message' => 'Username e senha são obrigatórios']);
}
// Limites de tamanho: usuário igual ao cadastro; senha até 256 (bcrypt usa só 72 bytes).
if (strlen($username) > 64 || strlen($password) > 256) {
    login_respond(400, ['success' => false, 'message' => 'Usuário ou senha inválidos.']);
}

$genericFail = ['success' => false, 'message' => 'Usuário ou senha inválidos.'];
$clientIp = umbra_client_ip();

try {
    $database = new Database();
    $db = $database->connect();

    $wait = umbra_auth_rate_limit_wait($db, 'login', $clientIp, $username);
    if ($wait > 0) {
        umbra_auth_rate_limit_respond($wait);
    }

    $stmt = $db->prepare(
        'SELECT id, username, email, password_hash, banned, ban_reason, isadmin
         FROM accounts WHERE username = :username LIMIT 1'
    );
    $stmt->execute([':username' => $username]);
    $account = $stmt->fetch(PDO::FETCH_ASSOC);

    // Usuário inexistente gasta o mesmo tempo de um bcrypt real (sem enumeração por tempo).
    $hash = $account ? (string)$account['password_hash']
        : '$2y$10$usesomesillystringfore7hnbRJHxXVLeakoG8K30oukPsA.ztMG';
    $passwordOk = password_verify($password, $hash) && $account;

    if (!$passwordOk) {
        umbra_auth_attempt_record($db, 'login', $clientIp, $username, false);
        login_respond(200, $genericFail);
    }
    umbra_auth_attempt_record($db, 'login', $clientIp, $username, true);

    if (!empty($account['banned'])) {
        login_respond(200, ['success' => false, 'message' => 'Conta banida: ' . (string)$account['ban_reason']]);
    }

    // Invalida sessões anteriores (novo login desconecta clientes antigos na zone).
    $sessionVersion = 0;
    try {
        $db->prepare('UPDATE accounts SET session_version = session_version + 1, last_login_at = NOW() WHERE id = :id')
            ->execute([':id' => $account['id']]);
        $svStmt = $db->prepare('SELECT session_version FROM accounts WHERE id = :id LIMIT 1');
        $svStmt->execute([':id' => $account['id']]);
        $svRow = $svStmt->fetch(PDO::FETCH_ASSOC);
        if ($svRow && isset($svRow['session_version'])) {
            $sessionVersion = (int)$svRow['session_version'];
        }
    } catch (Exception $e) {
        // Coluna session_version pode não existir ainda — rodar add_account_session_version.sql
        $db->prepare('UPDATE accounts SET last_login_at = NOW() WHERE id = :id')->execute([':id' => $account['id']]);
        error_log('[login] session_version indisponível — ' . $e->getMessage());
    }

    // Personagens
    $stmt = $db->prepare(
        'SELECT id, character_name, level, current_zone,
                health, max_health, mana, max_mana,
                stamina, max_stamina, strength, dexterity,
                intelligence, vitality
         FROM players WHERE account_id = :account_id'
    );
    $stmt->execute([':account_id' => $account['id']]);
    $players = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $players[] = [
            'character_name' => $row['character_name'],
            'level' => $row['level'],
            'current_zone' => $row['current_zone'],
            'player_id' => (int)$row['id'],
            'stats' => [
                'health' => (int)$row['health'],
                'max_health' => (int)$row['max_health'],
                'mana' => (int)$row['mana'],
                'max_mana' => (int)$row['max_mana'],
                'stamina' => (int)$row['stamina'],
                'max_stamina' => (int)$row['max_stamina'],
                'strength' => (int)$row['strength'],
                'dexterity' => (int)$row['dexterity'],
                'intelligence' => (int)$row['intelligence'],
                'vitality' => (int)$row['vitality'],
            ],
        ];
    }

    // JWT real (compatível com a zone); player_id do primeiro personagem (ou 0).
    $firstPlayerId = !empty($players) ? (int)$players[0]['player_id'] : 0;
    $jwtToken = generateJWT(
        (int)$account['id'],
        $firstPlayerId,
        $account['username'],
        60,
        null,
        $sessionVersion
    );
    if (!$jwtToken) {
        error_log('[login] generateJWT falhou para account_id=' . (int)$account['id']);
        login_respond(500, ['success' => false, 'message' => 'Erro interno']);
    }

    login_respond(200, [
        'success' => true,
        'message' => 'Login bem-sucedido!',
        'account' => [
            'id' => (int)$account['id'],
            'username' => $account['username'],
            'email' => $account['email'],
            'isadmin' => (bool)$account['isadmin'],
        ],
        'players' => $players,
        'token' => $jwtToken,
    ]);
} catch (Throwable $e) {
    error_log('[login] ' . $e->getMessage());
    login_respond(500, ['success' => false, 'message' => 'Erro interno']);
}
