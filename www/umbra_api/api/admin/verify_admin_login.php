<?php
/**
 * POST /api/admin/verify_admin_login.php
 * Valida username+senha admin, emite JWT e role (super|ops|content).
 */
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Content-Type: application/json; charset=utf-8');
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(204);
    exit;
}

include_once '../../config/database.php';
include_once '../../helpers/jwt_helper.php';
include_once 'verify_admin.php';
require_once __DIR__ . '/../../helpers/rate_limit_helper.php';

$response = ['success' => false, 'message' => 'Método não permitido. Use POST'];

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    $raw = file_get_contents('php://input');
    $data = json_decode($raw);

    if (!is_object($data) || !is_string($data->admin_username ?? null) || !is_string($data->password ?? null)
        || $data->admin_username === '' || $data->password === '') {
        $response = ['success' => false, 'message' => 'admin_username e password são obrigatórios'];
    } else {
        try {
            $db = function_exists('getConnection') ? getConnection() : null;
            if (!$db) {
                $database = new Database();
                $db = $database->connect();
            }
            if (!$db) {
                http_response_code(500);
                echo json_encode([
                    'success' => false,
                    'message' => 'Falha ao conectar no MySQL. Verifique secrets.local.php ou config/server.json (senha/porta).',
                ], JSON_UNESCAPED_UNICODE);
                exit;
            }

            // Rodada 18 (M1): mesmas credenciais da conta de jogo, mas sem o limite do login.php: dava para
            // testar senhas de admin à vontade. Agora o mesmo limite (falhas contam junto com o login do jogo).
            $clientIp = umbra_client_ip();
            $wait = umbra_auth_rate_limit_wait($db, 'login', $clientIp, $data->admin_username);
            if ($wait > 0) {
                umbra_auth_rate_limit_respond($wait);
            }
            $query = "SELECT id, username, email, password_hash, isadmin, banned, ban_reason,
                             COALESCE(admin_role, 'content') AS admin_role
                      FROM accounts WHERE username = :username LIMIT 1";
            try {
                $stmt = $db->prepare($query);
                $stmt->bindParam(':username', $data->admin_username);
                $stmt->execute();
            } catch (Exception $e) {
                // Coluna admin_role ainda não existe
                $query = "SELECT id, username, email, password_hash, isadmin, banned, ban_reason
                          FROM accounts WHERE username = :username LIMIT 1";
                $stmt = $db->prepare($query);
                $stmt->bindParam(':username', $data->admin_username);
                $stmt->execute();
            }

            $account = $stmt->fetch(PDO::FETCH_ASSOC);
            // Rodada 18 (M1): sem hash fictício, usuário inexistente respondia mais rápido (enumeração).
            $hash = $account ? (string)$account['password_hash']
                : '$2y$10$usesomesillystringfore7hnbRJHxXVLeakoG8K30oukPsA.ztMG';
            $passwordOk = password_verify($data->password, $hash) && $account;
            if (!$passwordOk || !empty($account['banned']) || (int)$account['isadmin'] !== 1) {
                umbra_auth_attempt_record($db, 'login', $clientIp, $data->admin_username, false);
                http_response_code(403);
                echo json_encode(['success' => false, 'message' => 'Credenciais inválidas'], JSON_UNESCAPED_UNICODE);
                exit;
            }
            umbra_auth_attempt_record($db, 'login', $clientIp, $data->admin_username, true);
            // Rodada 18 (M2): papel nulo/inválido = 'content' (o mesmo que verifyAdminFromJWT aplica);
            // antes o login mostrava 'super' ao Manager enquanto o servidor tratava como content.
            $role = strtolower(trim((string)($account['admin_role'] ?? 'content')));
            if (!in_array($role, ['super', 'ops', 'content'], true)) {
                $role = 'content';
            }

            $token = generateJWT([
                'account_id' => (int)$account['id'],
                'username' => $account['username'],
                'isadmin' => 1,
                'admin_role' => $role,
                'scope' => 'umbra_manager',
            ], 12);

            if (!$token) {
                http_response_code(500);
                echo json_encode(['success' => false, 'message' => 'Falha ao gerar JWT'], JSON_UNESCAPED_UNICODE);
                exit;
            }

            $response = [
                'success' => true,
                'token' => $token,
                'role' => $role,
                'admin' => [
                    'id' => (int)$account['id'],
                    'username' => $account['username'],
                    'email' => $account['email'],
                    'role' => $role,
                ],
            ];
        } catch (Exception $e) {
            http_response_code(500);
            $response = ['success' => false, 'message' => 'Erro interno'];
        }
    }
}

echo json_encode($response, JSON_UNESCAPED_UNICODE);
