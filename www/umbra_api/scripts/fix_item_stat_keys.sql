-- fix_item_stat_keys.sql — chaves de atributo canônicas nos itens e bônus de refino recalculado.
--
-- 1) stats_json dos itens: physical_attack -> attack e physical_defense -> defense. A zone aceita os
--    dois nomes, mas o cliente, o PHP e o Manager só leem attack/defense: a defesa física dos itens
--    nível 50 não aparecia em lugar nenhum. Se os dois nomes existirem, vale o maior.
-- 2) refinement_bonus_stats dos itens dos conjuntos nível 50 (marca [conjunto: na descrição) já
--    refinados: recalculado com os atributos novos, pela mesma conta do refine_item.php:
--    round(valor x mult - valor), só os positivos. O item +N usa a linha N-1 de refinement_config
--    (a do nível em que ele estava ao refinar).
--
-- Idempotente. Rodar DEPOIS de seed_level50_class_sets.sql e seed_level50_class_weapons.sql.
SET NAMES utf8mb4;
START TRANSACTION;

UPDATE item_templates
SET stats_json = JSON_REMOVE(
      JSON_SET(stats_json, '$.attack', GREATEST(
        COALESCE(CAST(JSON_UNQUOTE(JSON_EXTRACT(stats_json, '$.attack')) AS SIGNED), 0),
        COALESCE(CAST(JSON_UNQUOTE(JSON_EXTRACT(stats_json, '$.physical_attack')) AS SIGNED), 0))),
      '$.physical_attack')
WHERE JSON_CONTAINS_PATH(stats_json, 'one', '$.physical_attack');

UPDATE item_templates
SET stats_json = JSON_REMOVE(
      JSON_SET(stats_json, '$.defense', GREATEST(
        COALESCE(CAST(JSON_UNQUOTE(JSON_EXTRACT(stats_json, '$.defense')) AS SIGNED), 0),
        COALESCE(CAST(JSON_UNQUOTE(JSON_EXTRACT(stats_json, '$.physical_defense')) AS SIGNED), 0))),
      '$.physical_defense')
WHERE JSON_CONTAINS_PATH(stats_json, 'one', '$.physical_defense');

UPDATE player_inventory pi
JOIN item_templates t ON t.item_id = pi.item_template_id
LEFT JOIN (
  SELECT x.inventory_id, JSON_OBJECTAGG(x.stat_key, x.bonus) AS bonus_json
  FROM (
    SELECT p.inventory_id, k.stat_key,
           CAST(ROUND(v.val * rc.stat_bonus_multiplier - v.val) AS SIGNED) AS bonus
    FROM player_inventory p
    JOIN item_templates it ON it.item_id = p.item_template_id
    JOIN refinement_config rc ON rc.refinement_level = p.refinement_level - 1
    JOIN JSON_TABLE(JSON_KEYS(it.stats_json), '$[*]' COLUMNS (stat_key VARCHAR(64) PATH '$')) k
    JOIN LATERAL (
      SELECT CAST(JSON_UNQUOTE(JSON_EXTRACT(it.stats_json, CONCAT('$."', k.stat_key, '"'))) AS DECIMAL(12,2)) AS val
      WHERE JSON_TYPE(JSON_EXTRACT(it.stats_json, CONCAT('$."', k.stat_key, '"'))) IN ('INTEGER', 'DOUBLE', 'DECIMAL', 'UNSIGNED INTEGER')
    ) v
    WHERE p.refinement_level > 0 AND it.item_description LIKE '%[conjunto:%'
  ) x
  WHERE x.bonus > 0
  GROUP BY x.inventory_id
) calc ON calc.inventory_id = pi.inventory_id
SET pi.refinement_bonus_stats = COALESCE(calc.bonus_json, JSON_OBJECT())
WHERE pi.refinement_level > 0 AND t.item_description LIKE '%[conjunto:%';

COMMIT;
