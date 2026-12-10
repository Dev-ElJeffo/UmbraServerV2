<?php
/**
 * zone_admin_client.php — consulta à zone pelo canal admin (auditoria rodada 12, A12).
 *
 * Frame: 4 bytes LE de tamanho + JSON UTF-8. Handshake HMAC-SHA256 do nonce com o segredo
 * admin.shared_secret (ou env UMBRA_ADMIN_SECRET), o mesmo do UmbraManager. A porta admin da
 * zone escuta só em 127.0.0.1 por padrão (game_servers.internal_host/admin_port).
 *
 * Uso principal: posição ao vivo do personagem para a checagem de distância de NPC
 * (vendedor/quest), no lugar da posição enviada pelo cliente.
 */

require_once __DIR__ . '/../config/secrets.php';

/** Segredo do canal admin; '' = indisponível (o chamador usa o caminho antigo). */
function umbra_zone_admin_secret(): string
{
    $env = getenv('UMBRA_ADMIN_SECRET');
    if (is_string($env) && $env !== '') {
        return $env;
    }
    $cfg = umbra_load_server_json();
    return (string)($cfg['admin']['shared_secret'] ?? '');
}

/** Lê exatamente $len bytes; null em timeout/fechamento. */
function umbra_zone_admin_read_exact($fp, int $len): ?string
{
    $buf = '';
    while (strlen($buf) < $len) {
        $chunk = fread($fp, $len - strlen($buf));
        if ($chunk === false || $chunk === '') {
            $meta = stream_get_meta_data($fp);
            if (!empty($meta['timed_out']) || feof($fp)) {
                return null;
            }
            continue;
        }
        $buf .= $chunk;
    }
    return $buf;
}

function umbra_zone_admin_send($fp, array $payload): bool
{
    $body = json_encode($payload, JSON_UNESCAPED_UNICODE);
    if ($body === false) {
        return false;
    }
    $frame = pack('V', strlen($body)) . $body;
    return fwrite($fp, $frame) === strlen($frame);
}

function umbra_zone_admin_recv($fp): ?array
{
    $hdr = umbra_zone_admin_read_exact($fp, 4);
    if ($hdr === null) {
        return null;
    }
    $len = unpack('V', $hdr)[1];
    if ($len <= 0 || $len > 1048576) {
        return null;
    }
    $body = umbra_zone_admin_read_exact($fp, $len);
    if ($body === null) {
        return null;
    }
    $json = json_decode($body, true);
    return is_array($json) ? $json : null;
}

/**
 * Executa um comando admin numa zone. Devolve o campo "data" da resposta ou null em qualquer
 * falha (sem segredo, zone fora, handshake recusado, timeout).
 */
function umbra_zone_admin_command(string $host, int $port, string $cmd, array $args, float $timeoutSec = 0.6): ?array
{
    $secret = umbra_zone_admin_secret();
    if ($secret === '' || $port <= 0) {
        return null;
    }
    $errno = 0;
    $errstr = '';
    $fp = @fsockopen($host, $port, $errno, $errstr, $timeoutSec);
    if (!$fp) {
        return null;
    }
    try {
        stream_set_timeout($fp, 0, (int)($timeoutSec * 1000000));
        $nonce = bin2hex(random_bytes(16));
        if (!umbra_zone_admin_send($fp, [
            'type' => 'handshake',
            'nonce' => $nonce,
            'hmac' => hash_hmac('sha256', $nonce, $secret),
        ])) {
            return null;
        }
        $hs = umbra_zone_admin_recv($fp);
        if (!$hs || empty($hs['success'])) {
            return null;
        }
        if (!umbra_zone_admin_send($fp, [
            'type' => 'command',
            'cmd' => $cmd,
            'request_id' => 1,
            'args' => (object)$args,
        ])) {
            return null;
        }
        $resp = umbra_zone_admin_recv($fp);
        if (!$resp || empty($resp['success']) || !isset($resp['data']) || !is_array($resp['data'])) {
            return null;
        }
        return $resp['data'];
    } finally {
        fclose($fp);
    }
}

/**
 * Presença do personagem no mundo, pela zone onde ele está carregado (players.current_server_id).
 *
 * - state 'live': a zone respondeu com a posição (x, y, z, layer);
 * - state 'absent': o personagem não está no mundo (canais ligados e sem presença, ou a zone viva
 *   respondeu que ele não está lá). Quem chama recusa a ação de NPC;
 * - state 'unknown': sem como saber (banco sem canais, zone sem heartbeat, sem resposta). Quem
 *   chama segue a regra antiga (posição do cliente com folga).
 *
 * @return array{state:string,x?:float,y?:float,z?:float,layer?:int}
 */
function umbra_zone_player_presence(PDO $pdo, int $playerId): array
{
    $unknown = ['state' => 'unknown'];
    if ($playerId <= 0) {
        return $unknown;
    }
    try {
        $st = $pdo->prepare(
            "SELECT p.current_server_id, gs.internal_host, gs.admin_port,
                    (gs.state IN ('online', 'draining') AND gs.last_heartbeat >= NOW(3) - INTERVAL 15 SECOND) AS alive
             FROM players p
             LEFT JOIN game_servers gs ON gs.server_id = p.current_server_id
             WHERE p.id = :pid
             LIMIT 1"
        );
        $st->execute(['pid' => $playerId]);
        $srv = $st->fetch(PDO::FETCH_ASSOC);
        if (!$srv) {
            return $unknown;
        }
        if ($srv['current_server_id'] === null) {
            // Sem presença: só é "fora do mundo" se o sistema de canais estiver de fato rodando
            // (alguma zone viva registrada). Sem isso, ambiente sem canais: regra antiga.
            $any = $pdo->query(
                "SELECT 1 FROM game_servers WHERE state IN ('online', 'draining')
                   AND last_heartbeat >= NOW(3) - INTERVAL 15 SECOND LIMIT 1"
            )->fetchColumn();
            return $any ? ['state' => 'absent'] : $unknown;
        }
        if (empty($srv['alive'])) {
            return $unknown;
        }
    } catch (Throwable $e) {
        // Banco sem canais (game_servers/current_server_id ausentes): caminho antigo.
        error_log('[zone_admin_client] ' . $e->getMessage());
        return $unknown;
    }
    $data = umbra_zone_admin_command((string)$srv['internal_host'], (int)$srv['admin_port'], 'player_position',
        ['player_id' => $playerId]);
    if ($data === null) {
        return $unknown;
    }
    if (empty($data['found'])) {
        return ['state' => 'absent'];
    }
    return [
        'state' => 'live',
        'x' => (float)$data['x'],
        'y' => (float)$data['y'],
        'z' => (float)$data['z'],
        'layer' => (int)($data['layer'] ?? 0),
    ];
}
