<?php
/**
 * Arena (etapas B e C): campos de arena_settings (regras, fila, rating e honra) e do molde de arena
 * (instance_templates).
 * Limites iguais aos de src/zone/ArenaRules.hpp (clampSettings). Depois de salvar: reload_arena
 * (regras) ou reload_instances (mapas), que o Manager faz sozinho.
 */

/** Modos válidos: 1 = 1x1, 3 = 3x3, 5 = 5x5. */
function arena_modes(): array
{
    return [1, 3, 5];
}

/** Campos numéricos de arena_settings: [mínimo, máximo, padrão]. */
function arena_settings_int_fields(): array
{
    return [
        'enabled' => [0, 1, 1],
        'min_level' => [1, 1000, 20],
        'wait_players_seconds' => [10, 600, 60],
        'prep_seconds' => [0, 120, 15],
        'countdown_seconds' => [0, 30, 5],
        'rounds_to_win' => [1, 10, 2],
        'round_time_seconds' => [15, 1800, 120],
        'round_end_seconds' => [1, 30, 4],
        'reset_cooldowns_each_round' => [0, 1, 1],
        'match_time_seconds' => [30, 7200, 600],
        'points_per_kill' => [0, 100, 1],
        'points_per_assist' => [0, 100, 0],
        'score_to_win' => [1, 10000, 10],
        'respawn_seconds' => [1, 120, 5],
        // add_arena_settings_respawn_protect.sql: invulnerável ao renascer (0 = desligado).
        'respawn_protect_seconds' => [0, 30, 3],
        'sudden_death_seconds' => [10, 600, 60],
        'assist_window_seconds' => [1, 60, 10],
        'result_screen_seconds' => [3, 120, 10],
        // Etapa C (create_arena_queue.sql): fila, rating e honra.
        'queue_enabled' => [0, 1, 1],
        'ready_check_seconds' => [5, 120, 20],
        'decline_penalty_seconds' => [0, 3600, 120],
        'rating_initial' => [0, 5000, 1500],
        'k_factor' => [1, 200, 32],
        'rating_window' => [0, 5000, 100],
        'rating_window_growth' => [0, 1000, 50],
        'rating_window_growth_seconds' => [5, 600, 30],
        'honor_win' => [0, 10000, 20],
        'honor_loss' => [0, 10000, 5],
        'honor_per_kill' => [0, 10000, 2],
        'honor_daily_cap' => [0, 1000000, 500],
        // Etapa D (create_arena_bots.sql): bots por modo.
        'bots_enabled' => [0, 1, 1],
        'bots_fill_after_seconds' => [0, 3600, 60],
        'rating_with_bots' => [0, 1, 0],
        'show_bot_tag' => [0, 1, 1],
        'training_enabled' => [0, 1, 1],
        // create_arena_rooms.sql: salas personalizadas (limites do que o dono escolhe).
        'rooms_enabled' => [0, 1, 1],
        'room_max_minutes' => [1, 120, 30],
        'room_max_score' => [1, 1000, 50],
        // add_arena_wagers.sql (etapa E1): aposta. Valores em ouro (BIGINT; teto 100 bi).
        'wager_enabled' => [0, 1, 0],
        'wager_min_level' => [1, 1000, 30],
        'wager_min' => [1, 100000000000, 1000],
        'wager_max' => [1, 100000000000, 1000000000],
        'wager_tax_pct' => [0, 50, 5],
        'wager_honor_mult_pct' => [0, 1000, 100],
        'wager_allow_bots' => [0, 1, 0],
        'wager_block_same_ip' => [0, 1, 1],
        // add_arena_spectators.sql (etapa E2): bilheteria e espectadores.
        'ticket_min' => [1, 100000000000, 100],
        'ticket_max' => [0, 100000000000, 10000000],
        'ticket_tax_pct' => [0, 50, 10],
        'spectator_max' => [0, 100, 20],
        // add_arena_spectate_maps.sql (fase F1): espectador em partida normal (fila e treino).
        'spectate_open' => [0, 1, 1],
        'spectate_ticket' => [0, 100000000000, 0],
    ];
}

/** Campos de lista fechada de arena_settings: [valores, padrão]. */
function arena_settings_enum_fields(): array
{
    return [
        'win_mode' => [['rounds', 'points'], 'rounds'],
        'timeout_rule' => [['hp_percent', 'draw'], 'hp_percent'],
        'tie_rule' => [['draw', 'sudden_death'], 'sudden_death'],
    ];
}

