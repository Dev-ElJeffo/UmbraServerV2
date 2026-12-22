<?php
/**
 * Helper: visual meshes por item (multi-slot + override por classe).
 */

/** Slots com mesh visual no cliente UE. */
function item_visual_valid_slots(): array
{
    return ['head', 'chest', 'legs', 'feet', 'hands', 'main_hand', 'off_hand'];
}

/** Máximo de peças (SKMs) de um mesmo item num mesmo slot visual (ex.: peitoral = parte de cima + de baixo). */
function item_visual_max_parts_per_slot(): int
{
    return 6;
}

/** Nome opcional da peça (só organização no Manager): até 32 caracteres, sem controle. */
function item_visual_sanitize_part_name($raw): string
{
    if (!is_string($raw)) {
        return '';
    }
    $name = trim(preg_replace('/[\x00-\x1F\x7F]/u', '', $raw));
    return mb_substr($name, 0, 32);
}

/** Ordem estável de equipment_slot para desempate. */
function item_visual_equipment_slot_order(): array
{
    return [
        'head', 'chest', 'legs', 'feet', 'hands',
        'main_hand', 'off_hand', 'ring', 'amulet',
        'necklace', 'earring', 'bracelet', 'mount', 'belt',
    ];
}

function item_templates_has_visual_meshes_json(PDO $pdo): bool
{
    static $cached = null;
    if ($cached !== null) {
        return $cached;
    }
    try {
        $chk = $pdo->query("SHOW COLUMNS FROM item_templates LIKE 'visual_meshes_json'");
        $cached = $chk && $chk->rowCount() > 0;
    } catch (Exception $e) {
        $cached = false;
    }
    return $cached;
}

/**
 * Sanitiza hide_body_slots: nomes de slot de material do body separados por vírgula.
 * Só [A-Za-z0-9_], sem duplicatas, até 256 caracteres. Vazio = não esconde nada.
 *
 * @param mixed $raw string "Hands,Feet" ou array
 */
function item_visual_sanitize_hide_body_slots($raw): string
{
    if (is_array($raw)) {
        $raw = implode(',', array_map('strval', $raw));
    }
    if (!is_string($raw) || $raw === '') {
        return '';
    }
    $names = [];
    foreach (preg_split('/[,;]/', $raw) as $part) {
        $name = preg_replace('/[^A-Za-z0-9_]/', '', trim($part));
        if ($name !== '' && !in_array($name, $names, true)) {
            $names[] = $name;
        }
    }
    $out = implode(',', $names);
    return strlen($out) > 256 ? substr($out, 0, 256) : $out;
}

/**
 * Sanitiza o material da peça (cor do conjunto): path de objeto em /Game/, até 256 bytes
 * (limite do opcode 117). Inválido ou vazio = usa o material da própria malha.
 *
 * @param mixed $raw
 */
function item_visual_sanitize_material_path($raw): string
{
    if (!is_string($raw)) {
        return '';
    }
    $path = trim($raw);
    if (strlen($path) > 256 || !preg_match('#^/Game/[A-Za-z0-9_/\-]+\.[A-Za-z0-9_\-]+$#', $path)) {
        return '';
    }
    return $path;
}

/**
 * Normaliza lista de entradas [{slot, path, hide_hair?, hide_body_slots?, material?}] ->
 * [['equipment_slot'=>..., 'skeletal_mesh_path'=>..., 'hide_hair'=>bool, 'hide_body_slots'=>string, 'material'=>string]]
 *
 * @param array<int, array<string, mixed>> $entries
 * @return array<int, array<string, mixed>>
 */
