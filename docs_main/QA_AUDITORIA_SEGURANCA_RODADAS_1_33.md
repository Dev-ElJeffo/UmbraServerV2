# QA geral — auditoria de bugs e exploits (rodadas 1 a 33)

Roteiro para validar, antes de subir para a rede, tudo o que foi corrigido na auditoria de 2026-12-09. Cada linha cita o código do achado (ex.: **r28 L1** = rodada 28, achado L1); o detalhe técnico está em `.claude/skills/auditar-php/ja_auditados.md`.

**Como usar:** faça a preparação (§1), rode as consultas de sanidade **antes** (§2) para ter a linha de base, siga os roteiros (§3 a §5) e repita as consultas **depois** (§2). Marque `[x]` em cada item.

**Legenda do resultado esperado:** ✅ = funciona normal; ⛔ = deve ser recusado (mensagem ou código entre parênteses).

---

## 1) Preparação

### 1.1 Banco (rodar em produção; no dev já rodaram)

```
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_quest_accept_grant_log.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_trade_items_snapshot.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_personal_shop_listings_snapshot.sql
```

Os três são idempotentes (podem rodar de novo sem efeito).

### 1.2 Binários

- [ ] Parar `auth_server`, `gateway_server`, `world_server` e as zones (o Windows trava o `.exe` em uso).
- [ ] `cd D:\UmbraServerV2\build; cmake --build . --config Release --target zone_server auth_server gateway_server world_server`
- [ ] `ctest -C Release --output-on-failure`: 19 testes. O `ThreadCpuTimeTest` pode falhar com a máquina carregada (mede CPU de thread; não é bug).
- [ ] Subir tudo de novo e conferir no log da zone: sem `critical` do admin (§5.4).

### 1.3 PHP

- [ ] `scripts_main\sync_umbra_api_to_wamp.bat` e `bash .claude/skills/sync-wamp/compare_wamp.sh`: só devem sobrar arquivos "só no WAMP" (config local e imagens).
- [ ] Apagar `C:\wamp64\www\umbra_api\admin\TESTE_CLASSES_DEBUG.html` (fora do filtro de páginas de teste).
- [ ] Produção (Debian): `AllowOverride All` no `apache2.conf` para os `.htaccess` valerem (ver `GUIA_PROXMOX_DEPLOY.md`).

### 1.4 Segredos (antes de `environment = production`)

- [ ] `auth.jwt_secret` com 32+ caracteres, igual no PHP (`secrets.local.php` ou env) e no `server.json`.
- [ ] `admin.shared_secret` com 32+ caracteres (`openssl rand -hex 32`). O do Proxmox tem 22 e está no histórico do git; o de dev apareceu numa conversa (rodada 12). Atualizar também o `admin_secret` do Manager e o `UMBRA_ADMIN_SECRET` do PHP, se usado.
- [ ] Em produção, `environment: "production"`: a zone e o auth recusam segredo JWT fraco; o admin desliga com segredo < 32 (r31 A2).

### 1.5 Ambiente de teste

- PIE com **2 clients** (A e B) logados em contas diferentes, mais uma terceira conta (C) com 2 personagens para os testes de armazém.
- UmbraManager logado com conta admin `super`.
- Um token de jogador para os testes de `curl` (§4): faça login e copie o `token` da resposta:

```
curl -s -X POST http://localhost/umbra_api/api/login.php -H "Content-Type: application/json" -d "{\"username\":\"SEU_USUARIO\",\"password\":\"SUA_SENHA\"}"
```

---

## 2) Consultas de sanidade (antes e depois)

Todas devem voltar **0 linhas** (ou o número indicado). Linha encontrada = dado inconsistente; anotar o id e investigar.

