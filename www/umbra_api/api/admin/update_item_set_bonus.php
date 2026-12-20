<?php
/**
 * POST /api/admin/update_item_set_bonus.php — altera um bônus de conjunto.
 * Body: bonus_id, fields{...} (só as colunas da lista $allowed; o resto é ignorado).
 * Depois: reload_item_sets nas zones (o Manager manda sozinho).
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
require_once __DIR__ . '/../../helpers/stat_key_mapping.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

function set_bonus_fail(string $msg, int $code = 400): void
{
    http_response_code($code);
    echo json_encode(['success' => false, 'message' => $msg], JSON_UNESCAPED_UNICODE);
    exit;
}

/** Atributos que conjunto e efeito podem mexer (os que a zone aplica, StatKeyMapping.hpp). */
function set_bonus_known_stats(): array
{
    $stats = ['attack', 'magic_attack', 'defense', 'magic_defense', 'accuracy', 'dodge', 'critical', 'resistance',
        'double_attack_rate', 'double_attack_resistance', 'movement', 'strength', 'dexterity', 'intelligence',
        'vitality', 'luck', 'health_bonus', 'mana_bonus', 'damage_reduction', 'damage_reduction_percent',
        'pvp_damage', 'pvp_defense', 'pve_damage', 'healing_bonus', 'lifesteal', 'ignore_dodge', 'buff_duration',
        'all_resistance'];
    foreach (['physical', 'shadow', 'fire', 'holy', 'poison', 'ice', 'lightning', 'arcane'] as $e) {
        $stats[] = $e . '_resistance';
    }
    foreach (['stun', 'silence', 'root', 'slow'] as $cc) {
        $stats[] = $cc . '_resist';
        $stats[] = $cc . '_chance';
    }
    return $stats;
}

/** JSON de atributos validado e com chaves canônicas; null = vazio. */
function set_bonus_stats_json($raw, string $label): ?string
{
    $raw = is_array($raw) ? $raw : trim((string)$raw);
    if ($raw === '' || $raw === 'null' || $raw === []) {
        return null;
    }
    $decoded = is_array($raw) ? $raw : json_decode($raw, true);
    if (!is_array($decoded)) {
        set_bonus_fail("{$label}: JSON inválido. Exemplo: {\"attack\": 6}");
    }
    $known = set_bonus_known_stats();
    foreach ($decoded as $key => $value) {
        if (!is_numeric($value)) {
            set_bonus_fail("{$label}: o valor de {$key} precisa ser número");
        }
        if (!in_array(map_target_stat_to_canonical((string)$key), $known, true)) {
            set_bonus_fail("{$label}: atributo desconhecido ({$key})");
        }
    }
    $clean = canonicalize_stat_map($decoded);
    return $clean === [] ? null : json_encode($clean);
}

$bonusId = (int)($data['bonus_id'] ?? 0);
$in = is_array($data['fields'] ?? null) ? $data['fields'] : [];
if ($bonusId <= 0 || $in === []) {
    set_bonus_fail('bonus_id e fields são obrigatórios');
}

// Números: coluna => [mínimo, máximo, rótulo] (mesmos limites da zone).
$ranges = [
    'pieces_required' => [1, 20, 'Peças'],
    'chance_percent' => [0, 100, 'Chance (%)'],
    'cooldown_ms' => [0, 600000, 'Recarga (ms)'],
    'health_threshold_percent' => [1, 100, 'Vida abaixo de (%)'],
    'value_flat' => [-1000000, 1000000, 'Valor fixo'],
    'value_percent' => [-1000, 1000, 'Valor (%)'],
    'radius' => [0, 2000, 'Raio'],
    'duration_ms' => [0, 600000, 'Duração (ms)'],
    'tick_interval_ms' => [200, 60000, 'Intervalo do tick (ms)'],
    'element_id' => [1, 8, 'Elemento'],
    'vfx_scale_percent' => [10, 1000, 'Escala do visual (%)'],
    'is_active' => [0, 1, 'Ativo'],
];
$enums = [
    'trigger_type' => ['NONE', 'ON_HIT', 'ON_CRIT', 'ON_HIT_TAKEN', 'ON_LOW_HEALTH', 'ON_CC_TAKEN'],
    'effect_type' => ['NONE', 'DAMAGE', 'DOT', 'STUN', 'SILENCE', 'ROOT', 'SLOW', 'HEAL', 'RESTORE', 'SHIELD',
        'BUFF_STAT', 'DEBUFF_STAT', 'CLEANSE', 'KNOCKBACK'],
    'effect_target' => ['SELF', 'TARGET', 'AREA', 'PARTY'],
    'only_vs' => ['ANY', 'PLAYER', 'NPC'],
];

