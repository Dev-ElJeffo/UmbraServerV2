<?php
/**
 * POST /api/social/set_trade_ready.php
 * Marca jogador como pronto (clicou Accept Trade).
 * Quando ambos estão ready, executa a troca automaticamente.
 * Parâmetros: token, trade_session_id, ready (bool)
 */

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/../../config/database.php';
require_once __DIR__ . '/../../helpers/jwt_helper.php';
require_once __DIR__ . '/../../helpers/auction_helper.php';
require_once __DIR__ . '/../../helpers/inventory_slots_helper.php';
require_once __DIR__ . '/../../helpers/presence_helper.php';
require_once __DIR__ . '/../../helpers/economy_lock_helper.php';
require_once __DIR__ . '/../../helpers/trade_helper.php';

$json = file_get_contents('php://input');
$data = json_decode($json, true) ?: [];

$validation = validateJWTRequest($data, $_SERVER);
if (!$validation['valid']) {
    http_response_code(401);
    echo json_encode(['success' => false, 'message' => $validation['error'] ?? 'Token inválido ou expirado']);
    exit;
}

$player_id = (int)($validation['payload']['player_id'] ?? 0);
$trade_session_id = isset($data['trade_session_id']) ? (int)$data['trade_session_id'] : 0;
$ready = isset($data['ready']) ? (bool)$data['ready'] : true;

if (!$player_id || !$trade_session_id) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'trade_session_id é obrigatório']);
    exit;
}

function findFreeSlot(PDO $pdo, int $player_id): ?int
{
    return umbraFindFreeInventorySlot($pdo, $player_id);
}

/** Falha de regra na conclusão da troca: mensagem segura para o jogador (409). */
final class TradeAbortException extends RuntimeException
{
}

function executeTrade(PDO $pdo, array $session): void {
    $sid = (int)$session['trade_session_id'];
    $p1 = (int)$session['player1_id'];
    $p2 = (int)$session['player2_id'];
    $gold1 = (int)($session['player1_gold_offer'] ?? 0);
    $gold2 = (int)($session['player2_gold_offer'] ?? 0);

    $hasSnap = umbraTradeHasSnapshotColumn($pdo);
    $items = $pdo->prepare('SELECT trade_item_id, player_id, inventory_id, quantity'
        . ($hasSnap ? ', item_snapshot' : '') . ' FROM trade_items WHERE trade_session_id = ?');
    $items->execute([$sid]);
    $rows = $items->fetchAll(PDO::FETCH_ASSOC);

    foreach ($rows as $r) {
        $inv_id = (int)$r['inventory_id'];
        $from = (int)$r['player_id'];
        $to = ($from === $p1) ? $p2 : $p1;
        // E07: o item precisa AINDA ser de quem ofereceu. Antes o UPDATE só olhava o
        // inventory_id: item que saiu do inventário (correio, loja) depois de entrar na
        // troca "voltava" para o parceiro (dupe).
        $invRow = $pdo->prepare(
            'SELECT player_id, auction_listing_id, is_equipped, item_template_id, quantity, refinement_level,
                    refinement_bonus_stats, enchantments_json, custom_properties
             FROM player_inventory WHERE inventory_id = ? FOR UPDATE'
        );
        $invRow->execute([$inv_id]);
        $invCheck = $invRow->fetch(PDO::FETCH_ASSOC);
        if (!$invCheck || (int)$invCheck['player_id'] !== $from) {
            throw new TradeAbortException('Um dos itens da troca não está mais disponível. A troca foi cancelada.');
        }
        if (playerInventoryRowHeldForAuction($invCheck)) {
            throw new TradeAbortException('Um dos itens está anunciado no mercado e não pode ser trocado.');
        }
        // Rodada 24 (T3): item equipado depois de oferecido não sai (a zone seguia contando os
        // atributos dele para quem ofereceu, e o parceiro recebia a peça ao mesmo tempo).
        if (!empty($invCheck['is_equipped'])) {
            throw new TradeAbortException('Um item da troca foi equipado. Desequipe e confirmem outra vez.');
        }
        // Rodada 20 (T2): o item precisa estar como o parceiro viu (quantidade, refino, encantos).
        $changed = (int)$invCheck['quantity'] !== (int)$r['quantity'];
        if (!$changed && $hasSnap && !empty($r['item_snapshot'])) {
            $changed = !hash_equals((string)$r['item_snapshot'], umbraTradeItemSnapshot($invCheck));
        }
        if ($changed) {
            throw new TradeAbortException('Um item da troca mudou depois de oferecido. Ofereça de novo e confirmem outra vez.');
        }
        $freeSlot = findFreeSlot($pdo, $to);
        if ($freeSlot === null) {
            throw new TradeAbortException('Inventário cheio: libere espaço para concluir a troca.');
        }
        $pdo->prepare(
            'UPDATE player_inventory SET player_id = ?, slot_index = ?, is_equipped = 0, auction_listing_id = NULL
             WHERE inventory_id = ? AND player_id = ?'
        )->execute([$to, $freeSlot, $inv_id, $from]);
    }

    // E07: débito condicional (gold >= valor) — nunca deixa ouro negativo, mesmo com gasto
    // simultâneo em outro endpoint.
    $debit = $pdo->prepare('UPDATE players SET gold = gold - ? WHERE id = ? AND gold >= ?');
    $credit = $pdo->prepare('UPDATE players SET gold = gold + ? WHERE id = ?');
    foreach ([[$gold1, $p1, $p2], [$gold2, $p2, $p1]] as [$amount, $payer, $receiver]) {
        if ($amount <= 0) {
            continue;
        }
        $debit->execute([$amount, $payer, $amount]);
        if ($debit->rowCount() !== 1) {
            throw new TradeAbortException('Gold insuficiente para concluir a troca');
        }
        $credit->execute([$amount, $receiver]);
    }

    $pdo->prepare("UPDATE trade_sessions SET status = 'completed', completed_at = NOW(), player1_ready = 0, player2_ready = 0 WHERE trade_session_id = ?")
        ->execute([$sid]);
    $pdo->prepare("DELETE FROM trade_items WHERE trade_session_id = ?")->execute([$sid]);
}