```sql
-- 2.1 Dois itens no mesmo slot da bolsa (dupe/sobreposição)
SELECT player_id, slot_index, COUNT(*) n FROM player_inventory
WHERE slot_index BETWEEN 0 AND 99 GROUP BY player_id, slot_index HAVING n > 1;

-- 2.2 Dois itens no mesmo slot do armazém da conta (r22 ST3)
SELECT p.account_id, pi.slot_index, COUNT(*) n FROM player_inventory pi
JOIN players p ON p.id = pi.player_id
WHERE pi.slot_index BETWEEN 1000 AND 1099 GROUP BY p.account_id, pi.slot_index HAVING n > 1;

-- 2.3 Linha de armazém apontando para item fora do armazém (r22 ST1)
SELECT ps.storage_id, ps.inventory_id FROM player_storage ps
LEFT JOIN player_inventory pi ON pi.inventory_id = ps.inventory_id
WHERE pi.inventory_id IS NULL OR pi.slot_index NOT BETWEEN 1000 AND 1099;

-- 2.4 Pilha com quantidade zero ou negativa (r15 E1/E2)
SELECT inventory_id, player_id, quantity FROM player_inventory WHERE quantity <= 0;

-- 2.5 Personagem em dois grupos / grupo com mais de 6 (r24 PT1)
SELECT player_id, COUNT(*) n FROM party_members GROUP BY player_id HAVING n > 1;
SELECT party_id, COUNT(*) n FROM party_members GROUP BY party_id HAVING n > 6;

-- 2.6 Guilda sem dono ou sem mestre (r23 D2)
SELECT guild_id, guild_name FROM guilds WHERE owner_player_id IS NULL OR guild_leader_id IS NULL;

-- 2.7 Correio entre jogadores com anexo (desligado na r21 M1; só sistema/Manager anexam)
SELECT id, sender_player_id, recipient_player_id FROM mail_messages
WHERE sender_player_id IS NOT NULL AND attachment_count > 0;

-- 2.8 Personagem preso em troca de canal (com tudo parado deve dar 0)
SELECT id, character_name, transfer_state FROM players WHERE transfer_state <> 'none';

-- 2.9 Quest ativa com itens de aceite sem registro de entrega (r19 Q1)
SELECT pq.player_id, pq.quest_id FROM player_quests pq
WHERE pq.status IN ('active','ready')
  AND EXISTS (SELECT 1 FROM quest_accept_grants g WHERE g.quest_id = pq.quest_id)
  AND NOT EXISTS (SELECT 1 FROM quest_accept_grant_log l WHERE l.player_id = pq.player_id AND l.quest_id = pq.quest_id);
```

**Vendedor (r21 V1):** a venda ao NPC já é limitada ao menor preço de compra ativo (`npc_vendor_stock`), mas vale conferir no Manager os itens cujo valor de venda (`valor × taxa do vendedor`) passa do preço de compra e corrigir o cadastro. No dev eram 3 itens, mais 1 vendido por 0.

**Ouro e EXP (referência, não erro):** guarde o resultado de `SELECT id, character_name, gold, level, experience FROM players ORDER BY gold DESC LIMIT 10;` antes e depois. Saltos grandes sem explicação apontam para dupe.

---

## 3) Roteiro no jogo (PIE, 2 players)

### 3.1 Login, sessão e ban

| | Teste | Esperado | Código |
|---|---|---|---|
| [ x] | Login normal, escolher personagem, entrar no mundo | ✅ | — |
| [ x] | Errar a senha 6+ vezes seguidas | ⛔ espera antes de tentar de novo | r11, r18 M1 |
| [x ] | Logar a mesma conta num 2º client | ✅ o 1º cai; ⛔ as ações do 1º na API (sessão encerrada) | r3 A8, r13 |
| [x ] | Banir A pelo Manager com A no jogo | A cai na hora; ⛔ relogar ("Conta banida."); ⛔ API com o token antigo | r11 B1 |
| [x ] | Desbanir A e relogar | ✅ | — |
| [x ] | Criar personagem chamado `GM_Suporte`, `Admin`, `Sistema` | ⛔ nome reservado | r17 T1 |
| [ x] | Nome, título e guilda de A aparecem iguais para B (nameplate, chat) | ✅ vêm do banco | r11 N1 |

### 3.2 Movimento e combate

