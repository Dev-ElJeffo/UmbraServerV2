-- fix_instance_template_origins.sql — uma faixa de origem por molde de instância.
-- Guia: docs_main/GUIA_INSTANCIA_CEU_ARENAS_UE561.md (§5). Rodar DEPOIS de add_arena_grand01.sql.
--
-- As vagas das cópias são por molde: dois moldes com a mesma origem (e a mesma zone) empilham cópias no mesmo
-- lugar. Cada molde fica numa faixa de X própria; Y vai de -900000 a +750000 (12 cópias de 150000), dentro de
-- ±1.000.000. As dungeons ficam nas faixas mais externas (X ±900000), longe do mundo aberto (8 km).
--   ARENA_RING01 X 600000 · ARENA_COLISEUM01 X -600000 · ARENA_GRAND01 X -300000
--   VAEL_THORN   X 900000 · INST_TEST        X -900000
-- Molde novo: escolha uma faixa livre (o Manager avisa se encostar em outra; a zone loga um WARN ao carregar).
-- Idempotente (só mexe em quem ainda está na origem antiga). Depois: reload_instances ou reiniciar as zones.

UPDATE instance_templates SET origin_x = 900000, origin_y = -900000
WHERE code = 'VAEL_THORN' AND origin_x = 600000 AND origin_y = -900000;

UPDATE instance_templates SET origin_x = -900000, origin_y = -900000
WHERE code = 'INST_TEST' AND origin_x = 600000 AND origin_y = -900000;
