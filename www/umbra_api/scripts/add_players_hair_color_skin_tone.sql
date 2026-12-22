-- Cor do cabelo e tom de pele do personagem (escolhidos na criação). Idempotente MySQL 5.7+.
-- Formato: INT UNSIGNED 0x01RRGGBB (cor sRGB de 8 bits com o byte alto = 1); 0 = padrão do modelo (sem tingir).
-- Zone: MovementSessionAuth::loadPublicIdentity → opcode 4 (PlayerInfoUpdate, campos trailing hairColor/skinTone).
-- Bots da arena recebem uma cor aleatória das paletas (só quem ainda está com 0).
-- Guia: docs_main/GUIA_COR_CABELO_PELE_UE561.md
SET NAMES utf8mb4;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'players' AND COLUMN_NAME = 'hair_color'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE players ADD COLUMN hair_color INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Cor do cabelo 0x01RRGGBB (sRGB); 0 = padrão do modelo'' AFTER head',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @col_exists = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'players' AND COLUMN_NAME = 'skin_tone'
);
SET @sql = IF(@col_exists = 0,
  'ALTER TABLE players ADD COLUMN skin_tone INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''Tom de pele 0x01RRGGBB (sRGB); 0 = padrão do modelo'' AFTER hair_color',
  'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Paletas (as mesmas do seletor da criação: UmbraCreateCharacterWidget HairColorPalette/SkinTonePalette)
-- Cabelo: preto, castanho-escuro, castanho, loiro, platinado, ruivo, branco, grisalho (azul/roxo ficam só para o jogador)
-- Pele: 8 tons, do mais claro ao mais escuro
-- CONV(hex, 16, 10): hex literal no MySQL 8 é string binária; aqui tudo vira número (16777216 = 0x01000000)
UPDATE players p
JOIN arena_bots b ON b.bot_player_id = p.id
SET p.hair_color = 16777216 + CAST(CONV(ELT(1 + (p.id * 7) % 8,
      '191614', '352619', '523C29', 'AD9365', 'CEC5B1', '8B4829', 'DDDDDA', '909090'), 16, 10) AS UNSIGNED),
    p.skin_tone = 16777216 + CAST(CONV(ELT(1 + (p.id * 5) % 8,
      'F3D7C3', 'E8BFA0', 'D6A07C', 'C08860', 'A06A45', '7E4E31', '5C3823', '3E261A'), 16, 10) AS UNSIGNED)
WHERE p.hair_color = 0 AND p.skin_tone = 0;

-- Conferência
SELECT COUNT(*) AS bots_com_cor FROM players p JOIN arena_bots b ON b.bot_player_id = p.id
WHERE p.hair_color <> 0 AND p.skin_tone <> 0;