/** Rótulos pt-BR para as mensagens de erro. */
function arena_settings_label(string $field): string
{
    $labels = [
        'enabled' => 'Ativo',
        'min_level' => 'Nível mínimo',
        'wait_players_seconds' => 'Espera pelos jogadores',
        'prep_seconds' => 'Preparação',
        'countdown_seconds' => 'Contagem',
        'rounds_to_win' => 'Rodadas para vencer',
        'round_time_seconds' => 'Tempo da rodada',
        'round_end_seconds' => 'Pausa entre rodadas',
        'reset_cooldowns_each_round' => 'Zerar cooldowns por rodada',
        'match_time_seconds' => 'Tempo da partida',
        'points_per_kill' => 'Pontos por abate',
        'points_per_assist' => 'Pontos por assistência',
        'score_to_win' => 'Placar para vencer',
        'respawn_seconds' => 'Tempo de respawn',
        'respawn_protect_seconds' => 'Proteção ao renascer (s)',
        'sudden_death_seconds' => 'Morte súbita',
        'assist_window_seconds' => 'Janela de assistência',
        'result_screen_seconds' => 'Tela de resultado',
        'queue_enabled' => 'Fila ativa',
        'ready_check_seconds' => 'Tempo para aceitar',
        'decline_penalty_seconds' => 'Penalidade por recusar',
        'rating_initial' => 'Rating inicial',
        'k_factor' => 'Fator K',
        'rating_window' => 'Janela de rating',
        'rating_window_growth' => 'Abertura da janela',
        'rating_window_growth_seconds' => 'Abrir a cada (s)',
        'honor_win' => 'Honra por vitória',
        'honor_loss' => 'Honra por derrota',
        'honor_per_kill' => 'Honra por abate',
        'honor_daily_cap' => 'Teto diário de honra',
        'bots_enabled' => 'Bots ativos',
        'bots_fill_after_seconds' => 'Completar com bots após (s)',
        'rating_with_bots' => 'Rating com bots',
        'show_bot_tag' => 'Mostrar [BOT]',
        'training_enabled' => 'Treino contra bots',
        'rooms_enabled' => 'Salas personalizadas',
        'room_max_minutes' => 'Sala: tempo máximo (min)',
        'room_max_score' => 'Sala: pontos máximos',
        'wager_enabled' => 'Aposta ativa',
        'wager_min_level' => 'Aposta: nível mínimo',
        'wager_min' => 'Aposta mínima',
        'wager_max' => 'Aposta máxima',
        'wager_tax_pct' => 'Taxa da aposta (%)',
        'wager_honor_mult_pct' => 'Honra com aposta (%)',
        'wager_allow_bots' => 'Aposta com bots',
        'wager_block_same_ip' => 'Bloquear mesmo IP',
        'ticket_min' => 'Ingresso mínimo',
        'ticket_max' => 'Ingresso máximo',
        'ticket_tax_pct' => 'Taxa da bilheteria (%)',
        'spectator_max' => 'Espectadores por partida',
        'spectate_open' => 'Espectadores em partidas normais',
        'spectate_ticket' => 'Ingresso das partidas normais',
        'win_mode' => 'Modo de vitória',
        'timeout_rule' => 'Tempo esgotado (rodada)',
        'tie_rule' => 'Empate (pontos)',
    ];
    return $labels[$field] ?? $field;
}

/**
 * Normaliza uma linha de modo vinda do Manager. Lança InvalidArgumentException (pt-BR) se algo
 * estiver fora da faixa. Campo ausente = padrão.
 */
