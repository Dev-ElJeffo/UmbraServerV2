<?php
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST, GET, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

if (!function_exists('admin_decode_json_body')) {
    require_once __DIR__ . '/require_admin_auth.php';
}
$data = admin_decode_json_body();
if ($_SERVER['REQUEST_METHOD'] === 'GET') {
    $data['admin_username'] = $_GET['admin_username'] ?? $data['admin_username'] ?? null;
    $data['token'] = $_GET['token'] ?? $data['token'] ?? null;
}

require_once __DIR__ . '/require_admin_auth.php';
requireAdminAuth($data);

try {
    $pdo = getConnection();
    // C08 (canais): trava de loot por conta. Sem a migration create_loot_lockouts.sql, vem 0/1.
    $hasLockout = (bool)$pdo->query("SHOW COLUMNS FROM npc_templates LIKE 'loot_lockout_hours'")->fetch();
    $lockoutCols = $hasLockout
        ? 'COALESCE(t.loot_lockout_hours, 0) AS loot_lockout_hours, COALESCE(t.loot_lockout_max_kills, 1) AS loot_lockout_max_kills,'
        : '0 AS loot_lockout_hours, 1 AS loot_lockout_max_kills,';
    // E5: cérebro dos mobs (add_npc_templates_ai_brain.sql). Sem a migration, vem 0.
    $hasAiBrain = (bool)$pdo->query("SHOW COLUMNS FROM npc_templates LIKE 'ai_brain'")->fetch();
    $lockoutCols .= $hasAiBrain ? ' COALESCE(t.ai_brain, 0) AS ai_brain,' : ' 0 AS ai_brain,';
    // Perfil de IA (create_npc_ai_profiles.sql). Sem a migration, vem 0 (padrão pelo papel).
    $hasAiProfile = (bool)$pdo->query("SHOW COLUMNS FROM npc_templates LIKE 'ai_profile_id'")->fetch();
    $lockoutCols .= $hasAiProfile ? ' COALESCE(t.ai_profile_id, 0) AS ai_profile_id,' : ' 0 AS ai_profile_id,';
    $stmt = $pdo->query(
        "SELECT t.npc_template_id, t.npc_name, t.level, t.max_health, t.max_mana,
                t.strength, t.dexterity, t.vitality, t.intelligence, t.luck,
                t.physical_attack, t.magic_attack, t.damage_type, t.basic_power_coef, t.physical_defense, t.magic_defense,
                t.accuracy, t.dodge, t.critical, t.critical_resistance,
                t.double_attack_rate, t.double_attack_resistance,
                t.stun_resist, t.silence_resist, t.root_resist, t.slow_resist, t.knockdown_resist,
                t.knockback_resist, t.pull_resist, t.taunt_resist, t.interrupt_resist, t.cc_immune,
                t.skeletal_mesh_path, t.anim_blueprint_path, t.anim_states_json, t.mesh_scale, t.is_editable,
                t.is_attackable, t.interaction_radius, t.collision_radius, t.nameplate_radius, t.has_vendor, t.has_quest_dialog,
                t.dialog_title, t.dialog_text, t.respawn_seconds, t.kill_exp,
                t.aggro_radius, t.leash_radius, t.attack_range, t.combat_stop_range, t.attack_cooldown_ms,
                t.move_speed, t.chase_speed_mult, t.kite_speed_mult, t.roam_radius, t.is_hostile,
                t.basic_vfx_path, t.basic_hit_vfx_path,
                t.right_hand_mesh_path, t.left_hand_mesh_path,
                t.right_hand_rel_x, t.right_hand_rel_y, t.right_hand_rel_z,
                t.right_hand_rel_pitch, t.right_hand_rel_yaw, t.right_hand_rel_roll, t.right_hand_rel_scale,
                t.left_hand_rel_x, t.left_hand_rel_y, t.left_hand_rel_z,
                t.left_hand_rel_pitch, t.left_hand_rel_yaw, t.left_hand_rel_roll, t.left_hand_rel_scale,
                {$lockoutCols}
                v.vendor_id
         FROM npc_templates t
         LEFT JOIN npc_vendors v ON v.npc_template_id = t.npc_template_id
         ORDER BY t.npc_template_id ASC"
    );
    $rows = $stmt->fetchAll(PDO::FETCH_ASSOC);

    echo json_encode([
        'success' => true,
        'message' => 'Templates NPC carregados',
        'templates' => $rows,
        'total' => count($rows),
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_npc_templates] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
