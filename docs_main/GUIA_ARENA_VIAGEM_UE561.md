# GUIA — Arena, etapa A: viagem até o servidor de arena e volta (UE 5.6.1)

Primeira viagem **entre mapas** do jogo: o jogador sai do canal em que está, abre o level da arena, entra no servidor de arena e depois volta para o canal (e a posição) de onde saiu. **O C++ já resolve** a presença, a barreira de gravação, o ticket de uso único, a troca de level e a reconexão. No Editor só é preciso montar o level da arena.

Plano completo: `docs_main/PLANO_ARENA_BOTS_UE561.md` (esta é a etapa A).

## Objetivo

- **Servidor de arena:** um `zone_server` comum, marcado como **Servidor de arena** no Manager. Ele:
  - só aceita quem chega com ticket de viagem (login direto é recusado);
  - **não grava posição nem `current_zone`**: o banco continua com a origem, então queda, logout ou crash na arena levam o próximo login ao canal de onde o jogador saiu.
- **Ida:** o GM manda `arena_travel_test player_id=N` para a zone onde o jogador está.
  - **A zone de origem confere as mesmas regras da troca de canal:** combate, morte, instância, duelo, loja, troca, conjuração e CC.
  - **Depois disso, ela:**
    - grava o estado;
    - registra a origem em `arena_travel`;
    - manda o **144** com o `levelPath` da arena.
- **Volta:** o GM manda `arena_travel_return player_id=N` para a zone da arena. O destino é o canal de origem; se ele caiu ou lotou, vai para outro canal vivo do mesmo mapa. O jogador reaparece na posição de onde saiu.
- **Protocolo:**
  - o **144** ganhou o campo trailing `levelPath` (u16 + UTF-8, até 256), que só vai quando o destino é outro mapa;
  - motivo novo **4 = Arena** no ticket, que só o servidor usa (o 143 do cliente nunca carrega esse motivo);
  - nenhum opcode novo;
  - movimento sem mudança.
- **Cliente antigo:** continua funcionando na troca de canal; só não consegue viajar para a arena.
- **Fila, partidas e bots:** ainda não existem. São as etapas B a D.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `game_servers.level_path` | Manager → **Canais** → "Level do mapa" | Level que o cliente abre ao chegar de outro mapa. **Obrigatório nos dois mapas** (mundo e arena) |
| `game_servers.arrival_x/y/z/yaw` | **Canais** → "Chegada X/Y/Z", "Rotação (yaw)" | Onde o jogador aparece ao chegar na arena. `0,0,0` = PlayerStart do level |
| `game_servers.is_arena_host` | **Canais** → "Servidor de arena" | Marca o mapa como arena |
| `arena_travel` | (só leitura) | Origem de quem está na arena: canal e mapa |

Os três campos valem **para o mapa inteiro**: o Manager grava o mesmo valor em todos os canais do mapa.

