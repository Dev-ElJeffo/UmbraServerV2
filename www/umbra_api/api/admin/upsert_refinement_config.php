<?php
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
$data = admin_decode_json_body();
requireAdminAuth($data);
require_once __DIR__ . '/../../config/database.php';

$level = isset($data['refinement_level']) ? (int)$data['refinement_level'] : -1;
$successRate = isset($data['success_rate']) ? (float)$data['success_rate'] : null;
// Aceita success_percentage (0-100) como alternativa
if ($successRate === null && isset($data['success_percentage'])) {
    $successRate = ((float)$data['success_percentage']) / 100.0;
}
$itemId = isset($data['required_item_id']) ? (int)$data['required_item_id'] : 0;
$qty = isset($data['required_item_quantity']) ? (int)$data['required_item_quantity'] : 1;
$mult = isset($data['stat_bonus_multiplier']) ? (float)$data['stat_bonus_multiplier'] : null;
if ($mult === null && isset($data['bonus_percentage'])) {
    $mult = 1.0 + (((float)$data['bonus_percentage']) / 100.0);
}

$slotVfxJson = null;
if (array_key_exists('slot_vfx_json', $data)) {
    $raw = $data['slot_vfx_json'];
    if ($raw === null || $raw === '') {
        $slotVfxJson = null;
    } elseif (is_array($raw) || is_object($raw)) {
        $slotVfxJson = json_encode($raw, JSON_UNESCAPED_UNICODE);
    } else {
        $s = trim((string)$raw);
        if ($s === '' || strtolower($s) === 'null') {
            $slotVfxJson = null;
        } else {
            json_decode($s);
            if (json_last_error() !== JSON_ERROR_NONE) {
                http_response_code(400);
                echo json_encode(['success' => false, 'message' => 'slot_vfx_json inválido'], JSON_UNESCAPED_UNICODE);
                exit;
            }
            $slotVfxJson = $s;
        }
    }
}

// % de HP/MP máximo que cada item equipado neste nível soma. Fora do payload = não mexe.
$vitalPct = [];
foreach (['hp_bonus_pct', 'mp_bonus_pct'] as $field) {
    if (!array_key_exists($field, $data)) {
        continue;
    }
    if (!is_numeric($data[$field]) || (float)$data[$field] < 0 || (float)$data[$field] > 100) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => "{$field} deve estar entre 0 e 100"], JSON_UNESCAPED_UNICODE);
        exit;
    }
    $vitalPct[$field] = round((float)$data[$field], 2);
}

if ($level < 0 || $level > 12) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'refinement_level inválido (0-12)'], JSON_UNESCAPED_UNICODE);
    exit;
}
if ($successRate === null || $successRate < 0 || $successRate > 1) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'success_rate deve estar entre 0 e 1'], JSON_UNESCAPED_UNICODE);
    exit;
}
if ($itemId <= 0 || $qty < 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'required_item_id válido e quantity >= 0 obrigatórios'], JSON_UNESCAPED_UNICODE);
    exit;
}
if ($mult === null || $mult <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'stat_bonus_multiplier inválido'], JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $pdo = getConnection();
    $check = $pdo->prepare('SELECT item_id FROM item_templates WHERE item_id = :id LIMIT 1');
    $check->execute([':id' => $itemId]);
    if (!$check->fetch()) {
        http_response_code(400);
        echo json_encode(['success' => false, 'message' => "item_template_id {$itemId} não existe"], JSON_UNESCAPED_UNICODE);
        exit;
    }

    $hasSlotVfx = false;
    try {
        $colCheck = $pdo->query("SHOW COLUMNS FROM refinement_config LIKE 'slot_vfx_json'");
        $hasSlotVfx = $colCheck && $colCheck->rowCount() > 0;
    } catch (Throwable $e) {
        $hasSlotVfx = false;
    }

    if ($vitalPct !== []) {
        $colCheck = $pdo->query("SHOW COLUMNS FROM refinement_config WHERE Field IN ('hp_bonus_pct', 'mp_bonus_pct')");
        if ($colCheck->rowCount() < 2) {
            if (max($vitalPct) > 0) {
                http_response_code(400);
                echo json_encode(['success' => false,
                    'message' => 'HP % e MP % do refino: rode www/umbra_api/scripts/add_refinement_config_hp_mp.sql'],
                    JSON_UNESCAPED_UNICODE);
                exit;
            }
            $vitalPct = [];
        }
    }

    $pdo->beginTransaction();
    if ($hasSlotVfx && array_key_exists('slot_vfx_json', $data)) {
        $stmt = $pdo->prepare('
            INSERT INTO refinement_config (
                refinement_level, success_rate, required_item_id, required_item_quantity,
                stat_bonus_multiplier, slot_vfx_json
            ) VALUES (
                :lvl, :rate, :item, :qty, :mult, :slot_vfx
            )
            ON DUPLICATE KEY UPDATE
                success_rate = VALUES(success_rate),
                required_item_id = VALUES(required_item_id),
                required_item_quantity = VALUES(required_item_quantity),
                stat_bonus_multiplier = VALUES(stat_bonus_multiplier),
                slot_vfx_json = VALUES(slot_vfx_json)
        ');
        $stmt->execute([
            ':lvl' => $level,
            ':rate' => $successRate,
            ':item' => $itemId,
            ':qty' => $qty,
            ':mult' => $mult,
            ':slot_vfx' => $slotVfxJson,
        ]);
    } else {
        $stmt = $pdo->prepare('
            INSERT INTO refinement_config (
                refinement_level, success_rate, required_item_id, required_item_quantity, stat_bonus_multiplier
            ) VALUES (
                :lvl, :rate, :item, :qty, :mult
            )
            ON DUPLICATE KEY UPDATE
                success_rate = VALUES(success_rate),
                required_item_id = VALUES(required_item_id),
                required_item_quantity = VALUES(required_item_quantity),
                stat_bonus_multiplier = VALUES(stat_bonus_multiplier)
        ');
        $stmt->execute([
            ':lvl' => $level,
            ':rate' => $successRate,
            ':item' => $itemId,
            ':qty' => $qty,
            ':mult' => $mult,
        ]);
    }

    foreach ($vitalPct as $field => $value) {
        // $field vem da lista fixa acima.
        $pdo->prepare("UPDATE refinement_config SET {$field} = :v WHERE refinement_level = :lvl")
            ->execute([':v' => $value, ':lvl' => $level]);
    }
    $pdo->commit();

    echo json_encode([
        'success' => true,
        'message' => 'Configuração de refinação salva',
        'refinement_level' => $level,
        'success_rate' => $successRate,
        'required_item_id' => $itemId,
        'required_item_quantity' => $qty,
        'stat_bonus_multiplier' => $mult,
        'slot_vfx_json' => $slotVfxJson !== null ? json_decode($slotVfxJson, true) : null,
        'hp_bonus_pct' => $vitalPct['hp_bonus_pct'] ?? null,
        'mp_bonus_pct' => $vitalPct['mp_bonus_pct'] ?? null,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[admin/upsert_refinement_config] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
