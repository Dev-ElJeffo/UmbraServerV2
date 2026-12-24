-- =============================================================================
-- A10 (combate action): arremesso do Alchemist (aim_mode 8 = arco até o ponto).
-- O frasco voa em parábola até o ponto mirado e a skill resolve no pouso
-- (dano/CC em círculo nas bombas; cura em área nas poções).
-- Requer add_skills_aim_shape.sql (colunas aim_mode/travel_speed/projectile_vfx_path).
-- Idempotente: só converte a skill que ainda está no modo antigo (0 ou 1),
-- para não desfazer o que já foi ajustado no Manager → Skills.
--   65 Gás Paralisante, 66 Bomba Incendiária, 73 Bomba Disruptiva: 1 → 8
--   63 Tônico de Campo, 67 Névoa Restauradora: 0 → 8, alcance 1000 uu
-- =============================================================================

SET @c := (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'skills' AND COLUMN_NAME = 'aim_mode');
SET @sql := IF(@c = 0, 'SELECT ''rode add_skills_aim_shape.sql antes'' AS aviso', 'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Bombas: mesma área e alcance; frasco próprio no voo.
SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET aim_mode = 8, travel_speed = 1100,
     projectile_vfx_path = ''/Game/VFX/Alchemist/NS_Alch_Acid_Proj.NS_Alch_Acid_Proj''
   WHERE skill_id = 65 AND class_id = 4 AND aim_mode IN (0, 1)');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET aim_mode = 8, travel_speed = 1100,
     projectile_vfx_path = ''/Game/VFX/Alchemist/NS_Alch_Fire_Bolt.NS_Alch_Fire_Bolt''
   WHERE skill_id = 66 AND class_id = 4 AND aim_mode IN (0, 1)');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET aim_mode = 8, travel_speed = 1100,
     projectile_vfx_path = ''/Game/VFX/Alchemist/NS_Alch_Acid_Bolt.NS_Alch_Acid_Bolt''
   WHERE skill_id = 73 AND class_id = 4 AND aim_mode IN (0, 1)');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Poções (AREA_ALLY): passam a ter alcance; o efeito de chão vira o impacto do pouso.
SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET aim_mode = 8, travel_speed = 1100, range_max = IF(range_max > 0, range_max, 1000),
     vfx_path = ''/Game/VFX/Alchemist/NS_Alch_Throw_Trail.NS_Alch_Throw_Trail'',
     projectile_vfx_path = ''/Game/VFX/Alchemist/NS_Alch_Elixir_Bolt.NS_Alch_Elixir_Bolt''
   WHERE skill_id = 63 AND class_id = 4 AND aim_mode = 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql := IF(@c = 0, 'SELECT 1',
  'UPDATE skills SET aim_mode = 8, travel_speed = 1100, range_max = IF(range_max > 0, range_max, 1000),
     hit_vfx_path = COALESCE(hit_vfx_path, vfx_path),
     vfx_path = ''/Game/VFX/Alchemist/NS_Alch_Throw_Trail.NS_Alch_Throw_Trail'',
     projectile_vfx_path = ''/Game/VFX/Alchemist/NS_Alch_Elixir_Bolt.NS_Alch_Elixir_Bolt''
   WHERE skill_id = 67 AND class_id = 4 AND aim_mode = 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SELECT skill_id, skill_name, aim_mode, range_max, area_radius, travel_speed, projectile_vfx_path
FROM skills WHERE skill_id IN (63, 65, 66, 67, 73) ORDER BY skill_id;
