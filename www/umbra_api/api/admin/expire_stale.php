<?php
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') { http_response_code(200); exit; }
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Method Not Allowed']);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
$data = admin_decode_json_body();
requireAdminAuth($data);
require_once __DIR__ . '/../../helpers/auction_helper.php';
require_once __DIR__ . '/../../helpers/admin_audit_helper.php';

$operator = adminOperatorName();

try {
    $pdo = getConnection();
    $before = (int)$pdo->query("SELECT COUNT(*) FROM auction_listings WHERE status = 'active' AND expires_at < NOW()")->fetchColumn();
    auctionExpireStaleListings($pdo);
    logAdminAudit($pdo, $operator, 'expire_stale_auctions', "candidates={$before}", 'auction');
    echo json_encode(['success' => true, 'expired_candidates' => $before], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/expire_stale] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno']);
}
