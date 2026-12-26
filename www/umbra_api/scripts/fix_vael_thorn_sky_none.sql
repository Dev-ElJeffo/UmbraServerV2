-- fix_vael_thorn_sky_none.sql — Ossuário de Vael Thorn é um ambiente fechado: sem céu.
-- 'none' = o cliente esconde os atores do céu do mundo (tag UmbraSky) enquanto estiver na cópia
-- e não cria esfera própria; a luz vem só das tochas/braseiros do nível (fase "art").
-- Requer add_instance_templates_sky.sql. Idempotente (só troca se ainda estiver vazio).
-- Guia: docs_main/GUIA_DUNGEON_VAEL_THORN_UE561.md (Arte e luz).
-- Depois de aplicar: reiniciar a zone ou reload_instances.

UPDATE instance_templates
SET sky_mesh_path = 'none'
WHERE code = 'VAEL_THORN'
  AND (sky_mesh_path IS NULL OR sky_mesh_path = '');