function item_visual_normalize_entries(array $entries): array
{
    $valid = item_visual_valid_slots();
    $out = [];
    foreach ($entries as $entry) {
        if (!is_array($entry)) {
            continue;
        }
        $slot = isset($entry['slot']) ? trim((string)$entry['slot']) : '';
        if ($slot === '' && isset($entry['equipment_slot'])) {
            $slot = trim((string)$entry['equipment_slot']);
        }
        $path = isset($entry['path']) ? trim((string)$entry['path']) : '';
        if ($path === '' && isset($entry['skeletal_mesh_path'])) {
            $path = trim((string)$entry['skeletal_mesh_path']);
        }
        if ($slot === '' || $path === '' || !in_array($slot, $valid, true)) {
            continue;
        }
        $hideHair = false;
        if (array_key_exists('hide_hair', $entry)) {
            $raw = $entry['hide_hair'];
            $hideHair = ($raw === true || $raw === 1 || $raw === '1' || $raw === 'true');
        }
        $normalized = [
            'equipment_slot' => $slot,
            'skeletal_mesh_path' => $path,
        ];
        if ($hideHair) {
            $normalized['hide_hair'] = true;
        }
        $hideBody = item_visual_sanitize_hide_body_slots($entry['hide_body_slots'] ?? '');
        if ($hideBody !== '') {
            $normalized['hide_body_slots'] = $hideBody;
        }
        $material = item_visual_sanitize_material_path($entry['material'] ?? '');
        if ($material !== '') {
            $normalized['material'] = $material;
        }
        $part = item_visual_sanitize_part_name($entry['part'] ?? '');
        if ($part !== '') {
            $normalized['part'] = $part;
        }
        $out[] = $normalized;
    }
    return $out;
}

/**
 * @param mixed $json Raw JSON string, array ou null
 * @return array{default: array, by_class: array<string, array>}
 */
function parse_item_visual_meshes_json($json): array
{
    $empty = ['default' => [], 'by_class' => []];
    if ($json === null || $json === '') {
        return $empty;
    }
    if (is_string($json)) {
        $decoded = json_decode($json, true);
        if (json_last_error() !== JSON_ERROR_NONE || !is_array($decoded)) {
            return $empty;
        }
        $json = $decoded;
    }
    if (!is_array($json)) {
        return $empty;
    }

    $default = item_visual_normalize_entries($json['default'] ?? []);
    $byClass = [];
    if (isset($json['by_class']) && is_array($json['by_class'])) {
        foreach ($json['by_class'] as $classKey => $classEntries) {
            if (!is_array($classEntries)) {
                continue;
            }
            $classId = (string)(int)$classKey;
            if ((int)$classId <= 0) {
                continue;
            }
            $normalized = item_visual_normalize_entries($classEntries);
            if (!empty($normalized)) {
                $byClass[$classId] = $normalized;
            }
        }
    }

    return ['default' => $default, 'by_class' => $byClass];
}

/**
 * Valida e serializa payload para persistência.
 *
 * @param mixed $input string JSON ou array
 * @return array{ok: bool, json: ?string, error: ?string}
 */
function validate_item_visual_meshes_for_storage($input): array
{
    if ($input === null || $input === '') {
        return ['ok' => true, 'json' => null, 'error' => null];
    }
    if (is_string($input)) {
        $parsed = parse_item_visual_meshes_json($input);
    } elseif (is_array($input)) {
        $parsed = parse_item_visual_meshes_json($input);
    } else {
        return ['ok' => false, 'json' => null, 'error' => 'visual_meshes_json inválido'];
    }

    // Persiste também hide_hair e hide_body_slots (antes só slot/path eram gravados).
    $toStorage = static function ($e) {
        $row = ['slot' => $e['equipment_slot'], 'path' => $e['skeletal_mesh_path']];
        if (!empty($e['hide_hair'])) {
            $row['hide_hair'] = true;
        }
        if (!empty($e['hide_body_slots'])) {
            $row['hide_body_slots'] = $e['hide_body_slots'];
        }
        if (!empty($e['material'])) {
            $row['material'] = $e['material'];
        }
        if (!empty($e['part'])) {
            $row['part'] = $e['part'];
        }
        return $row;
    };
    $payload = [
        'default' => array_map($toStorage, $parsed['default']),
        'by_class' => [],
    ];
    foreach ($parsed['by_class'] as $classId => $entries) {
        $payload['by_class'][(string)$classId] = array_map($toStorage, $entries);
    }

    if (empty($payload['default']) && empty($payload['by_class'])) {
        return ['ok' => true, 'json' => null, 'error' => null];
    }

    return [
        'ok' => true,
        'json' => json_encode($payload, JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES),
        'error' => null,
    ];
}