function arena_settings_normalize_row(array $in): array
{
    $mode = (int)($in['mode'] ?? 0);
    if (!in_array($mode, arena_modes(), true)) {
        throw new InvalidArgumentException('mode: use 1, 3 ou 5');
    }
    $row = ['mode' => $mode];
    foreach (arena_settings_int_fields() as $field => [$min, $max, $def]) {
        $raw = $in[$field] ?? $def;
        if (!is_numeric($raw)) {
            throw new InvalidArgumentException(arena_settings_label($field) . ': informe um número');
        }
        $v = (int)$raw;
        if ($v < $min || $v > $max) {
            throw new InvalidArgumentException(arena_settings_label($field) . ": use um valor entre {$min} e {$max}");
        }
        $row[$field] = $v;
    }
    foreach (arena_settings_enum_fields() as $field => [$values, $def]) {
        $v = strtolower(trim((string)($in[$field] ?? $def)));
        if (!in_array($v, $values, true)) {
            throw new InvalidArgumentException(arena_settings_label($field) . ': use ' . implode(' ou ', $values));
        }
        $row[$field] = $v;
    }
    if ($row['win_mode'] === 'points' && $row['points_per_kill'] === 0 && $row['points_per_assist'] === 0) {
        throw new InvalidArgumentException('Pontos: abate e assistência não podem ser 0 ao mesmo tempo');
    }
    if ($row['wager_max'] < $row['wager_min']) {
        throw new InvalidArgumentException('Aposta máxima menor que a mínima');
    }
    if ($row['ticket_max'] !== 0 && $row['ticket_max'] < $row['ticket_min']) {
        throw new InvalidArgumentException('Ingresso máximo menor que o mínimo (0 = bilheteria desligada)');
    }
    // Partida normal: grátis (0) ou dentro da bilheteria do modo.
    if ($row['spectate_ticket'] > 0) {
        if ($row['ticket_max'] === 0) {
            throw new InvalidArgumentException('Ingresso das partidas normais: a bilheteria do modo está desligada (use 0)');
        }
        if ($row['spectate_ticket'] < $row['ticket_min'] || $row['spectate_ticket'] > $row['ticket_max']) {
            throw new InvalidArgumentException(
                "Ingresso das partidas normais: use 0 (grátis) ou entre {$row['ticket_min']} e {$row['ticket_max']}"
            );
        }
    }
    return $row;
}

/**
 * Colunas de arena_settings que existem no banco (sem create_arena_queue.sql, as da etapa C faltam e
 * ficam com o padrão na leitura e fora da gravação).
 */
function arena_settings_existing_columns(PDO $pdo): array
{
    $cols = [];
    foreach ($pdo->query('SHOW COLUMNS FROM arena_settings')->fetchAll(PDO::FETCH_ASSOC) as $c) {
        $cols[(string)$c['Field']] = true;
    }
    return $cols;
}

/** True se as tabelas de bots (create_arena_bots.sql) existem. */
function arena_has_bot_tables(PDO $pdo): bool
{
    return (bool)$pdo->query("SHOW TABLES LIKE 'arena_bot_profiles'")->fetch()
        && (bool)$pdo->query("SHOW TABLES LIKE 'arena_bots'")->fetch();
}

/** True se as tabelas da fila/rating (create_arena_queue.sql) existem. */
function arena_has_queue_tables(PDO $pdo): bool
{
    return (bool)$pdo->query("SHOW TABLES LIKE 'arena_seasons'")->fetch()
        && (bool)$pdo->query("SHOW TABLES LIKE 'arena_ratings'")->fetch();
}

// ---------------- Molde de arena (instance_templates) ----------------

/** Colunas do molde de arena (add_instance_templates_arena.sql). */
function instance_template_arena_columns(): array
{
    return ['is_arena', 'arena_modes', 'team_a_spawns_json', 'team_b_spawns_json', 'spawn_radius', 'floor_z',
        'obstacles_json'];
}