SQL (rodar uma vez):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_game_servers_arena.sql
```

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP: `list_game_servers.php` e `update_game_server.php` (`/sync-wamp`).
3. `zone_server` recompilado (todas as zones reiniciadas com o build novo).
4. Rebuild do módulo `UmbraEternumUE` (mudaram `UmbraGameInstanceChannels.cpp` e `NetMovementClient.{h,cpp}`).
5. Manager recompilado.

**Assets:**

| Asset | Path | O que precisa ter |
|-------|------|-------------------|
| `Lvl_Arena_Hub` (novo) | `/Game/Maps/Arena/Lvl_Arena_Hub` | Chão, luz, `PlayerStart`, **`BP_NetMovementClient`** e o mesmo GameMode do `Lvl_Tutorial_` |
| `Lvl_Tutorial_` (existente) | `/Game/Maps/Lvl_Tutorial_` | Nada muda. Só o caminho dele vai para o "Level do mapa" do mundo |

---

## 1) Editor — criar o `Lvl_Arena_Hub`

1. **Content Browser** → pasta `/Game/Maps/` → botão direito → **New Folder** → `Arena`.
2. **File → New Level → Basic** → **File → Save Current Level As** → `/Game/Maps/Arena/Lvl_Arena_Hub`.
3. **Chão plano:** um `Plane` ou `Cube` escalado (ex.: 40 × 40 m) em **Z = 0**. A arena da etapa B também será plana, porque o bot não tem navmesh no servidor.
4. **PlayerStart** no centro, uns 100 uu acima do chão. Anote a posição (X, Y, Z): ela vira o "Chegada X/Y/Z" no Manager.
5. **Rede:** arraste `/Game/Maps/BP_NetMovementClient` para o level. Sem ele, o cliente abre o level e **não conecta** na arena.
6. **GameMode:** abra o `Lvl_Tutorial_` → **Window → World Settings** → anote o **GameMode Override**. Volte ao `Lvl_Arena_Hub` → **World Settings** → **GameMode Override** = o mesmo.
7. **Save All**.

> O jeito mais rápido é duplicar o `Lvl_Tutorial_`, apagar o cenário e manter `BP_NetMovementClient`, luz, PlayerStart e World Settings. Confira que nenhum ator de quest ou NPC do tutorial ficou no level.

---

## 2) Subir o servidor de arena

Use o **mapa 90**: porta WS 8172 e admin 9192, sem conflito com as portas que já existem.

1. **Manager → Canais → Subir canal:** Mapa = **90**, Canal = **1** → **Iniciar**.
2. Espere o canal aparecer como `online` na lista e selecione-o.
3. Preencha:
   - **Level do mapa** = `/Game/Maps/Arena/Lvl_Arena_Hub.Lvl_Arena_Hub`;
   - **Chegada X/Y/Z** = a posição do PlayerStart (ou deixe 0,0,0);
   - **Servidor de arena** = marcado.
4. **Salvar canal.** A coluna **Arena** da lista fica marcada.
5. Selecione um canal do **mundo** (mapa do `Lvl_Tutorial_`) e preencha:
   - **Level do mapa** = `/Game/Maps/Lvl_Tutorial_.Lvl_Tutorial_`;
   - **Servidor de arena** = desmarcado.

   Salve. Esse level vale para todos os canais desse mapa.
6. A zone lê a mudança no próximo heartbeat (até 5 s).

---

## 3) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Diretório | `src/zone/ChannelDirectory.*` | Lê `level_path`, ponto de chegada e `is_arena_host`; acha o servidor de arena vivo (menor CCU) e canais vivos de outro mapa |
| Viagem | `src/zone/ChannelTransferService.*` (`handleArenaTravel`, `completeTransfer`) | Mesmo caminho seguro da troca de canal: estado `saving`, tira do mundo, barreira de gravação, transação com o ticket e o `arena_travel`, e 144 com url, ticket e level |
| Presença na arena | `ChannelTransferService::claim` | Sem ticket é recusado. Com ticket, aparece no ponto de chegada |
| Sem gravação na arena | `ZoneServer::autoSavePlayerPositions`, `runtimeStateSteps` | A arena só grava cooldowns e marca de combate; posição e mapa ficam os da origem |
| Volta | `handleArenaTravel` (ida = 0) | Canal de origem ou outro canal vivo do mapa; ao chegar, o `arena_travel` é apagado |
| Comandos GM | `src/admin/ServiceAdminRegister.cpp` | `arena_travel_test` e `arena_travel_return` (só agendam; o resultado chega ao cliente no 144) |
| Cliente | `Core/UmbraGameInstanceChannels.cpp` | 144 com `levelPath` de outro level: guarda url e ticket, solta o socket e abre o level |
| Cliente | `Network/NetMovementClient.cpp` (`BeginMapTravel`) | Solta o socket **sem** sair do grupo, sem marcar offline e sem o diálogo de desconexão. O `BP_NetMovementClient` do level novo conecta com o ticket |

> **Não** adicione lógica no Event Graph. Se algo parecer exigir nó, avise; o caminho é expor no C++.

---

## 4) Protocolo

| Opcode | Mudança |
|--------|---------|
| **144** `ChannelSwitchResult` | `[status:1][cooldown:u16][url:u16+utf8][ticket:u16+utf8]` + **trailing** `[levelPath:u16+utf8 ≤256]`, só quando o destino é outro mapa. Sem ele, o frame é igual ao antigo |
| `transfer_tickets.reason` | **4 = Arena** (gravado pelo servidor). Ticket de arena não conta no limite de trocas de canal (60 s e 10 por hora) |

Testes: `tests/test_channels.cpp` (`SwitchResultLevelPathTrailing`, `ArenaReasonIsServerOnly`).

---

## 5) QA

**Preparação:** SQL aplicado, PHP no WAMP, zones e UE recompilados, `Lvl_Arena_Hub` montado e os dois mapas com "Level do mapa" preenchido. Envie os comandos por **Manager → GM**, selecionando a zone certa.

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Com o player A no mundo (canal 1), anote o ouro, 3 itens do inventário e a posição (X, Y). GM na zone do mundo: `arena_travel_test player_id=<A>` | Em até 3 s o cliente abre o `Lvl_Arena_Hub` e aparece no ponto de chegada (±1 m). Na zone do mundo: `liberado para server_id=<arena> ... motivo=4` |
| 2 | Na arena, ande uns 20 m. GM na zone da arena: `arena_travel_return player_id=<A>` | Em até 3 s volta ao `Lvl_Tutorial_`, no canal 1, **na posição anotada no passo 1** (±1 m), com o mesmo ouro e os mesmos itens |
| 3 | Repita os passos 1 e 2 **10 vezes seguidas** | 10 de 10 sem diferença de ouro, itens ou posição. Nenhum "Aguarde X s" entre as idas (o ticket da arena não conta no limite de troca) |
| 4 | Player A e B no mesmo grupo; leve só o A à arena e traga de volta | O grupo continua (o B não vê o A sair do grupo) |
| 5 | Leve o A à arena e **feche o jogo** do A. Logue de novo | O login cai no **mundo**, no canal de origem, na posição de antes da viagem. `arena_travel` sem a linha do A |
| 6 | Com o A na arena, **pare a zone da arena** pelo Manager. Logue o A de novo | Mesmo resultado do passo 5 (o banco nunca recebeu a posição da arena) |
| 7 | Pare o canal 1 do mundo com o A na arena e um canal 2 vivo. `arena_travel_return` | O A volta para o **canal 2**, na posição de origem |
| 8 | Com o A em combate (bateu num mob há menos de 10 s): `arena_travel_test` | Recusado. O cliente mostra "Você está em combate..." e não viaja |
| 9 | Copie a URL da arena e tente conectar direto (login normal apontando para ela) | Recusado na entrada (`entrada sem ticket recusada no servidor de arena` no log da arena) |
| 10 | Apague o "Level do mapa" do mundo e tente a ida | Recusado com `level_path vazio` no log; o jogador continua no mundo |
| 11 | PIE com **2 clients**: leve o A à arena | O B vê o A sumir do mundo. Na volta, o B vê o A reaparecer |

## 6) Problemas comuns

| Sintoma | Causa | Ação |
|---------|-------|------|
| `arena_travel_test` responde "game_servers sem as colunas da viagem" | SQL não aplicado | Rode `add_game_servers_arena.sql` e reinicie as zones |
| "player não está conectado nesta zone" | Comando mandado para a zone errada | No GM, selecione a zone (mapa/canal) onde o player está |
| Cliente recebe "Esse canal não está disponível" | Arena offline, de outro build, ou sem "Level do mapa" | Confira a linha da arena em **Canais** (online, Arena marcado, level preenchido) e o log da zone de origem |
| Abre o level da arena e fica sem conectar | `BP_NetMovementClient` não está no `Lvl_Arena_Hub` | Arraste o `/Game/Maps/BP_NetMovementClient` para o level |
| Abre o level e o personagem não aparece / sem HUD | GameMode do level diferente do `Lvl_Tutorial_` | **World Settings → GameMode Override** igual ao do `Lvl_Tutorial_` |
| Aparece no lugar errado na arena | Ponto de chegada não cadastrado | Preencha "Chegada X/Y/Z" (ou deixe 0,0,0 para usar o PlayerStart) |
| Na volta, aparece no PlayerStart do mundo | Primeiro movimento longe da posição salva: a zone corrige com o 123 em seguida | Normal se durar um frame; se persistir, envie o log da zone |
| Login depois de queda na arena cai na arena | Zone da arena sem o build novo (gravou a posição) | Recompile e reinicie a zone da arena |
