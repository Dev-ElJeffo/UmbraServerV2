<?php
/**
 * Limite de tentativas de login e cadastro (E05/E06 em docs_main/PLANO_CANAIS_WORLD.md §8.1).
 * Tabela: scripts/create_auth_attempts.sql. Sem a tabela, o limite fica desligado (só loga),
 * para não travar o login em ambiente de desenvolvimento sem a migration.
 *
 * Login, em 15 minutos:
 *   - 20 falhas por IP;
 *   - 8 falhas por usuário + IP (desde o último acerto);
 *   - 50 falhas por usuário de qualquer IP (ataque distribuído).
 * Cadastro: 5 contas por IP por hora.
 */

const UMBRA_RL_WINDOW_MINUTES = 15;
const UMBRA_RL_LOGIN_FAILS_PER_IP = 20;
const UMBRA_RL_LOGIN_FAILS_PER_USER_IP = 8;
const UMBRA_RL_LOGIN_FAILS_PER_USER = 50;
const UMBRA_RL_REGISTER_PER_IP_HOUR = 5;

/** IP do cliente. Só REMOTE_ADDR: atrás do Caddy (php_fastcgi) ele já é o IP real; cabeçalho é forjável. */
function umbra_client_ip(): string
{
    $ip = (string)($_SERVER['REMOTE_ADDR'] ?? '');
    return $ip !== '' ? substr($ip, 0, 45) : 'desconhecido';
}

function umbra_rl_normalize_user(?string $username): ?string
{
    if ($username === null) {
        return null;
    }
    $u = strtolower(trim($username));
    return $u === '' ? null : substr($u, 0, 64);
}

/**
 * Minutos que o cliente precisa esperar (0 = liberado).
 * $kind: 'login' ou 'register'.
 */
function umbra_auth_rate_limit_wait(PDO $pdo, string $kind, string $ip, ?string $username = null): int
{
    try {
        $win = UMBRA_RL_WINDOW_MINUTES;
        if ($kind === 'register') {
            $stmt = $pdo->prepare(
                "SELECT COUNT(*) FROM auth_attempts
                 WHERE kind = 'register' AND ip = :ip AND success = 1
                   AND created_at > NOW() - INTERVAL 1 HOUR"
            );
            $stmt->execute([':ip' => $ip]);
            return ((int)$stmt->fetchColumn() >= UMBRA_RL_REGISTER_PER_IP_HOUR) ? 60 : 0;
        }

        $stmt = $pdo->prepare(
            "SELECT COUNT(*) FROM auth_attempts
             WHERE kind = 'login' AND ip = :ip AND success = 0
               AND created_at > NOW() - INTERVAL {$win} MINUTE"
        );
        $stmt->execute([':ip' => $ip]);
        if ((int)$stmt->fetchColumn() >= UMBRA_RL_LOGIN_FAILS_PER_IP) {
            return $win;
        }

        $user = umbra_rl_normalize_user($username);
        if ($user === null) {
            return 0;
        }

        // Usuário + IP, contando só as falhas depois do último acerto (quem errou e acertou zera).
        $stmt = $pdo->prepare(
            "SELECT COUNT(*) FROM auth_attempts a
             WHERE a.kind = 'login' AND a.username = :u AND a.ip = :ip AND a.success = 0
               AND a.created_at > NOW() - INTERVAL {$win} MINUTE
               AND a.created_at > COALESCE((
                   SELECT MAX(b.created_at) FROM auth_attempts b
                   WHERE b.kind = 'login' AND b.username = :u2 AND b.ip = :ip2 AND b.success = 1
               ), '1970-01-01')"
        );
        $stmt->execute([':u' => $user, ':ip' => $ip, ':u2' => $user, ':ip2' => $ip]);
        if ((int)$stmt->fetchColumn() >= UMBRA_RL_LOGIN_FAILS_PER_USER_IP) {
            return $win;
        }

        $stmt = $pdo->prepare(
            "SELECT COUNT(*) FROM auth_attempts
             WHERE kind = 'login' AND username = :u AND success = 0
               AND created_at > NOW() - INTERVAL {$win} MINUTE"
        );
        $stmt->execute([':u' => $user]);
        if ((int)$stmt->fetchColumn() >= UMBRA_RL_LOGIN_FAILS_PER_USER) {
            return $win;
        }
        return 0;
    } catch (Throwable $e) {
        error_log('[rate_limit] limite desligado (rodar scripts/create_auth_attempts.sql?): ' . $e->getMessage());
        return 0;
    }
}

function umbra_auth_attempt_record(PDO $pdo, string $kind, string $ip, ?string $username, bool $success): void
{
    try {
        $stmt = $pdo->prepare(
            'INSERT INTO auth_attempts (kind, ip, username, success) VALUES (:k, :ip, :u, :s)'
        );
        $stmt->execute([
            ':k' => $kind,
            ':ip' => $ip,
            ':u' => umbra_rl_normalize_user($username),
            ':s' => $success ? 1 : 0,
        ]);
        // Limpeza ocasional (~1% das chamadas).
        if (random_int(1, 100) === 1) {
            $pdo->exec('DELETE FROM auth_attempts WHERE created_at < NOW() - INTERVAL 1 DAY');
        }
    } catch (Throwable $e) {
        error_log('[rate_limit] falha ao registrar tentativa: ' . $e->getMessage());
    }
}

/** Resposta 429 padrão. */
function umbra_auth_rate_limit_respond(int $waitMinutes): void
{
    http_response_code(429);
    echo json_encode([
        'success' => false,
        'message' => "Muitas tentativas. Tente novamente em {$waitMinutes} minutos.",
        'retry_after_minutes' => $waitMinutes,
    ], JSON_UNESCAPED_UNICODE);
    exit;
}
