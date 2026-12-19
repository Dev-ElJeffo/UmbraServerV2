-- Uma cabeça por classe: catálogo e todos os players (e bots) na cabeça 1. Idempotente.
-- No cliente, part_id 0 significa "sem peça" (UmbraPlayerAppearanceComponent::ApplyPartMesh),
-- então a cabeça da classe precisa ter part_id >= 1.
-- Apaga a escolha de cabeça de cada personagem: rodar só enquanto houver uma cabeça por classe.
--
-- Para desfazer (valores originais de 19/12/2026; os demais players estavam em 0):
--   UPDATE player_appearance_parts SET part_id = 0 WHERE appearance_part_id IN (20, 21, 22);
--   UPDATE players SET head = 0;
--   UPDATE players SET head = 1 WHERE id IN (30, 31, 33, 34, 44, 46, 49, 62, 65, 85);
--   UPDATE players SET head = 2 WHERE id IN (23, 27);
--   UPDATE players SET head = 3 WHERE id IN (32, 80);
--   UPDATE players SET head = 4 WHERE id IN (25, 90);
--   UPDATE players SET head = 6 WHERE id IN (24);
--   UPDATE players SET head = 14 WHERE id IN (1);

START TRANSACTION;

-- Cabeças de classe cadastradas como 0 passam a 1 (pula a classe que já tem a 1).
UPDATE player_appearance_parts p
  LEFT JOIN (SELECT class_id FROM player_appearance_parts
              WHERE part_type = 'head' AND part_id = 1) j ON j.class_id = p.class_id
   SET p.part_id = 1
 WHERE p.part_type = 'head' AND p.part_id = 0 AND p.class_id > 0
   AND p.mesh_path IS NOT NULL AND j.class_id IS NULL;

UPDATE players
   SET head = 1
 WHERE head IS NULL OR head <> 1;

COMMIT;

-- Conferência
SELECT part_id, class_id, mesh_path FROM player_appearance_parts WHERE part_type = 'head';
SELECT head, COUNT(*) AS total FROM players GROUP BY head;
