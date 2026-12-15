<?php
/**
 * POST /api/admin/update_game_server.php — ajusta um canal (aba Canais do Manager).
 * Body: { server_id, server: { soft_cap?, hard_cap?, enabled?, draining?,
 *         level_path?, arrival_x?, arrival_y?, arrival_z?, arrival_yaw?, is_arena_host? } }
 *
 * - soft_cap / hard_cap: lotação (1..1000, soft ≤ hard). A zone lê no próximo heartbeat (≤ 5 s).
 * - draining = 1: o canal some da lista e não aceita entradas novas; quem está dentro continua.
 *   draining = 0 volta para online (só se o canal estiver draining).
 * - enabled = 0: a zone com esse mapa/canal se recusa a subir (vale no próximo start).
 * O estado online/offline e o CCU são escritos só pela zone.
 *
 * Viagem entre mapas (arena, etapa A; add_game_servers_arena.sql). Valem para o MAPA inteiro:
 * gravados em todos os canais do mesmo map_id.
 * - level_path: soft path do level (/Game/...), até 256; vazio = o mapa não recebe viagem.
 * - arrival_x/y/z/yaw: chegada de quem vem de outro mapa (0,0,0 = posição gravada).
 * - is_arena_host: 1 = servidor de arena (só entra com ticket; não grava posição).
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Method Not Allowed']);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
$data = admin_decode_json_body();
requireAdminAuth($data, ['super', 'ops']);

function gs_fail(string $msg, int $code = 400): void
{
    http_response_code($code);
    echo json_encode(['success' => false, 'message' => $msg], JSON_UNESCAPED_UNICODE);
    exit;
}

$serverId = (int)($data['server_id'] ?? 0);
$in = is_array($data['server'] ?? null) ? $data['server'] : [];
if ($serverId <= 0) {
    gs_fail('server_id é obrigatório');
}

// Whitelist: só estes campos podem ser alterados pelo Manager.
$allowed = ['soft_cap', 'hard_cap', 'enabled', 'draining',
    'level_path', 'arrival_x', 'arrival_y', 'arrival_z', 'arrival_yaw', 'is_arena_host'];
$travelKeys = ['level_path', 'arrival_x', 'arrival_y', 'arrival_z', 'arrival_yaw', 'is_arena_host'];
$in = array_intersect_key($in, array_flip($allowed));
if ($in === []) {
    gs_fail('Nada para alterar');
}

try {
    $pdo = getConnection();
    $cur = $pdo->prepare(
        'SELECT map_id, soft_cap, hard_cap, state, enabled FROM game_servers WHERE server_id = ? LIMIT 1'
    );
    $cur->execute([$serverId]);
    $row = $cur->fetch(PDO::FETCH_ASSOC);
    if (!$row) {
        gs_fail('Canal não encontrado', 404);
    }

    $soft = array_key_exists('soft_cap', $in) ? (int)$in['soft_cap'] : (int)$row['soft_cap'];
    $hard = array_key_exists('hard_cap', $in) ? (int)$in['hard_cap'] : (int)$row['hard_cap'];
    if ($soft < 1 || $soft > 1000 || $hard < 1 || $hard > 1000) {
        gs_fail('Lotação: use valores entre 1 e 1000');
    }
    if ($soft > $hard) {
        gs_fail('O limite suave não pode passar do limite rígido');
    }
    $enabled = array_key_exists('enabled', $in) ? (((int)$in['enabled']) !== 0 ? 1 : 0) : (int)$row['enabled'];

    $state = (string)$row['state'];
    if (array_key_exists('draining', $in)) {
        $wantDrain = ((int)$in['draining']) !== 0;
        if ($wantDrain && in_array($state, ['online', 'starting'], true)) {
            $state = 'draining';
        } elseif (!$wantDrain && $state === 'draining') {
            $state = 'online';
        }
    }

    // Viagem entre mapas: validar antes de gravar qualquer coisa.
    $travel = array_intersect_key($in, array_flip($travelKeys));
    if ($travel !== []) {
        if (!$pdo->query("SHOW COLUMNS FROM game_servers LIKE 'is_arena_host'")->fetch()) {
            gs_fail('Rode add_game_servers_arena.sql antes de configurar a viagem entre mapas');
        }
        $levelPath = trim((string)($travel['level_path'] ?? ''));
        if ($levelPath !== '' && (strlen($levelPath) > 256 || !preg_match('#^/Game/[A-Za-z0-9_/.\-]+$#', $levelPath))) {
            gs_fail('Level: use um caminho /Game/... (letras, números, _ - . /), até 256 caracteres');
        }
        $coords = [];
        foreach (['arrival_x', 'arrival_y', 'arrival_z', 'arrival_yaw'] as $k) {
            $v = (float)($travel[$k] ?? 0);
            if (!is_finite($v) || abs($v) > 10000000) {
                gs_fail('Ponto de chegada fora da faixa');
            }
            $coords[$k] = $v;
        }
        $arenaHost = ((int)($travel['is_arena_host'] ?? 0)) !== 0 ? 1 : 0;
    }

    $pdo->beginTransaction();
    $upd = $pdo->prepare(
        'UPDATE game_servers SET soft_cap = :soft, hard_cap = :hard, enabled = :enabled, state = :state
          WHERE server_id = :id'
    );
    $upd->execute([':soft' => $soft, ':hard' => $hard, ':enabled' => $enabled, ':state' => $state, ':id' => $serverId]);

    $saved = ['soft_cap' => $soft, 'hard_cap' => $hard, 'enabled' => $enabled, 'state' => $state];
    if ($travel !== []) {
        // Propriedades do mapa: iguais em todos os canais dele (a zone lê a própria linha).
        $mapUpd = $pdo->prepare(
            'UPDATE game_servers SET level_path = :lp, arrival_x = :ax, arrival_y = :ay, arrival_z = :az,
                    arrival_yaw = :ayaw, is_arena_host = :arena
              WHERE map_id = :map'
        );
        $mapUpd->execute([
            ':lp' => $levelPath, ':ax' => $coords['arrival_x'], ':ay' => $coords['arrival_y'],
            ':az' => $coords['arrival_z'], ':ayaw' => $coords['arrival_yaw'], ':arena' => $arenaHost,
            ':map' => (int)$row['map_id'],
        ]);
        $saved += ['level_path' => $levelPath, 'is_arena_host' => $arenaHost] + $coords;
    }
    $pdo->commit();
    auditAdminWrite('update_game_server', "server_id={$serverId} soft={$soft} hard={$hard} enabled={$enabled} state={$state}",
        'game_servers', $serverId, $saved);
    echo json_encode(['success' => true, 'message' => 'Canal atualizado', 'server' => $saved], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo instanceof PDO && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[admin/update_game_server] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