$set = [];
foreach ($ranges as $key => [$min, $max, $label]) {
    if (!array_key_exists($key, $in)) {
        continue;
    }
    $v = (int)$in[$key];
    if (!is_numeric($in[$key]) || $v < $min || $v > $max) {
        set_bonus_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $set[$key] = $v;
}
foreach ($enums as $key => $options) {
    if (!array_key_exists($key, $in)) {
        continue;
    }
    $v = strtoupper(trim((string)$in[$key]));
    if (!in_array($v, $options, true)) {
        set_bonus_fail("{$key}: valor inválido ({$v})");
    }
    $set[$key] = $v;
}
foreach (['stats_json' => 'Atributos fixos', 'stats_percent_json' => 'Atributos em %'] as $key => $label) {
    if (array_key_exists($key, $in)) {
        $set[$key] = set_bonus_stats_json($in[$key], $label);
    }
}
if (array_key_exists('description', $in)) {
    $set['description'] = trim((string)$in['description']);
    if (mb_strlen($set['description']) > 255) {
        set_bonus_fail('Descrição: no máximo 255 caracteres');
    }
}
if (array_key_exists('effect_stat', $in)) {
    $stat = map_target_stat_to_canonical(trim((string)$in['effect_stat']));
    if ($stat !== '' && !in_array($stat, set_bonus_known_stats(), true)) {
        set_bonus_fail("Atributo do efeito desconhecido ({$stat})");
    }
    $set['effect_stat'] = $stat === '' ? null : $stat;
}
if (array_key_exists('vfx_path', $in)) {
    $path = trim((string)$in['vfx_path']);
    if ($path !== '' && (strlen($path) > 255 || strpos($path, '/Game/') !== 0)) {
        set_bonus_fail('Efeito visual: use um caminho /Game/... (máximo 255 caracteres) ou deixe vazio');
    }
    $set['vfx_path'] = $path === '' ? null : $path;
}
if ($set === []) {
    set_bonus_fail('Nada para alterar');
}

try {
    $pdo = getConnection();
    $stmt = $pdo->prepare('SELECT bonus_id, trigger_type, chance_percent, effect_type, effect_stat, duration_ms, value_flat,
                                  value_percent FROM item_set_bonuses WHERE bonus_id = ?');
    $stmt->execute([$bonusId]);
    $current = $stmt->fetch(PDO::FETCH_ASSOC);
    if (!$current) {
        set_bonus_fail('Bônus não encontrado', 404);
    }
    // Combinações que não fariam nada no jogo são recusadas, em vez de gravadas em silêncio.
    $final = array_merge($current, $set);
    $hasTrigger = $final['trigger_type'] !== 'NONE';
    if ($hasTrigger !== ($final['effect_type'] !== 'NONE')) {
        set_bonus_fail('Gatilho e efeito andam juntos: preencha os dois ou deixe os dois em NONE');
    }
    if ($hasTrigger) {
        if ((int)$final['chance_percent'] <= 0) {
            set_bonus_fail('Chance: o efeito precisa de pelo menos 1%');
        }
        if (in_array($final['effect_type'], ['BUFF_STAT', 'DEBUFF_STAT'], true) && (string)$final['effect_stat'] === '') {
            set_bonus_fail('Informe o atributo do efeito');
        }
        if (in_array($final['effect_type'], ['DOT', 'STUN', 'SILENCE', 'ROOT', 'SLOW', 'SHIELD', 'BUFF_STAT', 'DEBUFF_STAT'], true)
            && (int)$final['duration_ms'] <= 0) {
            set_bonus_fail('Informe a duração do efeito (ms)');
        }
    }

    $assign = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($set)));
    $stmt = $pdo->prepare("UPDATE item_set_bonuses SET {$assign} WHERE bonus_id = :bonus_id");
    $stmt->execute($set + ['bonus_id' => $bonusId]);
    auditAdminWrite('update_item_set_bonus', implode(',', array_keys($set)), 'item_set_bonus', $bonusId, $set);
    echo json_encode(['success' => true, 'message' => 'Bônus salvo'], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/update_item_set_bonus] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
