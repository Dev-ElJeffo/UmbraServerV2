-- =============================================================================
-- Arena (etapa B): molde de instância usado como mapa de arena.
-- Plano: docs_main/PLANO_ARENA_BOTS_UE561.md (§8). Guia: docs_main/GUIA_ARENA_UE561.md.
--
-- instance_templates + is_arena, arena_modes, team_a_spawns_json, team_b_spawns_json,
--                      spawn_radius, floor_z, obstacles_json
--
-- Spawns: JSON com pontos LOCAIS do level (como a entrada do molde):
--   [{"x":-1200,"y":0,"z":100,"yaw":0}, {"x":-1200,"y":300,"z":100,"yaw":0}]
-- Um ponto por vaga do time (até 5); com menos pontos, os jogadores dividem os que existem.
-- Obstáculos (bots, etapa D): [{"x":0,"y":0,"r":300}] em coordenadas locais.
--
-- Idempotente: coluna via INFORMATION_SCHEMA + PREPARE/EXECUTE.
-- =============================================================================

SET NAMES utf8mb4;

SET @c = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE()
          AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'is_arena');
SET @sql = IF(@c = 0,
  'ALTER TABLE instance_templates
     ADD COLUMN is_arena TINYINT(1) NOT NULL DEFAULT 0 COMMENT ''Mapa de arena (sem portal; só o servidor de arena usa)'',
     ADD COLUMN arena_modes VARCHAR(16) NOT NULL DEFAULT ''1,3,5'' COMMENT ''Modos que usam o mapa (1, 3 e/ou 5)'',
     ADD COLUMN team_a_spawns_json TEXT NULL COMMENT ''Pontos locais do time A: [{x,y,z,yaw}]'',
     ADD COLUMN team_b_spawns_json TEXT NULL COMMENT ''Pontos locais do time B: [{x,y,z,yaw}]'',
     ADD COLUMN spawn_radius FLOAT NOT NULL DEFAULT 600 COMMENT ''Preparação: sair deste raio do spawn devolve ao spawn'',
     ADD COLUMN floor_z FLOAT NOT NULL DEFAULT 0 COMMENT ''Altura local do piso (bots, etapa D)'',
     ADD COLUMN obstacles_json TEXT NULL COMMENT ''Obstáculos em círculo para os bots: [{x,y,r}]''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
