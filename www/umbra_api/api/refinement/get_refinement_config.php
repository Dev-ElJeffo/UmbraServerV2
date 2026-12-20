<?php
/**
 * GET /api/inventory/get_refinement_config.php
 * Retorna a configuração completa do sistema de refinação
 * 
 * Headers requeridos:
 * - Authorization: Bearer {jwt_token} (opcional, mas recomendado)
 * 
 * Retorna:
 * {
 *   "success": true,
 *   "config": [
 *     {
 *       "refinement_level": 0,
 *       "success_rate": 1.00,
 *       "required_item_id": 1001,
 *       "required_item_name": "Fragmento de Energia Umbral",
 *       "required_item_quantity": 1,
 *       "stat_bonus_multiplier": 1.00,
 *       "bonus_percentage": 0
 *     },
 *     ...
 *   ]
 * }
 */

header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: GET, POST');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/../../config/database.php';

try {
    $pdo = getConnection();
    
    // Buscar toda a configuração de refinação
    $hasSlotVfx = false;
    try {
        $colCheck = $pdo->query("SHOW COLUMNS FROM refinement_config LIKE 'slot_vfx_json'");
        $hasSlotVfx = $colCheck && $colCheck->rowCount() > 0;
    } catch (Throwable $e) {
        $hasSlotVfx = false;
    }
    // add_refinement_config_hp_mp.sql
    $hasVitalPct = false;
    try {
        $colCheck = $pdo->query("SHOW COLUMNS FROM refinement_config WHERE Field IN ('hp_bonus_pct', 'mp_bonus_pct')");
        $hasVitalPct = $colCheck && $colCheck->rowCount() === 2;
    } catch (Throwable $e) {
        $hasVitalPct = false;
    }

    $slotSelect = $hasSlotVfx ? ', rc.slot_vfx_json' : ', NULL AS slot_vfx_json';
    $vitalSelect = $hasVitalPct
        ? ', rc.hp_bonus_pct, rc.mp_bonus_pct'
        : ', 0 AS hp_bonus_pct, 0 AS mp_bonus_pct';
    $query = "
        SELECT 
            rc.refinement_level,
            rc.success_rate,
            rc.required_item_id,
            rc.required_item_quantity,
            rc.stat_bonus_multiplier
            {$slotSelect}{$vitalSelect},
            it.item_name AS required_item_name,
            it.icon_path AS required_item_icon
        FROM refinement_config rc
        JOIN item_templates it ON rc.required_item_id = it.item_id
        ORDER BY rc.refinement_level ASC
    ";
    
    $stmt = $pdo->prepare($query);
    $stmt->execute();
    $configs = $stmt->fetchAll(PDO::FETCH_ASSOC);
    
    // Processar dados para o cliente
    $processed_configs = [];
    foreach ($configs as $config) {
        $slotVfx = null;
        if (!empty($config['slot_vfx_json'])) {
            $decoded = json_decode((string)$config['slot_vfx_json'], true);
            if (is_array($decoded)) {
                $slotVfx = $decoded;
            }
        }
        $processed_configs[] = [
            'refinement_level' => (int)$config['refinement_level'],
            'success_rate' => (float)$config['success_rate'],
            'success_percentage' => round((float)$config['success_rate'] * 100, 1),
            'required_item_id' => (int)$config['required_item_id'],
            'required_item_name' => $config['required_item_name'],
            'required_item_icon' => $config['required_item_icon'],
            'required_item_quantity' => (int)$config['required_item_quantity'],
            'stat_bonus_multiplier' => (float)$config['stat_bonus_multiplier'],
            'bonus_percentage' => round(((float)$config['stat_bonus_multiplier'] - 1.0) * 100, 0),
            'slot_vfx_json' => $slotVfx,
            'hp_bonus_pct' => (float)$config['hp_bonus_pct'],
            'mp_bonus_pct' => (float)$config['mp_bonus_pct'],
        ];
    }
    
    http_response_code(200);
    echo json_encode([
        'success' => true,
        'config' => $processed_configs,
        'total_levels' => count($processed_configs),
        'max_refinement_level' => 12
    ], JSON_UNESCAPED_UNICODE | JSON_PRETTY_PRINT);
    
} catch (PDOException $e) {
    error_log("Erro ao buscar configuração de refinação: " . $e->getMessage());
    http_response_code(500);
    echo json_encode([
        'success' => false,
        'message' => 'Erro ao buscar configuração de refinação'
    ], JSON_UNESCAPED_UNICODE);
} catch (Exception $e) {
    error_log("Erro inesperado ao buscar configuração: " . $e->getMessage());
    http_response_code(500);
    echo json_encode([
        'success' => false,
        'message' => 'Erro inesperado'
    ], JSON_UNESCAPED_UNICODE);
}
?>
