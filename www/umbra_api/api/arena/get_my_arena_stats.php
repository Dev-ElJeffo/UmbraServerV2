<?php
/**
 * GET|POST /api/arena/get_my_arena_stats.php — números da arena do personagem do token (etapa C).
 * Entrada: token (JWT).
 * Resposta: season{season_id, name}, modes[{mode, rating, wins, losses, draws}] (1, 3 e 5; sem partidas =
 *           rating 0), honor_total, honor_today, honor_daily_cap, penalty_seconds,
 *           recent[{match_id, mode, result, kills, deaths, assists, rating_before, rating_after, honor, ended_at}].
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: GET, POST, OPTIONS');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(200);
    exit;
}

require_once __DIR__ . '/arena_bootstrap.php';
$data = arena_request_data();

try {
    $pdo = getConnection();
    $playerId = arena_require_player($pdo, $data);
    $season = arena_active_season($pdo);

    $modes = [];
    $byMode = [];
    if ($season['season_id'] > 0) {
        $stmt = $pdo->prepare(
            'SELECT mode, rating, wins, losses, draws FROM arena_ratings WHERE player_id = :pid AND season_id = :season'
        );
        $stmt->execute([':pid' => $playerId, ':season' => $season['season_id']]);
        foreach ($stmt->fetchAll(PDO::FETCH_ASSOC) as $r) {
            $byMode[(int)$r['mode']] = $r;
        }
    }
    foreach ([1, 3, 5] as $m) {
        $r = $byMode[$m] ?? null;
        $modes[] = [
            'mode' => $m,
            'rating' => $r ? (int)$r['rating'] : 0,
            'wins' => $r ? (int)$r['wins'] : 0,
            'losses' => $r ? (int)$r['losses'] : 0,
            'draws' => $r ? (int)$r['draws'] : 0,
        ];
    }

    $hp = $pdo->prepare('SELECT honor FROM players WHERE id = :pid');
    $hp->execute([':pid' => $playerId]);
    $honorTotal = (int)$hp->fetchColumn();

    $honorToday = 0;
    if ($pdo->query("SHOW TABLES LIKE 'arena_honor_daily'")->fetch()) {
        $ht = $pdo->prepare('SELECT honor FROM arena_honor_daily WHERE player_id = :pid AND day = CURDATE()');
        $ht->execute([':pid' => $playerId]);
        $honorToday = (int)$ht->fetchColumn();
    }
    $cap = 0;
    $hasSettings = (bool)$pdo->query("SHOW TABLES LIKE 'arena_settings'")->fetch();
    if ($hasSettings && $pdo->query("SHOW COLUMNS FROM arena_settings LIKE 'honor_daily_cap'")->fetch()) {
        $cap = (int)$pdo->query('SELECT MAX(honor_daily_cap) FROM arena_settings')->fetchColumn();
    }

    $penalty = 0;
    if ($pdo->query("SHOW TABLES LIKE 'arena_queue_penalties'")->fetch()) {
        $pp = $pdo->prepare(
            'SELECT GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), until_at)) FROM arena_queue_penalties WHERE player_id = :pid'
        );
        $pp->execute([':pid' => $playerId]);
        $penalty = (int)$pp->fetchColumn();
    }

    $recent = [];
    if (!$pdo->query("SHOW TABLES LIKE 'arena_match_players'")->fetch()) {
        echo json_encode(['success' => true, 'season' => $season, 'modes' => $modes, 'honor_total' => $honorTotal,
            'honor_today' => $honorToday, 'honor_daily_cap' => $cap, 'penalty_seconds' => $penalty, 'recent' => []],
            JSON_UNESCAPED_UNICODE);
        exit;
    }
    $hasRating = $pdo->query("SHOW COLUMNS FROM arena_match_players LIKE 'rating_after'")->fetch();
    $extra = $hasRating ? 'mp.rating_before, mp.rating_after, mp.honor' : '0 AS rating_before, 0 AS rating_after, 0 AS honor';
    $rs = $pdo->prepare(
        "SELECT m.match_id, m.mode, mp.result, mp.kills, mp.deaths, mp.assists, {$extra}, m.ended_at
           FROM arena_match_players mp
           JOIN arena_matches m ON m.match_id = mp.match_id
          WHERE mp.player_id = :pid AND m.status = 'finished' AND m.is_test = 0
          ORDER BY m.match_id DESC
          LIMIT 20"
    );
    $rs->execute([':pid' => $playerId]);
    foreach ($rs->fetchAll(PDO::FETCH_ASSOC) as $r) {
        $recent[] = [
            'match_id' => (int)$r['match_id'],
            'mode' => (int)$r['mode'],
            'result' => (string)$r['result'],
            'kills' => (int)$r['kills'],
            'deaths' => (int)$r['deaths'],
            'assists' => (int)$r['assists'],
            'rating_before' => (int)$r['rating_before'],
            'rating_after' => (int)$r['rating_after'],
            'honor' => (int)$r['honor'],
            'ended_at' => (string)($r['ended_at'] ?? ''),
        ];
    }

    echo json_encode([
        'success' => true,
        'season' => $season,
        'modes' => $modes,
        'honor_total' => $honorTotal,
        'honor_today' => $honorToday,
        'honor_daily_cap' => $cap,
        'penalty_seconds' => $penalty,
        'recent' => $recent,
    ], JSON_UNESCAPED_UNICODE);
} catch (Throwable $e) {
    error_log('[arena/get_my_arena_stats] ' . $e->getMessage());
    http_response_code(500);
    echo json_encode(['success' => false, 'message' => 'Erro interno'], JSON_UNESCAPED_UNICODE);
}
