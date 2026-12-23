-- =============================================================================
-- E6b (dungeon Vael Thorn): mecânicas de chefe por fase (opcode 162 BossMechanic).
--
-- Cada linha é um padrão de áreas que o chefe solta sozinho, fora do sorteio de skills. O dano e os
-- efeitos vêm de uma npc_skill (npc_skill_id); a forma e o ritmo vêm daqui.
--
-- pattern  1 = círculo em cada jogador   2 = anel em volta do chefe (wave_step expande por onda)
--          3 = linhas em cruz girando     4 = cones girando
--          5 = chuva de círculos          6 = salão inteiro menos a(s) zona(s) segura(s)
-- trigger_mode 0 = a cada interval_ms   1 = uma vez ao entrar na fase   2 = uma vez com vida <= trigger_hp_pct
-- flags   1 = chefe para (não anda nem ataca) durante a mecânica
--         2 = chefe salta em cada círculo (padrão 1, uma onda por jogador)
--
-- Idempotente: CREATE ... IF NOT EXISTS. Rodar depois de add_boss_phases.sql.
-- Rodar: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_npc_boss_mechanics.sql
-- Depois: reload_boss_configs (ou reiniciar a zone). Guia: docs_main/GUIA_MECANICAS_CHEFE_UE561.md
-- =============================================================================

SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS npc_boss_phase_mechanics (
  mechanic_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  phase_id INT UNSIGNED NOT NULL,
  mechanic_order TINYINT UNSIGNED NOT NULL DEFAULT 1,
  name VARCHAR(64) NOT NULL DEFAULT '',
  pattern TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1 jogadores, 2 anel, 3 cruz, 4 cones, 5 chuva, 6 salão menos zona segura',
  npc_skill_id INT NOT NULL COMMENT 'Dano e efeitos de cada acerto',
  skill_rank TINYINT UNSIGNED NOT NULL DEFAULT 1,
  trigger_mode TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 intervalo, 1 ao entrar na fase, 2 vida <= trigger_hp_pct',
  interval_ms INT UNSIGNED NOT NULL DEFAULT 20000 COMMENT 'trigger 0: tempo entre um início e o próximo',
  first_delay_ms INT UNSIGNED NOT NULL DEFAULT 5000 COMMENT 'Espera depois de entrar na fase',
  trigger_hp_pct TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'trigger 2: vida do chefe <= X%',
  telegraph_ms INT UNSIGNED NOT NULL DEFAULT 1500 COMMENT 'Aviso no chão até o acerto (por onda)',
  waves TINYINT UNSIGNED NOT NULL DEFAULT 1,
  wave_interval_ms INT UNSIGNED NOT NULL DEFAULT 1000 COMMENT 'Entre o início de uma onda e o da próxima',
  wave_step FLOAT NOT NULL DEFAULT 0 COMMENT 'Por onda: graus (cruz/cones) ou uu (anel expande)',
  count TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Jogadores (0 = todos), linhas, cones, círculos ou zonas seguras',
  radius FLOAT NOT NULL DEFAULT 300 COMMENT 'Círculo / borda externa do anel / zona segura',
  inner_radius FLOAT NOT NULL DEFAULT 0 COMMENT 'Anel: borda interna (dentro dela é seguro)',
  length FLOAT NOT NULL DEFAULT 1200 COMMENT 'Linha/cone: alcance a partir do chefe',
  width FLOAT NOT NULL DEFAULT 200 COMMENT 'Linha: largura total',
  angle_deg FLOAT NOT NULL DEFAULT 60 COMMENT 'Cone: abertura total',
  area_radius FLOAT NOT NULL DEFAULT 1500 COMMENT 'Chuva/salão: raio da sala em volta do chefe',
  flags TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'Bits: 1 chefe para, 2 chefe salta em cada círculo',
  announce_text VARCHAR(200) NOT NULL DEFAULT '' COMMENT 'Fala no centro da tela ao começar',
  hit_vfx_path VARCHAR(255) NOT NULL DEFAULT '' COMMENT 'Niagara no centro de cada área no acerto (/Game/...NS.NS)',
  PRIMARY KEY (mechanic_id),
  KEY idx_boss_phase_mechanics (phase_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