try {
    $pdo = getConnection();
    $pdo->beginTransaction();
    // Rodada 20: trava os personagens antes da sessão (mesma ordem de add/remove/gold).
    $pre = $pdo->prepare('SELECT player1_id, player2_id FROM trade_sessions WHERE trade_session_id = ?');
    $pre->execute([$trade_session_id]);
    $preIds = $pre->fetch(PDO::FETCH_ASSOC);
    if ($preIds) {
        umbra_lock_players($pdo, (int)$preIds['player1_id'], (int)$preIds['player2_id']);
    }

    $stmt = $pdo->prepare("
        SELECT trade_session_id, player1_id, player2_id, player1_ready, player2_ready, status,
               COALESCE(player1_gold_offer, 0) as player1_gold_offer,
               COALESCE(player2_gold_offer, 0) as player2_gold_offer
        FROM trade_sessions
        WHERE trade_session_id = ?
        FOR UPDATE
    ");
    $stmt->execute([$trade_session_id]);
    $session = $stmt->fetch(PDO::FETCH_ASSOC);

    if (!$session || $session['status'] !== 'active') {
        $pdo->rollBack();
        http_response_code(404);
        echo json_encode(['success' => false, 'message' => 'Sessão não encontrada ou inativa']);
        exit;
    }

    $p1 = (int)$session['player1_id'];
    $p2 = (int)$session['player2_id'];
    if ($player_id !== $p1 && $player_id !== $p2) {
        $pdo->rollBack();
        http_response_code(403);
        echo json_encode(['success' => false, 'message' => 'Você não participa desta sessão']);
        exit;
    }

    $col = ($player_id === $p1) ? 'player1_ready' : 'player2_ready';
    $val = $ready ? 1 : 0;
    $pdo->prepare("UPDATE trade_sessions SET $col = ? WHERE trade_session_id = ?")->execute([$val, $trade_session_id]);

    if ($ready) {
        $stmt->execute([$trade_session_id]);
        $session = $stmt->fetch(PDO::FETCH_ASSOC);
        if ($session['player1_ready'] && $session['player2_ready']) {
            $gold1 = (int)($session['player1_gold_offer'] ?? 0);
            $gold2 = (int)($session['player2_gold_offer'] ?? 0);

            // Trava os dois personagens em ordem de id (evita deadlock com outra troca).
            $g = $pdo->prepare('SELECT id, gold FROM players WHERE id IN (?, ?) ORDER BY id FOR UPDATE');
            $g->execute([$p1, $p2]);
            // Canais (C11/C21): a troca só fecha com os dois no mesmo canal e fora de transferência.
            umbra_assert_not_transferring($pdo, $p1, $p2);
            umbra_assert_same_server($pdo, $p1, $p2);
            $balances = [];
            foreach ($g->fetchAll(PDO::FETCH_ASSOC) as $row) {
                $balances[(int)$row['id']] = (int)$row['gold'];
            }
            $bal1 = $balances[$p1] ?? 0;
            $bal2 = $balances[$p2] ?? 0;

            if ($gold1 > $bal1 || $gold2 > $bal2) {
                $pdo->rollBack();
                http_response_code(400);
                echo json_encode(['success' => false, 'message' => 'Gold insuficiente para concluir a troca']);
                exit;
            }

            executeTrade($pdo, $session);
        }
    }

    $pdo->commit();

    $final = $pdo->prepare("SELECT player1_ready, player2_ready, status FROM trade_sessions WHERE trade_session_id = ?");
    $final->execute([$trade_session_id]);
    $session = $final->fetch(PDO::FETCH_ASSOC);

    echo json_encode([
        'success' => true,
        'message' => $ready ? 'Pronto para trocar' : 'Não pronto',
        'trade_session_id' => $trade_session_id,
        'player1_ready' => (bool)$session['player1_ready'],
        'player2_ready' => (bool)$session['player2_ready'],
        'status' => $session['status'],
        'trade_completed' => ($session['status'] === 'completed')
    ], JSON_UNESCAPED_UNICODE);

} catch (TradeAbortException $e) {
    if ($pdo->inTransaction()) {
        $pdo->rollBack();
    }
    http_response_code(409);
    echo json_encode(['success' => false, 'message' => $e->getMessage()], JSON_UNESCAPED_UNICODE);
} catch (PDOException $e) {
    if ($pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log("set_trade_ready: " . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro ao processar'], JSON_UNESCAPED_UNICODE);
}
?>
