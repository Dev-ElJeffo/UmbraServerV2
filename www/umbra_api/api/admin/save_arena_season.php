<?php
/**
 * POST /api/admin/save_arena_season.php — temporadas da arena (etapa C).
 * Body:
 *  - action = "start": encerra a ativa (ends_at = agora) e abre uma nova. Campos: name (1-64),
 *    soft_reset_percent (0-100, padrão 50). Quem jogar na nova começa com
 *    inicial + (rating anterior - inicial) * % / 100 (a zone aplica na primeira leitura).
 *  - action = "rename": season_id, name e/ou soft_reset_percent (não muda qual está ativa).
 * A zone relê a temporada ativa a cada 30 s (sem reload). Partidas já formadas seguem na temporada delas.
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
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'message' => 'Method Not Allowed']);
    exit;
}

require_once __DIR__ . '/require_admin_auth.php';
require_once __DIR__ . '/arena_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

$action = strtolower(trim((string)($data['action'] ?? '')));
$name = trim((string)($data['name'] ?? ''));
$hasPercent = array_key_exists('soft_reset_percent', $data);
$percent = (int)($data['soft_reset_percent'] ?? 50);

function arena_season_fail(int $code, string $msg): void
{
    http_response_code($code);
    echo json_encode(['success' => false, 'message' => $msg], JSON_UNESCAPED_UNICODE);
    exit;
}

if (!in_array($action, ['start', 'rename'], true)) {
    arena_season_fail(400, 'action: use start ou rename');
}
if ($hasPercent && ($percent < 0 || $percent > 100)) {
    arena_season_fail(400, 'Reset suave: use um valor entre 0 e 100');
}
if ($name !== '' && mb_strlen($name) > 64) {
    arena_season_fail(400, 'Nome: no máximo 64 caracteres');
}

try {
    $pdo = getConnection();
    if (!arena_has_queue_tables($pdo)) {
        arena_season_fail(409, 'Tabelas da fila ausentes: rode create_arena_queue.sql');
    }
    if ($action === 'start') {
        if ($name === '') {
            arena_season_fail(400, 'Informe o nome da nova temporada');
        }
        $pdo->beginTransaction();
        $pdo->exec('UPDATE arena_seasons SET is_active = 0, ends_at = COALESCE(ends_at, NOW()) WHERE is_active = 1');
        $stmt = $pdo->prepare(
            'INSERT INTO arena_seasons (name, starts_at, is_active, soft_reset_percent) VALUES (:name, NOW(), 1, :pct)'
        );
        $stmt->execute([':name' => $name, ':pct' => $hasPercent ? $percent : 50]);
        $newId = (int)$pdo->lastInsertId();
        $pdo->commit();
        auditAdminWrite('save_arena_season', 'start', 'arena_seasons', $newId,
            ['name' => $name, 'soft_reset_percent' => $hasPercent ? $percent : 50]);
        echo json_encode(['success' => true, 'message' => 'Nova temporada iniciada', 'season_id' => $newId],
            JSON_UNESCAPED_UNICODE);
        exit;
    }

    $seasonId = (int)($data['season_id'] ?? 0);
    if ($seasonId <= 0) {
        arena_season_fail(400, 'season_id obrigatório');
    }
    $sets = [];
    $params = [':id' => $seasonId];
    if ($name !== '') {
        $sets[] = 'name = :name';
        $params[':name'] = $name;
    }
    if ($hasPercent) {
        $sets[] = 'soft_reset_percent = :pct';
        $params[':pct'] = $percent;
    }
    if (empty($sets)) {
        arena_season_fail(400, 'Nada para alterar');
    }
    $stmt = $pdo->prepare('UPDATE arena_seasons SET ' . implode(', ', $sets) . ' WHERE season_id = :id');
    $stmt->execute($params);
    if ($stmt->rowCount() === 0) {
        $exists = $pdo->prepare('SELECT 1 FROM arena_seasons WHERE season_id = :id');
        $exists->execute([':id' => $seasonId]);
        if (!$exists->fetch()) {
            arena_season_fail(404, 'Temporada não encontrada');
        }
    }
    auditAdminWrite('save_arena_season', 'rename', 'arena_seasons', $seasonId, $params);
    echo json_encode(['success' => true, 'message' => 'Temporada atualizada', 'season_id' => $seasonId],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[admin/save_arena_season] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
