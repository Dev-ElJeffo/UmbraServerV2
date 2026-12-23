<?php
/**
 * Mecânicas de chefe por fase (E6b, npc_boss_phase_mechanics, create_npc_boss_mechanics.sql).
 * As faixas são as mesmas do clampMechanic da zone (src/zone/BossMechanicRules.hpp).
 * Usado por get_boss_config.php e save_boss_config.php. Depois de salvar: reload_boss_configs.
 */

/** Campo numérico => [mínimo, máximo, padrão, tipo ('i' inteiro, 'f' decimal)]. */
function boss_mechanic_fields(): array
{
    return [
        'pattern' => [1, 6, 1, 'i'],
        'skill_rank' => [1, 255, 1, 'i'],
        'trigger_mode' => [0, 2, 0, 'i'],
        'interval_ms' => [3000, 600000, 20000, 'i'],
        'first_delay_ms' => [0, 600000, 5000, 'i'],
        'trigger_hp_pct' => [0, 99, 0, 'i'],
        'telegraph_ms' => [300, 10000, 1500, 'i'],
        'waves' => [1, 20, 1, 'i'],
        'wave_interval_ms' => [200, 10000, 1000, 'i'],
        'wave_step' => [-3000, 3000, 0, 'f'],
        'count' => [0, 32, 0, 'i'],
        'radius' => [50, 3000, 300, 'f'],
        'inner_radius' => [0, 2950, 0, 'f'],
        'length' => [100, 5000, 1200, 'f'],
        'width' => [50, 2000, 200, 'f'],
        'angle_deg' => [10, 360, 60, 'f'],
        'area_radius' => [200, 6000, 1500, 'f'],
        'flags' => [0, 3, 0, 'i'],
    ];
}

/** Colunas na ordem do INSERT/SELECT (sem mechanic_id e phase_id). */
function boss_mechanic_columns(): array
{
    return array_merge(['mechanic_order', 'name', 'npc_skill_id'], array_keys(boss_mechanic_fields()),
        ['announce_text', 'hit_vfx_path']);
}

/** True se a tabela npc_boss_phase_mechanics existe. */
function boss_has_mechanics_table(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW TABLES LIKE 'npc_boss_phase_mechanics'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** Linha do banco -> JSON tipado. */
function boss_mechanic_row_out(array $r): array
{
    $out = [
        'mechanic_order' => (int)$r['mechanic_order'],
        'name' => (string)$r['name'],
        'npc_skill_id' => (int)$r['npc_skill_id'],
        'skill_name' => (string)($r['skill_name'] ?? ''),
    ];
    foreach (boss_mechanic_fields() as $k => [$min, $max, $def, $type]) {
        $out[$k] = $type === 'f' ? (float)$r[$k] : (int)$r[$k];
    }
    $out['announce_text'] = (string)$r['announce_text'];
    $out['hit_vfx_path'] = (string)$r['hit_vfx_path'];
    return $out;
}

/**
 * Valida uma mecânica do body. Retorna [linha normalizada, erro]. Linha null + erro vazio = ignorar
 * (sem skill). $label entra na mensagem de erro.
 */
function boss_mechanic_normalize(array $m, int $order, string $label): array
{
    $skillId = (int)($m['npc_skill_id'] ?? 0);
    if ($skillId <= 0) {
        return [null, ''];
    }
    $row = [
        'mechanic_order' => $order,
        'name' => mb_substr(trim((string)($m['name'] ?? '')), 0, 64),
        'npc_skill_id' => $skillId,
    ];
    foreach (boss_mechanic_fields() as $k => [$min, $max, $def, $type]) {
        $v = array_key_exists($k, $m) ? $m[$k] : $def;
        $v = $type === 'f' ? (float)$v : (int)$v;
        $row[$k] = max($min, min($max, $v));
    }
    if ($row['trigger_mode'] === 2 && $row['trigger_hp_pct'] < 1) {
        return [null, "{$label}: gatilho por vida precisa de vida entre 1 e 99%"];
    }
    if ($row['inner_radius'] > $row['radius'] - 50) {
        $row['inner_radius'] = max(0.0, $row['radius'] - 50);
    }
    $announce = mb_substr(trim((string)($m['announce_text'] ?? '')), 0, 200);
    $vfx = trim((string)($m['hit_vfx_path'] ?? ''));
    if ($vfx !== '' && (!preg_match('#^/Game/[A-Za-z0-9_/\-]+\.[A-Za-z0-9_\-]+$#', $vfx) || mb_strlen($vfx) > 255)) {
        return [null, "{$label}: VFX do acerto precisa do soft path completo (/Game/.../Asset.Asset)"];
    }
    $row['announce_text'] = $announce;
    $row['hit_vfx_path'] = $vfx;
    return [$row, ''];
}
