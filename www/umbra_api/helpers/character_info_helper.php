<?php
/**
 * Helper para montar o payload "character" usado por get_character_info e get_public_info.
 * Retorna a mesma estrutura em ambos os casos para o cliente UE parsear igual.
 *
 * @param PDO $pdo
 * @param int $player_id
 * @param array $options ['create_stat_points_if_missing' => bool] Se true, insere linha em player_stat_points quando não existir (apenas para próprio personagem).
 * @return array|null Array 'character' ou null se jogador não existir.
 */
require_once __DIR__ . '/stat_key_mapping.php';
require_once __DIR__ . '/combat_formula_helper.php';
require_once __DIR__ . '/enchant_helper.php';
require_once __DIR__ . '/item_visual_helper.php';
require_once __DIR__ . '/item_weapon_class_helper.php';

/**
 * Lista passivas aprendidas e se health_below_percent está ativa (debug).
 *
 * @return array<int, array<string, mixed>>
 */
function collect_passive_debug(PDO $pdo, int $player_id, int $health_pct): array
{
    $passives = [];
    $passive_stmt = $pdo->prepare("
        SELECT s.skill_id, s.skill_name, s.effects_json
        FROM player_skills ps
        INNER JOIN skills s ON ps.skill_id = s.skill_id
        WHERE ps.player_id = :player_id AND s.type_id = 2
    ");
    $passive_stmt->execute(['player_id' => $player_id]);
    while ($prow = $passive_stmt->fetch(PDO::FETCH_ASSOC)) {
        $effects_raw = (string)($prow['effects_json'] ?? '');
        if ($effects_raw === '' || $effects_raw === 'null') {
            continue;
        }
        $effects = json_decode($effects_raw, true);
        if (!is_array($effects)) {
            continue;
        }
        foreach ($effects as $item) {
            if (!is_array($item)) {
                continue;
            }
            $cond = $item['conditions_json'] ?? [];
            if (!is_array($cond)) {
                continue;
            }
            $threshold = (int)($cond['health_below_percent'] ?? 0);
            if ($threshold <= 0) {
                continue;
            }
            $passives[] = [
                'skill_id' => (int)$prow['skill_id'],
                'skill_name' => (string)($prow['skill_name'] ?? ''),
                'condition' => 'health_below_percent:' . $threshold,
                'condition_met' => $health_pct < $threshold,
                'health_percent' => $health_pct,
                'target_stat' => (string)($item['target_stat'] ?? ''),
                'value_flat' => (int)($item['value_flat'] ?? $item['value'] ?? 0),
                'value_percent' => (int)($item['value_percent'] ?? 0),
            ];
        }
    }
    return $passives;
}

/**
 * Bônus de conjunto ativos para os itens equipados (espelha ItemSetRules::activeBonuses da zone).
 * Cada item conta uma vez por conjunto. Só os atributos: efeito ativado é da zone.
 *
 * @param int[] $item_template_ids
 * @return array{flat: array<string,int>[], percent: array<string,int>[]}
 */
function load_active_item_set_bonuses(PDO $pdo, array $item_template_ids): array
{
    $result = ['flat' => [], 'percent' => []];
    $ids = array_values(array_unique(array_filter(array_map('intval', $item_template_ids), static fn($v) => $v > 0)));
    if ($ids === []) {
        return $result;
    }
    try {
        $marks = implode(',', array_fill(0, count($ids), '?'));
        $stmt = $pdo->prepare("
            SELECT b.stats_json, b.stats_percent_json
            FROM (
                SELECT i.set_id, COUNT(DISTINCT i.item_template_id) AS pieces
                FROM item_set_items i
                INNER JOIN item_sets s ON s.set_id = i.set_id AND s.is_active = 1
                WHERE i.item_template_id IN ({$marks})
                GROUP BY i.set_id
            ) e
            INNER JOIN item_set_bonuses b
                ON b.set_id = e.set_id AND b.is_active = 1 AND b.pieces_required <= e.pieces
            ORDER BY b.set_id, b.pieces_required, b.bonus_id
        ");
        $stmt->execute($ids);
        while ($row = $stmt->fetch(PDO::FETCH_ASSOC)) {
            foreach (['flat' => 'stats_json', 'percent' => 'stats_percent_json'] as $kind => $col) {
                $decoded = json_decode((string)($row[$col] ?? ''), true);
                if (is_array($decoded) && $decoded !== []) {
                    $result[$kind][] = canonicalize_stat_map($decoded);
                }
            }
        }
    } catch (PDOException $e) {
        // Sem as tabelas (add_item_sets.sql não rodou) o personagem segue sem bônus de conjunto.
        if ($e->getCode() !== '42S02') {
            error_log('[character_info/item_sets] ' . $e->getMessage());
        }
    }
    return $result;
}

/**
 * % de HP e MP máximo do refino (refinement_config.hp_bonus_pct / mp_bonus_pct): cada item equipado
 * soma a % do próprio nível. Em centésimos, como na zone (CharacterStateLoader), para dar o mesmo número.
 *
 * @param array<int, int> $refinement_levels nível de cada item equipado
 * @return array{hp: int, mp: int}
 */
function load_refinement_vital_bonus(PDO $pdo, array $refinement_levels): array
{
    $total = ['hp' => 0, 'mp' => 0];
    $refinement_levels = array_filter(array_map('intval', $refinement_levels), static fn($l) => $l > 0);
    if ($refinement_levels === []) {
        return $total;
    }
    try {
        $rows = $pdo->query('SELECT refinement_level, hp_bonus_pct, mp_bonus_pct FROM refinement_config')
            ->fetchAll(PDO::FETCH_ASSOC);
    } catch (PDOException $e) {
        return $total; // add_refinement_config_hp_mp.sql ainda não rodou
    }
    $by_level = array_column($rows, null, 'refinement_level');
    foreach ($refinement_levels as $refinement_level) {
        $row = $by_level[$refinement_level] ?? null;
        if ($row !== null) {
            $total['hp'] += (int)round((float)$row['hp_bonus_pct'] * 100);
            $total['mp'] += (int)round((float)$row['mp_bonus_pct'] * 100);
        }
    }
    return $total;
}

function get_character_info_data(PDO $pdo, int $player_id, array $options = []): ?array
{
    $create_stat_points_if_missing = $options['create_stat_points_if_missing'] ?? false;
    $include_debug = !empty($options['include_debug']);

    // 1. Buscar informações básicas do personagem
    // Cor do cabelo/pele (add_players_hair_color_skin_tone.sql); sem a migration volta 0 = padrão do modelo.
    static $colorCols = null;
    if ($colorCols === null) {
        $colorCols = $pdo->query("SHOW COLUMNS FROM players LIKE 'skin_tone'")->fetch()
            ? 'p.hair_color, p.skin_tone' : '0 AS hair_color, 0 AS skin_tone';
    }
    $player_query = "SELECT 
                        p.id,
                        p.account_id,
                        p.character_name,
                        p.level,
                        p.experience,
                        p.current_zone,
                        p.pos_x,
                        p.pos_y,
                        p.pos_z,
                        p.health,
                        p.max_health,
                        p.mana,
                        p.max_mana,
                        p.stamina,
                        p.max_stamina,
                        p.strength,
                        p.dexterity,
                        p.intelligence,
                        p.vitality,
                        COALESCE(p.luck, 10) as luck,
                        p.class_id,
                        COALESCE(p.hair, 0) as hair,
                        COALESCE(p.head, 0) as head,
                        " . $colorCols . ",
                        p.faction_id,
                        p.current_guild_id,
                        p.equipped_title_id,
                        p.selected_class,
                        p.pvp,
                        p.chaos,
                        p.honor,
                        p.created_at,
                        p.last_played_at,
                        c.class_name,
                        c.base_strength,
                        c.base_dexterity,
                        c.base_intelligence,
                        c.base_vitality,
                        c.base_luck,
                        c.base_health,
                        c.base_mana,
                        c.base_stamina,
                        c.base_physical_attack,
                        c.base_magic_attack,
                        c.base_physical_defense,
                        c.base_magic_defense,
                        c.base_accuracy,
                        c.base_dodge,
                        c.base_critical,
                        c.base_movement,
                        c.base_critical_resistance,
                        c.base_double_attack_resistance,
                        c.base_double_attack_rate,
                        f.faction_name,
                        g.guild_name,
                        t.title_name
                    FROM players p
                    LEFT JOIN classes c ON p.class_id = c.class_id
                    LEFT JOIN factions f ON p.faction_id = f.faction_id
                    LEFT JOIN guilds g ON p.current_guild_id = g.guild_id
                    LEFT JOIN titles t ON p.equipped_title_id = t.title_id
                    WHERE p.id = :player_id";
    $player_stmt = $pdo->prepare($player_query);
    $player_stmt->execute(['player_id' => $player_id]);
    $player = $player_stmt->fetch(PDO::FETCH_ASSOC);

    if (!$player) {
        return null;
    }

    // 2. Buscar pontos de atributos não distribuídos
    $stat_points_query = "SELECT 
                            unspent_points,
                            strength_points,
                            dexterity_points,
                            intelligence_points,
                            vitality_points,
                            luck_points
                          FROM player_stat_points
                          WHERE player_id = :player_id";
    $stat_points_stmt = $pdo->prepare($stat_points_query);
    $stat_points_stmt->execute(['player_id' => $player_id]);
    $stat_points = $stat_points_stmt->fetch(PDO::FETCH_ASSOC);

    if (!$stat_points) {
        if ($create_stat_points_if_missing) {
            $insert_stat_points = $pdo->prepare("
                INSERT INTO player_stat_points 
                (player_id, unspent_points, strength_points, dexterity_points, 
                 intelligence_points, vitality_points, luck_points)
                VALUES (:player_id, 0, 0, 0, 0, 0, 0)
            ");
            $insert_stat_points->execute(['player_id' => $player_id]);
        }
        $stat_points = [
            'unspent_points' => 0,
            'strength_points' => 0,
            'dexterity_points' => 0,
            'intelligence_points' => 0,
            'vitality_points' => 0,
            'luck_points' => 0
        ];
    }

    // 3. Buscar todos os itens equipados
    $hasItemSkmPath = false;
    try {
        $chkSkm = $pdo->query("SHOW COLUMNS FROM item_templates LIKE 'skeletal_mesh_path'");
        $hasItemSkmPath = $chkSkm && $chkSkm->rowCount() > 0;
    } catch (Exception $e) {
        $hasItemSkmPath = false;
    }
    $hasVisualJson = item_templates_has_visual_meshes_json($pdo);
    $skmCol = $hasItemSkmPath ? "it.skeletal_mesh_path," : "";
    $visualJsonCol = $hasVisualJson ? "it.visual_meshes_json," : "";
    $allowedSelect = item_templates_allowed_class_select_sql($pdo, 'it');

    $equipped_query = "SELECT 
                        pi.inventory_id,
                        pi.item_template_id,
                        pi.quantity,
                        pi.durability,
                        pi.custom_properties,
                        pi.refinement_level,
                        pi.refinement_bonus_stats,
                        pi.enchantments_json,
                        it.item_name,
                        it.item_description,
                        it.item_type,
                        it.item_subtype,
                        it.icon_path,
                        {$skmCol}
                        {$visualJsonCol}
                        it.equipment_slot,
                        it.required_level,
                        it.stats_json,
                        it.rarity,
                        it.value,
                        it.weight,
                        it.can_be_refined,
                        it.tradeable{$allowedSelect}
                      FROM player_inventory pi
                      INNER JOIN item_templates it ON pi.item_template_id = it.item_id
                      WHERE pi.player_id = :player_id
                        AND pi.is_equipped = TRUE
                      ORDER BY it.equipment_slot ASC";
    $equipped_stmt = $pdo->prepare($equipped_query);
    $equipped_stmt->execute(['player_id' => $player_id]);
    $equipped_items = $equipped_stmt->fetchAll(PDO::FETCH_ASSOC);

    $player_class_id = (int)($player['class_id'] ?? 0);

    // 4. Processar itens equipados e calcular stats totais
    $equipped_by_slot = [];

    $base_phys_atk = (int)($player['base_physical_attack'] ?? 0);
    $base_mag_atk = (int)($player['base_magic_attack'] ?? 0);
    $base_phys_def = (int)($player['base_physical_defense'] ?? 0);
    $base_mag_def = (int)($player['base_magic_defense'] ?? 0);
    $base_accuracy = (int)($player['base_accuracy'] ?? 0);
    $base_dodge = (int)($player['base_dodge'] ?? 0);
    $base_critical = (int)($player['base_critical'] ?? 0);
    $base_movement = (int)($player['base_movement'] ?? 0);
    $base_resistance = (int)($player['base_critical_resistance'] ?? 0);
    $base_double_atk = (int)($player['base_double_attack_rate'] ?? 0);

    $level = (int)$player['level'];
    $base_strength = (int)($player['base_strength'] ?? 10);
    $base_dexterity = (int)($player['base_dexterity'] ?? 10);
    $base_intelligence = (int)($player['base_intelligence'] ?? 10);
    $base_vitality = (int)($player['base_vitality'] ?? 10);
    $base_luck = (int)($player['base_luck'] ?? 10);

    $total_strength = $base_strength + (int)$stat_points['strength_points'];
    $total_dexterity = $base_dexterity + (int)$stat_points['dexterity_points'];
    $total_intelligence = $base_intelligence + (int)$stat_points['intelligence_points'];
    $total_vitality = $base_vitality + (int)$stat_points['vitality_points'];
    $total_luck = $base_luck + (int)$stat_points['luck_points'];

    $level_hp_bonus = $level * 20;
    $level_mp_bonus = $level * 20;
    $level_phys_atk = $level * 5;
    $level_mag_atk = $level * 5;
    $level_phys_def = $level * 3;
    $level_mag_def = $level * 3;

    $total_stats = [
        'strength' => $total_strength,
        'dexterity' => $total_dexterity,
        'intelligence' => $total_intelligence,
        'vitality' => $total_vitality,
        'luck' => $total_luck,
        'health_bonus' => 0,
        'mana_bonus' => 0,
        'defense' => $base_phys_def + $level_phys_def,
        'magic_defense' => $base_mag_def + $level_mag_def,
        'attack' => $base_phys_atk + $level_phys_atk,
        'magic_attack' => $base_mag_atk + $level_mag_atk,
        'accuracy' => $base_accuracy,
        'dodge' => $base_dodge,
        'critical' => $base_critical,
        'movement' => $base_movement,
        'resistance' => $base_resistance,
        'double_attack_resistance' => 0,
        'double_attack_rate' => $base_double_atk,
        'stun_chance' => 0,
        'silence_chance' => 0,
        'root_chance' => 0,
        'slow_chance' => 0,
        'knockdown_chance' => 0,
        'knockback_chance' => 0,
        'pull_chance' => 0,
        'taunt_chance' => 0,
        'interrupt_chance' => 0,
        'stun_resist' => 0,
        'silence_resist' => 0,
        'root_resist' => 0,
        'slow_resist' => 0,
        'knockdown_resist' => 0,
        'knockback_resist' => 0,
        'pull_resist' => 0,
        'taunt_resist' => 0,
        'interrupt_resist' => 0,
    ];

    foreach ($equipped_items as $item) {
        $equipment_slot = $item['equipment_slot'];
        $stats = [];
        $refinement_level = (int)($item['refinement_level'] ?? 0);
        $refinement_bonus_stats = [];
        if (!empty($item['stats_json']) && trim($item['stats_json']) !== '' && trim($item['stats_json']) !== 'null') {
            $decoded_stats = json_decode($item['stats_json'], true);
            if (json_last_error() === JSON_ERROR_NONE && is_array($decoded_stats)) {
                if (empty($decoded_stats)) {
                    $stats = [];
                } elseif (array_keys($decoded_stats) !== range(0, count($decoded_stats) - 1)) {
                    $stats = $decoded_stats;
                } else {
                    $stats = [];
                }
            } else {
                $stats = [];
            }
        } else {
            $stats = [];
        }

        if (!empty($item['refinement_bonus_stats']) && trim((string)$item['refinement_bonus_stats']) !== '' && trim((string)$item['refinement_bonus_stats']) !== 'null') {
            $decoded_bonus = json_decode($item['refinement_bonus_stats'], true);
            if (json_last_error() === JSON_ERROR_NONE && is_array($decoded_bonus)) {
                $refinement_bonus_stats = $decoded_bonus;
            }
        }

        // Chaves canônicas (physical_attack -> attack...) e bônus de refino por cima.
        $stats = canonicalize_stat_map($stats);
        $refinement_bonus_stats = canonicalize_stat_map($refinement_bonus_stats, false);
        foreach ($refinement_bonus_stats as $bonus_key => $bonus_int) {
            $stats[$bonus_key] = ($stats[$bonus_key] ?? 0) + $bonus_int;
        }

        $enchantments = enchant_parse_list($item['enchantments_json'] ?? null);
        enchant_apply_flats_to_totals($enchantments, $total_stats);

        $visual_entries = resolve_item_visual_entries($item, $player_class_id);

        $equipped_by_slot[$equipment_slot] = [
            'inventory_id' => (int)$item['inventory_id'],
            'item_template_id' => (int)$item['item_template_id'],
            'item_name' => $item['item_name'],
            'item_description' => $item['item_description'],
            'item_type' => $item['item_type'],
            'item_subtype' => $item['item_subtype'],
            'icon_path' => $item['icon_path'],
            'skeletal_mesh_path' => $item['skeletal_mesh_path'] ?? null,
            'visual_meshes_json' => $hasVisualJson ? ($item['visual_meshes_json'] ?? null) : null,
            'visual_entries' => $visual_entries,
            'equipment_slot' => $equipment_slot,
            'required_level' => (int)$item['required_level'],
            'durability' => (float)$item['durability'],
            'rarity' => $item['rarity'],
            'value' => (int)$item['value'],
            'weight' => (float)$item['weight'],
            'can_be_refined' => (bool)$item['can_be_refined'],
            'tradeable' => (bool)$item['tradeable'],
            'refinement_level' => $refinement_level,
            'refinement_bonus_stats' => $refinement_bonus_stats,
            'enchantments' => $enchantments,
            'stats' => $stats
        ];
        append_allowed_class_fields($equipped_by_slot[$equipment_slot], $item['allowed_class_ids'] ?? null);

        // Todo atributo do item entra (antes resistência e chance de controle de item ficavam de fora).
        foreach ($stats as $stat_key => $stat_value) {
            apply_flat_to_totals((string)$stat_key, (int)$stat_value, $total_stats);
        }
    }

    // Conjuntos: soma fixa aqui; % no valor final, mais abaixo.
    $set_bonuses = load_active_item_set_bonuses($pdo, array_column($equipped_items, 'item_template_id'));
    foreach ($set_bonuses['flat'] as $set_stats) {
        foreach ($set_stats as $stat_key => $stat_value) {
            apply_flat_to_totals((string)$stat_key, (int)$stat_value, $total_stats);
        }
    }

    // Buffs temporários de poções (player_item_buffs)
    $now_ms_buff = (int)round(microtime(true) * 1000);
    $buffs_stmt = $pdo->prepare("
        SELECT buff_key, bonus_value
        FROM player_item_buffs
        WHERE player_id = :player_id AND expires_at_ms > :now_ms
    ");
    $buffs_stmt->execute(['player_id' => $player_id, 'now_ms' => $now_ms_buff]);
    while ($buff_row = $buffs_stmt->fetch(PDO::FETCH_ASSOC)) {
        $buff_key = (string)($buff_row['buff_key'] ?? '');
        if (strlen($buff_key) < 6 || substr($buff_key, -5) !== '_buff') {
            continue;
        }
        $stat_base = substr($buff_key, 0, -5);
        $bonus = (int)($buff_row['bonus_value'] ?? 0);
        if ($bonus <= 0) {
            continue;
        }
        if (isset($total_stats[$stat_base])) {
            $total_stats[$stat_base] += $bonus;
        }
    }

    // Buffs/debuffs de skills (active_buffs) — flat + percent, espelhando CharacterStateLoader.
    $skill_percent_mods = [];
    $skill_buffs_stmt = $pdo->prepare("
        SELECT buff_type, current_stacks, COALESCE(snapshot_json, '') AS snapshot_json
        FROM active_buffs
        WHERE target_player_id = :player_id
          AND (expires_at > NOW(3) OR is_permanent = 1)
    ");
    $skill_buffs_stmt->execute(['player_id' => $player_id]);
    while ($sb = $skill_buffs_stmt->fetch(PDO::FETCH_ASSOC)) {
        $snap_raw = (string)($sb['snapshot_json'] ?? '');
        if ($snap_raw === '' || $snap_raw === 'null') {
            continue;
        }
        $snap = json_decode($snap_raw, true);
        if (!is_array($snap) || !empty($snap['reaction_armed'])) {
            continue;
        }
        $stacks = max(1, (int)($sb['current_stacks'] ?? 1));
        $stat_key = map_target_stat_to_canonical((string)($snap['target_stat'] ?? ''));
        $flat = (int)($snap['value_flat'] ?? 0) * $stacks;
        $pct = (int)($snap['value_percent'] ?? 0) * $stacks;
        if ($stat_key !== '' && $flat !== 0) {
            apply_flat_to_totals($stat_key, $flat, $total_stats);
        }
        if ($stat_key !== '' && $pct !== 0) {
            $skill_percent_mods[] = [
                'key' => $stat_key,
                'percent' => $pct,
                'apply_to_totals' => is_totals_percent_key($stat_key),
            ];
        }
    }

    // Passivas condicionais (health_below_percent).
    $current_health = (int)($player['health'] ?? 0);
    $base_health_for_pct = (int)($player['base_health'] ?? $player['max_health'] ?? 100);
    $health_pct = ($current_health > 0 && $base_health_for_pct > 0)
        ? (int)floor($current_health * 100 / $base_health_for_pct)
        : 100;
    // R1: passivas escalam com o rank (mesma fórmula do servidor: SkillTypes.hpp).
    static $has_rank_growth = null;
    if ($has_rank_growth === null) {
        $has_rank_growth = $pdo->query("SHOW COLUMNS FROM skills LIKE 'rank_growth_percent'")->fetch() !== false;
    }
    $growth_col = $has_rank_growth ? 'COALESCE(s.rank_growth_percent, -1)' : '-1';
    $passive_stmt = $pdo->prepare("
        SELECT s.effects_json, COALESCE(ps.current_rank, 1) AS current_rank, {$growth_col} AS rank_growth
        FROM player_skills ps
        INNER JOIN skills s ON ps.skill_id = s.skill_id
        WHERE ps.player_id = :player_id AND s.type_id = 2
    ");
    $passive_stmt->execute(['player_id' => $player_id]);
    while ($prow = $passive_stmt->fetch(PDO::FETCH_ASSOC)) {
        $passive_rank = max(1, (int)($prow['current_rank'] ?? 1));
        $skill_growth = (float)($prow['rank_growth'] ?? -1);
        $effects_raw = (string)($prow['effects_json'] ?? '');
        if ($effects_raw === '' || $effects_raw === 'null') {
            continue;
        }
        $effects = json_decode($effects_raw, true);
        if (!is_array($effects)) {
            continue;
        }
        foreach ($effects as $item) {
            if (!is_array($item)) {
                continue;
            }
            $cond = $item['conditions_json'] ?? [];
            if (!is_array($cond)) {
                $cond = [];
            }
            if (isset($cond['trigger'])) {
                continue; // passiva reativa (ReactionEngine da zone)
            }
            // Sem condição a passiva vale sempre; com health_below_percent só abaixo do limiar.
            $threshold = (int)($cond['health_below_percent'] ?? 0);
            if ($threshold > 0 && $health_pct >= $threshold) {
                continue;
            }
            $effect_type = strtoupper((string)($item['type'] ?? $item['effect_type'] ?? ''));
            if ($effect_type !== 'BUFF_STAT' && $effect_type !== 'DEBUFF_STAT') {
                continue;
            }
            $stat_key = map_target_stat_to_canonical((string)($item['target_stat'] ?? ''));
            // Crescimento: efeito (rank_growth) > skill > padrão de stat (10%/rank).
            $growth = isset($item['rank_growth']) && is_numeric($item['rank_growth'])
                ? (float)$item['rank_growth']
                : ($skill_growth >= 0 ? $skill_growth : 10.0);
            $rank_factor = 1.0 + max(0.0, $growth) * ($passive_rank - 1) / 100.0;
            $flat = (int)round((int)($item['value_flat'] ?? $item['value'] ?? 0) * $rank_factor);
            $pct = (int)round((int)($item['value_percent'] ?? 0) * $rank_factor);
            if ($stat_key !== '' && $flat !== 0) {
                apply_flat_to_totals($stat_key, $flat, $total_stats);
            }
            if ($stat_key !== '' && $pct !== 0) {
                $skill_percent_mods[] = [
                    'key' => $stat_key,
                    'percent' => $pct,
                    'apply_to_totals' => is_totals_percent_key($stat_key),
                ];
            }
        }
    }

    $strength_phys_atk_bonus = floor($total_stats['strength'] / 5) * 2;
    $strength_crit_atk_bonus = floor($total_stats['strength'] / 10);
    $strength_double_atk_bonus = floor($total_stats['strength'] / 10);
    $dexterity_accuracy_bonus = floor($total_stats['dexterity'] / 5);
    $dexterity_phys_atk_bonus = floor($total_stats['dexterity'] / 10);
    $dexterity_dodge_bonus = floor($total_stats['dexterity'] / 10);
    $intelligence_mag_atk_bonus = floor($total_stats['intelligence'] / 5) * 2;
    $intelligence_crit_atk_bonus = floor($total_stats['intelligence'] / 10);
    $intelligence_mana_bonus_total = floor($total_stats['intelligence'] / 10) * 30;
    $vitality_crit_res_bonus = floor($total_stats['vitality'] / 5);
    $vitality_double_res_bonus = floor($total_stats['vitality'] / 10);
    $vitality_hp_bonus_total = floor($total_stats['vitality'] / 10) * 30;

    $total_stats['attack'] += $strength_phys_atk_bonus + $dexterity_phys_atk_bonus;
    $total_stats['magic_attack'] += $intelligence_mag_atk_bonus;
    $total_stats['accuracy'] += $dexterity_accuracy_bonus;
    $total_stats['dodge'] += $dexterity_dodge_bonus;
    $total_stats['critical'] += $strength_crit_atk_bonus + $intelligence_crit_atk_bonus;
    $total_stats['resistance'] += $vitality_crit_res_bonus;
    $total_stats['double_attack_resistance'] += $vitality_double_res_bonus;
    $total_stats['double_attack_rate'] += $strength_double_atk_bonus;
    $total_stats['health_bonus'] += $vitality_hp_bonus_total;
    $total_stats['mana_bonus'] += $intelligence_mana_bonus_total;

    foreach ($skill_percent_mods as $pm) {
        if (!empty($pm['apply_to_totals'])) {
            apply_percent_to_totals($pm['key'], (int)$pm['percent'], $total_stats);
        }
    }

    $base_health = (int)($player['base_health'] ?? $player['max_health']);
    $base_mana = (int)($player['base_mana'] ?? $player['max_mana']);
    $final_max_health = (int)($base_health + $level_hp_bonus + $total_stats['health_bonus']);
    $final_max_mana = (int)($base_mana + $level_mp_bonus + $total_stats['mana_bonus']);
    // Refino: % de HP/MP por item equipado, antes do % de conjunto (mesma ordem da zone).
    $refine_vitals = load_refinement_vital_bonus($pdo, array_column($equipped_items, 'refinement_level'));
    $refine_hp = intdiv($final_max_health * $refine_vitals['hp'], 10000);
    $refine_mp = intdiv($final_max_mana * $refine_vitals['mp'], 10000);
    $final_max_health += $refine_hp;
    $final_max_mana += $refine_mp;
    $total_stats['health_bonus'] += $refine_hp;
    $total_stats['mana_bonus'] += $refine_mp;

    $combat_stats = [
        'physical_attack' => $total_stats['attack'],
        'magic_attack' => $total_stats['magic_attack'],
        'physical_defense' => $total_stats['defense'],
        'magic_defense' => $total_stats['magic_defense'],
        'accuracy' => $total_stats['accuracy'],
        'dodge' => $total_stats['dodge'],
        'critical' => $total_stats['critical'],
        'movement' => $total_stats['movement'],
        'critical_resistance' => $total_stats['resistance'],
        'double_attack_rate' => $total_stats['double_attack_rate'],
        'double_attack_resistance' => $total_stats['double_attack_resistance'],
        'stun_chance' => max(0, min(100, (int)($total_stats['stun_chance'] ?? 0))),
        'silence_chance' => max(0, min(100, (int)($total_stats['silence_chance'] ?? 0))),
        'root_chance' => max(0, min(100, (int)($total_stats['root_chance'] ?? 0))),
        'slow_chance' => max(0, min(100, (int)($total_stats['slow_chance'] ?? 0))),
        'knockdown_chance' => max(0, min(100, (int)($total_stats['knockdown_chance'] ?? 0))),
        'knockback_chance' => max(0, min(100, (int)($total_stats['knockback_chance'] ?? 0))),
        'pull_chance' => max(0, min(100, (int)($total_stats['pull_chance'] ?? 0))),
        'taunt_chance' => max(0, min(100, (int)($total_stats['taunt_chance'] ?? 0))),
        'interrupt_chance' => max(0, min(100, (int)($total_stats['interrupt_chance'] ?? 0))),
        'stun_resist' => max(0, min(100, (int)($total_stats['stun_resist'] ?? 0))),
        'silence_resist' => max(0, min(100, (int)($total_stats['silence_resist'] ?? 0))),
        'root_resist' => max(0, min(100, (int)($total_stats['root_resist'] ?? 0))),
        'slow_resist' => max(0, min(100, (int)($total_stats['slow_resist'] ?? 0))),
        'knockdown_resist' => max(0, min(100, (int)($total_stats['knockdown_resist'] ?? 0))),
        'knockback_resist' => max(0, min(100, (int)($total_stats['knockback_resist'] ?? 0))),
        'pull_resist' => max(0, min(100, (int)($total_stats['pull_resist'] ?? 0))),
        'taunt_resist' => max(0, min(100, (int)($total_stats['taunt_resist'] ?? 0))),
        'interrupt_resist' => max(0, min(100, (int)($total_stats['interrupt_resist'] ?? 0))),
        'damage_reduction_percent' => max(0, min(90, (int)($total_stats['damage_reduction_percent'] ?? 0))),
        'pvp_damage' => max(0, min(200, (int)($total_stats['pvp_damage'] ?? 0))),
        'pvp_defense' => max(0, min(60, (int)($total_stats['pvp_defense'] ?? 0))),
        'pve_damage' => max(0, min(200, (int)($total_stats['pve_damage'] ?? 0))),
        'healing_bonus' => max(-90, min(300, (int)($total_stats['healing_bonus'] ?? 0))),
        'lifesteal' => max(0, min(100, (int)($total_stats['lifesteal'] ?? 0))),
    ];
    $elements = ['physical', 'shadow', 'fire', 'holy', 'poison', 'ice', 'lightning', 'arcane'];
    foreach ($elements as $element) {
        $combat_stats[$element . '_resistance'] = max(0, min(100,
            (int)($total_stats[$element . '_resistance'] ?? 0) + (int)($total_stats['all_resistance'] ?? 0)));
    }
    // % de conjunto sobre o valor final, antes dos buffs de skill (mesma ordem da zone).
    foreach ($set_bonuses['percent'] as $set_percents) {
        foreach ($set_percents as $stat_key => $pct) {
            $stat_key = (string)$stat_key;
            if ($stat_key === 'health_bonus') {
                $add = intdiv($final_max_health * $pct, 100);
                $final_max_health += $add;
                $total_stats['health_bonus'] += $add;
            } elseif ($stat_key === 'mana_bonus') {
                $add = intdiv($final_max_mana * $pct, 100);
                $final_max_mana += $add;
                $total_stats['mana_bonus'] += $add;
            } elseif ($stat_key === 'movement') {
                // Na zone o % incide sobre 100 + bônus.
                $combat_stats['movement'] += intdiv((100 + (int)$combat_stats['movement']) * $pct, 100);
            } elseif (is_totals_percent_key($stat_key)) {
                $total_stats[$stat_key] += intdiv((int)$total_stats[$stat_key] * $pct, 100);
            } else {
                apply_percent_to_combat_stats($stat_key, $pct, $combat_stats);
            }
        }
    }
    foreach ($skill_percent_mods as $pm) {
        if (empty($pm['apply_to_totals'])) {
            apply_percent_to_combat_stats($pm['key'], (int)$pm['percent'], $combat_stats);
        }
    }

    $combat_formulas = combat_formula_load($pdo);

    $current_level = (int)$player['level'];
    $current_exp = (int)$player['experience'];

    $level_query = "SELECT exp_for_next_level, exp_required FROM player_levels WHERE level_number = :level";
    $level_stmt = $pdo->prepare($level_query);
    $level_stmt->execute(['level' => $current_level]);
    $level_data = $level_stmt->fetch(PDO::FETCH_ASSOC);

    if ($level_data) {
        $exp_for_next_level = (int)$level_data['exp_for_next_level'];
        $exp_required_for_current = (int)$level_data['exp_required'];
        $exp_in_current_level = $current_exp - $exp_required_for_current;
        $exp_progress = $exp_for_next_level > 0 ? ($exp_in_current_level / $exp_for_next_level) * 100 : 0;
        if ($exp_progress < 0) $exp_progress = 0;
        if ($exp_progress > 100) $exp_progress = 100;
    } else {
        $exp_for_next_level = $current_level * 1000;
        $exp_progress = $exp_for_next_level > 0 ? ($current_exp / $exp_for_next_level) * 100 : 0;
    }

    $character_payload = [
        'player_id' => (int)$player['id'],
        'character_name' => $player['character_name'],
        'level' => $current_level,
        'experience' => $current_exp,
        'total_experience' => $current_exp,
        'exp_in_current_level' => (int)($exp_in_current_level ?? 0),
        'exp_for_next_level' => $exp_for_next_level ?? ($current_level * 1000),
        'exp_progress_percent' => round($exp_progress ?? 0, 2),
        'current_zone' => $player['current_zone'],
        'position' => [
            'x' => (float)$player['pos_x'],
            'y' => (float)$player['pos_y'],
            'z' => (float)$player['pos_z']
        ],
        'class' => [
            'class_id' => (int)($player['class_id'] ?: 0),
            'class_name' => $player['class_name'] ?: ''
        ],
        'faction' => [
            'faction_id' => (int)($player['faction_id'] ?: 0),
            'faction_name' => $player['faction_name'] ?: ''
        ],
        'guild' => [
            'guild_id' => (int)($player['current_guild_id'] ?: 0),
            'guild_name' => $player['guild_name'] ?: ''
        ],
        'title' => [
            'title_id' => (int)($player['equipped_title_id'] ?: 0),
            'title_name' => $player['title_name'] ?: ''
        ],
        'selected_class' => (int)($player['selected_class'] ?: 0),
        'appearance' => [
            'hair' => (int)($player['hair'] ?? 0),
            'head' => (int)($player['head'] ?? 0),
            'hair_color' => (int)($player['hair_color'] ?? 0),
            'skin_tone' => (int)($player['skin_tone'] ?? 0),
        ],
        'pvp_stats' => [
            'pvp' => (int)$player['pvp'],
            'chaos' => (int)$player['chaos'],
            'honor' => (int)$player['honor']
        ],
        'stats' => [
            'base' => [
                'strength' => $base_strength,
                'dexterity' => $base_dexterity,
                'intelligence' => $base_intelligence,
                'vitality' => $base_vitality,
                'luck' => $base_luck
            ],
            'total' => [
                'strength' => $total_stats['strength'],
                'dexterity' => $total_stats['dexterity'],
                'intelligence' => $total_stats['intelligence'],
                'vitality' => $total_stats['vitality'],
                'luck' => $total_stats['luck']
            ],
            'health' => [
                'current' => (int)$player['health'],
                'max_base' => $base_health,
                'max_total' => $final_max_health,
                'bonus' => $total_stats['health_bonus']
            ],
            'mana' => [
                'current' => (int)$player['mana'],
                'max_base' => $base_mana,
                'max_total' => $final_max_mana,
                'bonus' => $total_stats['mana_bonus']
            ],
            'stamina' => [
                'current' => (int)$player['stamina'],
                'max' => (int)$player['max_stamina']
            ],
            'combat' => $combat_stats,
            // Fórmulas de combate: % efetivos e constantes (o cliente recalcula na prévia de pontos).
            'combat_effective' => combat_formula_effective($combat_formulas, $combat_stats, (int)$player['level']),
            'combat_formulas' => $combat_formulas
        ],
        'equipped_items' => $equipped_by_slot,
        'resolved_visual' => aggregate_player_equipped_visual($pdo, $player_id, $player_class_id),
        'stat_points' => [
            'unspent_points' => (int)$stat_points['unspent_points'],
            'strength_points' => (int)$stat_points['strength_points'],
            'dexterity_points' => (int)$stat_points['dexterity_points'],
            'intelligence_points' => (int)$stat_points['intelligence_points'],
            'vitality_points' => (int)$stat_points['vitality_points'],
            'luck_points' => (int)$stat_points['luck_points']
        ],
        'created_at' => $player['created_at'],
        'last_played_at' => $player['last_played_at']
    ];

    if ($include_debug) {
        $character_payload['debug'] = [
            'health_percent' => $health_pct,
            'passives' => collect_passive_debug($pdo, $player_id, $health_pct),
        ];
    }

    return $character_payload;
}
