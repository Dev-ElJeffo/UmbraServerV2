<?php
/**
 * Helper para operações de trade
 * Limpa automaticamente solicitações expiradas e sessões órfãs
 */

/**
 * Limpa trade_requests expiradas (status='pending' e expires_at passou)
 * e cancela trade_sessions ativas há mais de 10 minutos (sessões órfãs/abandonadas)
 * Deve ser chamado no início de endpoints de trade para evitar bloqueios
 *
 * @param PDO $pdo Conexão com o banco
 * @param int $sessionTimeoutMinutes Tempo em minutos para considerar sessão abandonada (padrão 1)
 * @return array ['expired_requests' => int, 'cancelled_sessions' => int]
 */
function cleanupExpiredTrades(PDO $pdo, int $sessionTimeoutMinutes = 1): array {
    $result = ['expired_requests' => 0, 'cancelled_sessions' => 0];

    try {
        // 1. Marcar solicitações pendentes como expiradas
        $stmt = $pdo->prepare("
            UPDATE trade_requests 
            SET status = 'expired' 
            WHERE status = 'pending' AND expires_at IS NOT NULL AND expires_at < NOW()
        ");
        $stmt->execute();
        $result['expired_requests'] = $stmt->rowCount();

        // 2. Cancelar sessões ativas há muito tempo (jogador não respondeu ou abandonou)
        $stmt = $pdo->prepare("
            UPDATE trade_sessions 
            SET status = 'cancelled', completed_at = NOW() 
            WHERE status = 'active' 
            AND created_at < DATE_SUB(NOW(), INTERVAL ? MINUTE)
        ");
        $stmt->execute([$sessionTimeoutMinutes]);
        $result['cancelled_sessions'] = $stmt->rowCount();

        if ($result['expired_requests'] > 0 || $result['cancelled_sessions'] > 0) {
            error_log("[trade_helper] Cleanup: expired_requests={$result['expired_requests']}, cancelled_sessions={$result['cancelled_sessions']}");
        }
    } catch (PDOException $e) {
        error_log("[trade_helper] Erro no cleanup: " . $e->getMessage());
    }

    return $result;
}

/** Rodada 20 (T2): coluna trade_items.item_snapshot existe? (scripts/add_trade_items_snapshot.sql) */
function umbraTradeHasSnapshotColumn(PDO $pdo): bool
{
    static $cached = null;
    if ($cached === null) {
        try {
            $st = $pdo->query("SHOW COLUMNS FROM trade_items LIKE 'item_snapshot'");
            $cached = $st !== false && $st->fetch() !== false;
        } catch (Throwable $e) {
            $cached = false;
        }
    }
    return $cached;
}

/**
 * Rodada 20 (T2): retrato do item oferecido (modelo, quantidade, refino, encantos, propriedades).
 * Se mudar entre a oferta e a conclusão, a troca não fecha.
 */
function umbraTradeItemSnapshot(array $row): string
{
    return hash('sha256', json_encode([
        (int)($row['item_template_id'] ?? 0),
        (int)($row['quantity'] ?? 0),
        (int)($row['refinement_level'] ?? 0),
        (string)($row['refinement_bonus_stats'] ?? ''),
        (string)($row['enchantments_json'] ?? ''),
        (string)($row['custom_properties'] ?? ''),
    ], JSON_UNESCAPED_UNICODE));
}

/** Rodada 20 (T1): qualquer mudança na oferta desmarca o "pronto" dos dois lados. */
function umbraTradeResetReady(PDO $pdo, int $tradeSessionId): void
{
    $pdo->prepare('UPDATE trade_sessions SET player1_ready = 0, player2_ready = 0 WHERE trade_session_id = ?')
        ->execute([$tradeSessionId]);
}

/**
 * Rodada 20: trava os dois personagens (ordem de id) e depois a sessão, a mesma ordem do
 * set_trade_ready (evita deadlock). Devolve a sessão relida com FOR UPDATE, ou null.
 */
function umbraTradeLockSession(PDO $pdo, int $tradeSessionId): ?array
{
    $pre = $pdo->prepare('SELECT player1_id, player2_id FROM trade_sessions WHERE trade_session_id = ?');
    $pre->execute([$tradeSessionId]);
    $ids = $pre->fetch(PDO::FETCH_ASSOC);
    if (!$ids) {
        return null;
    }
    umbra_lock_players($pdo, (int)$ids['player1_id'], (int)$ids['player2_id']);
    $st = $pdo->prepare('SELECT player1_id, player2_id, status FROM trade_sessions WHERE trade_session_id = ? FOR UPDATE');
    $st->execute([$tradeSessionId]);
    $row = $st->fetch(PDO::FETCH_ASSOC);
    return $row ?: null;
}

/** Rodada 21 (S1): coluna personal_shop_listings.item_snapshot existe? (scripts/add_personal_shop_listings_snapshot.sql) */
function umbraPersonalShopHasSnapshotColumn(PDO $pdo): bool
{
    static $cached = null;
    if ($cached === null) {
        try {
            $st = $pdo->query("SHOW COLUMNS FROM personal_shop_listings LIKE 'item_snapshot'");
            $cached = $st !== false && $st->fetch() !== false;
        } catch (Throwable $e) {
            $cached = false;
        }
    }
    return $cached;
}