| | Teste | Esperado | Código |
|---|---|---|---|
| [ x] | Andar, correr, pular, cair de altura | ✅ sem correções (rubber band) no uso normal | r6 Z4 |
| [ x] | Lançar todas as skills aprendidas da classe | ✅ | r10 K1 |
| [ x] | Ataque básico em sequência rápida | ✅ cadência de no mínimo 250 ms | r10 K2 |
| [ x] | Regen de HP/MP e poção: não passam do máximo real | ✅ | r6 Z1 |
| [ x] | A e B atacando mobs ao mesmo tempo, com muitas skills | ✅ nenhuma skill "some" | r12 Q1 |
| [ ] | **A fecha o jogo apanhando de um mob.** B olha | ✅ corpo de A fica parado, leva dano, morre ou some em até 60 s | r27 | fiz isso, reloguei, personagem aparece morto e depois vivo no mesmo lugar
| [ x] | A fecha o jogo em combate e reloga em seguida | ✅ volta no mesmo personagem, com o HP que sobrou | r27 |
| [x ] | A fecha o jogo **fora** de combate | ✅ some na hora para B | r27 |
| [ x] | A morre pelo mob com o corpo parado e loga depois | ✅ entra morto e renasce | r27 |
| [x ] | Morrer e renascer | ✅ ponto de respawn mais próximo de onde morreu | r11 R1, r29 R2 |
| [ x] | Clicar em "renascer" várias vezes | ✅ renasce uma vez | r13 S2 |

### 3.3 Duelo, instância e dungeon

| | Teste | Esperado | Código |
|---|---|---|---|
| [ x] | A desafia B; B aceita; lutam até o fim | ✅ HP/MP voltam ao valor **do aceite**, não ao máximo | r9 D1 | fica hp do fim do duelo, justo
| [x ] | Desafiar várias vezes seguidas | ✅ no máximo 1 pedido a cada 2 s | r9 D2 |
| [ x] | A fecha o jogo no meio do duelo | ✅ derrota de A (quando o corpo sai do mundo) | r27 |
| [ x] | Entrar numa instância com o grupo; B fica no mundo aberto nas mesmas coordenadas | ✅ um não vê nem ouve o outro (movimento, chat local, vitals) | r14 X2 |
| [ x] | Matar mob no mundo aberto com um membro do grupo dentro da instância | ✅ ele não ganha EXP nem crédito de quest | r14 X1 |
| [ x] | Completar uma dungeon com a bolsa cheia | ✅ o correio da recompensa chega para **quem completou** | r28 L2 |

### 3.4 Loot, EXP e quests

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Matar mob e pegar item por item; depois "pegar tudo" | ✅ | — |
| [ ] | **Bolsa quase cheia**: saquear mob com vários itens | ✅ entra o que couber, o resto fica no corpo; conferir que nada duplicou (§2.1, contagem) | r28 L1 |
| [ ] | Pet de coleta ativo + clicar no corpo ao mesmo tempo | ✅ cada item uma vez só | r8 L1 |
| [ ] | B tenta pegar o loot do mob que A matou | ⛔ | r8 |
| [ ] | Item equipável com encantamento: o encanto aparece no item certo | ✅ | r28 L2 |
| [ ] | Matar mob dentro de uma zona de EXP | ✅ a EXP da kill e a da zona somam | r28 X1 |
| [ ] | Grupo A+B: B morto não ganha EXP da kill de A | ✅ | r15 |
| [ ] | Quest com itens de aceite: aceitar, vender os itens, abandonar, aceitar de novo | ⛔ abandonar exige devolver; os itens **não** vêm de novo | r19 Q1 |
| [ ] | Entregar quest clicando duas vezes rápido | ✅ recompensa uma vez | r19 Q3 |
| [ ] | Quest "usar item no local" | ✅ consome o item; spam não avança mais rápido (1 s) | r8 Q2/Q3 |
| [ ] | Vendedor/quest de NPC: tentar falar de longe (> 90 m) | ⛔ distância | r12 A12 |

