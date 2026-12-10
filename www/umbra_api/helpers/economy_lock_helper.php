<?php
/**
 * Trava de economia por personagem (E07 em docs_main/PLANO_CANAIS_WORLD.md §8.1).
 *
 * Todo endpoint que mexe em item, ouro, pontos ou listagem chama umbra_lock_players()
 * logo depois do beginTransaction(). A linha de `players` vira o "mutex" do personagem:
 * duas requisições paralelas do mesmo jogador (dividir pilha 2x, sacar 2x, vender 2x...)
 * passam uma de cada vez, e a segunda já enxerga o resultado da primeira.
 *
 * Ordem de travas (evita deadlock): sempre personagens primeiro, em ordem crescente de id;
 * depois as linhas de item/listagem.
 *
 * Canais (C11): com a linha travada, recusa (409) se o personagem estiver trocando de canal.
 * A zone só termina a troca depois da barreira de gravação; economia no meio dela seria perdida
 * ou duplicada no canal de destino.
 */

require_once __DIR__ . '/presence_helper.php';

if (!function_exists('umbra_lock_players')) {
    function umbra_lock_players(PDO $pdo, int ...$playerIds): void
    {
        $ids = array_values(array_unique(array_filter($playerIds, static fn (int $id): bool => $id > 0)));
        if ($ids === []) {
            return;
        }
        sort($ids);
        $placeholders = implode(',', array_fill(0, count($ids), '?'));
        $stmt = $pdo->prepare("SELECT id FROM players WHERE id IN ($placeholders) ORDER BY id FOR UPDATE");
        $stmt->execute($ids);
        $stmt->closeCursor();
        umbra_assert_not_transferring($pdo, ...$ids);
    }
}
