<?php
/**
 * helpers/session_check_helper.php — revogação de token de jogador (auditoria 2026-12-09, A8).
 *
 * O JWT vale 1 h e antes nada o revogava: conta banida ou sessão substituída (login em outro lugar)
 * seguia usando a API até expirar. Aqui, a cada requisição:
 * - accounts.banned = 1  -> token recusado;
 * - token com session_version diferente de accounts.session_version -> recusado (login mais novo).
 * Tokens do Manager (scope umbra_manager) não passam pela checagem de session_version (o login do
 * Manager não a usa), mas o ban vale para eles também (rodada 32, J2: antes o token do Manager pulava
 * tudo e um admin banido seguia usando os endpoints de jogador da própria conta por até 12 h).
 * Sem a coluna session_version (migration antiga) a checagem é pulada.
 */

if (!function_exists('umbra_token_revocation_error')) {
    /** @return string|null mensagem de erro (token revogado) ou null (ok) */
    function umbra_token_revocation_error(array $payload): ?string
    {
        $isManagerToken = ($payload['scope'] ?? '') === 'umbra_manager';
        $accountId = (int)($payload['account_id'] ?? 0);
        if ($accountId <= 0) {
            return null;
        }
        static $cache = [];
        if (!array_key_exists($accountId, $cache)) {
            $cache[$accountId] = null;
            try {
                if (!function_exists('getConnection')) {
                    require_once __DIR__ . '/../config/database.php';
                }
                $pdo = getConnection();
                try {
                    $st = $pdo->prepare('SELECT banned, session_version FROM accounts WHERE id = ? LIMIT 1');
                    $st->execute([$accountId]);
                } catch (PDOException $e) {
                    $st = $pdo->prepare('SELECT banned, NULL AS session_version FROM accounts WHERE id = ? LIMIT 1');
                    $st->execute([$accountId]);
                }
                $cache[$accountId] = $st->fetch(PDO::FETCH_ASSOC) ?: false;
            } catch (Throwable $e) {
                error_log('[session_check] ' . $e->getMessage());
                $cache[$accountId] = null;  // banco fora: o próprio endpoint vai falhar
            }
        }
        $row = $cache[$accountId];
        if ($row === false) {
            return 'Conta não encontrada';
        }
        if ($row === null) {
            return null;
        }
        if ((int)($row['banned'] ?? 0) === 1) {
            return 'Conta banida';
        }
        if (!$isManagerToken && array_key_exists('session_version', $payload) && $row['session_version'] !== null
            && (int)$payload['session_version'] !== (int)$row['session_version']) {
            return 'Sessão encerrada: sua conta entrou em outro lugar';
        }
        return null;
    }
}
