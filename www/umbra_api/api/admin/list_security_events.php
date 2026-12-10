<?php
/**
 * POST /api/admin/list_security_events.php — log anti-cheat (security_events) para a aba Segurança do Manager.
 * Body: { kind?: string, account_id?: int, player_id?: int, hours?: int (1..2160, padrão 24), limit?: int (1..1000, padrão 200) }
 * Resposta: events[{id, created_at, kind, account_id, player_id, server_id, detail, ip}], kinds[{kind, total}].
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

require_once __DIR__ . '/require_admin_auth.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

$kind = trim((string)($data['kind'] ?? ''));
if ($kind !== '' && !preg_match('/^[a-z0-9_]{1,48}$/', $kind)) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Tipo inválido'], JSON_UNESCAPED_UNICODE);
    exit;
}
$accountId = max(0, (int)($data['account_id'] ?? 0));
$playerId = max(0, (int)($data['player_id'] ?? 0));
$hours = min(2160, max(1, (int)($data['hours'] ?? 24)));
$limit = min(1000, max(1, (int)($data['limit'] ?? 200)));

try {
    $pdo = getConnection();
    if (!$pdo->query("SHOW TABLES LIKE 'security_events'")->fetch()) {
        echo json_encode(['success' => true, 'events' => [], 'kinds' => [],
            'message' => 'Tabela security_events ausente (rode create_security_events.sql)'], JSON_UNESCAPED_UNICODE);
        exit;
    }

    $where = ['created_at > NOW(3) - INTERVAL ? HOUR'];
    $params = [$hours];
    if ($kind !== '') {
        $where[] = 'kind = ?';
        $params[] = $kind;
    }
    if ($accountId > 0) {
        $where[] = 'account_id = ?';
        $params[] = $accountId;
    }
    if ($playerId > 0) {
        $where[] = 'player_id = ?';
        $params[] = $playerId;
    }
    $whereSql = implode(' AND ', $where);

    // LIMIT vem de um int já limitado (prepared statements nativos não aceitam LIMIT como parâmetro em toda versão).
    $stmt = $pdo->prepare(
        "SELECT id, created_at, kind, account_id, player_id, server_id, detail, ip
           FROM security_events WHERE {$whereSql}
          ORDER BY id DESC LIMIT {$limit}"
    );
    $stmt->execute($params);
    $events = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $events[] = [
            'id' => (int)$r['id'],
            'created_at' => (string)$r['created_at'],
            'kind' => (string)$r['kind'],
            'account_id' => (int)$r['account_id'],
            'player_id' => (int)$r['player_id'],
            'server_id' => (int)$r['server_id'],
            'detail' => (string)$r['detail'],
            'ip' => (string)$r['ip'],
        ];
    }

    // Resumo por tipo na mesma janela (sem os filtros de conta/tipo), para o filtro do Manager.
    $sum = $pdo->prepare(
        'SELECT kind, COUNT(*) AS total FROM security_events
          WHERE created_at > NOW(3) - INTERVAL ? HOUR GROUP BY kind ORDER BY total DESC'
    );
    $sum->execute([$hours]);
    $kinds = [];
    foreach ($sum->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $kinds[] = ['kind' => (string)$r['kind'], 'total' => (int)$r['total']];
    }

    echo json_encode(['success' => true, 'events' => $events, 'kinds' => $kinds], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_security_events] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
