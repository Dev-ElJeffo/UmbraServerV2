-- add_instance_templates_sky.sql — céu (esfera) por molde de instância.
-- Guia: docs_main/GUIA_INSTANCIA_CEU_ARENAS_UE561.md.
-- A zone manda os campos no 135 (Entered, trailing) e o cliente cria a esfera na origem da cópia:
--   sky_mesh_path      NULL/'' = o céu do mundo (atores com a tag UmbraSky) acompanha a cópia;
--                      'none'  = sem esfera; '/Game/...Mesh.Mesh' = esfera própria da instância.
--   sky_material_path  NULL/'' = material da própria mesh; '/Game/...Material.Material' = troca o material.
--   sky_scale          escala uniforme da esfera (NULL/0 = 100).
--   sky_offset_z       altura do centro da esfera acima da origem da cópia (uu; NULL = 0).
-- Editado no Manager: Instâncias -> "Céu da instância". Idempotente.
-- Depois de aplicar: reiniciar a zone ou reload_instances.

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'sky_mesh_path'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE instance_templates ADD COLUMN sky_mesh_path VARCHAR(255) NULL DEFAULT NULL COMMENT ''Esfera do céu da cópia; vazio = céu do mundo, none = sem esfera''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'sky_material_path'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE instance_templates ADD COLUMN sky_material_path VARCHAR(255) NULL DEFAULT NULL COMMENT ''Material da esfera do céu; vazio = o da mesh''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'sky_scale'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE instance_templates ADD COLUMN sky_scale FLOAT NULL DEFAULT NULL COMMENT ''Escala uniforme da esfera do céu; NULL/0 = 100''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'instance_templates' AND COLUMN_NAME = 'sky_offset_z'
);
SET @sql := IF(@col = 0,
  'ALTER TABLE instance_templates ADD COLUMN sky_offset_z FLOAT NULL DEFAULT NULL COMMENT ''Altura do centro da esfera acima da origem da cópia (uu)''',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- As arenas vivem no Lvl_Arena_Hub, que não tem esfera de céu: usam o domo do Necropolis por padrão.
UPDATE instance_templates
SET sky_mesh_path = '/Game/Necropolis/Placeables/Scenery/SM_SkyDome.SM_SkyDome',
    sky_material_path = '/Game/Necropolis/Materials/MasterMaterials/M_Sky.M_Sky',
    sky_scale = 100,
    sky_offset_z = 0
WHERE is_arena = 1 AND (sky_mesh_path IS NULL OR sky_mesh_path = '');
