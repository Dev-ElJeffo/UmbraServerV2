<?php
/**
 * POST /api/zone/list_channels.php
 * Canais do mapa salvo do personagem (Fase 1 de docs_main/PLANO_CANAIS_WORLD.md §6.1).
 *
 * Body (JSON): { "token": "jwt", "player_id": 123 }
 *
 * Retorna só canais vivos, ligados e online, com a lotação em faixas (sem CCU exato, C22/§5):
 *   load 0 vazio, 1 normal, 2 cheio (acima do limite suave), 3 lotado.
 * preferred_server_id:
 *   - o canal onde o personagem ainda está carregado (saindo/em combate): é para lá que ele volta;
 *   - senão, o menos cheio abaixo do limite suave; senão, o menos cheio abaixo do rígido.
 * held_server_id: canal onde o personagem ainda está carregado (0 = nenhum). Enquanto ele existir, a zone
 *   recusa a entrada em qualquer outro canal (CharacterBusy); a tela de escolha trava nele.
 * O cliente conecta na "url" do canal escolhido. Quem decide a entrada é a zone (trava de presença).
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
$accountId = (int)($validation['payload']['account_id'] ?? 0);
$playerId = (int)($data['player_id'] ?? ($validation['payload']['player_id'] ?? 0));
if ($accountId <= 0 || $playerId <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'player_id é obrigatório'], JSON_UNESCAPED_UNICODE);
    exit;
}

/** Mesma regra de ChannelDirectory::loadBand (zone). */
function umbra_channel_load_band(int $ccu, int $soft, int $hard): int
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

    $hasPresence = (bool)$pdo->query("SHOW COLUMNS FROM players LIKE 'current_server_id'")->fetch();
    $stmt = $pdo->prepare(
        'SELECT current_zone' . ($hasPresence ? ', current_server_id' : ', NULL AS current_server_id') .
        ' FROM players WHERE id = ? AND account_id = ? LIMIT 1'
    );
    $stmt->execute([$playerId, $accountId]);
    $player = $stmt->fetch(PDO::FETCH_ASSOC);
    if (!$player) {
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Personagem não encontrado'], JSON_UNESCAPED_UNICODE);
        exit;
    }

    if (!$pdo->query("SHOW TABLES LIKE 'game_servers'")->fetch()) {
        echo json_encode(['success' => true, 'map_id' => 0, 'preferred_server_id' => 0, 'held_server_id' => 0,
            'channels' => []],
            JSON_UNESCAPED_UNICODE);
        exit;
    }

    // current_zone = "Zone_<mapa>" (gravado pela zone; Zone_0 = mapa 0, o padrão do dev na porta 8082).
    // Sem número (personagem que nunca entrou numa zone, ex.: "Tutorial"): menor mapa com canal vivo.
    $mapId = null;
    if (preg_match('/(\d+)$/', (string)($player['current_zone'] ?? ''), $m)) {
        $mapId = max(0, (int)$m[1]);
    }
    if ($mapId === null) {
        $first = $pdo->query(
            "SELECT MIN(map_id) FROM game_servers
              WHERE enabled = 1 AND state = 'online' AND last_heartbeat > NOW(3) - INTERVAL 15 SECOND"
        )->fetchColumn();
        $mapId = $first !== null && $first !== false ? (int)$first : 0;
    }

    $rows = $pdo->prepare(
        "SELECT server_id, channel_no, public_url, state, ccu, soft_cap, hard_cap
           FROM game_servers
          WHERE map_id = ? AND enabled = 1 AND state IN ('online', 'draining')
            AND last_heartbeat > NOW(3) - INTERVAL 15 SECOND
          ORDER BY channel_no"
    );
    $rows->execute([$mapId]);

    $heldServer = $player['current_server_id'] !== null ? (int)$player['current_server_id'] : 0;
    $channels = [];
    $preferred = 0;
    $bestSoft = null;
    $bestHard = null;
    foreach ($rows->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $sid = (int)$r['server_id'];
        $ccu = (int)$r['ccu'];
        $soft = (int)$r['soft_cap'];
        $hard = (int)$r['hard_cap'];
        $draining = $r['state'] === 'draining';
        // Canal esvaziando só aparece se o personagem ainda estiver preso nele.
        if ($draining && $sid !== $heldServer) {
            continue;
        }
        $channels[] = [
            'server_id' => $sid,
            'channel_no' => (int)$r['channel_no'],
            'load' => $draining ? 3 : umbra_channel_load_band($ccu, $soft, $hard),
            'url' => (string)$r['public_url'],
        ];
        if ($sid === $heldServer) {
            $preferred = $sid;
        }
        if (!$draining && $ccu < $soft && ($bestSoft === null || $ccu < $bestSoft[1])) {
            $bestSoft = [$sid, $ccu];
        }
        if (!$draining && $ccu < $hard && ($bestHard === null || $ccu < $bestHard[1])) {
            $bestHard = [$sid, $ccu];
        }
    }
    $heldAlive = $preferred !== 0 ? $preferred : 0;
    if ($preferred === 0) {
        $preferred = $bestSoft[0] ?? ($bestHard[0] ?? 0);
    }

    echo json_encode([
        'success' => true,
        'map_id' => $mapId,
        'preferred_server_id' => $preferred,
        'held_server_id' => $heldAlive,
        'channels' => $channels,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[zone/list_channels] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