### 3.5 Consumíveis e companheiros

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Usar poção; usar outra do mesmo tipo em recarga | ✅ / ⛔ recarga | r8 C1 |
| [ ] | Trocar de canal e usar a poção em recarga | ⛔ a recarga vem junto | r29 |
| [ ] | Elemental com regra de poção automática | ✅ usa quando a regra dispara | r14, r29 |
| [ ] | Invocar e recolher pet/elemental; deixar um com validade vencer | ✅; o vencido é recolhido sozinho | r9 P2 |

### 3.6 Inventário, armazém e economia

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Dividir pilha, juntar pilhas, mover, organizar, travar item | ✅ | r15, r22, r24 |
| [ ] | Item travado: vender, trocar, usar no craft | ⛔ | r20 C1 |
| [ ] | Conta C: guardar item com o personagem 1, tirar com o personagem 2 | ✅ o item passa a ser do personagem 2 | r22 ST1/ST4 |
| [ ] | Conta C: "guardar tudo" com os dois personagens | ✅ nenhum item por cima de outro (§2.2) | r22 ST3 |
| [ ] | Apagar o personagem 1 da conta C com itens no armazém | ✅ os itens continuam no armazém (passam ao outro personagem) | r23 D3 |
| [ ] | Apagar personagem com a zone ligada e ele no mundo | ⛔ | r23 D1 |
| [ ] | Apagar personagem dono de guilda | ⛔ transferir ou dissolver antes | r23 D2 |
| [ ] | Depositar e sacar ouro do armazém | ✅ | r15 E3 |

### 3.7 Troca, loja pessoal, vendedor, leilão e correio

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Troca A↔B com item e ouro | ✅ | — |
| [ ] | B marca pronto; A tira o ouro ou um item | ✅ o pronto dos dois é desmarcado | r20 T1 |
| [ ] | Item ofertado é dividido/refinado/encantado depois do pronto | ⛔ troca cancelada (409) | r20 T2 |
| [ ] | Equipar um item que está na troca | ⛔ conclusão recusada | r24 T3 |
| [ ] | Loja pessoal: abrir, B compra | ✅ | — |
| [ ] | Item anunciado é alterado (dividir, refinar) antes da compra | ⛔ compra recusada (409) | r21 S1 |
| [ ] | Anunciar item não negociável | ⛔ | r21 S2 |
| [ ] | Nome da loja com quebra de linha ou muito longo | ✅ limpo/cortado no nameplate | r14 P1 |
| [ ] | Vender ao NPC um item que ele também vende | ✅ preço de venda nunca acima do de compra | r21 V1 |
| [ ] | Leilão: anunciar, comprar, cancelar | ✅ | r21 |
| [ ] | Correio de jogador com texto | ✅ (sem anexo; o UE não anexa) | r21 M1 |
| [ ] | Correio do sistema/Manager com anexo | ✅ | r21 |

### 3.8 Craft e refino

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Craft normal e com quantidade | ✅ | r20 |
| [ ] | Refinar usando como material um item equipado, travado ou anunciado | ⛔ | r20 R1 |
| [ ] | Refinar item anunciado no leilão | ⛔ | r20 R1 |

### 3.9 Grupo, guilda, chat e social

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | A convida B; B aceita | ✅ o painel de grupo atualiza nos dois | r24 PT1, r33 Z1 |
| [ ] | Chat de grupo logo depois de formar o grupo | ✅ em até ~1 s passa a funcionar | r30 S2 |
| [ ] | B sai do grupo | ✅ o painel de A atualiza | r33 Z1 |
| [ ] | Aceitar um convite depois que quem convidou saiu do grupo | ⛔ (409) | r24 PT1 |
| [ ] | Spam de convites (grupo, troca, amizade) | ✅ no máximo 1 popup a cada 0,5 s | r13 S1 |
| [ ] | Criar guilda | ✅ custo de 100 000 de ouro cobrado | r3 A7 |
| [ ] | Nome/descrição da guilda com quebra de linha ou caracteres invisíveis | ✅ limpos; tag só `A-Z0-9` | r17 T2 |
| [ ] | Oficial tenta expulsar ou promover outro oficial | ⛔ | r23 G1 |
| [ ] | Chat de guilda; expulsar alguém e ver se ainda recebe | ✅ deixa de receber em até 10 s | r30, r33 |
| [ ] | Missão de guilda: progredir, concluir e resgatar | ✅ EXP de guilda uma vez; resgate exige contribuição feita antes do fim | r30 G1 |
| [ ] | Chat com `\n` ou caracteres de controle | ✅ viram espaço (não dá para forjar linha "[Global] GM:") | r10 H1 |
| [ ] | Sussurro para si mesmo / mensagem enorme / spam | ⛔ | r10 H2 |
| [ ] | Denunciar o mesmo jogador 2 vezes no dia | ⛔ a 2ª (429) | r24 R1 |
| [ ] | Inspecionar outro jogador | ✅ sem posição, conta e datas na resposta | r25 I1 |

