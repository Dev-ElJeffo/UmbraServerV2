<?php
/**
 * POST /api/admin/generate_arena_bots.php — cria personagens bot para um perfil (etapa D3, botão "Gerar bots").
 * Body: profile_id, count (1-50).
 * Cada bot é um personagem de verdade na conta de sistema umbra_bots (is_bot = 1), nível 1 com os atributos
 * base da classe (o servidor aplica nível, pontos, kit e skills do perfil a cada partida), mais a linha em
 * player_stat_points e no pool (arena_bots). Nome: com name_pattern, <prefixo><NN> (NN continua do maior
 * número já usado); sem prefixo, um nome com cara de jogador (sílabas sorteadas, às vezes com número ou _).
 * Depois: reload_arena (o Manager faz sozinho).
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

/** Nome com cara de jogador: 2 ou 3 sílabas, às vezes com número ou "_" no fim (até 20, [A-Za-z0-9_]). */
function gen_bots_player_like_name(): string
{
    $first = ['Kae', 'Bru', 'Ro', 'Tho', 'Val', 'Gor', 'Hro', 'Ska', 'Ul', 'Dra', 'Al', 'Se', 'Lu', 'Ive', 'Cas',
        'O', 'Be', 'Ga', 'The', 'Mar', 'Ny', 'Mor', 'Ves', 'Za', 'Li', 'Cor', 'Ys', 'Ma', 'Sor', 'E', 'Au', 'Mi',
        'So', 'Ond', 'Ce', 'Ra', 'Ves', 'Ke', 'Zep', 'Qui', 'Shen', 'Ryu', 'Ta', 'Mei', 'Ka', 'Han', 'Bao', 'Jin'];
    $mid = ['', '', 'la', 'ri', 'the', 'no', 'va', 'ma', 'ro', 'li', 'de', 'sa'];
    $last = ['thor', 'hart', 'var', 'grim', 'drek', 'ran', 'dan', 'rn', 'gar', 'mir', 'dric', 'fin', 'nor', 'lios',
        'sian', 'riel', 'dikt', 'hor', 'ron', 'lus', 'xara', 'vhen', 'per', 'this', 'lith', 'vane', 'olde', 'char',
        'wind', 'veil', 'wen', 'relia', 'bel', 'lenne', 'saly', 'dine', 'stin', 'cel', 'brose', 'ora', 'dek', 'xis',
        'ven', 'strel', 'nira', 'usk', 'lon', 'phra', 'jar', 'llon', 'lao', 'ko', 'vin', 'lun', 'zuro', 'zo', 'tien',
        'woo', 'ssai', 'to'];
    $name = $first[random_int(0, count($first) - 1)] . $mid[random_int(0, count($mid) - 1)]
        . $last[random_int(0, count($last) - 1)];
    $tail = random_int(1, 10);
    if ($tail <= 2) {
        $name .= (string)random_int(1, 99);
    } elseif ($tail === 3) {
        $name .= '_';
    }
    return ucfirst(strtolower(substr($name, 0, 20)));
}

function gen_bots_fail(int $code, string $message): void
{
    http_response_code($code);
    echo json_encode(['success' => false, 'message' => $message], JSON_UNESCAPED_UNICODE);
    exit;
}

$profileId = (int)($data['profile_id'] ?? 0);
$count = (int)($data['count'] ?? 0);
if ($profileId <= 0) {
    gen_bots_fail(400, 'profile_id obrigatório');
}
if ($count < 1 || $count > 50) {
    gen_bots_fail(400, 'Quantidade: de 1 a 50 por vez');
}
const ARENA_BOT_POOL_MAX_PER_PROFILE = 200;
const ARENA_BOT_NAME_MAX = 20;

