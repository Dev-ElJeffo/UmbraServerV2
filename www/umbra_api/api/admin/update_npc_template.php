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

$templateId = (int)($data['npc_template_id'] ?? 0);
if ($templateId <= 0) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'npc_template_id é obrigatório']);
    exit;
}

$allowed = [
    'npc_name', 'level', 'max_health', 'max_mana',
    'strength', 'dexterity', 'vitality', 'intelligence', 'luck',
    'physical_attack', 'magic_attack', 'damage_type', 'basic_power_coef', 'physical_defense', 'magic_defense',
    'accuracy', 'dodge', 'critical', 'critical_resistance',
    'double_attack_rate', 'double_attack_resistance',
    'stun_resist', 'silence_resist', 'root_resist', 'slow_resist', 'knockdown_resist',
    'knockback_resist', 'pull_resist', 'taunt_resist', 'interrupt_resist', 'cc_immune',
    'skeletal_mesh_path', 'anim_blueprint_path', 'anim_states_json', 'mesh_scale', 'is_editable',
    'kill_exp', 'is_attackable', 'interaction_radius', 'collision_radius', 'nameplate_radius', 'has_vendor', 'has_quest_dialog',
    'dialog_title', 'dialog_text', 'respawn_seconds',
    'aggro_radius', 'leash_radius', 'attack_range', 'combat_stop_range', 'attack_cooldown_ms',
    'move_speed', 'chase_speed_mult', 'kite_speed_mult', 'roam_radius', 'is_hostile',
    'basic_vfx_path', 'basic_hit_vfx_path',
    'right_hand_mesh_path', 'left_hand_mesh_path',
    'right_hand_rel_x', 'right_hand_rel_y', 'right_hand_rel_z',
    'right_hand_rel_pitch', 'right_hand_rel_yaw', 'right_hand_rel_roll', 'right_hand_rel_scale',
    'left_hand_rel_x', 'left_hand_rel_y', 'left_hand_rel_z',
    'left_hand_rel_pitch', 'left_hand_rel_yaw', 'left_hand_rel_roll', 'left_hand_rel_scale',
];
$sets = [];
$params = [':id' => $templateId];
foreach ($allowed as $field) {
    if (array_key_exists($field, $data)) {
        $key = ':' . $field;
        $sets[] = "$field = $key";
        $value = $data[$field];
        if ($field === 'anim_states_json') {
            if ($value === null || $value === '') {
                $value = null;
            } elseif (is_array($value) || is_object($value)) {
                $value = json_encode($value, JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES);
            } else {
                $raw = trim((string)$value);
                if ($raw === '') {
                    $value = null;
                } else {
                    json_decode($raw, true);
                    $value = (json_last_error() === JSON_ERROR_NONE) ? $raw : null;
                }
            }
        }
        if ($field === 'collision_radius') {
            $value = (float)$value;
            if ($value < 1.0) {
                $value = 45.0;
            }
        }
        if ($field === 'nameplate_radius') {
            $value = (float)$value;
            if ($value < 1.0) {
                $value = 2000.0;
            }
        }
        if ($field === 'damage_type') {
            $dt = strtoupper(trim((string)$value));
            $value = in_array($dt, ['MAGIC', 'TRUE'], true) ? $dt : 'PHYSICAL';
        }
        if (in_array($field, ['stun_resist', 'silence_resist', 'root_resist', 'slow_resist', 'knockdown_resist',
            'knockback_resist', 'pull_resist', 'taunt_resist', 'interrupt_resist'], true)) {
            $value = max(0, min(100, (int)$value));
        }
        if ($field === 'cc_immune') {
            $value = !empty($value) ? 1 : 0;
        }
        if ($field === 'basic_power_coef') {
            $value = max(1, min(1000, (int)$value));
        }
        $params[$key] = $value;
    }
}
// C08 (canais): trava de loot por conta (0 h = sem trava). Só se a migration create_loot_lockouts.sql rodou.
$lockoutFields = array_values(array_filter(['loot_lockout_hours', 'loot_lockout_max_kills'],
    static fn (string $f): bool => array_key_exists($f, $data)));
if ($lockoutFields !== []) {
    try {
        $hasLockout = (bool)getConnection()->query("SHOW COLUMNS FROM npc_templates LIKE 'loot_lockout_hours'")->fetch();
    } catch (Throwable $e) {
        $hasLockout = false;
    }
    if ($hasLockout) {
        foreach ($lockoutFields as $field) {
            $sets[] = "$field = :$field";
            $params[':' . $field] = $field === 'loot_lockout_hours'
                ? max(0, min(720, (int)$data[$field]))
                : max(1, min(100, (int)$data[$field]));
        }
    }
}

// E5: cérebro dos mobs (0 = IA antiga, 1 = novo). Só se a migration add_npc_templates_ai_brain.sql rodou.
if (array_key_exists('ai_brain', $data)) {
    try {
        $hasAiBrain = (bool)getConnection()->query("SHOW COLUMNS FROM npc_templates LIKE 'ai_brain'")->fetch();
    } catch (Throwable $e) {
        $hasAiBrain = false;
    }
    if ($hasAiBrain) {
        $sets[] = 'ai_brain = :ai_brain';
        $params[':ai_brain'] = !empty($data['ai_brain']) ? 1 : 0;
    }
}

// Perfil de IA (npc_ai_profiles; 0 = padrão pelo papel). Só com create_npc_ai_profiles.sql aplicado.
if (array_key_exists('ai_profile_id', $data)) {
    try {
        $hasAiProfile = (bool)getConnection()->query("SHOW COLUMNS FROM npc_templates LIKE 'ai_profile_id'")->fetch();
    } catch (Throwable $e) {
        $hasAiProfile = false;
    }
    if ($hasAiProfile) {
        $sets[] = 'ai_profile_id = :ai_profile_id';
        $params[':ai_profile_id'] = max(0, (int)$data['ai_profile_id']);
    }
}

if (empty($sets)) {
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => 'Nenhum campo para atualizar']);
    exit;
}

try {
    $pdo = getConnection();
    $sql = 'UPDATE npc_templates SET ' . implode(', ', $sets) . ' WHERE npc_template_id = :id';
    $stmt = $pdo->prepare($sql);
    $stmt->execute($params);

    echo json_encode([
        'success' => true,
        'message' => 'Template NPC atualizado',
        'npc_template_id' => $templateId,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/update_npc_template] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
