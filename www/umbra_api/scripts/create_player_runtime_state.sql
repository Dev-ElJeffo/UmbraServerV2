-- Estado em memória que não pode resetar ao trocar de canal, relogar ou reiniciar a zone (C07).
-- Fase 1 de docs_main/PLANO_CANAIS_WORLD.md (§3). Gravado pela zone na saída (depois da barreira
-- de gravação) e lido na entrada.
-- Buffs, debuffs, DoTs e CC NÃO entram aqui: já ficam em active_buffs/active_dots com expiração
-- absoluta. HP/mana ficam em players (fila de gravação da zone, drenada pela barreira).
--   cooldowns_json   [[skill_id, expira_em_ms_epoch], ...] (só os que ainda correm)
--   combat_until_ms  fim da marca de combate (epoch ms): a troca é negada até lá
-- Idempotente (CREATE TABLE IF NOT EXISTS).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_player_runtime_state.sql

CREATE TABLE IF NOT EXISTS player_runtime_state (
  player_id INT UNSIGNED NOT NULL,
  cooldowns_json TEXT NULL,
  combat_until_ms BIGINT NOT NULL DEFAULT 0,
  pos_x FLOAT NOT NULL DEFAULT 0,
  pos_y FLOAT NOT NULL DEFAULT 0,
  pos_z FLOAT NOT NULL DEFAULT 0,
  rot_yaw FLOAT NOT NULL DEFAULT 0,
  saved_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  saved_by_server_id INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (player_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