try {
    $pdo = getConnection();
    if (!arena_has_bot_tables($pdo)) {
        gen_bots_fail(409, 'Tabelas de bots ausentes: rode create_arena_bots.sql');
    }
    $acc = $pdo->query("SELECT id FROM accounts WHERE username = 'umbra_bots' LIMIT 1")->fetchColumn();
    if ($acc === false) {
        gen_bots_fail(409, 'Conta de sistema umbra_bots ausente: rode create_arena_bots.sql');
    }
    $accountId = (int)$acc;

    $st = $pdo->prepare(
        'SELECT p.class_id, p.name_pattern, c.class_name, c.base_strength, c.base_dexterity, c.base_intelligence,
                c.base_vitality, c.base_luck, c.base_health, c.base_mana, c.base_stamina,
                (SELECT COUNT(*) FROM arena_bots ab WHERE ab.profile_id = p.profile_id) AS bot_count
         FROM arena_bot_profiles p
         JOIN classes c ON c.class_id = p.class_id
         WHERE p.profile_id = ?'
    );
    $st->execute([$profileId]);
    $prof = $st->fetch(PDO::FETCH_ASSOC);
    if ($prof === false) {
        gen_bots_fail(404, 'Perfil não encontrado (ou a classe dele não existe)');
    }
    if ((int)$prof['bot_count'] + $count > ARENA_BOT_POOL_MAX_PER_PROFILE) {
        gen_bots_fail(409, 'O perfil passaria de ' . ARENA_BOT_POOL_MAX_PER_PROFILE . ' bots (tem '
            . (int)$prof['bot_count'] . ')');
    }

    $prefix = (string)$prof['name_pattern'];
    $playerLike = $prefix === '';
    if ($playerLike) {
        $prefix = 'Bot' . preg_replace('/[^A-Za-z0-9]/', '', (string)$prof['class_name']);
    }
    $prefix = substr($prefix, 0, ARENA_BOT_NAME_MAX - 3);
    if (strlen($prefix) < 1) {
        $prefix = 'Bot';
    }

    // Próximo número livre depois do maior <prefixo><dígitos> já existente (qualquer conta).
    $like = str_replace(['\\', '%', '_'], ['\\\\', '\\%', '\\_'], $prefix) . '%';
    $names = $pdo->prepare('SELECT character_name FROM players WHERE character_name LIKE ?');
    $names->execute([$like]);
    $taken = [];
    $next = 1;
    foreach ($names->fetchAll(PDO::FETCH_COLUMN) as $n) {
        $n = (string)$n;
        $taken[strtolower($n)] = true;
        $suffix = substr($n, strlen($prefix));
        if ($suffix !== '' && ctype_digit($suffix)) {
            $next = max($next, (int)$suffix + 1);
        }
    }

    // head = 1: cabeça padrão da classe (no cliente, 0 = sem cabeça).
    $insPlayer = $pdo->prepare(
        "INSERT INTO players (
            account_id, character_name, level, experience, next_level_exp, pos_x, pos_y, pos_z, current_zone,
            health, max_health, mana, max_mana, stamina, max_stamina, strength, dexterity, intelligence, vitality,
            hair, head, class_id, faction_id, current_guild_id, equipped_title_id, selected_class, luck, pvp, chaos,
            honor, created_at, is_bot
        ) VALUES (
            ?, ?, 1, 0, 1000, 0.0, 0.0, 0.0, 'Tutorial',
            ?, ?, ?, ?, ?, ?, ?, ?, ?, ?,
            0, 1, ?, NULL, NULL, NULL, ?, ?, 0, 0,
            0, NOW(), 1
        )"
    );
    $insPoints = $pdo->prepare('INSERT INTO player_stat_points (player_id, unspent_points) VALUES (?, 0)');
    $insPool = $pdo->prepare('INSERT INTO arena_bots (bot_player_id, profile_id) VALUES (?, ?)');

    $hp = (int)$prof['base_health'];
    $mp = (int)$prof['base_mana'];
    $sta = (int)$prof['base_stamina'];
    $classId = (int)$prof['class_id'];
    $created = [];
    $pdo->beginTransaction();
    $exists = $pdo->prepare('SELECT 1 FROM players WHERE character_name = ? LIMIT 1');
    $tries = 0;
    while (count($created) < $count) {
        if ($playerLike) {
            // Sorteio com teto de tentativas; nome já usado (qualquer conta) é descartado.
            if (++$tries > $count * 50) {
                $pdo->rollBack();
                gen_bots_fail(409, 'Não achei nomes livres suficientes; tente uma quantidade menor');
            }
            $name = gen_bots_player_like_name();
            if (strlen($name) < 3 || isset($taken[strtolower($name)])) {
                continue;
            }
            $exists->execute([$name]);
            if ($exists->fetchColumn() !== false) {
                $taken[strtolower($name)] = true;
                continue;
            }
        } else {
            if ($next > 999) {
                $pdo->rollBack();
                gen_bots_fail(409, "Sem números livres para o prefixo {$prefix} (limite 999)");
            }
            $digits = max(2, strlen((string)$next));
            $name = $prefix . str_pad((string)$next, $digits, '0', STR_PAD_LEFT);
            $next++;
            if (strlen($name) > ARENA_BOT_NAME_MAX || isset($taken[strtolower($name)])) {
                continue;
            }
        }
        $insPlayer->execute([
            $accountId, $name, $hp, $hp, $mp, $mp, $sta, $sta,
            (int)$prof['base_strength'], (int)$prof['base_dexterity'], (int)$prof['base_intelligence'],
            (int)$prof['base_vitality'], $classId, $classId, (int)$prof['base_luck'],
        ]);
        $playerId = (int)$pdo->lastInsertId();
        $insPoints->execute([$playerId]);
        $insPool->execute([$playerId, $profileId]);
        $taken[strtolower($name)] = true;
        $created[] = ['player_id' => $playerId, 'name' => $name];
    }
    $pdo->commit();

    auditAdminWrite('generate_arena_bots', "profile_id={$profileId};count={$count}", 'arena_bot_profile', $profileId,
        ['bots' => $created]);
    echo json_encode(['success' => true, 'message' => count($created) . ' bot(s) criado(s)', 'bots' => $created,
        'pool_size' => (int)$prof['bot_count'] + count($created)], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    if (isset($pdo) && $pdo->inTransaction()) {
        $pdo->rollBack();
    }
    error_log('[admin/generate_arena_bots] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