/**
 * Resolve entradas visuais de um template para uma class_id.
 *
 * @param array<string, mixed> $templateRow
 * @return array<int, array<string, string>>
 */
function resolve_item_visual_entries(array $templateRow, int $classId): array
{
    $equipmentSlot = isset($templateRow['equipment_slot'])
        ? trim((string)$templateRow['equipment_slot'])
        : 'none';

    $parsed = ['default' => [], 'by_class' => []];
    if (!empty($templateRow['visual_meshes_json'])) {
        $parsed = parse_item_visual_meshes_json($templateRow['visual_meshes_json']);
    }

    $classKey = (string)$classId;
    if ($classId > 0 && !empty($parsed['by_class'][$classKey])) {
        return $parsed['by_class'][$classKey];
    }
    if (!empty($parsed['default'])) {
        return $parsed['default'];
    }

    // Fallback legado
    $legacyPath = isset($templateRow['skeletal_mesh_path'])
        ? trim((string)$templateRow['skeletal_mesh_path'])
        : '';
    if ($legacyPath !== '' && $equipmentSlot !== '' && $equipmentSlot !== 'none') {
        return item_visual_normalize_entries([
            ['slot' => $equipmentSlot, 'path' => $legacyPath],
        ]);
    }

    return [];
}

/**
 * Agrega visual de todos os itens equipados com regra de conflito.
 * O conflito entre ITENS decide qual item vence cada slot visual (prioridade: o slot do item
 * coincide com o slot visual; depois a ordem de slot). O item vencedor leva TODAS as suas peças
 * naquele slot (até item_visual_max_parts_per_slot()), na ordem em que foram cadastradas.
 *
 * @return array<int, array<string, string>>
 */
function aggregate_player_equipped_visual(PDO $pdo, int $playerId, int $classId): array
{
    $hasVisualJson = item_templates_has_visual_meshes_json($pdo);
    $hasSkmPath = false;
    try {
        $chk = $pdo->query("SHOW COLUMNS FROM item_templates LIKE 'skeletal_mesh_path'");
        $hasSkmPath = $chk && $chk->rowCount() > 0;
    } catch (Exception $e) {
        $hasSkmPath = false;
    }

    $visualJsonCol = $hasVisualJson ? 'it.visual_meshes_json,' : '';
    $skmCol = $hasSkmPath ? 'it.skeletal_mesh_path,' : '';

    $sql = "
        SELECT pi.inventory_id,
               it.item_id,
               it.equipment_slot,
               {$visualJsonCol}
               {$skmCol}
               it.item_name
        FROM player_inventory pi
        INNER JOIN item_templates it ON pi.item_template_id = it.item_id
        WHERE pi.player_id = :player_id
          AND pi.is_equipped = TRUE
        ORDER BY it.equipment_slot ASC, pi.inventory_id ASC
    ";
    $stmt = $pdo->prepare($sql);
    $stmt->execute(['player_id' => $playerId]);
    $rows = $stmt->fetchAll(PDO::FETCH_ASSOC);

    $slotOrder = item_visual_equipment_slot_order();
    $orderIndex = array_flip($slotOrder);

    /**
     * Por slot visual: um candidato por ITEM, com a lista das peças dele.
     * @var array<string, array<int, array{priority: int, order: int, inv: int, parts: array<int, array<string, mixed>>}>> $candidates
     */
    $candidates = [];

    foreach ($rows as $row) {
        $itemEquipSlot = trim((string)($row['equipment_slot'] ?? 'none'));
        $itemOrder = $orderIndex[$itemEquipSlot] ?? 999;
        $invId = (int)($row['inventory_id'] ?? 0);
        $entries = resolve_item_visual_entries($row, $classId);
        foreach ($entries as $entry) {
            $visualSlot = $entry['equipment_slot'];
            $key = $visualSlot . '#' . $invId;
            if (!isset($candidates[$visualSlot][$key])) {
                $candidates[$visualSlot][$key] = [
                    'priority' => ($visualSlot === $itemEquipSlot) ? 1 : 2,
                    'order' => $itemOrder,
                    'inv' => $invId,
                    'parts' => [],
                ];
            }
            $candidates[$visualSlot][$key]['parts'][] = $entry;
        }
    }

    $maxParts = item_visual_max_parts_per_slot();
    $result = [];
    foreach ($candidates as $visualSlot => $byItem) {
        $list = array_values($byItem);
        usort($list, static function ($a, $b) {
            if ($a['priority'] !== $b['priority']) {
                return $a['priority'] <=> $b['priority'];
            }
            if ($a['order'] !== $b['order']) {
                return $b['order'] <=> $a['order'];
            }
            return $a['inv'] <=> $b['inv'];
        });
        foreach (array_slice($list[0]['parts'], 0, $maxParts) as $part) {
            $rowOut = [
                'equipment_slot' => $visualSlot,
                'skeletal_mesh_path' => $part['skeletal_mesh_path'],
            ];
            if (!empty($part['hide_hair'])) {
                $rowOut['hide_hair'] = true;
            }
            if (!empty($part['hide_body_slots'])) {
                $rowOut['hide_body_slots'] = $part['hide_body_slots'];
            }
            if (!empty($part['material'])) {
                $rowOut['material'] = $part['material'];
            }
            $result[] = $rowOut;
        }
    }

    // ordena por slot mantendo a ordem das peças dentro do slot (usort não é estável no PHP < 8)
    $indexed = [];
    foreach ($result as $i => $r) {
        $indexed[] = [$orderIndex[$r['equipment_slot']] ?? 999, $i, $r];
    }
    usort($indexed, static function ($a, $b) {
        return $a[0] === $b[0] ? $a[1] <=> $b[1] : $a[0] <=> $b[0];
    });
    return array_map(static fn ($x) => $x[2], $indexed);
}

