<?php
/**
 * Presença do personagem entre canais (Fase 1 de docs_main/PLANO_CANAIS_WORLD.md).
 *
 * Quem escreve a presença é só a zone (players.current_server_id / transfer_state). O PHP lê:
 * - C11: economia é recusada enquanto o personagem troca de canal (transfer_state ≠ none).
 *   Chamado por umbra_lock_players(), então vale para todos os endpoints de economia.
 * - C21: troca e loja entre dois jogadores exigem os dois no mesmo canal.
 *
 * Sem a migration add_players_presence_fields.sql, as funções não bloqueiam nada.
 */

if (!function_exists('umbra_presence_columns_ready')) {
    function umbra_presence_columns_ready(PDO $pdo): bool
    {
        static $ready = null;
        if ($ready === null) {
            try {
                $ready = (bool)$pdo->query("SHOW COLUMNS FROM players LIKE 'transfer_state'")->fetch();
            } catch (Throwable $e) {
                $ready = false;
            }
        }
        return $ready;
    }
}

if (!function_exists('umbra_presence_abort')) {
    /** Encerra a requisição com 409 (desfaz a transação aberta). */
    function umbra_presence_abort(PDO $pdo, string $message): void
    {
        if ($pdo->inTransaction()) {
            $pdo->rollBack();
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => $message], JSON_UNESCAPED_UNICODE);
        exit;
    }
}

if (!function_exists('umbra_assert_not_transferring')) {
    /**
     * Recusa (409) se algum personagem estiver no meio de uma troca de canal.
     * Chamar dentro da transação, depois das travas FOR UPDATE.
     */
    function umbra_assert_not_transferring(PDO $pdo, int ...$playerIds): void
    {
        $ids = array_values(array_unique(array_filter($playerIds, static fn (int $id): bool => $id > 0)));
        if ($ids === [] || !umbra_presence_columns_ready($pdo)) {
            return;
        }
        $placeholders = implode(',', array_fill(0, count($ids), '?'));
        $stmt = $pdo->prepare("SELECT id FROM players WHERE id IN ($placeholders) AND transfer_state <> 'none' LIMIT 1");
        $stmt->execute($ids);
        $busy = $stmt->fetchColumn();
        $stmt->closeCursor();
        if ($busy !== false) {
            umbra_presence_abort($pdo, 'Personagem trocando de canal. Tente de novo em alguns segundos.');
        }
    }
}

if (!function_exists('umbra_assert_same_server')) {
    /**
     * C21: os dois personagens precisam estar carregados no mesmo canal (troca, loja pessoal).
     * NULL (zone sem canais ou fora do mundo) não bloqueia: a zone atual grava a presença de
     * todo personagem no mundo, então só canais diferentes de fato são recusados.
     */
    function umbra_assert_same_server(PDO $pdo, int $playerA, int $playerB): void
    {
        if ($playerA <= 0 || $playerB <= 0 || $playerA === $playerB || !umbra_presence_columns_ready($pdo)) {
            return;
        }
        $stmt = $pdo->prepare('SELECT id, current_server_id FROM players WHERE id IN (?, ?)');
        $stmt->execute([$playerA, $playerB]);
        $servers = [];
        foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
            $servers[(int)$row['id']] = $row['current_server_id'];
        }
        $a = $servers[$playerA] ?? null;
        $b = $servers[$playerB] ?? null;
        if ($a !== null && $b !== null && (int)$a !== (int)$b) {
            umbra_presence_abort($pdo, 'Vocês precisam estar no mesmo canal.');
        }
    }
}
