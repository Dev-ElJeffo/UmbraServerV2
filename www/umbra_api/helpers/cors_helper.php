<?php
/**
 * cors_helper.php — CORS da API (auditoria rodada 4, A10).
 *
 * Substitui o antigo header('Access-Control-Allow-Origin: *') de cada endpoint.
 * O cliente UE (VaRest) e o Manager não passam por CORS: isto só afeta páginas no navegador.
 *
 * Origens permitidas (a 1ª fonte que existir vale):
 *   1. env UMBRA_CORS_ORIGINS = "https://site.com,https://painel.site.com";
 *   2. config/secrets.local.php: 'cors_origins' => ['https://site.com', ...].
 * Sem lista configurada: '*' apenas com environment = development (env UMBRA_ENV ou
 * config/server.json "environment"). Em produção, ou se o ambiente não for encontrado,
 * nenhum Access-Control-Allow-Origin é enviado (o navegador bloqueia a leitura).
 */

require_once __DIR__ . '/../config/secrets.php';

function umbra_environment(): string
{
    static $env = null;
    if ($env !== null) {
        return $env;
    }
    $raw = getenv('UMBRA_ENV') ?: '';
    if ($raw === '') {
        $cfg = umbra_load_server_json();
        $raw = (string)($cfg['environment'] ?? '');
    }
    $raw = strtolower(trim($raw));
    $env = $raw !== '' ? $raw : 'production';
    return $env;
}

function umbra_cors_origins(): array
{
    static $origins = null;
    if ($origins !== null) {
        return $origins;
    }
    $list = [];
    $envList = getenv('UMBRA_CORS_ORIGINS') ?: '';
    if ($envList !== '') {
        $list = explode(',', $envList);
    } else {
        $local = umbra_load_local_secrets();
        if (isset($local['cors_origins']) && is_array($local['cors_origins'])) {
            $list = $local['cors_origins'];
        }
    }
    $origins = [];
    foreach ($list as $o) {
        $o = rtrim(trim((string)$o), '/');
        if ($o !== '') {
            $origins[] = $o;
        }
    }
    return $origins;
}

function umbra_send_cors(): void
{
    $allowed = umbra_cors_origins();
    if (empty($allowed)) {
        if (umbra_environment() === 'development') {
            header('Access-Control-Allow-Origin: *');
        }
        return;
    }
    $origin = rtrim((string)($_SERVER['HTTP_ORIGIN'] ?? ''), '/');
    header('Vary: Origin');
    if ($origin !== '' && in_array($origin, $allowed, true)) {
        header('Access-Control-Allow-Origin: ' . $origin);
    }
}
