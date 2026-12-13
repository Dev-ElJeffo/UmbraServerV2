<?php
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Content-Type: application/json; charset=utf-8');
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(204);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';

if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Método não permitido. Use POST'], JSON_UNESCAPED_UNICODE);
    exit;
}

$data = admin_decode_json_body();
requireAdminAuth($data);

try {
    $pdo = getConnection();

    // Busca opcional (usuário, e-mail ou ID) e paginação opcional: sem limit devolve todas (compatível).
    $search = trim((string)($data['search'] ?? ''));
    $limit = (int)($data['limit'] ?? 0);
    $offset = max(0, (int)($data['offset'] ?? 0));
    if ($limit > 500) {
        $limit = 500;
    }

    $where = '';
    $params = [];
    if ($search !== '') {
        $where = ' WHERE (username LIKE :s1 OR email LIKE :s2'
            . (ctype_digit($search) ? ' OR id = :sid' : '') . ')';
        $params[':s1'] = '%' . $search . '%';
        $params[':s2'] = '%' . $search . '%';
        if (ctype_digit($search)) {
            $params[':sid'] = (int)$search;
        }
    }

    $countStmt = $pdo->prepare("SELECT COUNT(*) FROM accounts" . $where);
    $countStmt->execute($params);
    $totalFiltered = (int)$countStmt->fetchColumn();

    $query = "SELECT
                id,
                username,
                email,
                banned,
                ban_reason,
                isadmin,
                created_at,
                last_login_at,
                (SELECT COUNT(*) FROM players WHERE account_id = accounts.id) as player_count
              FROM accounts" . $where . "
              ORDER BY created_at DESC";
    if ($limit > 0) {
        $query .= " LIMIT :lim OFFSET :off";
    }
    $stmt = $pdo->prepare($query);
    foreach ($params as $k => $v) {
        $stmt->bindValue($k, $v, is_int($v) ? PDO::PARAM_INT : PDO::PARAM_STR);
    }
    if ($limit > 0) {
        $stmt->bindValue(':lim', $limit, PDO::PARAM_INT);
        $stmt->bindValue(':off', $offset, PDO::PARAM_INT);
    }
    $stmt->execute();
    $accounts = $stmt->fetchAll(PDO::FETCH_ASSOC);

    // Estatísticas sempre sobre todas as contas (não só a página).
    $statsRow = $pdo->query(
        "SELECT COUNT(*) AS total,
                COALESCE(SUM(isadmin <> 0), 0) AS admins,
                COALESCE(SUM(banned <> 0), 0) AS banned
           FROM accounts"
    )->fetch(PDO::FETCH_ASSOC);
    $stats = [
        'total' => (int)$statsRow['total'],
        'admins' => (int)$statsRow['admins'],
        'banned' => (int)$statsRow['banned'],
        'active' => (int)$statsRow['total'] - (int)$statsRow['banned'],
    ];

    echo json_encode([
        'success' => true,
        'accounts' => $accounts,
        'total_filtered' => $totalFiltered,
        'limit' => $limit,
        'offset' => $offset,
        'stats' => $stats,
        'admin' => currentAdmin(),
    ], JSON_UNESCAPED_UNICODE);
} catch (Exception $e) {
    error_log('[admin/list_accounts] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
