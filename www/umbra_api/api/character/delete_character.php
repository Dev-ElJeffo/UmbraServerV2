<?php
/**
 * API: Deletar Personagem
 * Método: POST
 * Parâmetros: token (JWT), player_id
 * 
 * ATUALIZADO: Valida token JWT antes de processar
 * Usa account_id do token JWT, não do cliente (segurança)
 */

error_reporting(0);
ini_set('display_errors', '0');

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

// Carregar JWT helper
$jwt_helper_paths = [
    __DIR__ . '/../common/jwt_helper.php',
    __DIR__ . '/../../common/jwt_helper.php',
];

$jwt_loaded = false;
foreach ($jwt_helper_paths as $path) {
    if (file_exists($path)) {
        require_once $path;
        $jwt_loaded = true;
        break;
    }
}

if (!$jwt_loaded) {
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro de configuração do servidor (JWT helper não encontrado)']);
    exit;
}

// Carregar database.php
$db_loaded = false;
$possible_paths = [
    __DIR__ . '/../config/database.php',
    __DIR__ . '/../../config/database.php',
    'C:/wamp64/www/umbra_api/config/database.php',
];

foreach ($possible_paths as $path) {
    if (file_exists($path)) {
        require_once $path;
        $db_loaded = true;
        break;
    }
}

if (!$db_loaded) {
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro de configuração do servidor']);
    exit;
}

if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Método não permitido. Use POST.']);
    exit;
}

$json = file_get_contents('php://input');
$data = json_decode($json, true);

// ✅ VALIDAÇÃO JWT (SEGURANÇA CRÍTICA)
$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error']]);
    exit;
}

// ✅ Usar account_id do token JWT, não do cliente (segurança)
$account_id = intval($validation['payload']['account_id']);

if (empty($data['player_id'])) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'player_id é obrigatório']);
    exit;
}

$player_id = intval($data['player_id']);

try {
    $pdo = getConnection();
    
    if (!$pdo) {
        throw new Exception("Falha na conexão");
    }
    
    require_once __DIR__ . '/../../helpers/economy_lock_helper.php';
    $pdo->beginTransaction();
    // Verificar ownership (usando nomes corretos)
    $stmt = $pdo->prepare("SELECT id, character_name FROM players WHERE id = ? AND account_id = ? FOR UPDATE");
    $stmt->execute([$player_id, $account_id]);
    $player = $stmt->fetch(PDO::FETCH_ASSOC);
    
    if (!$player) {
        $pdo->rollBack();
        echo json_encode(['success' => false, 'message' => 'Personagem não encontrado ou não pertence a esta conta']);
        exit;
    }
    
    $character_name = $player['character_name'];
    // Rodada 23 (D1): recusa se estiver em troca de canal (a linha já está travada acima).
    umbra_assert_not_transferring($pdo, $player_id);

    // Rodada 23 (D1): personagem no mundo (zone viva com ele carregado) não é apagado; a zone
    // continuaria jogando e gravando um personagem que não existe mais.
    try {
        $on = $pdo->prepare("SELECT 1 FROM players p INNER JOIN game_servers gs ON gs.server_id = p.current_server_id
            WHERE p.id = ? AND gs.state IN ('online', 'draining') AND gs.last_heartbeat >= NOW(3) - INTERVAL 15 SECOND");
        $on->execute([$player_id]);
        $inWorld = (bool)$on->fetchColumn();
    } catch (PDOException $e) {
        $inWorld = false; // banco sem canais
    }
    if ($inWorld) {
        $pdo->rollBack();
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Saia do mundo antes de apagar o personagem.'], JSON_UNESCAPED_UNICODE);
        exit;
    }

    // Rodada 23 (D2): dono ou mestre de guilda não é apagado (a guilda ficava sem dono e sem
    // mestre, com a chave estrangeira em NULL, e ninguém conseguia transferir nem dissolver).
    $gs = $pdo->prepare('SELECT 1 FROM guilds WHERE owner_player_id = ? OR guild_leader_id = ? LIMIT 1');
    $gs->execute([$player_id, $player_id]);
    if ($gs->fetchColumn()) {
        $pdo->rollBack();
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Transfira a liderança ou dissolva a guilda antes de apagar o personagem.'], JSON_UNESCAPED_UNICODE);
        exit;
    }

    // Rodada 23 (D3): o armazém é da conta. Os itens guardados por este personagem iam junto na
    // exclusão em cascata; passam para outro personagem da conta (se houver).
    $heir = $pdo->prepare('SELECT id FROM players WHERE account_id = ? AND id <> ? ORDER BY id LIMIT 1 FOR UPDATE');
    $heir->execute([$account_id, $player_id]);
    $heirId = (int)($heir->fetchColumn() ?: 0);
    if ($heirId > 0) {
        $pdo->prepare('UPDATE player_inventory SET player_id = ? WHERE player_id = ? AND slot_index >= 1000 AND slot_index < 1100 AND auction_listing_id IS NULL')
            ->execute([$heirId, $player_id]);
        $pdo->prepare('UPDATE player_storage s INNER JOIN player_inventory i ON i.inventory_id = s.inventory_id
                       SET s.player_id = ? WHERE s.player_id = ? AND i.player_id = ?')
            ->execute([$heirId, $player_id, $heirId]);
    }

    // Guilda em que era só membro: o contador cai junto com a linha (cascata).
    $pdo->prepare('UPDATE guilds g INNER JOIN guild_members gm ON gm.guild_id = g.guild_id
                   SET g.member_count = GREATEST(g.member_count - 1, 0) WHERE gm.player_id = ?')
        ->execute([$player_id]);

    // Deletar personagem
    $stmt = $pdo->prepare("DELETE FROM players WHERE id = ?");
    $stmt->execute([$player_id]);
    $pdo->commit();
    
    echo json_encode([
        'success' => true,
        'message' => "Personagem '{$character_name}' deletado com sucesso!"
    ]);
    
} catch (Exception $e) {
    if (isset($pdo) && $pdo instanceof PDO && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log("Delete Character Error: " . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro ao deletar personagem']);
}