### 3.10 Canais

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Trocar de canal fora de combate | ✅ | r13 |
| [ ] | Trocar de canal em combate | ⛔ espera o combate acabar | r13 |
| [ ] | Trocar de canal duas vezes em menos de 60 s | ⛔ | r13 |

---

## 4) Testes de ataque pela API (curl)

Substitua `TOKEN` pelo token do §1.5 e `INV` por um `inventory_id` de uma pilha do personagem. Todos devem ser **recusados** com o código indicado.

| | Pedido | Esperado | Código |
|---|---|---|---|
| [ ] | `curl -s -X POST http://localhost/umbra_api/api/inventory/remove_item.php -d "{\"token\":\"TOKEN\",\"inventory_id\":INV,\"quantity\":-1000}"` | ⛔ 400 | r15 E1 |
| [ ] | `curl -s -X POST http://localhost/umbra_api/api/inventory/split_item.php -d "{\"token\":\"TOKEN\",\"inventory_id\":INV,\"split_amount\":2.5}"` | ⛔ 400 | r15 E2 |
| [ ] | `curl -s -X POST http://localhost/umbra_api/api/combat/apply_vitals.php -d "{\"token\":\"TOKEN\",\"target_player_id\":1,\"delta_health\":-9999}"` (id de outro personagem) | ⛔ 403 | r2 A1 |
| [ ] | `curl -s -X POST http://localhost/umbra_api/api/combat/apply_vitals.php -d "{\"token\":\"TOKEN\",\"delta_health\":500}"` (cura) | ⛔ 403 | r2 A1 |
| [ ] | `curl -s -o NUL -w "%{http_code}" -X POST http://localhost/umbra_api/api/combat/dot_apply.php -d "{}"` | ⛔ 410 | r16 D1 |
| [ ] | Mesmo para `combat/dot_remove.php`, `combat/respawn.php`, `character/update_pvp_honor.php` | ⛔ 410 | r16 |
| [ ] | `curl -s -o NUL -w "%{http_code}" -X POST http://localhost/umbra_api/api/storage/get_storage.php -d "{}"` (sem token) | ⛔ 401 | — |
| [ ] | `curl -s -o NUL -w "%{http_code}" -X POST http://localhost/umbra_api/api/inventory/add_item.php -d "{\"token\":\"TOKEN\"}"` (token de jogador) | ⛔ 401/403 | r3 A9, r18 |
| [ ] | `curl -s -o NUL -w "%{http_code}" http://localhost/umbra_api/scripts/create_spawn_points.sql` | ⛔ 403 | r5 A15 |
| [ ] | `curl -s -o NUL -w "%{http_code}" http://localhost/umbra_api/config/` | ⛔ 403 | r5 A15 |
| [ ] | `curl -s -o NUL -w "%{http_code}" http://localhost/umbra_api/test_block.html` (qualquer `test_*`/`debug_*`) | ⛔ 403 | r25 W1 |
| [ ] | `curl -s -X POST http://localhost/umbra_api/api/character/update_position.php -d "{\"token\":\"TOKEN\",\"pos_x\":0,\"pos_y\":0,\"pos_z\":99999}"` | ✅ `saved: false` (não grava) | r2 A4 |
| [ ] | `curl -s -I http://localhost/umbra_api/api/login.php -H "Origin: https://exemplo.com"` em produção | sem `Access-Control-Allow-Origin` (ou só o domínio do site) | r4 A10 |

