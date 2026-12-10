<?php
/**
 * Engine autoritativa de quests (aceitar, progresso, turn-in, recompensas).
 */

require_once __DIR__ . '/experience_helper.php';
require_once __DIR__ . '/npc_vendor_helper.php';
require_once __DIR__ . '/stat_key_mapping.php';
require_once __DIR__ . '/enchant_helper.php';
require_once __DIR__ . '/item_weapon_class_helper.php';
require_once __DIR__ . '/economy_lock_helper.php';

// reach_area/use_item_at: a zone valida a posição real (QuestProgressService, margem 50 uu).

function questDecodeParams(?string $json): array
{
    if ($json === null || $json === '') {
        return [];
    }
    $decoded = json_decode($json, true);
    return is_array($decoded) ? $decoded : [];
}

function questLoadQuestRow(PDO $pdo, int $quest_id): ?array
{
    $stmt = $pdo->prepare('SELECT * FROM quests WHERE quest_id = ? AND is_active = 1 LIMIT 1');
    $stmt->execute([$quest_id]);
    $row = $stmt->fetch(PDO::FETCH_ASSOC);
    return $row ?: null;
}

function questGetPlayerQuestRow(PDO $pdo, int $player_id, int $quest_id): ?array
{
    $stmt = $pdo->prepare('
        SELECT * FROM player_quests
        WHERE player_id = ? AND quest_id = ?
        ORDER BY player_quest_id DESC
        LIMIT 1
    ');
    $stmt->execute([$player_id, $quest_id]);
    $row = $stmt->fetch(PDO::FETCH_ASSOC);
    if (!$row) {
        return null;
    }
    // Quests v2: tempo limite estourado → failed (todo caminho passa por aqui).
    if ((string)$row['status'] === 'active') {
        $q = $pdo->prepare('SELECT time_limit_minutes FROM quests WHERE quest_id = ?');
        $q->execute([$quest_id]);
        $limit = (int)($q->fetchColumn() ?: 0);
        if ($limit > 0 && questExpireIfNeeded($pdo, $row, ['time_limit_minutes' => $limit])) {
            $row['status'] = 'failed';
        }
    }
    return $row;
}

function questPlayerCompletedQuest(PDO $pdo, int $player_id, int $quest_id): bool
{
    $stmt = $pdo->prepare("
        SELECT 1 FROM player_quests
        WHERE player_id = ? AND quest_id = ? AND status = 'completed'
        LIMIT 1
    ");
    $stmt->execute([$player_id, $quest_id]);
    return (bool)$stmt->fetchColumn();
}

/** none | always | daily | weekly (Quests v2; sem a coluna, cai no repeatable antigo). */
function questRepeatType(array $questRow): string
{
    $rt = (string)($questRow['repeat_type'] ?? '');
    if (in_array($rt, ['none', 'always', 'daily', 'weekly'], true)) {
        return $rt;
    }
    return empty($questRow['repeatable']) ? 'none' : 'always';
}

/**
 * Já concluiu dentro do período de repetição? none = alguma vez; daily = hoje (00h do servidor);
 * weekly = desde segunda-feira; always = nunca bloqueia.
 */
function questCompletedInRepeatWindow(PDO $pdo, int $player_id, array $questRow): bool
{
    $rt = questRepeatType($questRow);
    if ($rt === 'always') {
        return false;
    }
    $quest_id = (int)$questRow['quest_id'];
    if ($rt === 'none') {
        return questPlayerCompletedQuest($pdo, $player_id, $quest_id);
    }
    $since = $rt === 'daily'
        ? 'CURDATE()'
        : 'DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY)';
    $stmt = $pdo->prepare("
        SELECT 1 FROM player_quests
        WHERE player_id = ? AND quest_id = ? AND status = 'completed' AND completed_at >= {$since}
        LIMIT 1
    ");
    $stmt->execute([$player_id, $quest_id]);
    return (bool)$stmt->fetchColumn();
}

/** class_ids do quest (vazio = todas as classes). */
function questAllowedClassIds(array $questRow): array
{
    $raw = $questRow['class_ids'] ?? null;
    if ($raw === null || $raw === '') {
        return [];
    }
    $ids = is_array($raw) ? $raw : json_decode((string)$raw, true);
    return is_array($ids) ? array_values(array_filter(array_map('intval', $ids), static fn($v) => $v > 0)) : [];
}

/**
 * Tempo limite: quest ativa que passou do prazo vira 'failed' (devolve true se expirou agora).
 */
function questExpireIfNeeded(PDO $pdo, ?array $playerQuestRow, array $questRow): bool
{
    $limit = (int)($questRow['time_limit_minutes'] ?? 0);
    if ($limit <= 0 || !$playerQuestRow || (string)$playerQuestRow['status'] !== 'active') {
        return false;
    }
    $acceptedTs = strtotime((string)($playerQuestRow['accepted_at'] ?? ''));
    if ($acceptedTs === false || time() <= $acceptedTs + $limit * 60) {
        return false;
    }
    $pdo->prepare("UPDATE player_quests SET status = 'failed' WHERE player_quest_id = ? AND status = 'active'")
        ->execute([(int)$playerQuestRow['player_quest_id']]);
    return true;
}

function questResolveAvailability(PDO $pdo, int $player_id, array $questRow, ?array $playerQuestRow): string
{
    if ($playerQuestRow && in_array((string)$playerQuestRow['status'], ['active', 'ready'], true)) {
        return (string)$playerQuestRow['status'];
    }
    // completed/failed/null: a repetição decide se há nova run.
    if (!empty($questRow['prerequisite_quest_id'])) {
        if (!questPlayerCompletedQuest($pdo, $player_id, (int)$questRow['prerequisite_quest_id'])) {
            return 'locked';
        }
    }
    if (questCompletedInRepeatWindow($pdo, $player_id, $questRow)) {
        return 'completed';
    }
    $lvlStmt = $pdo->prepare('SELECT level, class_id FROM players WHERE id = ? LIMIT 1');
    $lvlStmt->execute([$player_id]);
    $playerRow = $lvlStmt->fetch(PDO::FETCH_ASSOC) ?: [];
    $playerLevel = (int)($playerRow['level'] ?? 1);
    if ($playerLevel < (int)$questRow['min_level']) {
        return 'locked';
    }
    $maxLevel = (int)($questRow['max_level'] ?? 0);
    if ($maxLevel > 0 && $playerLevel > $maxLevel) {
        return 'locked';
    }
    $classIds = questAllowedClassIds($questRow);
    if ($classIds && !in_array((int)($playerRow['class_id'] ?? 0), $classIds, true)) {
        return 'locked';
    }
    foreach (questLoadStartRequirements($pdo, (int)$questRow['quest_id']) as $req) {
        $itemId = (int)($req['item_template_id'] ?? 0);
        $need = max(1, (int)($req['quantity'] ?? 1));
        if ($itemId <= 0) {
            continue;
        }
        if (questCountPlayerItem($pdo, $player_id, $itemId) < $need) {
            return 'locked';
        }
    }
    return 'available';
}

function questLoadObjectives(PDO $pdo, int $quest_id): array
{
    $stmt = $pdo->prepare('
        SELECT objective_id, sort_order, objective_type, description, params_json
        FROM quest_objectives
        WHERE quest_id = ?
        ORDER BY sort_order ASC, objective_id ASC
    ');
    $stmt->execute([$quest_id]);
    return $stmt->fetchAll(PDO::FETCH_ASSOC) ?: [];
}

function questLoadRewards(PDO $pdo, int $quest_id): array
{
    $allowedSelect = item_templates_allowed_class_select_sql($pdo, 'it');
    $stmt = $pdo->prepare("
        SELECT qr.reward_id, qr.reward_type, qr.amount, qr.item_template_id, qr.quantity,
               qr.choice_group_id, qr.sort_order,
               it.item_name, it.icon_path, it.item_description, it.item_type, it.item_subtype,
               it.equipment_slot, it.rarity, it.required_level, it.max_stack_size, it.value, it.weight,
               it.can_be_refined, it.tradeable, it.stats_json{$allowedSelect}, ct.name AS companion_name
        FROM quest_rewards qr
        LEFT JOIN item_templates it ON it.item_id = qr.item_template_id
        LEFT JOIN companion_templates ct ON qr.reward_type = 'companion' AND ct.companion_id = qr.amount
        WHERE qr.quest_id = ?
        ORDER BY qr.sort_order ASC, qr.reward_id ASC
    ");
    $stmt->execute([$quest_id]);
    return $stmt->fetchAll(PDO::FETCH_ASSOC) ?: [];
}

function questLoadRewardChoices(PDO $pdo, int $quest_id): array
{
    $allowedSelect = item_templates_allowed_class_select_sql($pdo, 'it');
    $stmt = $pdo->prepare("
        SELECT qrc.choice_id, qrc.choice_group_id, qrc.label, qrc.reward_type, qrc.amount,
               qrc.item_template_id, qrc.quantity, qrc.sort_order,
               it.item_name, it.icon_path, it.item_description, it.item_type, it.item_subtype,
               it.equipment_slot, it.rarity, it.required_level, it.max_stack_size, it.value, it.weight,
               it.can_be_refined, it.tradeable, it.stats_json{$allowedSelect}, ct.name AS companion_name
        FROM quest_reward_choices qrc
        LEFT JOIN item_templates it ON it.item_id = qrc.item_template_id
        LEFT JOIN companion_templates ct ON qrc.reward_type = 'companion' AND ct.companion_id = qrc.amount
        WHERE qrc.quest_id = ?
        ORDER BY qrc.choice_group_id ASC, qrc.sort_order ASC, qrc.choice_id ASC
    ");
    $stmt->execute([$quest_id]);
    return $stmt->fetchAll(PDO::FETCH_ASSOC) ?: [];
}

function questLoadAcceptGrants(PDO $pdo, int $quest_id): array
{
    $allowedSelect = item_templates_allowed_class_select_sql($pdo, 'it');
    $stmt = $pdo->prepare("
        SELECT g.grant_id, g.quest_id, g.item_template_id, g.quantity, g.sort_order,
               it.item_name, it.icon_path{$allowedSelect}
        FROM quest_accept_grants g
        LEFT JOIN item_templates it ON it.item_id = g.item_template_id
        WHERE g.quest_id = ?
        ORDER BY g.sort_order ASC, g.grant_id ASC
    ");
    $stmt->execute([$quest_id]);
    return $stmt->fetchAll(PDO::FETCH_ASSOC) ?: [];
}

function questLoadStartRequirements(PDO $pdo, int $quest_id): array
{
    $allowedSelect = item_templates_allowed_class_select_sql($pdo, 'it');
    $stmt = $pdo->prepare("
        SELECT r.requirement_id, r.quest_id, r.item_template_id, r.quantity, r.sort_order,
               it.item_name, it.icon_path{$allowedSelect}
        FROM quest_start_requirements r
        LEFT JOIN item_templates it ON it.item_id = r.item_template_id
        WHERE r.quest_id = ?
        ORDER BY r.sort_order ASC, r.requirement_id ASC
    ");
    $stmt->execute([$quest_id]);
    return $stmt->fetchAll(PDO::FETCH_ASSOC) ?: [];
}

function questFormatItemQtyRow(array $row, string $idKey): array
{
    $out = [
        $idKey => (int)($row[$idKey] ?? 0),
        'item_template_id' => (int)($row['item_template_id'] ?? 0),
        'item_name' => $row['item_name'] ?? '',
        'icon_path' => $row['icon_path'] ?? '',
        'quantity' => max(1, (int)($row['quantity'] ?? 1)),
        'sort_order' => (int)($row['sort_order'] ?? 0),
    ];
    append_allowed_class_fields($out, $row['allowed_class_ids'] ?? null);
    return $out;
}

function questPlayerMeetsStartRequirements(PDO $pdo, int $player_id, int $quest_id): bool
{
    foreach (questLoadStartRequirements($pdo, $quest_id) as $req) {
        $itemId = (int)($req['item_template_id'] ?? 0);
        $need = max(1, (int)($req['quantity'] ?? 1));
        if ($itemId <= 0) {
            continue;
        }
        if (questCountPlayerItem($pdo, $player_id, $itemId) < $need) {
            return false;
        }
    }
    return true;
}

function questApplyAcceptGrants(PDO $pdo, int $player_id, int $quest_id): void
{
    foreach (questLoadAcceptGrants($pdo, $quest_id) as $grant) {
        $itemId = (int)($grant['item_template_id'] ?? 0);
        $qty = max(1, (int)($grant['quantity'] ?? 1));
        if ($itemId <= 0) {
            continue;
        }
        if (!questGrantItemToPlayer($pdo, $player_id, $itemId, $qty)) {
            throw new RuntimeException('Inventário cheio ou item inválido ao conceder item de aceite.');
        }
    }
}

/**
 * Remove os itens de aceite que ainda estão com o jogador. true = devolveu todos (quantidade cheia).
 */
function questRevokeAcceptGrants(PDO $pdo, int $player_id, int $quest_id): bool
{
    $all = true;
    foreach (questLoadAcceptGrants($pdo, $quest_id) as $grant) {
        $itemId = (int)($grant['item_template_id'] ?? 0);
        $qty = max(1, (int)($grant['quantity'] ?? 1));
        if ($itemId <= 0) {
            continue;
        }
        $take = min($qty, questCountPlayerItem($pdo, $player_id, $itemId));
        questRemoveDeliverItems($pdo, $player_id, $itemId, $take);
        if ($take < $qty) {
            $all = false;
        }
    }
    return $all;
}

/** Rodada 19 (Q1): tabela quest_accept_grant_log existe? (scripts/create_quest_accept_grant_log.sql) */
function questGrantLogAvailable(PDO $pdo): bool
{
    static $ok = null;
    if ($ok === null) {
        try {
            $ok = (bool)$pdo->query("SHOW TABLES LIKE 'quest_accept_grant_log'")->fetchColumn();
        } catch (Throwable $e) {
            $ok = false;
        }
        if (!$ok) {
            error_log('[quest] quest_accept_grant_log ausente: rodar scripts/create_quest_accept_grant_log.sql');
        }
    }
    return $ok;
}

function questClearGrantLog(PDO $pdo, int $player_id, int $quest_id): void
{
    if (questGrantLogAvailable($pdo)) {
        $pdo->prepare('DELETE FROM quest_accept_grant_log WHERE player_id = ? AND quest_id = ?')
            ->execute([$player_id, $quest_id]);
    }
}

function questCountPlayerItem(PDO $pdo, int $player_id, int $item_template_id): int
{
    $stmt = $pdo->prepare('
        SELECT COALESCE(SUM(quantity), 0)
        FROM player_inventory
        WHERE player_id = ? AND item_template_id = ? AND auction_listing_id IS NULL
    ');
    $stmt->execute([$player_id, $item_template_id]);
    return (int)$stmt->fetchColumn();
}

function questFormatRewardRow(array $row): array
{
    $out = [
        'reward_id' => (int)($row['reward_id'] ?? 0),
        'reward_type' => $row['reward_type'] ?? '',
        'amount' => (int)($row['amount'] ?? 0),
        'item_template_id' => isset($row['item_template_id']) ? (int)$row['item_template_id'] : 0,
        'item_name' => $row['item_name'] ?? '',
        'icon_path' => $row['icon_path'] ?? '',
        'quantity' => (int)($row['quantity'] ?? 1),
        'choice_group_id' => isset($row['choice_group_id']) ? (int)$row['choice_group_id'] : 0,
        'label' => (string)($row['label'] ?? '') !== '' ? $row['label'] : (string)($row['companion_name'] ?? ''),
        'choice_id' => isset($row['choice_id']) ? (int)$row['choice_id'] : 0,
    ];

    // Catalog fields for client tooltip preview (ParseItemTemplate).
    if (!empty($row['item_template_id'])) {
        if (array_key_exists('item_description', $row)) {
            $out['item_description'] = $row['item_description'] ?? '';
        }
        if (array_key_exists('item_type', $row) && $row['item_type'] !== null && $row['item_type'] !== '') {
            $out['item_type'] = $row['item_type'];
        }
        if (array_key_exists('item_subtype', $row)) {
            $out['item_subtype'] = $row['item_subtype'] ?? '';
        }
        if (array_key_exists('equipment_slot', $row) && $row['equipment_slot'] !== null && $row['equipment_slot'] !== '') {
            $out['equipment_slot'] = $row['equipment_slot'];
        }
        if (array_key_exists('rarity', $row) && $row['rarity'] !== null && $row['rarity'] !== '') {
            $out['rarity'] = $row['rarity'];
        }
        if (array_key_exists('required_level', $row)) {
            $out['required_level'] = (int)($row['required_level'] ?? 1);
        }
        if (array_key_exists('max_stack_size', $row)) {
            $out['max_stack_size'] = (int)($row['max_stack_size'] ?? 1);
        }
        if (array_key_exists('value', $row)) {
            $out['value'] = (int)($row['value'] ?? 0);
        }
        if (array_key_exists('weight', $row)) {
            $out['weight'] = (float)($row['weight'] ?? 0);
        }
        if (array_key_exists('can_be_refined', $row)) {
            $out['can_be_refined'] = (bool)(int)($row['can_be_refined'] ?? 0);
        }
        if (array_key_exists('tradeable', $row)) {
            $out['tradeable'] = (bool)(int)($row['tradeable'] ?? 1);
        }
        if (!empty($row['stats_json'])) {
            $decoded = json_decode($row['stats_json'], true);
            $out['stats'] = is_array($decoded) ? $decoded : new stdClass();
        } elseif (array_key_exists('stats_json', $row)) {
            $out['stats'] = new stdClass();
        }
    }

    append_allowed_class_fields($out, $row['allowed_class_ids'] ?? null);
    return $out;
}

/** Meta do objetivo: earn_gold usa amount, reach_level usa level; o resto required_count. */
function questObjectiveRequired(string $type, array $params): int
{
    if ($type === 'earn_gold') {
        return max(1, (int)($params['amount'] ?? 1));
    }
    if ($type === 'reach_level') {
        return max(1, (int)($params['level'] ?? 1));
    }
    return max(1, (int)($params['required_count'] ?? 1));
}

/**
 * Quests v2: evento creditado pelo PHP (craft_item, refine_item).
 * craft_item: $key = item criado; refine_item: $key = nível de refino atingido.
 * Devolve os quest_id que avançaram.
 */
function questCreditEvent(PDO $pdo, int $player_id, string $type, int $key, int $amount = 1): array
{
    if (!in_array($type, ['craft_item', 'refine_item'], true) || $player_id <= 0) {
        return [];
    }
    $stmt = $pdo->prepare("
        SELECT pqo.player_objective_id, pqo.current_count, pq.player_quest_id, pq.quest_id, qo.params_json,
               pq.accepted_at, q.time_limit_minutes
        FROM player_quest_objectives pqo
        INNER JOIN player_quests pq ON pq.player_quest_id = pqo.player_quest_id
        INNER JOIN quest_objectives qo ON qo.objective_id = pqo.objective_id
        INNER JOIN quests q ON q.quest_id = pq.quest_id
        WHERE pq.player_id = ? AND pq.status = 'active' AND pqo.is_completed = 0 AND qo.objective_type = ?
    ");
    $stmt->execute([$player_id, $type]);
    $advanced = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $limit = (int)($row['time_limit_minutes'] ?? 0);
        $acceptedTs = strtotime((string)($row['accepted_at'] ?? ''));
        if ($limit > 0 && $acceptedTs !== false && time() > $acceptedTs + $limit * 60) {
            continue;
        }
        $params = questDecodeParams($row['params_json'] ?? null);
        if ($type === 'craft_item') {
            $need = (int)($params['item_template_id'] ?? 0);
            if ($need > 0 && $need !== $key) {
                continue;
            }
        } elseif ((int)($params['min_refine_level'] ?? 1) > $key) {
            continue;
        }
        $required = questObjectiveRequired($type, $params);
        $next = min($required, (int)$row['current_count'] + max(1, $amount));
        $pdo->prepare('
            UPDATE player_quest_objectives SET current_count = ?, is_completed = ?
            WHERE player_objective_id = ? AND is_completed = 0
        ')->execute([$next, $next >= $required ? 1 : 0, (int)$row['player_objective_id']]);
        questPromoteToReadyIfComplete($pdo, (int)$row['player_quest_id']);
        $advanced[] = (int)$row['quest_id'];
    }
    return array_values(array_unique($advanced));
}

function questFormatObjectiveForApi(array $objRow, ?array $progressRow = null): array
{
    $params = questDecodeParams($objRow['params_json'] ?? null);
    $required = questObjectiveRequired((string)$objRow['objective_type'], $params);
    $current = (int)($progressRow['current_count'] ?? 0);
    $completed = !empty($progressRow['is_completed']);
    return [
        'objective_id' => (int)$objRow['objective_id'],
        'sort_order' => (int)$objRow['sort_order'],
        'objective_type' => $objRow['objective_type'],
        'description' => $objRow['description'] ?? '',
        'params' => $params,
        'current_count' => $current,
        'required_count' => $required,
        'is_completed' => $completed,
    ];
}

function questLoadPlayerObjectiveMap(PDO $pdo, int $player_quest_id): array
{
    $stmt = $pdo->prepare('
        SELECT objective_id, current_count, is_completed
        FROM player_quest_objectives
        WHERE player_quest_id = ?
    ');
    $stmt->execute([$player_quest_id]);
    $map = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $map[(int)$row['objective_id']] = $row;
    }
    return $map;
}

function questRefreshCollectProgress(PDO $pdo, int $player_id, int $player_quest_id): void
{
    $stmt = $pdo->prepare('
        SELECT pqo.player_objective_id, qo.objective_id, qo.objective_type, qo.params_json
        FROM player_quest_objectives pqo
        INNER JOIN quest_objectives qo ON qo.objective_id = pqo.objective_id
        WHERE pqo.player_quest_id = ? AND pqo.is_completed = 0 AND qo.objective_type = \'collect\'
    ');
    $stmt->execute([$player_quest_id]);
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $params = questDecodeParams($row['params_json'] ?? null);
        $itemId = (int)($params['item_template_id'] ?? 0);
        $required = max(1, (int)($params['required_count'] ?? 1));
        if ($itemId <= 0) {
            continue;
        }
        $have = questCountPlayerItem($pdo, $player_id, $itemId);
        $count = min($have, $required);
        $done = $have >= $required ? 1 : 0;
        $upd = $pdo->prepare('
            UPDATE player_quest_objectives
            SET current_count = ?, is_completed = ?
            WHERE player_objective_id = ?
        ');
        $upd->execute([$count, $done, (int)$row['player_objective_id']]);
    }
}

function questRefreshDeliverReadiness(PDO $pdo, int $player_id, int $player_quest_id): void
{
    $stmt = $pdo->prepare('
        SELECT pqo.player_objective_id, qo.objective_id, qo.objective_type, qo.params_json
        FROM player_quest_objectives pqo
        INNER JOIN quest_objectives qo ON qo.objective_id = pqo.objective_id
        WHERE pqo.player_quest_id = ? AND qo.objective_type = \'deliver\'
    ');
    $stmt->execute([$player_quest_id]);
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $params = questDecodeParams($row['params_json'] ?? null);
        $itemId = (int)($params['item_template_id'] ?? 0);
        $required = max(1, (int)($params['required_count'] ?? 1));
        if ($itemId <= 0) {
            continue;
        }
        $have = questCountPlayerItem($pdo, $player_id, $itemId);
        $count = min($have, $required);
        $done = $have >= $required ? 1 : 0;
        $upd = $pdo->prepare('
            UPDATE player_quest_objectives
            SET current_count = ?, is_completed = ?
            WHERE player_objective_id = ?
        ');
        $upd->execute([$count, $done, (int)$row['player_objective_id']]);
    }
}

function questRefreshPlayerQuestProgress(PDO $pdo, int $player_id, int $player_quest_id): void
{
    questRefreshCollectProgress($pdo, $player_id, $player_quest_id);
    questRefreshDeliverReadiness($pdo, $player_id, $player_quest_id);
    questPromoteToReadyIfComplete($pdo, $player_quest_id);
}

function questAllObjectivesComplete(PDO $pdo, int $player_quest_id): bool
{
    // Se a quest tem objetivos definidos mas o player não tem linhas de progresso
    // (ex.: CASCADE após editar quest no Manager), NÃO considerar completa.
    $stmt = $pdo->prepare('
        SELECT
            (SELECT COUNT(*)
             FROM quest_objectives qo
             INNER JOIN player_quests pq ON pq.quest_id = qo.quest_id
             WHERE pq.player_quest_id = ?) AS need_count,
            (SELECT COUNT(*)
             FROM player_quest_objectives
             WHERE player_quest_id = ?) AS have_count,
            (SELECT COUNT(*)
             FROM player_quest_objectives
             WHERE player_quest_id = ? AND is_completed = 0) AS incomplete_count
    ');
    $stmt->execute([$player_quest_id, $player_quest_id, $player_quest_id]);
    $row = $stmt->fetch(PDO::FETCH_ASSOC) ?: [];
    $need = (int)($row['need_count'] ?? 0);
    $have = (int)($row['have_count'] ?? 0);
    $incomplete = (int)($row['incomplete_count'] ?? 0);
    if ($need > 0 && $have < $need) {
        return false;
    }
    return $incomplete === 0;
}

/**
 * Recria player_quest_objectives após REPLACE de objetivos no admin,
 * e volta quests órfãs (ready sem progresso) para active.
 */
function questResyncPlayerObjectivesForQuest(PDO $pdo, int $quest_id): void
{
    $objStmt = $pdo->prepare('
        SELECT objective_id, objective_type, params_json
        FROM quest_objectives
        WHERE quest_id = ?
        ORDER BY sort_order ASC, objective_id ASC
    ');
    $objStmt->execute([$quest_id]);
    $objectives = $objStmt->fetchAll(PDO::FETCH_ASSOC);

    $pqStmt = $pdo->prepare("
        SELECT player_quest_id, player_id, status
        FROM player_quests
        WHERE quest_id = ? AND status IN ('active', 'ready')
    ");
    $pqStmt->execute([$quest_id]);
    $players = $pqStmt->fetchAll(PDO::FETCH_ASSOC);
    if (empty($players)) {
        return;
    }

    $ins = $pdo->prepare('
        INSERT INTO player_quest_objectives (player_quest_id, objective_id, current_count, is_completed)
        VALUES (?, ?, ?, ?)
        ON DUPLICATE KEY UPDATE objective_id = VALUES(objective_id)
    ');
    // Unique is (player_quest_id, objective_id) — ON DUPLICATE keeps existing counts.

    foreach ($players as $pq) {
        $playerQuestId = (int)$pq['player_quest_id'];
        $playerId = (int)$pq['player_id'];

        // Remove progresso de objetivos que não existem mais nesta quest.
        $pdo->prepare('
            DELETE pqo FROM player_quest_objectives pqo
            LEFT JOIN quest_objectives qo ON qo.objective_id = pqo.objective_id AND qo.quest_id = ?
            WHERE pqo.player_quest_id = ? AND qo.objective_id IS NULL
        ')->execute([$quest_id, $playerQuestId]);

        foreach ($objectives as $obj) {
            $objectiveId = (int)$obj['objective_id'];
            $exists = $pdo->prepare('
                SELECT 1 FROM player_quest_objectives
                WHERE player_quest_id = ? AND objective_id = ? LIMIT 1
            ');
            $exists->execute([$playerQuestId, $objectiveId]);
            if ($exists->fetchColumn()) {
                continue;
            }
            $params = questDecodeParams($obj['params_json'] ?? null);
            $initial = 0;
            $done = 0;
            if (($obj['objective_type'] ?? '') === 'talk') {
                $initial = 1;
                $done = 1;
            } elseif (($obj['objective_type'] ?? '') === 'collect') {
                $itemId = (int)($params['item_template_id'] ?? 0);
                $required = max(1, (int)($params['required_count'] ?? 1));
                $have = $itemId > 0 ? questCountPlayerItem($pdo, $playerId, $itemId) : 0;
                $initial = min($have, $required);
                $done = $have >= $required ? 1 : 0;
            }
            $ins->execute([$playerQuestId, $objectiveId, $initial, $done]);
        }

        questRefreshPlayerQuestProgress($pdo, $playerId, $playerQuestId);

        // Se ficou "ready" sem completar de verdade, volta para active.
        if (!questAllObjectivesComplete($pdo, $playerQuestId)) {
            $pdo->prepare("
                UPDATE player_quests SET status = 'active'
                WHERE player_quest_id = ? AND status = 'ready'
            ")->execute([$playerQuestId]);
        }
    }
}

function questPromoteToReadyIfComplete(PDO $pdo, int $player_quest_id): void
{
    if (!questAllObjectivesComplete($pdo, $player_quest_id)) {
        return;
    }
    $pdo->prepare("
        UPDATE player_quests SET status = 'ready'
        WHERE player_quest_id = ? AND status = 'active'
    ")->execute([$player_quest_id]);
}


function questGrantItemToPlayer(PDO $pdo, int $player_id, int $item_template_id, int $quantity): bool
{
    if ($item_template_id <= 0 || $quantity <= 0) {
        return false;
    }
    $tpl = $pdo->prepare('SELECT item_id, max_stack_size FROM item_templates WHERE item_id = ? LIMIT 1');
    $tpl->execute([$item_template_id]);
    $template = $tpl->fetch(PDO::FETCH_ASSOC);
    if (!$template) {
        return false;
    }
    $remaining = $quantity;
    $maxStack = max(1, (int)$template['max_stack_size']);
    while ($remaining > 0) {
        $chunk = min($remaining, $maxStack);
        $slot = npcVendorFindFreeSlot($pdo, $player_id);
        if ($slot === null) {
            return false;
        }
        $ins = $pdo->prepare('
            INSERT INTO player_inventory (player_id, item_template_id, quantity, slot_index)
            VALUES (?, ?, ?, ?)
        ');
        $ins->execute([$player_id, $item_template_id, $chunk, $slot]);
        enchant_apply_roll_to_inventory_id($pdo, (int)$pdo->lastInsertId());
        $remaining -= $chunk;
    }
    return true;
}

/**
 * EXP de guilda (recompensa guild_xp): soma na guilda do jogador e na contribuição dele.
 * Sem guilda = false (a quest completa mesmo assim).
 */
function questApplyGuildXp(PDO $pdo, int $player_id, int $amount): bool
{
    $m = $pdo->prepare('SELECT guild_id FROM guild_members WHERE player_id = ? LIMIT 1');
    $m->execute([$player_id]);
    $guildId = (int)($m->fetchColumn() ?: 0);
    if ($guildId <= 0) {
        return false;
    }
    $g = $pdo->prepare('SELECT guild_xp FROM guilds WHERE guild_id = ? FOR UPDATE');
    $g->execute([$guildId]);
    $xp = $g->fetchColumn();
    if ($xp === false) {
        return false;
    }
    $newXp = (int)$xp + $amount;
    $newLevel = function_exists('guild_calculate_level_from_xp')
        ? guild_calculate_level_from_xp($newXp)
        : max(1, (int)floor(sqrt($newXp / 1000.0)) + 1);
    $pdo->prepare('UPDATE guilds SET guild_xp = ?, guild_level = ?, ranking_score = ? WHERE guild_id = ?')
        ->execute([$newXp, $newLevel, $newXp, $guildId]);
    $pdo->prepare('UPDATE guild_members SET contribution_xp = contribution_xp + ? WHERE guild_id = ? AND player_id = ?')
        ->execute([$amount, $guildId, $player_id]);
    return true;
}

function questApplyReward(PDO $pdo, int $player_id, string $reward_type, int $amount, ?int $item_template_id, int $quantity): array
{
    $result = ['reward_type' => $reward_type, 'amount' => $amount, 'item_template_id' => $item_template_id, 'quantity' => $quantity];
    if ($reward_type === 'gold' && $amount > 0) {
        $pdo->prepare('UPDATE players SET gold = gold + ? WHERE id = ?')->execute([$amount, $player_id]);
        $goldStmt = $pdo->prepare('SELECT gold FROM players WHERE id = ?');
        $goldStmt->execute([$player_id]);
        $result['new_gold'] = (int)$goldStmt->fetchColumn();
    } elseif ($reward_type === 'experience' && $amount > 0) {
        $exp = umbra_grant_experience($pdo, $player_id, $amount, 'quest_reward', false);
        if ($exp === null) {
            throw new RuntimeException('Falha ao conceder experiência da recompensa de quest.');
        }
        $result['experience_grant'] = $exp;
    } elseif ($reward_type === 'item' && $item_template_id) {
        if (!questGrantItemToPlayer($pdo, $player_id, $item_template_id, max(1, $quantity))) {
            throw new RuntimeException('Inventário cheio ao conceder item de recompensa.');
        }
    } elseif ($reward_type === 'skill_points' && $amount > 0) {
        // bonus_points: o level up recalcula nível × 3 + bônus (não apaga o ganho da quest).
        $pdo->prepare('INSERT IGNORE INTO player_skill_points (player_id, total_points_earned, points_spent, points_available) VALUES (?, 0, 0, 0)')
            ->execute([$player_id]);
        $pdo->prepare('
            UPDATE player_skill_points
            SET bonus_points = bonus_points + ?, total_points_earned = total_points_earned + ?,
                points_available = points_available + ?
            WHERE player_id = ?
        ')->execute([$amount, $amount, $amount, $player_id]);
    } elseif ($reward_type === 'stat_points' && $amount > 0) {
        $has = $pdo->prepare('SELECT id FROM player_stat_points WHERE player_id = ? LIMIT 1');
        $has->execute([$player_id]);
        if (!$has->fetchColumn()) {
            $pdo->prepare('INSERT INTO player_stat_points (player_id, unspent_points) VALUES (?, 0)')->execute([$player_id]);
        }
        $pdo->prepare('UPDATE player_stat_points SET unspent_points = unspent_points + ? WHERE player_id = ?')
            ->execute([$amount, $player_id]);
    } elseif ($reward_type === 'companion' && $amount > 0) {
        // amount = companion_id. Já possui: não duplica (a recompensa vira só aviso).
        $ins = $pdo->prepare('INSERT IGNORE INTO player_companions (player_id, companion_id) VALUES (?, ?)');
        $ins->execute([$player_id, $amount]);
        $result['companion_granted'] = $ins->rowCount() > 0;
    } elseif ($reward_type === 'guild_xp' && $amount > 0) {
        $result['guild_xp_applied'] = questApplyGuildXp($pdo, $player_id, $amount);
    }
    return $result;
}

function questValidateDeliverItems(PDO $pdo, int $player_id, int $quest_id): ?string
{
    $deliverStmt = $pdo->prepare('
        SELECT qo.params_json FROM quest_objectives qo
        WHERE qo.quest_id = ? AND qo.objective_type = \'deliver\'
    ');
    $deliverStmt->execute([$quest_id]);
    foreach ($deliverStmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $params = questDecodeParams($row['params_json'] ?? null);
        $itemId = (int)($params['item_template_id'] ?? 0);
        $required = max(1, (int)($params['required_count'] ?? 1));
        $have = questCountPlayerItem($pdo, $player_id, $itemId);
        if ($have < $required) {
            return 'Itens insuficientes para entregar a quest.';
        }
    }
    return null;
}

function questRemoveDeliverObjectives(PDO $pdo, int $player_id, int $quest_id): bool
{
    $deliverStmt = $pdo->prepare('
        SELECT qo.params_json FROM quest_objectives qo
        WHERE qo.quest_id = ? AND qo.objective_type = \'deliver\'
    ');
    $deliverStmt->execute([$quest_id]);
    foreach ($deliverStmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $params = questDecodeParams($row['params_json'] ?? null);
        $itemId = (int)($params['item_template_id'] ?? 0);
        $required = max(1, (int)($params['required_count'] ?? 1));
        if (!questRemoveDeliverItems($pdo, $player_id, $itemId, $required)) {
            return false;
        }
    }
    return true;
}

function questRemoveDeliverItems(PDO $pdo, int $player_id, int $item_template_id, int $required): bool
{
    if ($item_template_id <= 0 || $required <= 0) {
        return true;
    }
    $have = questCountPlayerItem($pdo, $player_id, $item_template_id);
    if ($have < $required) {
        return false;
    }
    $remaining = $required;
    $stmt = $pdo->prepare('
        SELECT inventory_id, quantity FROM player_inventory
        WHERE player_id = ? AND item_template_id = ? AND auction_listing_id IS NULL
        ORDER BY slot_index ASC
    ');
    $stmt->execute([$player_id, $item_template_id]);
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        if ($remaining <= 0) {
            break;
        }
        $invId = (int)$row['inventory_id'];
        $qty = (int)$row['quantity'];
        if ($qty <= $remaining) {
            $pdo->prepare('DELETE FROM player_inventory WHERE inventory_id = ?')->execute([$invId]);
            $remaining -= $qty;
        } else {
            $pdo->prepare('UPDATE player_inventory SET quantity = quantity - ? WHERE inventory_id = ?')
                ->execute([$remaining, $invId]);
            $remaining = 0;
        }
    }
    return $remaining <= 0;
}

function questResolveTurnInNpcLabel(PDO $pdo, int $npc_template_id): string
{
    if ($npc_template_id <= 0) {
        return '';
    }
    $stmt = $pdo->prepare('
        SELECT COALESCE(NULLIF(TRIM(nv.vendor_display_name), \'\'), nt.npc_name) AS label
        FROM npc_templates nt
        LEFT JOIN npc_vendors nv ON nv.npc_template_id = nt.npc_template_id
        WHERE nt.npc_template_id = ?
        LIMIT 1
    ');
    $stmt->execute([$npc_template_id]);
    return (string)($stmt->fetchColumn() ?: '');
}

/** Unix (s) em que a run ativa expira; 0 = sem limite ou não ativa. */
function questExpiresAt(array $questRow, ?array $progressRow): int
{
    $limit = (int)($questRow['time_limit_minutes'] ?? 0);
    if ($limit <= 0 || !$progressRow || !in_array((string)$progressRow['status'], ['active'], true)) {
        return 0;
    }
    $acceptedTs = strtotime((string)($progressRow['accepted_at'] ?? ''));
    return $acceptedTs === false ? 0 : $acceptedTs + $limit * 60;
}

function questBuildDetailPayload(PDO $pdo, int $player_id, array $questRow, ?array $playerQuestRow): array
{
    $quest_id = (int)$questRow['quest_id'];
    $status = questResolveAvailability($pdo, $player_id, $questRow, $playerQuestRow);
    // Reoferta de repeatable: não mostrar progresso/id da run completed antiga.
    $progressRow = $playerQuestRow;
    if ($status === 'available' && $playerQuestRow
        && in_array((string)$playerQuestRow['status'], ['completed', 'failed'], true)) {
        $progressRow = null;
    }
    $objectives = questLoadObjectives($pdo, $quest_id);
    $progressMap = $progressRow ? questLoadPlayerObjectiveMap($pdo, (int)$progressRow['player_quest_id']) : [];
    $objOut = [];
    $seenObjectiveIds = [];
    foreach ($objectives as $obj) {
        $pid = (int)$obj['objective_id'];
        if (isset($seenObjectiveIds[$pid])) {
            continue;
        }
        $seenObjectiveIds[$pid] = true;
        $objOut[] = questFormatObjectiveForApi($obj, $progressMap[$pid] ?? null);
    }
    $rewards = array_map('questFormatRewardRow', questLoadRewards($pdo, $quest_id));
    $choices = array_map('questFormatRewardRow', questLoadRewardChoices($pdo, $quest_id));
    $acceptGrants = array_map(
        static fn(array $row) => questFormatItemQtyRow($row, 'grant_id'),
        questLoadAcceptGrants($pdo, $quest_id)
    );
    $startReqs = array_map(
        static fn(array $row) => questFormatItemQtyRow($row, 'requirement_id'),
        questLoadStartRequirements($pdo, $quest_id)
    );
    $turnInTemplateId = (int)($questRow['turn_in_npc_template_id'] ?? 0);
    $turnInNpcName = questResolveTurnInNpcLabel($pdo, $turnInTemplateId);
    return [
        'quest_id' => $quest_id,
        'quest_key' => $questRow['quest_key'],
        'title' => $questRow['title'],
        'description' => $questRow['description'] ?? '',
        'offer_text' => $questRow['offer_text'] ?? '',
        'turn_in_text' => $questRow['turn_in_text'] ?? '',
        'turn_in_npc_template_id' => $turnInTemplateId,
        'turn_in_npc_name' => $turnInNpcName,
        'min_level' => (int)$questRow['min_level'],
        'repeatable' => questRepeatType($questRow) !== 'none',
        // Quests v2
        'repeat_type' => questRepeatType($questRow),
        'max_level' => (int)($questRow['max_level'] ?? 0),
        'quest_category' => (string)($questRow['quest_category'] ?? 'side'),
        'time_limit_minutes' => (int)($questRow['time_limit_minutes'] ?? 0),
        'expires_at' => questExpiresAt($questRow, $progressRow),
        'status' => $status,
        'player_quest_id' => $progressRow ? (int)$progressRow['player_quest_id'] : 0,
        'objectives' => $objOut,
        'rewards' => $rewards,
        'reward_choices' => $choices,
        'accept_grants' => $acceptGrants,
        'start_requirements' => $startReqs,
    ];
}

function questGetNpcOffers(PDO $pdo, int $player_id, int $npc_template_id): array
{
    $stmt = $pdo->prepare('
        SELECT q.*, nqo.sort_order AS offer_sort
        FROM npc_quest_offers nqo
        INNER JOIN quests q ON q.quest_id = nqo.quest_id
        WHERE nqo.npc_template_id = ? AND q.is_active = 1
        ORDER BY nqo.sort_order ASC, q.quest_id ASC
    ');
    $stmt->execute([$npc_template_id]);
    $offers = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $questRow) {
        $playerQuest = questGetPlayerQuestRow($pdo, $player_id, (int)$questRow['quest_id']);
        if ($playerQuest && in_array($playerQuest['status'], ['active', 'ready'], true)) {
            $status = (string)$playerQuest['status'];
        } else {
            $status = questResolveAvailability($pdo, $player_id, $questRow, $playerQuest);
        }
        // Oculta quests bloqueadas (prerequisite/min_level) ou já concluídas (não repetíveis).
        if (in_array($status, ['locked', 'completed'], true)) {
            continue;
        }
        $offers[] = [
            'quest_id' => (int)$questRow['quest_id'],
            'quest_key' => $questRow['quest_key'],
            'title' => $questRow['title'],
            'offer_text' => $questRow['offer_text'] ?? '',
            'status' => $status,
            'sort_order' => (int)$questRow['offer_sort'],
        ];
    }
    return $offers;
}

function questAccept(PDO $pdo, int $player_id, int $quest_id, int $npc_template_id = 0): array
{
    $quest = questLoadQuestRow($pdo, $quest_id);
    if (!$quest) {
        return ['ok' => false, 'message' => 'Quest não encontrada.'];
    }
    $existing = questGetPlayerQuestRow($pdo, $player_id, $quest_id);
    if ($existing && in_array($existing['status'], ['active', 'ready'], true)) {
        return ['ok' => false, 'message' => 'Quest já está ativa.'];
    }
    $avail = questResolveAvailability($pdo, $player_id, $quest, $existing);
    if ($avail !== 'available') {
        return ['ok' => false, 'message' => 'Quest indisponível (' . $avail . ').'];
    }
    if (!questPlayerMeetsStartRequirements($pdo, $player_id, $quest_id)) {
        return ['ok' => false, 'message' => 'Você não possui o item necessário para iniciar esta quest.'];
    }
    if ($npc_template_id > 0) {
        $offerStmt = $pdo->prepare('SELECT 1 FROM npc_quest_offers WHERE npc_template_id = ? AND quest_id = ? LIMIT 1');
        $offerStmt->execute([$npc_template_id, $quest_id]);
        if (!$offerStmt->fetchColumn()) {
            return ['ok' => false, 'message' => 'Este NPC não oferece esta quest.'];
        }
    }
    try {
        $pdo->beginTransaction();
        // Rodada 19 (Q2): sem trava, dois aceites em paralelo criavam duas linhas e davam os itens de
        // aceite duas vezes (player_quests não tem índice único: repetíveis guardam o histórico).
        umbra_lock_players($pdo, $player_id);
        $existingTx = questGetPlayerQuestRow($pdo, $player_id, $quest_id);
        if ($existingTx && in_array($existingTx['status'], ['active', 'ready'], true)) {
            throw new RuntimeException('Quest já está ativa.');
        }
        if (!questPlayerMeetsStartRequirements($pdo, $player_id, $quest_id)) {
            throw new RuntimeException('Você não possui o item necessário para iniciar esta quest.');
        }
        $pdo->prepare('INSERT INTO player_quests (player_id, quest_id, status) VALUES (?, ?, \'active\')')
            ->execute([$player_id, $quest_id]);
        $player_quest_id = (int)$pdo->lastInsertId();
        foreach (questLoadObjectives($pdo, $quest_id) as $obj) {
            $params = questDecodeParams($obj['params_json'] ?? null);
            $initial = 0;
            $done = 0;
            if ($obj['objective_type'] === 'talk') {
                $done = 1;
                $initial = 1;
            } elseif ($obj['objective_type'] === 'collect') {
                $itemId = (int)($params['item_template_id'] ?? 0);
                $required = max(1, (int)($params['required_count'] ?? 1));
                $have = $itemId > 0 ? questCountPlayerItem($pdo, $player_id, $itemId) : 0;
                $initial = min($have, $required);
                $done = $have >= $required ? 1 : 0;
            } elseif ($obj['objective_type'] === 'reach_level') {
                // Já tem o nível: conta na hora (a zone credita os próximos level ups).
                $required = max(1, (int)($params['level'] ?? 1));
                $lvl = $pdo->prepare('SELECT level FROM players WHERE id = ?');
                $lvl->execute([$player_id]);
                $level = (int)($lvl->fetchColumn() ?: 1);
                $initial = min($level, $required);
                $done = $level >= $required ? 1 : 0;
            }
            $pdo->prepare('
                INSERT INTO player_quest_objectives (player_quest_id, objective_id, current_count, is_completed)
                VALUES (?, ?, ?, ?)
            ')->execute([$player_quest_id, (int)$obj['objective_id'], $initial, $done]);
        }
        // Rodada 19 (Q1): itens de aceite só se não ficaram com o jogador de um aceite anterior
        // (abandonar sem devolver tudo mantém o registro; ver questAbandon).
        $giveGrants = true;
        if (questLoadAcceptGrants($pdo, $quest_id) !== [] && questGrantLogAvailable($pdo)) {
            $log = $pdo->prepare('INSERT IGNORE INTO quest_accept_grant_log (player_id, quest_id) VALUES (?, ?)');
            $log->execute([$player_id, $quest_id]);
            $giveGrants = $log->rowCount() === 1;
        }
        if ($giveGrants) {
            questApplyAcceptGrants($pdo, $player_id, $quest_id);
        }
        // Re-sincroniza collect após grants (item concedido pode completar objetivo).
        foreach (questLoadObjectives($pdo, $quest_id) as $obj) {
            if ($obj['objective_type'] !== 'collect') {
                continue;
            }
            $params = questDecodeParams($obj['params_json'] ?? null);
            $itemId = (int)($params['item_template_id'] ?? 0);
            $required = max(1, (int)($params['required_count'] ?? 1));
            $have = $itemId > 0 ? questCountPlayerItem($pdo, $player_id, $itemId) : 0;
            $initial = min($have, $required);
            $done = $have >= $required ? 1 : 0;
            $pdo->prepare('
                UPDATE player_quest_objectives
                SET current_count = ?, is_completed = ?
                WHERE player_quest_id = ? AND objective_id = ?
            ')->execute([$initial, $done, $player_quest_id, (int)$obj['objective_id']]);
        }
        questRefreshPlayerQuestProgress($pdo, $player_id, $player_quest_id);
        $pdo->commit();
        $pq = questGetPlayerQuestRow($pdo, $player_id, $quest_id);
        return ['ok' => true, 'detail' => questBuildDetailPayload($pdo, $player_id, $quest, $pq)];
    } catch (Throwable $e) {
        if ($pdo->inTransaction()) {
            $pdo->rollBack();
        }
        error_log('questAccept: ' . $e->getMessage());
        $msg = ($e instanceof RuntimeException && !($e instanceof PDOException)) ? $e->getMessage() : 'Falha ao aceitar quest.';
        return ['ok' => false, 'message' => $msg];
    }
}

function questAbandon(PDO $pdo, int $player_id, int $quest_id): array
{
    $pq = questGetPlayerQuestRow($pdo, $player_id, $quest_id);
    if (!$pq || !in_array($pq['status'], ['active', 'ready'], true)) {
        return ['ok' => false, 'message' => 'Quest não está ativa.'];
    }
    try {
        $pdo->beginTransaction();
        umbra_lock_players($pdo, $player_id);
        $pq = questGetPlayerQuestRow($pdo, $player_id, $quest_id);
        if (!$pq || !in_array($pq['status'], ['active', 'ready'], true)) {
            throw new RuntimeException('Quest não está ativa.');
        }
        // Rodada 19 (Q1): devolvendo todos os itens de aceite, o próximo aceite dá de novo; senão o
        // registro fica e o próximo aceite não dá (antes: abandonar sem os itens e aceitar = itens de novo).
        $returnedAll = questRevokeAcceptGrants($pdo, $player_id, $quest_id);
        if ($returnedAll) {
            questClearGrantLog($pdo, $player_id, $quest_id);
        } elseif (!questGrantLogAvailable($pdo)) {
            throw new RuntimeException('Para abandonar, deixe na bolsa os itens recebidos ao aceitar a quest.');
        }
        $pdo->prepare('DELETE FROM player_quests WHERE player_quest_id = ?')->execute([(int)$pq['player_quest_id']]);
        $pdo->commit();
        return ['ok' => true, 'quest_id' => $quest_id];
    } catch (Throwable $e) {
        if ($pdo->inTransaction()) {
            $pdo->rollBack();
        }
        error_log('questAbandon: ' . $e->getMessage());
        $msg = ($e instanceof RuntimeException && !($e instanceof PDOException)) ? $e->getMessage() : 'Falha ao abandonar quest.';
        return ['ok' => false, 'message' => $msg];
    }
}


function questHasPendingChoiceRewards(PDO $pdo, int $quest_id): bool
{
    $stmt = $pdo->prepare('SELECT 1 FROM quest_reward_choices WHERE quest_id = ? LIMIT 1');
    $stmt->execute([$quest_id]);
    return (bool)$stmt->fetchColumn();
}

/** IDs distintos de choice_group_id para a quest (ordenados). */
function questDistinctChoiceGroups(PDO $pdo, int $quest_id): array
{
    $stmt = $pdo->prepare('
        SELECT DISTINCT choice_group_id
        FROM quest_reward_choices
        WHERE quest_id = ?
        ORDER BY choice_group_id ASC
    ');
    $stmt->execute([$quest_id]);
    $groups = [];
    foreach ($stmt->fetchAll(PDO::FETCH_COLUMN) ?: [] as $g) {
        $groups[] = (int)$g;
    }
    return $groups;
}

/**
 * Normaliza choice_ids do request (array ou choice_id único).
 * @return int[]
 */
function questNormalizeChoiceIds($choice_ids, $single_choice_id = 0): array
{
    $out = [];
    if (is_array($choice_ids)) {
        foreach ($choice_ids as $id) {
            $n = (int)$id;
            if ($n > 0) {
                $out[] = $n;
            }
        }
    }
    $single = (int)$single_choice_id;
    if ($single > 0 && !in_array($single, $out, true)) {
        $out[] = $single;
    }
    return array_values(array_unique($out));
}

function questTurnIn(PDO $pdo, int $player_id, int $quest_id, int $npc_template_id = 0): array
{
    $pq = questGetPlayerQuestRow($pdo, $player_id, $quest_id);
    if (!$pq || $pq['status'] !== 'ready') {
        return ['ok' => false, 'message' => 'Quest não está pronta para entrega.'];
    }
    $quest = questLoadQuestRow($pdo, $quest_id);
    if (!$quest) {
        return ['ok' => false, 'message' => 'Quest não encontrada.'];
    }
    if ($npc_template_id > 0 && !empty($quest['turn_in_npc_template_id'])) {
        if ((int)$quest['turn_in_npc_template_id'] !== $npc_template_id) {
            return ['ok' => false, 'message' => 'Entregue esta quest ao NPC correto.'];
        }
    }
    $player_quest_id = (int)$pq['player_quest_id'];
    $deliverError = questValidateDeliverItems($pdo, $player_id, $quest_id);
    if ($deliverError !== null) {
        return ['ok' => false, 'message' => $deliverError];
    }
    if (questHasPendingChoiceRewards($pdo, $quest_id)) {
        return [
            'ok' => true,
            'needs_reward_choice' => true,
            'quest_id' => $quest_id,
            'player_quest_id' => $player_quest_id,
            'reward_choices' => array_map('questFormatRewardRow', questLoadRewardChoices($pdo, $quest_id)),
        ];
    }
    try {
        $pdo->beginTransaction();
        // Rodada 19 (Q3): o status era conferido fora da transação e o UPDATE final não exigia 'ready':
        // duas entregas em paralelo davam a recompensa duas vezes. Agora reivindica a linha primeiro.
        umbra_lock_players($pdo, $player_id);
        $claim = $pdo->prepare("
            UPDATE player_quests SET status = 'completed', completed_at = NOW()
            WHERE player_quest_id = ? AND status = 'ready'
        ");
        $claim->execute([$player_quest_id]);
        if ($claim->rowCount() !== 1) {
            throw new RuntimeException('Quest não está pronta para entrega.');
        }
        if (!questRemoveDeliverObjectives($pdo, $player_id, $quest_id)) {
            throw new RuntimeException('Itens insuficientes para entregar a quest.');
        }
        $grants = [];
        foreach (questLoadRewards($pdo, $quest_id) as $reward) {
            if (!empty($reward['choice_group_id'])) {
                continue;
            }
            $grants[] = questApplyReward(
                $pdo,
                $player_id,
                $reward['reward_type'],
                (int)$reward['amount'],
                isset($reward['item_template_id']) ? (int)$reward['item_template_id'] : null,
                (int)($reward['quantity'] ?? 1)
            );
        }
        questClearGrantLog($pdo, $player_id, $quest_id);
        $pdo->commit();
        $goldStmt = $pdo->prepare('SELECT gold FROM players WHERE id = ?');
        $goldStmt->execute([$player_id]);
        return [
            'ok' => true,
            'needs_reward_choice' => false,
            'quest_id' => $quest_id,
            'rewards_granted' => $grants,
            'new_gold' => (int)$goldStmt->fetchColumn(),
        ];
    } catch (Throwable $e) {
        if ($pdo->inTransaction()) {
            $pdo->rollBack();
        }
        error_log('questTurnIn: ' . $e->getMessage());
        // Rodada 19: só mensagens nossas vão ao cliente (antes, qualquer exceção do banco).
        $msg = ($e instanceof RuntimeException && !($e instanceof PDOException)) ? $e->getMessage() : 'Falha ao entregar a quest.';
        return ['ok' => false, 'message' => $msg];
    }
}

/**
 * Completa a quest aplicando exatamente 1 choice por choice_group_id.
 * @param int[] $choice_ids
 */
function questChooseRewardAndComplete(PDO $pdo, int $player_id, int $quest_id, $choice_ids): array
{
    // Compat: chamada antiga com int único.
    if (!is_array($choice_ids)) {
        $choice_ids = [(int)$choice_ids];
    }
    $choice_ids = questNormalizeChoiceIds($choice_ids, 0);
    if (empty($choice_ids)) {
        return ['ok' => false, 'message' => 'Informe choice_ids (ou choice_id).'];
    }

    $pq = questGetPlayerQuestRow($pdo, $player_id, $quest_id);
    if (!$pq || $pq['status'] !== 'ready') {
        return ['ok' => false, 'message' => 'Quest não está pronta.'];
    }

    $requiredGroups = questDistinctChoiceGroups($pdo, $quest_id);
    if (empty($requiredGroups)) {
        return ['ok' => false, 'message' => 'Esta quest não tem escolhas de recompensa.'];
    }

    $placeholders = implode(',', array_fill(0, count($choice_ids), '?'));
    $params = $choice_ids;
    $params[] = $quest_id;
    $choiceStmt = $pdo->prepare("
        SELECT * FROM quest_reward_choices
        WHERE choice_id IN ($placeholders) AND quest_id = ?
    ");
    $choiceStmt->execute($params);
    $choices = $choiceStmt->fetchAll(PDO::FETCH_ASSOC) ?: [];
    if (count($choices) !== count($choice_ids)) {
        return ['ok' => false, 'message' => 'Escolha de recompensa inválida.'];
    }

    $pickedByGroup = [];
    $chosenMeta = [];
    foreach ($choices as $choice) {
        $gid = (int)$choice['choice_group_id'];
        $cid = (int)$choice['choice_id'];
        if (isset($pickedByGroup[$gid])) {
            return ['ok' => false, 'message' => 'Selecione apenas uma opção por grupo de recompensa.'];
        }
        $pickedByGroup[$gid] = $choice;
        $chosenMeta[] = ['choice_id' => $cid, 'choice_group_id' => $gid];
    }

    sort($requiredGroups);
    $pickedGroups = array_keys($pickedByGroup);
    sort($pickedGroups);
    if ($pickedGroups !== $requiredGroups) {
        return ['ok' => false, 'message' => 'Selecione exatamente uma recompensa em cada grupo.'];
    }

    $player_quest_id = (int)$pq['player_quest_id'];
    $chosenJson = json_encode(['choices' => $chosenMeta], JSON_UNESCAPED_UNICODE);
    try {
        $pdo->beginTransaction();
        // Rodada 19 (Q3): mesma reivindicação da entrega (duas escolhas em paralelo = recompensa dobrada).
        umbra_lock_players($pdo, $player_id);
        $claim = $pdo->prepare("
            UPDATE player_quests
            SET status = 'completed', completed_at = NOW(), chosen_rewards_json = ?
            WHERE player_quest_id = ? AND status = 'ready'
        ");
        $claim->execute([$chosenJson, $player_quest_id]);
        if ($claim->rowCount() !== 1) {
            throw new RuntimeException('Quest não está pronta.');
        }
        if (!questRemoveDeliverObjectives($pdo, $player_id, $quest_id)) {
            throw new RuntimeException('Itens insuficientes para entregar a quest.');
        }
        $grants = [];
        foreach ($pickedByGroup as $choice) {
            $grants[] = questApplyReward(
                $pdo,
                $player_id,
                $choice['reward_type'],
                (int)$choice['amount'],
                isset($choice['item_template_id']) ? (int)$choice['item_template_id'] : null,
                (int)($choice['quantity'] ?? 1)
            );
        }
        $fixed = [];
        foreach (questLoadRewards($pdo, $quest_id) as $reward) {
            if (!empty($reward['choice_group_id'])) {
                continue;
            }
            $fixed[] = questApplyReward(
                $pdo,
                $player_id,
                $reward['reward_type'],
                (int)$reward['amount'],
                isset($reward['item_template_id']) ? (int)$reward['item_template_id'] : null,
                (int)($reward['quantity'] ?? 1)
            );
        }
        questClearGrantLog($pdo, $player_id, $quest_id);
        $pdo->commit();
        $goldStmt = $pdo->prepare('SELECT gold FROM players WHERE id = ?');
        $goldStmt->execute([$player_id]);
        $primary = $grants[0] ?? null;
        if (is_array($primary)) {
            $primary['fixed_rewards'] = $fixed;
            $primary['choice_rewards'] = $grants;
        }
        return [
            'ok' => true,
            'quest_id' => $quest_id,
            'reward_granted' => $primary,
            'rewards_granted' => array_merge($grants, $fixed),
            'chosen_rewards' => $chosenMeta,
            'new_gold' => (int)$goldStmt->fetchColumn(),
        ];
    } catch (Throwable $e) {
        if ($pdo->inTransaction()) {
            $pdo->rollBack();
        }
        error_log('questChooseReward: ' . $e->getMessage());
        $msg = ($e instanceof RuntimeException && !($e instanceof PDOException)) ? $e->getMessage() : 'Falha ao entregar a quest.';
        return ['ok' => false, 'message' => $msg];
    }
}

function questGetJournal(PDO $pdo, int $player_id): array
{
    $stmt = $pdo->prepare("
        SELECT pq.*, q.quest_key, q.title, q.description
        FROM player_quests pq
        INNER JOIN quests q ON q.quest_id = pq.quest_id
        WHERE pq.player_id = ? AND pq.status IN ('active', 'ready', 'completed')
        ORDER BY FIELD(pq.status, 'ready', 'active', 'completed'), pq.accepted_at DESC
    ");
    $stmt->execute([$player_id]);
    $entries = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        if (in_array($row['status'], ['active', 'ready'], true)) {
            questRefreshPlayerQuestProgress($pdo, $player_id, (int)$row['player_quest_id']);
            $fresh = questGetPlayerQuestRow($pdo, $player_id, (int)$row['quest_id']);
            if ($fresh) {
                $row = array_merge($row, $fresh);
            }
            if ((string)$row['status'] === 'failed') {
                continue;  // tempo esgotado: sai do diário; pode aceitar de novo no NPC
            }
        }
        $quest = questLoadQuestRow($pdo, (int)$row['quest_id']);
        if (!$quest) {
            continue;
        }
        $detail = questBuildDetailPayload($pdo, $player_id, $quest, $row);
        $currentObjective = '';
        foreach ($detail['objectives'] as $obj) {
            if (empty($obj['is_completed'])) {
                $req = (int)$obj['required_count'];
                $cur = (int)$obj['current_count'];
                $currentObjective = $obj['description'] . ($req > 1 ? " ({$cur}/{$req})" : '');
                break;
            }
        }
        $entries[] = [
            'quest_id' => (int)$row['quest_id'],
            'title' => $row['title'],
            'status' => $row['status'],
            'quest_category' => $detail['quest_category'],
            'expires_at' => $detail['expires_at'],
            'current_objective' => $currentObjective,
            'detail' => $detail,
        ];
    }
    return $entries;
}

function questCountOffersForNpc(PDO $pdo, int $npc_template_id): int
{
    $stmt = $pdo->prepare('
        SELECT COUNT(*) FROM npc_quest_offers nqo
        INNER JOIN quests q ON q.quest_id = nqo.quest_id
        WHERE nqo.npc_template_id = ? AND q.is_active = 1
    ');
    $stmt->execute([$npc_template_id]);
    return (int)$stmt->fetchColumn();
}

/**
 * Melhor marcador overhead por npc_template_id para o jogador.
 * Prioridade: ready > available > active.
 *
 * @return list<array{npc_template_id:int,marker:string}>
 */
function questGetNpcMarkersForPlayer(PDO $pdo, int $player_id): array
{
    $rank = ['ready' => 3, 'available' => 2, 'active' => 1];
    /** @var array<int,string> $best */
    $best = [];

    $setBest = static function (int $templateId, string $marker) use (&$best, $rank): void {
        if ($templateId <= 0 || !isset($rank[$marker])) {
            return;
        }
        if (!isset($best[$templateId]) || $rank[$marker] > $rank[$best[$templateId]]) {
            $best[$templateId] = $marker;
        }
    };

    // Uma query: ofertas + quests ativas (evita questGetNpcOffers por template).
    $offerStmt = $pdo->query('
        SELECT nqo.npc_template_id, q.quest_id
        FROM npc_quest_offers nqo
        INNER JOIN quests q ON q.quest_id = nqo.quest_id
        WHERE q.is_active = 1
    ');
    $offerRows = $offerStmt ? $offerStmt->fetchAll(PDO::FETCH_ASSOC) : [];
    /** @var array<int,string> $questStatusCache */
    $questStatusCache = [];
    foreach ($offerRows as $row) {
        $tid = (int)$row['npc_template_id'];
        $qid = (int)$row['quest_id'];
        if ($tid <= 0 || $qid <= 0) {
            continue;
        }
        if (!isset($questStatusCache[$qid])) {
            $quest = questLoadQuestRow($pdo, $qid);
            if (!$quest) {
                $questStatusCache[$qid] = 'locked';
            } else {
                $playerQuest = questGetPlayerQuestRow($pdo, $player_id, $qid);
                if ($playerQuest && in_array($playerQuest['status'], ['active', 'ready'], true)) {
                    $questStatusCache[$qid] = (string)$playerQuest['status'];
                } else {
                    $questStatusCache[$qid] = questResolveAvailability($pdo, $player_id, $quest, $playerQuest);
                }
            }
        }
        $st = $questStatusCache[$qid];
        if (isset($rank[$st])) {
            $setBest($tid, $st);
        }
    }

    // Turn-in: quests ready do jogador → marcador no NPC de entrega.
    $readyStmt = $pdo->prepare("
        SELECT pq.quest_id, pq.player_quest_id, pq.status, q.turn_in_npc_template_id
        FROM player_quests pq
        INNER JOIN quests q ON q.quest_id = pq.quest_id
        WHERE pq.player_id = ? AND pq.status IN ('active', 'ready') AND q.is_active = 1
    ");
    $readyStmt->execute([$player_id]);
    foreach ($readyStmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        $pqId = (int)$row['player_quest_id'];
        questRefreshPlayerQuestProgress($pdo, $player_id, $pqId);
        $fresh = questGetPlayerQuestRow($pdo, $player_id, (int)$row['quest_id']);
        $status = $fresh ? (string)$fresh['status'] : (string)($row['status'] ?? '');
        if ($status !== 'ready') {
            continue;
        }
        $turnIn = (int)($row['turn_in_npc_template_id'] ?? 0);
        $setBest($turnIn, 'ready');
    }

    $out = [];
    foreach ($best as $templateId => $marker) {
        $out[] = [
            'npc_template_id' => (int)$templateId,
            'marker' => $marker,
        ];
    }
    usort($out, static function ($a, $b) {
        return $a['npc_template_id'] <=> $b['npc_template_id'];
    });
    return $out;
}
