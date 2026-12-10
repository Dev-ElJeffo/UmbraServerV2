<?php
/**
 * POST /api/gold/withdraw_gold.php
 * Saca gold do armazém da conta para o inventário do jogador
 * 
 * Body (JSON):
 * {
 *   "token": "jwt_token",
 *   "amount": 100
 * }
 * 
 * Retorna:
 * - Confirmação do saque
 * - Saldos atualizados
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
require_once __DIR__ . '/../../helpers/economy_lock_helper.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
require_once __DIR__ . '/../../helpers/input_int_helper.php';

// Obter dados do POST
$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

// Validar JWT e obter player_id
$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado']);
    exit;
}

$player_id = $validation['payload']['player_id'] ?? null;
$account_id = $validation['payload']['account_id'] ?? null;

if (!$player_id || !$account_id) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Player ID ou Account ID não encontrado no token']);
    exit;
}

// Obter quantidade a sacar
// Rodada 15 (E3): o teste "> 0" vinha antes do (int): float gigante (1.8e19) passava e o cast
// dava a volta para negativo (depósito negativo = saque). Agora inteiro estrito, >= 1.
$amount = umbra_strict_int($data['amount'] ?? null);

if ($amount === null || $amount <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Quantidade inválida. Deve ser um número maior que 0.']);
    exit;
}

$amount = (int)$amount;

try {
    $pdo = getConnection();
    $pdo->beginTransaction();
    // E07: serializa a economia deste personagem (requisições paralelas = dupe).
    umbra_lock_players($pdo, (int)$player_id);
    
    // Buscar gold armazenado atual
    $account_query = "SELECT stored_gold FROM accounts WHERE id = :account_id FOR UPDATE";
    $account_stmt = $pdo->prepare($account_query);
    $account_stmt->execute(['account_id' => $account_id]);
    $account_result = $account_stmt->fetch(PDO::FETCH_ASSOC);
    
    if (!$account_result) {
        $pdo->rollBack();
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Conta não encontrada']);
        exit;
    }
    
    $current_stored_gold = (int)($account_result['stored_gold'] ?? 0);
    
    // Verificar se tem gold suficiente no armazém
    if ($current_stored_gold < $amount) {
        $pdo->rollBack();
        http_response_code(400);
        echo json_encode([
            'success' => false, 
            'message' => 'Gold insuficiente no armazém',
            'stored_gold' => $current_stored_gold,
            'requested_amount' => $amount
        ]);
        exit;
    }
    
    // Subtrair gold do armazém
    $update_account = "UPDATE accounts SET stored_gold = stored_gold - :amount WHERE id = :account_id";
    $update_account_stmt = $pdo->prepare($update_account);
    $update_account_stmt->execute(['amount' => $amount, 'account_id' => $account_id]);
    
    // Adicionar gold ao jogador
    $update_player = "UPDATE players SET gold = gold + :amount WHERE id = :player_id";
    $update_player_stmt = $pdo->prepare($update_player);
    $update_player_stmt->execute(['amount' => $amount, 'player_id' => $player_id]);
    
    // Buscar saldos atualizados
    $player_query = "SELECT gold FROM players WHERE id = :player_id";
    $player_stmt = $pdo->prepare($player_query);
    $player_stmt->execute(['player_id' => $player_id]);
    $new_player_gold = (int)$player_stmt->fetch(PDO::FETCH_ASSOC)['gold'];
    
    $account_stmt->execute(['account_id' => $account_id]);
    $new_stored_gold = (int)$account_stmt->fetch(PDO::FETCH_ASSOC)['stored_gold'];
    
    $pdo->commit();
    
    http_response_code(200);
    echo json_encode([
        'success' => true,
        'message' => "Sacado $amount gold do armazém",
        'withdrawn_amount' => $amount,
        'player_gold' => $new_player_gold,
        'stored_gold' => $new_stored_gold
    ]);
    
} catch (PDOException $e) {
    if ($pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log("Erro ao sacar gold: " . $e->getMessage());
    http_response_code(500);
    echo json_encode([
        'success' => false,
        'message' => 'Erro ao sacar gold'
    ]);
}
?>
