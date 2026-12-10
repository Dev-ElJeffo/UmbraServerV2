-- Registro dos itens de aceite de quest já entregues ao personagem (auditoria rodada 19, Q1).
-- Antes: abandonar devolvia só o que ainda estava na bolsa (o anunciado no leilão, vendido ou
-- enviado por correio não contava) e aceitar de novo dava os itens outra vez: itens infinitos.
-- Agora: o aceite só entrega os itens se não houver linha aqui; abandonar devolvendo tudo apaga a
-- linha; entregar a quest também apaga (quest repetível recebe os itens de novo).
-- Usado por helpers/quest_helper.php (sem a tabela, abandonar exige devolver todos os itens).
-- Idempotente (CREATE TABLE IF NOT EXISTS).
-- Uso: mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_quest_accept_grant_log.sql

CREATE TABLE IF NOT EXISTS quest_accept_grant_log (
  player_id INT NOT NULL COMMENT 'Personagem que recebeu os itens de aceite',
  quest_id INT NOT NULL COMMENT 'Quest cujos itens de aceite foram entregues',
  granted_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (player_id, quest_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Preenchimento inicial: quest ativa/pronta que tem itens de aceite já os entregou ao aceitar.
-- Sem isto, quem aceitou antes da migration poderia abandonar sem devolver e receber de novo.
INSERT IGNORE INTO quest_accept_grant_log (player_id, quest_id)
SELECT DISTINCT pq.player_id, pq.quest_id
FROM player_quests pq
WHERE pq.status IN ('active', 'ready')
  AND EXISTS (SELECT 1 FROM quest_accept_grants g WHERE g.quest_id = pq.quest_id);
