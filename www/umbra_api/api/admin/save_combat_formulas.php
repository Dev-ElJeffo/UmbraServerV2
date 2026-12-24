<?php
/**
 * POST /api/admin/save_combat_formulas.php — grava as constantes das fórmulas de combate (id = 1).
 * Body: settings{...} com as chaves de combat_formula_defaults(). Valor fora da faixa é recusado.
 * Dash (dash_*): validado aqui e gravado em UPDATE separado (exige add_combat_formula_settings_dash.sql).
 * Depois: reload_combat_formulas nas zones.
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
require_once __DIR__ . '/../../helpers/combat_formula_helper.php';
$data = admin_decode_json_body();
requireAdminAuth($data);

function formula_fail(string $msg): void
{
    http_response_code(400);
    echo json_encode(['success' => false, 'message' => $msg], JSON_UNESCAPED_UNICODE);
    exit;
}

$in = is_array($data['settings'] ?? null) ? $data['settings'] : [];
$defaults = combat_formula_defaults();

// chave => [mínimo, máximo, rótulo]
$ranges = [
    'crit_base_pct' => [0, 100, 'Crítico base (%)'],
    'crit_bonus_max_pct' => [0, 100, 'Bônus máximo de crítico (%)'],
    'crit_k' => [1, 100000, 'K do crítico'],
    'crit_resist_k' => [1, 100000, 'K da resistência a crítico'],
    'crit_cap_pct' => [0, 100, 'Teto do crítico (%)'],
    'double_max_pct' => [0, 100, 'Duplo máximo (%)'],
    'double_k' => [1, 100000, 'K do duplo'],
    'double_resist_k' => [1, 100000, 'K da resistência a duplo'],
    'double_damage_pct' => [0, 500, 'Golpe extra do duplo (%)'],
    'hit_base_pct' => [0, 100, 'Acerto base (%)'],
    'hit_accuracy_bonus_pct' => [0, 100, 'Bônus máximo de precisão (%)'],
    'hit_accuracy_k' => [1, 100000, 'K da precisão'],
    'hit_dodge_max_pct' => [0, 100, 'Esquiva máxima (%)'],
    'hit_dodge_k' => [1, 100000, 'K da esquiva'],
    'hit_min_pct' => [0, 100, 'Acerto mínimo (%)'],
    'hit_max_pct' => [0, 100, 'Acerto máximo (%)'],
    'defense_k_base' => [1, 1000000, 'K base da defesa'],
    'defense_k_per_level' => [0, 100000, 'K da defesa por nível'],
    'defense_cap_pct' => [0, 95, 'Teto da defesa (%)'],
    'attribute_scaling_k' => [1, 100000, 'K da escala de atributo'],
    'damage_variance_pct' => [0, 50, 'Variação de dano (%)'],
];

$s = [];
foreach ($ranges as $key => [$min, $max, $label]) {
    $v = isset($in[$key]) ? (float)$in[$key] : (float)$defaults[$key];
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $s[$key] = $key === 'double_damage_pct' ? (int)round($v) : $v;
}
if ($s['hit_min_pct'] > $s['hit_max_pct']) {
    formula_fail('Acerto mínimo não pode ser maior que o máximo');
}

// Dash universal: chave => [mínimo, máximo, rótulo] (mesmos limites da zone).
$dashRanges = [
    'dash_distance' => [100, 1500, 'Dash: distância (uu)'],
    'dash_duration_ms' => [80, 1000, 'Dash: duração (ms)'],
    'dash_cooldown_ms' => [500, 120000, 'Dash: cooldown (ms)'],
    'dash_dodge_ms' => [0, 1000, 'Dash: invulnerabilidade (ms)'],
];
$dashDefaults = combat_formula_dash_defaults();
$dash = [];
foreach ($dashRanges as $key => [$min, $max, $label]) {
    $v = isset($in[$key]) ? (int)round((float)$in[$key]) : $dashDefaults[$key];
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $dash[$key] = $v;
}

// Sensação de combate (F1): tremor, hit-stop e intensidade dos VFX.
$feel = [];
foreach (combat_formula_feel_ranges() as $key => [$def, $min, $max, $label]) {
    $v = isset($in[$key]) ? (float)$in[$key] : (float)$def;
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $feel[$key] = $key === 'feel_npc_basic_shake' ? round($v, 1) : (int)round($v);
}

// Fases do golpe (F2): fila de comando e dano do básico no contato.
$strike = [];
foreach (combat_formula_strike_ranges() as $key => [$def, $min, $max, $label]) {
    $v = isset($in[$key]) ? (int)round((float)$in[$key]) : (int)$def;
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $strike[$key] = $v;
}

// Combo do básico (F3): tempo sem atacar até voltar ao golpe 1.
$combo = [];
foreach (combat_formula_combo_ranges() as $key => [$def, $min, $max, $label]) {
    $v = isset($in[$key]) ? (int)round((float)$in[$key]) : (int)$def;
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $combo[$key] = $v;
}

// Combate action (A1): compensação de latência, alvos por golpe e desenho das cápsulas.
$action = [];
foreach (combat_formula_action_ranges() as $key => [$def, $min, $max, $label]) {
    $v = isset($in[$key]) ? (int)round((float)$in[$key]) : (int)$def;
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $action[$key] = $v;
}

// Estamina e guarda (A2/A3).
$vitals = [];
foreach (combat_formula_vitals_ranges() as $key => [$def, $min, $max, $label, $isFloat]) {
    $raw = isset($in[$key]) ? (float)$in[$key] : (float)$def;
    $v = $isFloat ? round($raw, 1) : (int)round($raw);
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $vitals[$key] = $v;
}

// Posicionamento (A6): cones de frente e de costas.
$position = [];
foreach (combat_formula_position_ranges() as $key => [$def, $min, $max, $label]) {
    $v = isset($in[$key]) ? (int)round((float)$in[$key]) : (int)$def;
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $position[$key] = $v;
}
if ($position['position_front_arc_deg'] + $position['position_back_arc_deg'] > 360) {
    formula_fail('Os cones da frente e das costas juntos não podem passar de 360 graus');
}

// Equilíbrio (A7): recuperação, durações, i-frames, dano no chão e PvP.
$poise = [];
foreach (combat_formula_poise_ranges() as $key => [$def, $min, $max, $label]) {
    $v = isset($in[$key]) ? (int)round((float)$in[$key]) : (int)$def;
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $poise[$key] = $v;
}

// Esquiva perfeita (A8).
$defense = [];
foreach (combat_formula_defense_ranges() as $key => [$def, $min, $max, $label, $isFloat]) {
    $raw = isset($in[$key]) ? (float)$in[$key] : (float)$def;
    $v = $isFloat ? round($raw, 1) : (int)round($raw);
    if ($v < $min || $v > $max) {
        formula_fail("{$label}: use um valor entre {$min} e {$max}");
    }
    $defense[$key] = $v;
}

try {
    $pdo = getConnection();
    $cols = array_keys($s);
    $insertCols = implode(', ', $cols);
    $params = implode(', ', array_map(static fn($c) => ':' . $c, $cols));
    $updates = implode(', ', array_map(static fn($c) => "{$c} = VALUES({$c})", $cols));
    $stmt = $pdo->prepare(
        "INSERT INTO combat_formula_settings (id, {$insertCols}) VALUES (1, {$params})
         ON DUPLICATE KEY UPDATE {$updates}"
    );
    $stmt->execute($s);
    try {
        $dstmt = $pdo->prepare(
            'UPDATE combat_formula_settings SET dash_distance = :dash_distance, dash_duration_ms = :dash_duration_ms,
             dash_cooldown_ms = :dash_cooldown_ms, dash_dodge_ms = :dash_dodge_ms WHERE id = 1'
        );
        $dstmt->execute($dash);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        // Coluna ausente: fórmulas já gravadas; só o dash precisa do SQL.
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas salvas, mas o dash precisa do SQL '
            . 'www/umbra_api/scripts/add_combat_formula_settings_dash.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $feelSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($feel)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$feelSet} WHERE id = 1")->execute($feel);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas e dash salvos, mas a sensação de combate '
            . 'precisa do SQL www/umbra_api/scripts/add_combat_impact_feel.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $strikeSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($strike)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$strikeSet} WHERE id = 1")->execute($strike);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas e sensação salvas, mas as fases do golpe '
            . 'precisam do SQL www/umbra_api/scripts/add_strike_phases.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $comboSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($combo)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$comboSet} WHERE id = 1")->execute($combo);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas e fases do golpe salvas, mas o combo do básico '
            . 'precisa do SQL www/umbra_api/scripts/add_basic_combo.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $actionSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($action)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$actionSet} WHERE id = 1")->execute($action);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas e combo salvos, mas o combate action '
            . 'precisa do SQL www/umbra_api/scripts/add_action_combat.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $vitalsSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($vitals)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$vitalsSet} WHERE id = 1")->execute($vitals);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas e combate action salvos, mas estamina/guarda '
            . 'precisam do SQL www/umbra_api/scripts/add_action_stamina_guard.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $positionSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($position)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$positionSet} WHERE id = 1")->execute($position);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas e estamina/guarda salvas, mas o posicionamento '
            . 'precisa do SQL www/umbra_api/scripts/add_action_position_bonus.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $poiseSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($poise)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$poiseSet} WHERE id = 1")->execute($poise);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas salvas, mas o equilíbrio '
            . 'precisa do SQL www/umbra_api/scripts/add_action_poise.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    try {
        $defenseSet = implode(', ', array_map(static fn($c) => "{$c} = :{$c}", array_keys($defense)));
        $pdo->prepare("UPDATE combat_formula_settings SET {$defenseSet} WHERE id = 1")->execute($defense);
    } catch (PDOException $e) {
        if ($e->getCode() !== '42S22') {
            throw $e;
        }
        http_response_code(409);
        echo json_encode(['success' => false, 'message' => 'Fórmulas salvas, mas a esquiva perfeita '
            . 'precisa do SQL www/umbra_api/scripts/add_action_defense.sql'], JSON_UNESCAPED_UNICODE);
        exit;
    }
    auditAdminWrite('save_combat_formulas', 'crit_k=' . $s['crit_k'] . ' def_k_lvl=' . $s['defense_k_per_level']
        . ' var=' . $s['damage_variance_pct'] . ' dash=' . $dash['dash_distance'] . '/' . $dash['dash_cooldown_ms'],
        'combat_formula_settings', 1, $s + $dash + $feel);
    echo json_encode(['success' => true, 'message' => 'Fórmulas de combate salvas', 'settings' => $s + $dash + $feel],
        JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[admin/save_combat_formulas] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
