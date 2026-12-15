-- update_skills_range_round1.sql — rodada 1 das bases de combate: alcance um pouco maior.
-- Melee errava contra jogador em movimento; suporte com alvo único ficava curto.
-- Idempotente: cada UPDATE só altera a skill se o range_max ainda for o valor antigo
-- (rodar de novo, ou depois de um ajuste manual no Manager, não muda nada).
-- Guia: docs_main/GUIA_COMBATE_AREAS_UE561.md
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_skills_range_round1.sql

-- Ataque básico melee
UPDATE skills SET range_max = 320 WHERE skill_id IN (91, 92) AND range_max = 275;  -- Barbarian, Templar
UPDATE skills SET range_max = 310 WHERE skill_id = 96 AND range_max = 265;         -- Martial
UPDATE skills SET range_max = 290 WHERE skill_id = 95 AND range_max = 240;         -- Assassin

-- Ataque básico à distância (Alquimista)
UPDATE skills SET range_max = 800 WHERE skill_id = 94 AND range_max = 700;

-- Skills melee com alvo
UPDATE skills SET range_max = 320 WHERE skill_id IN (1, 10) AND range_max = 275;          -- Golpe da Ruína, Retaliação Primitiva
UPDATE skills SET range_max = 310 WHERE skill_id IN (31, 38, 42) AND range_max = 265;     -- Corte Técnico, Ripostar, Execução Marcial
UPDATE skills SET range_max = 290 WHERE skill_id IN (79, 81, 86, 90) AND range_max = 240; -- Ataque Duplo, Sangramento, Execução, Assassinato

-- Suporte com alvo único (sem aliado selecionado vira self-cast)
UPDATE skills SET range_max = 1100
 WHERE skill_id IN (54, 57, 62, 64, 68, 69, 70, 71, 72) AND range_max = 900;

SELECT skill_id, skill_name, range_max
  FROM skills
 WHERE skill_id IN (1, 10, 31, 38, 42, 54, 57, 62, 64, 68, 69, 70, 71, 72, 79, 81, 86, 90, 91, 92, 94, 95, 96)
 ORDER BY skill_id;
