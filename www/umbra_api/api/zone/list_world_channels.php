<?php
/**
 * POST /api/zone/list_world_channels.php
 * Canais por número, para a tela de escolha logo depois do login (antes da lista de personagens).
 *
 * Body (JSON): { "token": "jwt" }
 *
 * O canal é por mapa (um zone_server por mapa+canal). No login ainda não há personagem, então o jogador
 * escolhe o NÚMERO do canal; ao entrar, o cliente usa o canal com esse número no mapa do personagem
 * (api/zone/list_channels.php decide a URL; canal preso ainda vence).
 *
 * Resposta: channels[{channel_no, load}], ordenado por número.
 *   load = pior faixa entre os mapas desse número (0 vazio, 1 normal, 2 cheio, 3 lotado). Sem CCU exato (C22).
 * Só entram canais ligados, online (não esvaziando) e com heartbeat recente.
 */

header('Content-Type: application/json; charset=utf-8');

if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Método não permitido'], JSON_UNESCAPED_UNICODE);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';

$data = json_decode(file_get_contents('php://input'), true) ?: [];

$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => 'Token inválido ou expirado'], JSON_UNESCAPED_UNICODE);
    exit;
}
if ((int)($validation['payload']['account_id'] ?? 0) <= 0) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => 'Token sem conta'], JSON_UNESCAPED_UNICODE);
    exit;
}

/** Mesma regra de ChannelDirectory::loadBand (zone) e de list_channels.php. */
function umbra_world_channel_load_band(int $ccu, int $soft, int $hard): int
{
    if ($hard > 0 && $ccu >= $hard) {
        return 3;
    }
    if ($soft > 0 && $ccu >= $soft) {
        return 2;
    }
    return $ccu === 0 ? 0 : 1;
}

try {
    $pdo = getConnection();

    if (!$pdo->query("SHOW TABLES LIKE 'game_servers'")->fetch()) {
        echo json_encode(['success' => true, 'channels' => []], JSON_UNESCAPED_UNICODE);
        exit;
    }

    $rows = $pdo->query(
        "SELECT channel_no, ccu, soft_cap, hard_cap
           FROM game_servers
          WHERE enabled = 1 AND state = 'online'
            AND last_heartbeat > NOW(3) - INTERVAL 15 SECOND
          ORDER BY channel_no"
    )->fetchAll(PDO::FETCH_ASSOC);

    $byNo = [];
    foreach ($rows as $r) {
        $no = (int)$r['channel_no'];
        $band = umbra_world_channel_load_band((int)$r['ccu'], (int)$r['soft_cap'], (int)$r['hard_cap']);
        $byNo[$no] = isset($byNo[$no]) ? max($byNo[$no], $band) : $band;
    }

    $channels = [];
    foreach ($byNo as $no => $load) {
        $channels[] = ['channel_no' => $no, 'load' => $load];
    }

    echo json_encode(['success' => true, 'channels' => $channels], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[zone/list_world_channels] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