/** True se instance_templates já tem as colunas de arena. */
function instance_template_has_arena_columns(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM instance_templates LIKE 'is_arena'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** Lista de pontos JSON [{x,y,z,yaw}] (ou [{x,y,r}] em obstáculos), validada e regravada limpa. */
function arena_points_json($value, string $label, bool $obstacles): ?string
{
    if (is_array($value)) {
        $list = $value;
    } else {
        $raw = trim((string)$value);
        if ($raw === '') {
            return null;
        }
        $list = json_decode($raw, true);
        if (!is_array($list)) {
            throw new InvalidArgumentException("{$label}: JSON inválido (use uma lista de pontos)");
        }
    }
    if (count($list) === 0) {
        return null;
    }
    $max = $obstacles ? 64 : 10;
    if (count($list) > $max) {
        throw new InvalidArgumentException("{$label}: no máximo {$max} pontos");
    }
    $out = [];
    foreach ($list as $i => $p) {
        $n = $i + 1;
        if (!is_array($p) || !isset($p['x'], $p['y']) || !is_numeric($p['x']) || !is_numeric($p['y'])) {
            throw new InvalidArgumentException("{$label}: ponto {$n} precisa de x e y numéricos");
        }
        $pt = ['x' => round((float)$p['x'], 1), 'y' => round((float)$p['y'], 1)];
        if ($obstacles) {
            $r = isset($p['r']) && is_numeric($p['r']) ? (float)$p['r'] : 0.0;
            if ($r <= 0 || $r > 20000) {
                throw new InvalidArgumentException("{$label}: ponto {$n} precisa de r entre 1 e 20000");
            }
            $pt['r'] = round($r, 1);
        } else {
            $pt['z'] = isset($p['z']) && is_numeric($p['z']) ? round((float)$p['z'], 1) : 0.0;
            $pt['yaw'] = isset($p['yaw']) && is_numeric($p['yaw']) ? round((float)$p['yaw'], 1) : 0.0;
        }
        foreach ($pt as $k => $v) {
            if (abs($v) > 1000000) {
                throw new InvalidArgumentException("{$label}: ponto {$n} fora de ±1.000.000 em {$k}");
            }
        }
        $out[] = $pt;
    }
    return json_encode($out, JSON_UNESCAPED_UNICODE);
}

/** Colunas da arquibancada no molde (add_arena_spectators.sql, etapa E2). */
function instance_template_spectator_columns(): array
{
    return ['spectator_spawns_json', 'spectator_radius'];
}

/** True se instance_templates já tem as colunas da arquibancada. */
function instance_template_has_spectator_columns(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM instance_templates LIKE 'spectator_spawns_json'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** Colunas do catálogo de mapas no molde (add_arena_spectate_maps.sql, fase F3). */
function instance_template_map_columns(): array
{
    return ['arena_display_name', 'arena_thumb_path', 'arena_in_rotation'];
}

/** True se instance_templates já tem as colunas do catálogo de mapas. */
function instance_template_has_map_columns(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM instance_templates LIKE 'arena_in_rotation'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** Normaliza um campo de arena do molde; lança InvalidArgumentException (pt-BR) se inválido. */
function instance_template_normalize_arena_field(string $field, $value)
{
    switch ($field) {
        case 'is_arena':
            return ((int)$value) !== 0 ? 1 : 0;
        case 'arena_modes':
            $modes = [];
            foreach (preg_split('/[^0-9]+/', (string)$value) as $part) {
                if ($part === '') {
                    continue;
                }
                $m = (int)$part;
                if (!in_array($m, arena_modes(), true)) {
                    throw new InvalidArgumentException('arena_modes: use 1, 3 e/ou 5 (ex.: 1,3)');
                }
                $modes[$m] = true;
            }
            if (empty($modes)) {
                return '1,3,5';
            }
            $keys = array_keys($modes);
            sort($keys);
            return implode(',', $keys);
        case 'team_a_spawns_json':
            return arena_points_json($value, 'Spawns do time A', false);
        case 'team_b_spawns_json':
            return arena_points_json($value, 'Spawns do time B', false);
        case 'obstacles_json':
            return arena_points_json($value, 'Obstáculos', true);
        case 'spectator_spawns_json':
            return arena_points_json($value, 'Arquibancada', false);
        case 'arena_display_name':
            $v = trim((string)$value);
            if (mb_strlen($v) > 64) {
                throw new InvalidArgumentException('Nome do mapa na arena: no máximo 64 caracteres');
            }
            return $v;
        case 'arena_thumb_path':
            $v = trim((string)$value);
            if ($v !== '' && (strpos($v, '/Game/') !== 0 || strlen($v) > 255)) {
                throw new InvalidArgumentException('Imagem do mapa: use um caminho /Game/...Asset.Asset (até 255)');
            }
            return $v;
        case 'arena_in_rotation':
            return ((int)$value) !== 0 ? 1 : 0;
        case 'spectator_radius':
            $v = (float)$value;
            if ($v < 200 || $v > 20000) {
                throw new InvalidArgumentException('spectator_radius: use um valor entre 200 e 20000');
            }
            return $v;
        case 'spawn_radius':
            $v = (float)$value;
            if ($v < 100 || $v > 20000) {
                throw new InvalidArgumentException('spawn_radius: use um valor entre 100 e 20000');
            }
            return $v;
        case 'floor_z':
            $v = (float)$value;
            if (abs($v) > 1000000) {
                throw new InvalidArgumentException('floor_z: fique dentro de ±1.000.000');
            }
            return $v;
    }
    throw new InvalidArgumentException("Campo desconhecido: {$field}");
}

// ---------------- Perfis de bot (etapa D3) ----------------

/** Campos numéricos de arena_bot_profiles: [mínimo, máximo, padrão]. Iguais ao clamp do BotService. */
function arena_bot_profile_int_fields(): array
{
    return [
        'class_id' => [1, 255, 1],
        'enabled' => [0, 1, 1],
        'fixed_level' => [1, 200, 20],
        'level_offset' => [-100, 100, 0],
        'stat_str' => [0, 100, 0],
        'stat_dex' => [0, 100, 0],
        'stat_int' => [0, 100, 0],
        'stat_vit' => [0, 100, 0],
        'stat_luck' => [0, 100, 0],
        'reaction_ms' => [50, 3000, 400],
        'aim_error_uu' => [0, 600, 60],
        'preferred_range' => [0, 5000, 0],
        'heal_ally_below_pct' => [0, 100, 50],
    ];
}

/** Campos decimais: [mínimo, máximo, padrão, casas]. */
function arena_bot_profile_float_fields(): array
{
    return [
        'aim_error_deg' => [0.0, 45.0, 9.0, 2],
        'dodge_chance' => [0.0, 1.0, 0.35, 3],
        'skill_usage_rate' => [0.0, 1.0, 0.8, 3],
        'focus_discipline' => [0.0, 1.0, 0.6, 3],
    ];
}

/**
 * A12 (add_arena_bot_guard.sql): guarda e parry no combate action. [mínimo, máximo, padrão, casas].
 * Gravados/lidos só se as colunas existirem (arena_bot_has_guard_cols).
 */
function arena_bot_profile_guard_fields(): array
{
    return [
        'guard_chance' => [0.0, 1.0, 0.4, 3],
        'parry_chance' => [0.0, 1.0, 0.2, 3],
    ];
}

/** True se arena_bot_profiles.guard_chance/parry_chance existem (add_arena_bot_guard.sql). */
function arena_bot_has_guard_cols(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM arena_bot_profiles LIKE 'parry_chance'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** Campos de lista fechada: [valores, padrão]. */
function arena_bot_profile_enum_fields(): array
{
    return [
        'difficulty' => [['easy', 'normal', 'hard', 'custom'], 'normal'],
        'level_mode' => [['mirror', 'fixed'], 'mirror'],
        'target_policy' => [['nearest', 'lowest_hp', 'healer_first', 'threat'], 'nearest'],
        'role' => [['auto', 'melee', 'ranged', 'support'], 'auto'],
    ];
}

/** Campos numéricos da regra de skill: [mínimo, máximo, padrão]. */
function arena_bot_rule_int_fields(): array
{
    return [
        'priority' => [0, 65535, 100],
        'skill_id' => [1, 2147483647, 0],
        'skill_rank' => [0, 255, 0],
        'min_level' => [0, 1000, 0],
        'cond_target_hp_below' => [0, 100, 0],
        'cond_self_hp_below' => [0, 100, 0],
        'cond_ally_hp_below' => [0, 100, 0],
        'cond_enemies_in_radius' => [0, 10, 0],
        'cond_radius' => [0, 10000, 0],
        'cond_target_casting' => [0, 1, 0],
        'enabled' => [0, 1, 1],
    ];
}

/** Lê um inteiro na faixa; lança InvalidArgumentException com o rótulo. */
function arena_bot_int($raw, string $label, int $min, int $max): int
{
    if (!is_numeric($raw)) {
        throw new InvalidArgumentException("{$label}: informe um número");
    }
    $v = (int)$raw;
    if ($v < $min || $v > $max) {
        throw new InvalidArgumentException("{$label}: use um valor entre {$min} e {$max}");
    }
    return $v;
}

/**
 * Normaliza o perfil vindo do Manager (sem kits/regras). Campo ausente = padrão.
 * name: 1-50 caracteres; name_pattern: até 17 letras/números (o sufixo NN é somado ao gerar).
 */
function arena_bot_normalize_profile(array $in): array
{
    $name = trim((string)($in['name'] ?? ''));
    if ($name === '' || mb_strlen($name) > 50) {
        throw new InvalidArgumentException('Nome do perfil: de 1 a 50 caracteres');
    }
    $pattern = trim((string)($in['name_pattern'] ?? ''));
    if ($pattern !== '' && !preg_match('/^[A-Za-z0-9]{1,17}$/', $pattern)) {
        throw new InvalidArgumentException('Prefixo do nome: até 17 letras/números, sem espaço');
    }
    $row = ['name' => $name, 'name_pattern' => $pattern];
    foreach (arena_bot_profile_int_fields() as $f => [$min, $max, $def]) {
        $row[$f] = arena_bot_int($in[$f] ?? $def, $f, $min, $max);
    }
    foreach (arena_bot_profile_float_fields() + arena_bot_profile_guard_fields() as $f => [$min, $max, $def, $dec]) {
        $raw = $in[$f] ?? $def;
        if (!is_numeric($raw)) {
            throw new InvalidArgumentException("{$f}: informe um número");
        }
        $v = round((float)$raw, $dec);
        if ($v < $min || $v > $max) {
            throw new InvalidArgumentException("{$f}: use um valor entre {$min} e {$max}");
        }
        $row[$f] = $v;
    }
    foreach (arena_bot_profile_enum_fields() as $f => [$values, $def]) {
        $v = strtolower(trim((string)($in[$f] ?? $def)));
        if (!in_array($v, $values, true)) {
            throw new InvalidArgumentException("{$f}: use " . implode(', ', $values));
        }
        $row[$f] = $v;
    }
    // Grupo (add_arena_bot_groups.sql): '' = normal, 'elite' = Elite. Gravado só se a coluna existir.
    $tag = strtolower(trim((string)($in['pool_tag'] ?? '')));
    if (!in_array($tag, arena_bot_pool_tags(), true)) {
        throw new InvalidArgumentException('Grupo: use vazio (normal) ou elite');
    }
    $row['pool_tag'] = $tag;
    return $row;
}

/** Grupos de bot aceitos em arena_bot_profiles.pool_tag ('' = normal). */
function arena_bot_pool_tags(): array
{
    return ['', 'elite'];
}

/** True se arena_bot_profiles.pool_tag existe (add_arena_bot_groups.sql). */
function arena_bot_has_pool_tag(PDO $pdo): bool
{
    static $has = null;
    if ($has === null) {
        $stmt = $pdo->query("SHOW COLUMNS FROM arena_bot_profiles LIKE 'pool_tag'");
        $has = $stmt && $stmt->fetch() !== false;
    }
    return $has;
}

/** Normaliza a lista de kits: [{level_min, level_max, item_template_id, refine_level}], até 64. */
function arena_bot_normalize_kits($list): array
{
    if (!is_array($list)) {
        return [];
    }
    if (count($list) > 64) {
        throw new InvalidArgumentException('Kit: no máximo 64 itens por perfil');
    }
    $out = [];
    $seen = [];
    foreach (array_values($list) as $i => $k) {
        $n = $i + 1;
        if (!is_array($k)) {
            throw new InvalidArgumentException("Kit {$n}: item inválido");
        }
        $min = arena_bot_int($k['level_min'] ?? 1, "Kit {$n} nível mín.", 1, 1000);
        $max = arena_bot_int($k['level_max'] ?? 999, "Kit {$n} nível máx.", 1, 1000);
        if ($max < $min) {
            throw new InvalidArgumentException("Kit {$n}: nível máx. menor que o mínimo");
        }
        $item = arena_bot_int($k['item_template_id'] ?? 0, "Kit {$n} item", 1, 2147483647);
        $refine = arena_bot_int($k['refine_level'] ?? 0, "Kit {$n} refino", 0, 12);
        $key = "{$min}-{$max}-{$item}";
        if (isset($seen[$key])) {
            throw new InvalidArgumentException("Kit {$n}: item {$item} repetido na faixa {$min}-{$max}");
        }
        $seen[$key] = true;
        $out[] = ['level_min' => $min, 'level_max' => $max, 'item_template_id' => $item, 'refine_level' => $refine];
    }
    return $out;
}

/** Normaliza as regras de skill, até 32. */
function arena_bot_normalize_rules($list): array
{
    if (!is_array($list)) {
        return [];
    }
    if (count($list) > 32) {
        throw new InvalidArgumentException('Regras: no máximo 32 por perfil');
    }
    $out = [];
    foreach (array_values($list) as $i => $r) {
        $n = $i + 1;
        if (!is_array($r)) {
            throw new InvalidArgumentException("Regra {$n}: inválida");
        }
        $row = [];
        foreach (arena_bot_rule_int_fields() as $f => [$min, $max, $def]) {
            $row[$f] = arena_bot_int($r[$f] ?? $def, "Regra {$n} {$f}", $min, $max);
        }
        $buff = trim((string)($r['not_if_target_has_buff'] ?? ''));
        if (mb_strlen($buff) > 50) {
            throw new InvalidArgumentException("Regra {$n}: efeito com mais de 50 caracteres");
        }
        $row['not_if_target_has_buff'] = $buff;
        $out[] = $row;
    }
    return $out;
}
