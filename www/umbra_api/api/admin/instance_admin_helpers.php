<?php
/**
 * Instâncias (etapa 4): campos editáveis de instance_templates e colunas novas de npc_instances.
 * Depois de salvar: admin TCP reload_instances (o Manager faz sozinho).
 */

function instance_template_columns(): array
{
    $cols = [
        'code', 'name', 'description', 'zone_id', 'map_path', 'origin_x', 'origin_y', 'origin_z', 'slot_spacing',
        'entry_x', 'entry_y', 'entry_z', 'entry_yaw', 'min_level', 'max_players', 'party_required',
        'time_limit_minutes', 'empty_close_seconds', 'max_copies', 'is_active',
    ];
    return array_merge($cols, instance_template_dungeon_columns());
}

/** Etapa 5 (add_dungeons.sql): regras de dungeon do molde. */
function instance_template_dungeon_columns(): array
{
    return ['is_dungeon', 'completion_mode', 'reward_exp', 'reward_gold', 'lockout_reset', 'completion_close_seconds'];
}

/** True se instance_templates já tem as colunas de dungeon. */
function instance_template_has_dungeon_columns(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM instance_templates LIKE 'is_dungeon'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** True se instance_templates já tem party_hp_scale (add_instance_templates_party_hp_scale.sql). */
function instance_template_has_party_hp_scale(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM instance_templates LIKE 'party_hp_scale'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/**
 * Vida dos inimigos pelo tamanho do grupo: multiplicadores separados por vírgula, um por jogador
 * (ex.: "1.0,1.7,2.3,2.8,3.2"). Vazio = sem escala. Até 20 valores, cada um entre 0,1 e 20.
 */
function instance_template_party_hp_scale($value): string
{
    $v = str_replace(' ', '', trim((string)$value));
    if ($v === '') {
        return '';
    }
    $parts = explode(',', $v);
    if (count($parts) > 20 || mb_strlen($v) > 64) {
        throw new InvalidArgumentException('party_hp_scale: até 20 valores (64 caracteres)');
    }
    $out = [];
    foreach ($parts as $p) {
        if (!preg_match('/^\d+(\.\d+)?$/', $p) || (float)$p < 0.1 || (float)$p > 20) {
            throw new InvalidArgumentException('party_hp_scale: use números de 0.1 a 20 separados por vírgula');
        }
        $out[] = $p;
    }
    return implode(',', $out);
}

/** True se instance_templates já tem o céu por instância (add_instance_templates_sky.sql). */
function instance_template_has_sky_columns(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM instance_templates LIKE 'sky_mesh_path'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** Colunas do céu por instância (mesh, material, escala e altura), repassadas pela zone no 135. */
function instance_template_sky_columns(): array
{
    return ['sky_mesh_path', 'sky_material_path', 'sky_scale', 'sky_offset_z'];
}

/**
 * Normaliza um campo do céu. Paths: vazio = NULL (mesh: céu do mundo; material: o da mesh),
 * 'none' (só na mesh) = sem esfera, ou '/Game/...'. Escala 0 a 100000 (0 = padrão 100). Altura em uu.
 */
function instance_template_normalize_sky_field(string $field, $value)
{
    if ($field === 'sky_mesh_path' || $field === 'sky_material_path') {
        $v = trim((string)$value);
        if ($v === '') {
            return null;
        }
        if ($field === 'sky_mesh_path' && strtolower($v) === 'none') {
            return 'none';
        }
        if (mb_strlen($v) > 255 || !preg_match('#^/Game/[A-Za-z0-9_./\-]+$#', $v)) {
            throw new InvalidArgumentException($field . ': use um path /Game/... (ou vazio' .
                ($field === 'sky_mesh_path' ? ', ou none' : '') . ')');
        }
        return $v;
    }
    if ($field === 'sky_scale') {
        if ($value === null || $value === '') {
            return null;
        }
        $f = (float)$value;
        if ($f < 0 || $f > 100000) {
            throw new InvalidArgumentException('sky_scale: de 0 a 100000 (0 = padrão 100)');
        }
        return $f;
    }
    if ($value === null || $value === '') {
        return null;
    }
    return max(-1000000.0, min(1000000.0, (float)$value));
}

/** True se npc_instances já tem dungeon_role. */
function npc_instance_has_dungeon_role(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM npc_instances LIKE 'dungeon_role'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** True se npc_instances já tem is_arena_master (arena etapa C, add_npc_arena_master.sql). */
function npc_instance_has_arena_master(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM npc_instances LIKE 'is_arena_master'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** True se npc_instances já tem pack_group (E5, add_npc_instances_pack_group.sql). */
function npc_instance_has_pack_group(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM npc_instances LIKE 'pack_group'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** E5: grupo do pack. '' = NULL (sem pack); letras, números e _ (até 32). */
function npc_instance_pack_group($value): ?string
{
    $v = trim((string)$value);
    if ($v === '') {
        return null;
    }
    if (!preg_match('/^[A-Za-z0-9_]{1,32}$/', $v)) {
        throw new InvalidArgumentException('pack_group: use letras, números e _ (até 32 caracteres)');
    }
    return $v;
}

/** '' / 'none' = NULL (inimigo comum); trash, boss, final_boss. */
function npc_instance_dungeon_role($value): ?string
{
    $v = strtolower(trim((string)$value));
    if ($v === '' || $v === 'none' || $v === 'null') {
        return null;
    }
    if (!in_array($v, ['trash', 'boss', 'final_boss'], true)) {
        throw new InvalidArgumentException('dungeon_role: use trash, boss, final_boss ou vazio');
    }
    return $v;
}

/** Normaliza um campo; lança InvalidArgumentException (pt-BR) se inválido. */
function instance_template_normalize_field(string $field, $value)
{
    switch ($field) {
        case 'code':
            $v = strtoupper(trim((string)$value));
            if (!preg_match('/^[A-Z0-9_]{2,64}$/', $v)) {
                throw new InvalidArgumentException('code: use 2-64 letras maiúsculas, números ou _');
            }
            return $v;
        case 'name':
            $v = trim((string)$value);
            if ($v === '' || mb_strlen($v) > 120) {
                throw new InvalidArgumentException('name: obrigatório, até 120 caracteres');
            }
            return $v;
        case 'description':
            return mb_substr(trim((string)$value), 0, 500);
        case 'map_path':
            $v = trim((string)$value);
            // Soft path completo do level: /Game/.../Lvl_X.Lvl_X
            if (!preg_match('#^/Game/[A-Za-z0-9_/\-]+\.[A-Za-z0-9_\-]+$#', $v) || mb_strlen($v) > 255) {
                throw new InvalidArgumentException('map_path: use o soft path do level, ex.: /Game/Maps/Instances/Lvl_X.Lvl_X');
            }
            return $v;
        case 'origin_x':
        case 'origin_y':
        case 'origin_z':
            $v = (float)$value;
            if (abs($v) > 1000000) {
                throw new InvalidArgumentException("{$field}: fique dentro de ±1.000.000");
            }
            return $v;
        case 'slot_spacing':
            $v = (float)$value;
            return $v < 30000 ? 150000.0 : min($v, 1000000.0);
        case 'entry_x':
        case 'entry_y':
        case 'entry_z':
        case 'entry_yaw':
            return (float)$value;
        case 'zone_id':
            return max(0, (int)$value);
        case 'min_level':
            return max(1, (int)$value);
        case 'max_players':
            $v = (int)$value;
            return $v <= 0 ? 5 : min(40, $v);
        case 'party_required':
        case 'is_active':
            return ((int)$value) !== 0 ? 1 : 0;
        case 'time_limit_minutes':
            return max(0, min(1440, (int)$value));
        case 'empty_close_seconds':
            $v = (int)$value;
            return $v < 10 ? 120 : min(3600, $v);
        case 'max_copies':
            $v = (int)$value;
            return $v <= 0 ? 12 : min(200, $v);
        case 'is_dungeon':
            return ((int)$value) !== 0 ? 1 : 0;
        case 'completion_mode':
            $v = strtolower(trim((string)$value));
            if (!in_array($v, ['final_boss', 'all_bosses'], true)) {
                throw new InvalidArgumentException('completion_mode: final_boss ou all_bosses');
            }
            return $v;
        case 'reward_exp':
        case 'reward_gold':
            return max(0, (int)$value);
        case 'lockout_reset':
            $v = strtolower(trim((string)$value));
            if (!in_array($v, ['none', 'daily', 'weekly'], true)) {
                throw new InvalidArgumentException('lockout_reset: none, daily ou weekly');
            }
            return $v;
        case 'completion_close_seconds':
            $v = (int)$value;
            return $v < 10 ? 300 : min(3600, $v);
    }
    throw new InvalidArgumentException("Campo desconhecido: {$field}");
}

/** True se npc_instances já tem instance_template_id/portal_instance_template_id (create_instances.sql). */
function npc_instance_has_instance_columns(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM npc_instances LIKE 'portal_instance_template_id'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** 0/vazio = NULL (mundo aberto / não é portal). */
function npc_instance_template_ref($value): ?int
{
    $v = (int)$value;
    return $v > 0 ? $v : null;
}
