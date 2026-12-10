<?php
/**
 * GET /api/social/get_friend_list.php
 * Obtém lista de amigos do jogador
 */

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: GET');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';

$data = [];
$headers = getallheaders();
if (isset($headers['Authorization'])) {
    $data['token'] = str_replace('Bearer ', '', $headers['Authorization']);
}
if (empty($data['token']) && isset($_GET['token']) && $_GET['token'] !== '') {
    $data['token'] = $_GET['token'];
}

$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado']);
    exit;
}

$account_id = intval($validation['payload']['account_id'] ?? 0);
$player_id = intval($validation['payload']['player_id'] ?? 0);

if ($player_id <= 0 || $account_id <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Token sem personagem ativo. Selecione o personagem novamente.']);
    exit;
}

try {
    $pdo = getConnection();

    $ownStmt = $pdo->prepare('SELECT id FROM players WHERE id = ? AND account_id = ? LIMIT 1');
    $ownStmt->execute([$player_id, $account_id]);
    if (!$ownStmt->fetch()) {
        http_response_code(403);
        echo json_encode([
            'success' => false,
            'message' => 'Personagem do token não pertence à conta. Selecione o personagem novamente.',
        ], JSON_UNESCAPED_UNICODE);
        exit;
    }
    
    // Amigos (player1 ou player2), sem quem EU bloqueei.
    // blocked_me = o amigo me bloqueou: ele continua na lista, mas sem online/canal (C22, igual à zone).
    $query = $pdo->prepare("
        SELECT
            CASE WHEN f.player1_id = :pid1 THEN f.player2_id ELSE f.player1_id END AS friend_id,
            p.character_name AS friend_name,
            EXISTS (SELECT 1 FROM blocked_players bm WHERE bm.player_id = p.id AND bm.blocked_player_id = :pid7)
                AS blocked_me
        FROM friends f
        INNER JOIN players p ON p.id = (CASE WHEN f.player1_id = :pid2 THEN f.player2_id ELSE f.player1_id END)
        WHERE (f.player1_id = :pid3 OR f.player2_id = :pid4)
          AND f.player1_id IS NOT NULL
          AND f.player2_id IS NOT NULL
          AND (CASE WHEN f.player1_id = :pid5 THEN f.player2_id ELSE f.player1_id END) NOT IN (
              SELECT blocked_player_id FROM blocked_players WHERE player_id = :pid6
          )
        ORDER BY f.created_at DESC
        LIMIT 500
    ");
    $query->execute([
        'pid1' => $player_id,
        'pid2' => $player_id,
        'pid3' => $player_id,
        'pid4' => $player_id,
        'pid5' => $player_id,
        'pid6' => $player_id,
        'pid7' => $player_id,
    ]);
    $friends = $query->fetchAll(PDO::FETCH_ASSOC);

    $visibleIds = [];
    foreach ($friends as $f) {
        if (!(int)$f['blocked_me']) {
            $visibleIds[] = (int)$f['friend_id'];
        }
    }

    // Online: sessão recente (player_sessions.last_seen < 2 min), só dos amigos visíveis.
    $online_ids = [];
    // Canal: presença na zone (players.current_server_id) num canal vivo, fora de troca de canal.
    $channel_by_id = [];
    if ($visibleIds !== []) {
        $in = implode(',', array_fill(0, count($visibleIds), '?'));
        try {
            $online_stmt = $pdo->prepare(
                "SELECT DISTINCT player_id FROM player_sessions
                  WHERE last_seen >= NOW() - INTERVAL 2 MINUTE AND player_id IN ($in)"
            );
            $online_stmt->execute($visibleIds);
            while ($row = $online_stmt->fetch(PDO::FETCH_ASSOC)) {
                $online_ids[(int)$row['player_id']] = true;
            }
        } catch (PDOException $e) {
            error_log('[social/get_friend_list] player_sessions inacessível: ' . $e->getMessage());
        }
        try {
            $hasPresence = (bool)$pdo->query("SHOW COLUMNS FROM players LIKE 'transfer_state'")->fetch()
                && (bool)$pdo->query("SHOW TABLES LIKE 'game_servers'")->fetch();
            if ($hasPresence) {
                $ch_stmt = $pdo->prepare(
                    "SELECT p.id, g.map_id, g.channel_no
                       FROM players p
                       JOIN game_servers g ON g.server_id = p.current_server_id
                      WHERE p.id IN ($in) AND p.transfer_state = 'none'
                        AND g.state IN ('online', 'draining')
                        AND g.last_heartbeat > NOW(3) - INTERVAL 15 SECOND"
                );
                $ch_stmt->execute($visibleIds);
                while ($row = $ch_stmt->fetch(PDO::FETCH_ASSOC)) {
                    $channel_by_id[(int)$row['id']] = [(int)$row['map_id'], (int)$row['channel_no']];
                }
            }
        } catch (PDOException $e) {
            error_log('[social/get_friend_list] canal dos amigos indisponível: ' . $e->getMessage());
        }
    }

    $out = [];
    foreach ($friends as $f) {
        $fid = (int)$f['friend_id'];
        $hidden = (bool)(int)$f['blocked_me'];
        $ch = (!$hidden && isset($channel_by_id[$fid])) ? $channel_by_id[$fid] : null;
        $out[] = [
            'friend_id' => $fid,
            'friend_name' => (string)$f['friend_name'],
            // Presença na zone também conta como online (sessão PHP pode estar parada).
            'is_online' => !$hidden && (isset($online_ids[$fid]) || $ch !== null),
            'map_id' => $ch[0] ?? 0,
            'channel_no' => $ch[1] ?? 0,
        ];
    }

    http_response_code(200);
    echo json_encode([
        'success' => true,
        'friends' => $out,
        'count' => count($out)
    ], JSON_UNESCAPED_UNICODE);

} catch (Throwable $e) {
    error_log('[social/get_friend_list] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
