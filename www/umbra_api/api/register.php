<?php
/**
 * POST /api/register.php — cadastro de conta pelo cliente UE.
 * Body JSON: { "username": "...", "email": "...", "password": "..." }
 *
 * Segurança (E06 em docs_main/PLANO_CANAIS_WORLD.md §8.1):
 * - limite de contas por IP (helpers/rate_limit_helper.php);
 * - mesmas regras do UmbraRegisterWidget: usuário 3–20 (letras, números, _), senha 6+;
 * - senha até 72 bytes (limite do bcrypt: acima disso o resto seria ignorado);
 * - e-mail validado e não repetido;
 * - erro interno não vaza detalhes; sem CORS.
 */
header('Content-Type: application/json; charset=utf-8');

require_once __DIR__ . '/../config/database.php';
require_once __DIR__ . '/../helpers/rate_limit_helper.php';

function register_respond(int $http, array $body): void
{
    http_response_code($http);
    echo json_encode($body, JSON_UNESCAPED_UNICODE);
    exit;
}

if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    register_respond(405, ['success' => false, 'message' => 'Método não permitido. Use POST']);
}

$data = json_decode((string)file_get_contents('php://input'), true);
$username = is_array($data) && is_string($data['username'] ?? null) ? trim($data['username']) : '';
$email = is_array($data) && is_string($data['email'] ?? null) ? trim($data['email']) : '';
$password = is_array($data) && is_string($data['password'] ?? null) ? $data['password'] : '';

if ($username === '' || $email === '' || $password === '') {
    register_respond(400, ['success' => false, 'message' => 'Dados incompletos (username, email, password)']);
}
if (!preg_match('/^[A-Za-z0-9_]{3,20}$/', $username)) {
    register_respond(400, ['success' => false, 'message' => 'Usuário: de 3 a 20 caracteres, só letras, números e _.']);
}
if (strlen($email) > 120 || filter_var($email, FILTER_VALIDATE_EMAIL) === false) {
    register_respond(400, ['success' => false, 'message' => 'E-mail inválido.']);
}
if (strlen($password) < 6 || strlen($password) > 72) {
    register_respond(400, ['success' => false, 'message' => 'A senha precisa ter de 6 a 72 caracteres.']);
}

$clientIp = umbra_client_ip();

try {
    $database = new Database();
    $db = $database->connect();

    $wait = umbra_auth_rate_limit_wait($db, 'register', $clientIp);
    if ($wait > 0) {
        umbra_auth_rate_limit_respond($wait);
    }

    $stmt = $db->prepare('SELECT id FROM accounts WHERE username = :username LIMIT 1');
    $stmt->execute([':username' => $username]);
    if ($stmt->fetch()) {
        register_respond(200, ['success' => false, 'message' => 'Username já existe']);
    }
    $stmt = $db->prepare('SELECT id FROM accounts WHERE email = :email LIMIT 1');
    $stmt->execute([':email' => $email]);
    if ($stmt->fetch()) {
        register_respond(200, ['success' => false, 'message' => 'E-mail já cadastrado']);
    }

    $passwordHash = password_hash($password, PASSWORD_BCRYPT);
    $salt = bin2hex(random_bytes(16));
    $stmt = $db->prepare(
        'INSERT INTO accounts (username, email, password_hash, salt)
         VALUES (:username, :email, :password_hash, :salt)'
    );
    $stmt->execute([
        ':username' => $username,
        ':email' => $email,
        ':password_hash' => $passwordHash,
        ':salt' => $salt,
    ]);
    $accountId = (int)$db->lastInsertId();
    umbra_auth_attempt_record($db, 'register', $clientIp, $username, true);

    register_respond(200, [
        'success' => true,
        'message' => 'Conta criada com sucesso!',
        'account_id' => $accountId,
        'username' => $username,
    ]);
} catch (Throwable $e) {
    // Corrida entre o SELECT e o INSERT cai aqui se houver UNIQUE no banco.
    error_log('[register] ' . $e->getMessage());
    register_respond(500, ['success' => false, 'message' => 'Erro interno']);
}
