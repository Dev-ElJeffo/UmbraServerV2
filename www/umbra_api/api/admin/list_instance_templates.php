<?php
/**
 * POST /api/admin/list_instance_templates.php — moldes de instância (Manager → Instâncias).
 * Inclui a contagem de NPCs do molde (npc_instances.instance_template_id).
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

require_once __DIR__ . '/require_admin_auth.php';
require_once __DIR__ . '/instance_admin_helpers.php';
require_once __DIR__ . '/arena_admin_helpers.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

try {
    $pdo = getConnection();
    $npcCount = npc_instance_has_instance_columns($pdo)
        ? '(SELECT COUNT(*) FROM npc_instances ni WHERE ni.instance_template_id = t.instance_template_id)'
        : '0';
    // Etapa 5: regras de dungeon e quantidade de chefes do molde.
    $dungeonCols = instance_template_has_dungeon_columns($pdo)
        ? 't.is_dungeon, t.completion_mode, t.reward_exp, t.reward_gold, t.lockout_reset, t.completion_close_seconds'
        : "0 AS is_dungeon, 'final_boss' AS completion_mode, 0 AS reward_exp, 0 AS reward_gold, "
          . "'daily' AS lockout_reset, 300 AS completion_close_seconds";
    // Arena (etapa B): mapa de arena, spawns por time e obstáculos.
    $hasArena = instance_template_has_arena_columns($pdo);
    $arenaCols = $hasArena
        ? 't.is_arena, t.arena_modes, t.team_a_spawns_json, t.team_b_spawns_json, t.spawn_radius, t.floor_z, '
          . 't.obstacles_json'
        : "0 AS is_arena, '1,3,5' AS arena_modes, NULL AS team_a_spawns_json, NULL AS team_b_spawns_json, "
          . '600 AS spawn_radius, 0 AS floor_z, NULL AS obstacles_json';
    // Etapa E2: arquibancada (add_arena_spectators.sql).
    $hasSpectators = $hasArena && instance_template_has_spectator_columns($pdo);
    $arenaCols .= $hasSpectators
        ? ', t.spectator_spawns_json, t.spectator_radius'
        : ', NULL AS spectator_spawns_json, 1200 AS spectator_radius';
    // Fase F3: catálogo de mapas (add_arena_spectate_maps.sql).
    $hasMaps = $hasArena && instance_template_has_map_columns($pdo);
    $arenaCols .= $hasMaps
        ? ', t.arena_display_name, t.arena_thumb_path, t.arena_in_rotation'
        : ", '' AS arena_display_name, '' AS arena_thumb_path, 1 AS arena_in_rotation";
    // Vida por tamanho do grupo (add_instance_templates_party_hp_scale.sql). Sem a migration, vem ''.
    $dungeonCols .= instance_template_has_party_hp_scale($pdo)
        ? ', t.party_hp_scale'
        : ", '' AS party_hp_scale";
    // Céu por instância (add_instance_templates_sky.sql). Sem a migration, vem vazio.
    $hasSky = instance_template_has_sky_columns($pdo);
    $dungeonCols .= $hasSky
        ? ", COALESCE(t.sky_mesh_path, '') AS sky_mesh_path, COALESCE(t.sky_material_path, '') AS sky_material_path,
             COALESCE(t.sky_scale, 0) AS sky_scale, COALESCE(t.sky_offset_z, 0) AS sky_offset_z"
        : ", '' AS sky_mesh_path, '' AS sky_material_path, 0 AS sky_scale, 0 AS sky_offset_z";
    $bossCount = npc_instance_has_dungeon_role($pdo)
        ? "(SELECT COUNT(*) FROM npc_instances nb WHERE nb.instance_template_id = t.instance_template_id
              AND nb.dungeon_role IN ('boss','final_boss'))"
        : '0';
    $stmt = $pdo->query(
        "SELECT t.instance_template_id, t.code, t.name, t.description, t.zone_id, t.map_path,
                t.origin_x, t.origin_y, t.origin_z, t.slot_spacing, t.entry_x, t.entry_y, t.entry_z, t.entry_yaw,
                t.min_level, t.max_players, t.party_required, t.time_limit_minutes, t.empty_close_seconds,
                t.max_copies, t.is_active, {$npcCount} AS npc_count, {$dungeonCols}, {$bossCount} AS boss_count,
                {$arenaCols}
           FROM instance_templates t
          ORDER BY t.instance_template_id"
    );
    $rows = $stmt->fetchAll(PDO::FETCH_ASSOC);
    foreach ($rows as &$r) {
        foreach (['instance_template_id', 'zone_id', 'min_level', 'max_players', 'party_required',
                  'time_limit_minutes', 'empty_close_seconds', 'max_copies', 'is_active', 'npc_count',
                  'is_dungeon', 'reward_exp', 'reward_gold', 'completion_close_seconds', 'boss_count',
                  'is_arena', 'arena_in_rotation'] as $k) {
            $r[$k] = (int)$r[$k];
        }
        foreach (['origin_x', 'origin_y', 'origin_z', 'slot_spacing', 'entry_x', 'entry_y', 'entry_z', 'entry_yaw',
                  'spawn_radius', 'floor_z', 'spectator_radius', 'sky_scale', 'sky_offset_z'] as $k) {
            $r[$k] = (float)$r[$k];
        }
        foreach (['arena_modes', 'team_a_spawns_json', 'team_b_spawns_json', 'obstacles_json',
                  'spectator_spawns_json', 'arena_display_name', 'arena_thumb_path', 'party_hp_scale',
                  'sky_mesh_path', 'sky_material_path'] as $k) {
            $r[$k] = (string)($r[$k] ?? '');
        }
    }
    unset($r);
    echo json_encode(['success' => true, 'message' => 'Instâncias carregadas', 'templates' => $rows, 'total' => count($rows),
        'has_arena_columns' => $hasArena, 'has_spectator_columns' => $hasSpectators,
        'has_map_columns' => $hasMaps, 'has_sky_columns' => $hasSky], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/list_instance_templates] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