---

## 5) Manager, admin e servidores

### 5.1 Manager

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Login do Manager com senha errada 6+ vezes | ⛔ espera, como no jogo | r18 M1 |
| [ ] | Conta admin `content` tenta dar abas de inventário / itens | ⛔ só `super` | r18 M3 |
| [ ] | Rebaixar ou banir um admin com o Manager aberto | ⛔ as próximas ações dele, na hora | r18, r32 J2 |
| [ ] | Comandos de GM: teleportar, kick, broadcast, reload de NPC/loot/skills | ✅ | r31 |
| [ ] | Enviar correio com anexo pelo Manager | ✅ | r21 |

### 5.2 Galeria do site (admin)

| | Teste | Esperado | Código |
|---|---|---|---|
| [ ] | Subir e apagar imagem pelo Manager | ✅ | r2 A2 |
| [ ] | Apagar com `filename` contendo `../` | ⛔ | r5 A16 |

### 5.3 Zone com abuso de rede (opcional, se tiver ferramenta de WS)

Com um cliente WS próprio, conectado e autenticado, enviar em rajada:

| | Pacote | Esperado | Código |
|---|---|---|---|
| [ ] | Opcodes 80–83 (avisos de guilda) | ignorados (nenhum outro cliente recebe) | r33 Z2 |
| [ ] | 13/14 (aviso de grupo) sem estar em grupo | ninguém recebe; no máximo 1/s | r33 Z1 |
| [ ] | 117 com `meshPath` de um mapa | ignorado | r11 N2 |
| [ ] | 84 com `iconPath` | ícone zerado | r13 S3 |
| [ ] | 109 de novo depois de autenticado | ignorado | r13 T1 |
| [ ] | MoveUpdate com NaN ou salto grande | recusado, correção de posição | r6 Z4 |
| [ ] | 96 com `skillId` não aprendida | ⛔ 105 "Habilidade não aprendida" | r10 K1 |

### 5.4 Logs ao subir

- [ ] Zone, auth, gateway e world **sem** `Admin ... fora do loopback` nem `shared_secret com menos de 32` em produção (r31).
- [ ] Zone sem `auth.jwt_secret nao configurado` (chave dev hardcoded).
- [ ] Durante o QA, procurar no log da zone: `entrega do item ... desfeita` (r28 L1, normal com a bolsa cheia), `mudou 4 vezes durante a concessão` (r28 X1, não deveria aparecer), `corpo fica no mundo` / `corpo sai do mundo` (r27).

---

## 6) Aceito ou pendente (não reprovar o QA por isto)

| Item | Situação |
|---|---|
| Vendedor NPC com ~90 m de folga quando a zone não responde | Aceito (a correção total é a compra pela zone) |
| Movimento vertical sem orçamento (voar) | Aceito: alvo único usa alcance horizontal (r26 Z2) |
| Lockout de dungeon por personagem (alts recebem de novo) | Design (r9) |
| Mute de chat por GM, bloqueio de sussurro de quem foi bloqueado | Feature a fazer (r10, r30) |
| Honra/PvP fora de duelo | Desativado até o PvP por facção na zone (r16 H3) |
| Conexões admin sem handshake sem prazo (16 por IP) | Aceito, só local (r31) |
| `skills/set_skillbar.php` aceita fração no `slot_index` | Baixo, só arredonda o próprio slot (r15) |

## 7) Critério de pronto

- Todas as linhas de §3, §4 e §5.1/5.2 marcadas com o resultado esperado.
- Consultas do §2 com 0 linhas depois do QA (ou diferença explicada).
- Segredos do §1.4 trocados e `environment: "production"` no servidor final.
- Falhas encontradas: anotar o código do achado (ex.: r28 L1), passos e log da zone, para a correção voltar direto ao ponto.
