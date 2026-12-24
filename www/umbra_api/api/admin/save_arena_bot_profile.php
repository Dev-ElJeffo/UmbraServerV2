<?php
/**
 * POST /api/admin/save_arena_bot_profile.php — cria, grava ou exclui um perfil de bot (etapa D3).
 * Body: action = "save" (padrão) | "delete";
 *   save: profile{profile_id (0 = novo), name, class_id, enabled, name_pattern, difficulty, level_mode,
 *         fixed_level, level_offset, stat_str..stat_luck, reaction_ms, aim_error_deg, aim_error_uu,
 *         dodge_chance, skill_usage_rate, focus_discipline, target_policy, role, preferred_range,
 *         heal_ally_below_pct, guard_chance, parry_chance (A12, se as colunas existirem)}, kits[{level_min, level_max, item_template_id, refine_level}],
 *         rules[{priority, skill_id, skill_rank, min_level, cond_*, not_if_target_has_buff, enabled}].
 *         Kits e regras são substituídos por inteiro (transação). Sem regras = ordem automática do bot.
 *   delete: profile_id. Recusado se o perfil ainda tem bots no pool (desative em vez de excluir).
 * A classe não muda se já há bots gerados (o personagem bot é de uma classe só).
 * Depois: reload_arena (recarrega o pool de bots), que o Manager faz sozinho.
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

function bot_profile_fail(int $code, string $message): void
{
    http_response_code($code);
    echo json_encode(['success' => false, 'message' => $message], JSON_UNESCAPED_UNICODE);
    exit;
}

$action = strtolower(trim((string)($data['action'] ?? 'save')));
if (!in_array($action, ['save', 'delete'], true)) {
    bot_profile_fail(400, 'action: use save ou delete');
}

try {
    $pdo = getConnection();
    if (!arena_has_bot_tables($pdo)) {
        bot_profile_fail(409, 'Tabelas de bots ausentes: rode create_arena_bots.sql');
    }

    if ($action === 'delete') {
        $profileId = (int)($data['profile_id'] ?? 0);
        if ($profileId <= 0) {
            bot_profile_fail(400, 'profile_id obrigatório');
        }
        $cnt = $pdo->prepare('SELECT COUNT(*) FROM arena_bots WHERE profile_id = ?');
        $cnt->execute([$profileId]);
        if ((int)$cnt->fetchColumn() > 0) {
            bot_profile_fail(409, 'O perfil ainda tem bots no pool. Desative o perfil em vez de excluir.');
        }
        $pdo->beginTransaction();
        $pdo->prepare('DELETE FROM arena_bot_kits WHERE profile_id = ?')->execute([$profileId]);
        $pdo->prepare('DELETE FROM arena_bot_skill_rules WHERE profile_id = ?')->execute([$profileId]);
        $del = $pdo->prepare('DELETE FROM arena_bot_profiles WHERE profile_id = ?');
        $del->execute([$profileId]);
        $pdo->commit();
        if ($del->rowCount() === 0) {
            bot_profile_fail(404, 'Perfil não encontrado');
        }
        auditAdminWrite('delete_arena_bot_profile', "profile_id={$profileId}", 'arena_bot_profile', $profileId);
        echo json_encode(['success' => true, 'message' => 'Perfil excluído', 'profile_id' => $profileId],
            JSON_UNESCAPED_UNICODE);
        exit;
    }

    $in = is_array($data['profile'] ?? null) ? $data['profile'] : [];
    try {
        $profile = arena_bot_normalize_profile($in);
        $kits = arena_bot_normalize_kits($data['kits'] ?? []);
        $rules = arena_bot_normalize_rules($data['rules'] ?? []);
    } catch (InvalidArgumentException $e) {
        bot_profile_fail(400, $e->getMessage());
    }
    $profileId = max(0, (int)($in['profile_id'] ?? 0));
    $classId = $profile['class_id'];

    $cls = $pdo->prepare('SELECT class_id FROM classes WHERE class_id = ?');
    $cls->execute([$classId]);
    if ($cls->fetchColumn() === false) {
        bot_profile_fail(400, "Classe {$classId} não existe");
    }
    if ($profileId > 0) {
        $cur = $pdo->prepare('SELECT p.class_id, (SELECT COUNT(*) FROM arena_bots ab WHERE ab.profile_id = p.profile_id)
                              FROM arena_bot_profiles p WHERE p.profile_id = ?');
        $cur->execute([$profileId]);
        $row = $cur->fetch(PDO::FETCH_NUM);
        if ($row === false) {
            bot_profile_fail(404, 'Perfil não encontrado');
        }
        if ((int)$row[0] !== $classId && (int)$row[1] > 0) {
            bot_profile_fail(409, 'Perfil já tem bots gerados: a classe não pode mudar (crie outro perfil)');
        }
    }

    // Itens do kit precisam existir e ser equipáveis; skills das regras precisam ser da classe.
    if (!empty($kits)) {
        $ids = array_values(array_unique(array_column($kits, 'item_template_id')));
        $st = $pdo->prepare('SELECT item_id, COALESCE(equipment_slot, \'\') FROM item_templates WHERE item_id IN ('
            . implode(',', array_fill(0, count($ids), '?')) . ')');
        $st->execute($ids);
        $found = [];
        foreach ($st->fetchAll(PDO::FETCH_NUM) as $r) {
            $found[(int)$r[0]] = (string)$r[1];
        }
        foreach ($ids as $id) {
            if (!isset($found[$id])) {
                bot_profile_fail(400, "Kit: item {$id} não existe");
            }
            if ($found[$id] === '') {
                bot_profile_fail(400, "Kit: item {$id} não é equipável (sem equipment_slot)");
            }
        }
    }
    if (!empty($rules)) {
        $ids = array_values(array_unique(array_column($rules, 'skill_id')));
        $st = $pdo->prepare('SELECT skill_id, class_id FROM skills WHERE skill_id IN ('
            . implode(',', array_fill(0, count($ids), '?')) . ')');
        $st->execute($ids);
        $found = [];
        foreach ($st->fetchAll(PDO::FETCH_NUM) as $r) {
            $found[(int)$r[0]] = (int)$r[1];
        }
        foreach ($ids as $id) {
            if (!isset($found[$id])) {
                bot_profile_fail(400, "Regra: skill {$id} não existe");
            }
            if ($found[$id] !== $classId) {
                bot_profile_fail(400, "Regra: skill {$id} é de outra classe");
            }
        }
    }

    $fields = array_merge(['name', 'name_pattern'], array_keys(arena_bot_profile_int_fields()),
        array_keys(arena_bot_profile_float_fields()), array_keys(arena_bot_profile_enum_fields()));
    if (arena_bot_has_pool_tag($pdo)) {
        $fields[] = 'pool_tag';
    }
    if (arena_bot_has_guard_cols($pdo)) {
        $fields = array_merge($fields, array_keys(arena_bot_profile_guard_fields()));
    }
    $params = [];
    foreach ($fields as $f) {
        $params[':' . $f] = $profile[$f];
    }

    $pdo->beginTransaction();
    if ($profileId > 0) {
        $sets = array_map(fn($f) => "{$f} = :{$f}", $fields);
        $params[':profile_id'] = $profileId;
        $pdo->prepare('UPDATE arena_bot_profiles SET ' . implode(', ', $sets) . ' WHERE profile_id = :profile_id')
            ->execute($params);
    } else {
        $pdo->prepare('INSERT INTO arena_bot_profiles (' . implode(', ', $fields) . ') VALUES ('
            . implode(', ', array_map(fn($f) => ':' . $f, $fields)) . ')')->execute($params);
        $profileId = (int)$pdo->lastInsertId();
    }

    $pdo->prepare('DELETE FROM arena_bot_kits WHERE profile_id = ?')->execute([$profileId]);
    $insKit = $pdo->prepare('INSERT INTO arena_bot_kits (profile_id, level_min, level_max, item_template_id, refine_level)
                             VALUES (?, ?, ?, ?, ?)');
    foreach ($kits as $k) {
        $insKit->execute([$profileId, $k['level_min'], $k['level_max'], $k['item_template_id'], $k['refine_level']]);
    }

    $ruleFields = array_merge(array_keys(arena_bot_rule_int_fields()), ['not_if_target_has_buff']);
    $pdo->prepare('DELETE FROM arena_bot_skill_rules WHERE profile_id = ?')->execute([$profileId]);
    $insRule = $pdo->prepare('INSERT INTO arena_bot_skill_rules (profile_id, ' . implode(', ', $ruleFields)
        . ') VALUES (?' . str_repeat(', ?', count($ruleFields)) . ')');
    foreach ($rules as $r) {
        $vals = [$profileId];
        foreach ($ruleFields as $f) {
            $vals[] = $r[$f];
        }
        $insRule->execute($vals);
    }
    $pdo->commit();

    auditAdminWrite('save_arena_bot_profile', "profile_id={$profileId};kits=" . count($kits) . ';rules=' . count($rules),
        'arena_bot_profile', $profileId, ['profile' => $profile, 'kits' => $kits, 'rules' => $rules]);
    echo json_encode(['success' => true, 'message' => 'Perfil salvo', 'profile_id' => $profileId],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[admin/save_arena_bot_profile] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