/** Chaves aceitas em classes.showcase_set (mesmas da marca [conjunto:<chave>_...] dos itens). */
function class_showcase_set_keys(): array
{
    return ['offense', 'defense', 'pvp', 'pve'];
}

/**
 * Visual do conjunto nível 50 que a classe veste na fila do palco da criação: armadura + arma do conjunto
 * (marca [conjunto:<set>_<classe>_armadura|arma], a mesma dos bots). Acessórios não têm malha.
 * Set inválido ou vazio = lista vazia (personagem sem armadura).
 *
 * @return array<int, array<string, mixed>> entradas no formato de aggregate_player_equipped_visual
 */
function class_showcase_visual(PDO $pdo, int $classId, string $className, ?string $setKey): array
{
    $setKey = strtolower(trim((string)$setKey));
    $className = strtolower(preg_replace('/[^A-Za-z0-9]/', '', $className));
    if ($classId <= 0 || $className === '' || !in_array($setKey, class_showcase_set_keys(), true)
        || !item_templates_has_visual_meshes_json($pdo)) {
        return [];
    }
    $stmt = $pdo->prepare("
        SELECT item_id, equipment_slot, visual_meshes_json
        FROM item_templates
        WHERE required_level = 50
          AND (item_description LIKE :armor OR item_description LIKE :weapon)
        ORDER BY item_id ASC
    ");
    $prefix = '%[conjunto:' . $setKey . '\\_' . $className . '\\_';
    $stmt->execute(['armor' => $prefix . 'armadura]%', 'weapon' => $prefix . 'arma]%']);

    $slotOrder = array_flip(item_visual_equipment_slot_order());
    $out = [];
    foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $row) {
        foreach (resolve_item_visual_entries($row, $classId) as $entry) {
            $rowOut = [
                'equipment_slot' => $entry['equipment_slot'],
                'skeletal_mesh_path' => $entry['skeletal_mesh_path'],
            ];
            foreach (['hide_hair', 'hide_body_slots', 'material'] as $k) {
                if (!empty($entry[$k])) {
                    $rowOut[$k] = $entry[$k];
                }
            }
            $out[] = $rowOut;
        }
    }
    usort($out, static fn ($a, $b) => ($slotOrder[$a['equipment_slot']] ?? 999) <=> ($slotOrder[$b['equipment_slot']] ?? 999));
    return $out;
}
