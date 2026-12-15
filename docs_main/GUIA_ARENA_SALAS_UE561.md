# GUIA — Salas personalizadas da arena (UE 5.6.1)

No Mestre da Arena, além da fila, o jogador pode **abrir uma sala**: escolhe o nome, o tamanho do time, o tipo (Rodadas ou Pontos), a meta, o tempo, se os bots completam as vagas e uma senha opcional. Outros jogadores veem a lista, entram, escolhem o time, e o dono inicia. A partida roda no mesmo servidor de arena da fila, com as regras da sala. **Partida de sala nunca vale rating nem honra.** O C++ resolve rede, estado, listas e botões; os WBPs só definem layout.

## Objetivo

- Aba **Salas** no `WBP_ArenaQueue`, com lista de salas, formulário de criação e a sala atual (times A e B).
- Opcodes: **151** ganha as ações 8–14 (campos trailing); **156** `ArenaRoomList` e **157** `ArenaRoomState` são novos.
- Não muda: a fila, o treino, o ready check, a viagem e o placar (153/154/155) continuam iguais.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `arena_settings.rooms_enabled` | Manager → Arena → Modos → “Salas ativas” | Liga/desliga as salas no modo (1x1, 3x3, 5x5) |
| `arena_settings.room_max_minutes` | Manager → Arena → Modos → “Tempo máximo (min)” | Maior tempo que o dono escolhe (rodada ou partida), 1–120 |
| `arena_settings.room_max_score` | Manager → Arena → Modos → “Pontos máximos” | Maior placar para vencer no modo Pontos, 1–1000 (rodadas ficam em 1–10) |
| `arena_rooms` / `arena_room_players` | só o servidor | Salas e membros (valem para todos os canais) |

As outras regras da partida (preparação, respawn, proteção ao renascer, pontos por abate, morte súbita...) vêm do modo, como na fila.

SQL (rodar depois de `create_arena_queue.sql`):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_arena_rooms.sql
```

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat` (`api/admin/arena_admin_helpers.php`).
3. `zone_server` recompilado e **todas** as zones reiniciadas (a origem e o servidor de arena).
4. Rebuild do módulo `UmbraEternumUE` (classe nova `UmbraArenaRoomsWidget` e binds novos no `UmbraArenaQueueWidget`).
5. **Parar o PIE** antes de editar o Designer.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| `WBP_ArenaRooms` (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaRooms` | `UmbraArenaRoomsWidget` |
| `WBP_ArenaQueue` (ganha abas) | `/Game/Widgets/UI/Arena/WBP_ArenaQueue` | `UmbraArenaQueueWidget` |

---

## 1) Designer — `WBP_ArenaRooms` (painel das salas)

1. **Content Browser** → `/Game/Widgets/UI/Arena/` → botão direito → **User Interface → Widget Blueprint** → **Parent Class** = `UmbraArenaRoomsWidget` → nome `WBP_ArenaRooms`.
2. Hierarquia sugerida (sem moldura própria: ele fica dentro da janela da arena, ~520 de largura):

```
VB_RoomsRoot  (Vertical Box, raiz)
  SB_RoomsWidth                    (Size Box, Min Desired Width 540)
  Switcher_RoomPages               (Widget Switcher, dentro do SB_RoomsWidth)
    [0] VB_RoomListPage
          Border_Section_RoomList
            SB_RoomList            (Size Box, Height Override 220)
            ScrollBox_RoomList
              Box_RoomList         (Vertical Box; linhas montadas em C++)
            Text_RoomListEmpty
          HB_RoomListActions
            Edit_RoomJoinPassword  (Fill)
            Btn_RoomRefresh        (texto "Atualizar")
            Btn_RoomJoin           (texto "Entrar")
            Btn_RoomCreateOpen     (texto "Criar sala")
    [1] VB_RoomCreatePage
          Border_Section_RoomCreate
            VB_RoomCreateFields
              Edit_RoomName
              Edit_RoomPassword
              HB_RoomCreateRow1
                Combo_RoomMode       (Fill)
                Combo_RoomWinMode    (Fill)
              HB_RoomCreateRow2
                Text_RoomTargetLabel ("Meta")
                Edit_RoomTarget      (Fill)   ← rodadas ou pontos
                Text_RoomMinutesLabel ("Minutos")
                Edit_RoomMinutes     (Fill)   ← minutos
              HB_RoomCreateRow3
                Check_RoomBots
                Text_RoomBotsLabel   ("Completar com bots")
                Combo_RoomBotGroup   (Fill)
              Text_RoomCreateHint  (Wrap Text At 480)
          HB_RoomCreateActions
            Btn_RoomCreateBack     (texto "Voltar")
            Btn_RoomCreateConfirm  (texto "Criar")
    [2] VB_RoomPage
          Text_RoomName
          Text_RoomRules
          Text_RoomStatus          (Wrap Text At 480)
          HB_RoomTeams
            Border_Section_RoomTeamA  (Fill)
              VB_RoomTeamA
                Text_RoomTeamA
                Box_RoomTeamA      (Vertical Box; membros montados em C++)
                Btn_RoomTeamA      (texto "Ir para o time A")
            Border_Section_RoomTeamB  (Fill)
              VB_RoomTeamB
                Text_RoomTeamB
                Box_RoomTeamB
                Btn_RoomTeamB      (texto "Ir para o time B")
          HB_RoomActions
            Btn_RoomLeave          (texto "Sair da sala")
            Btn_RoomStart          (texto "Iniciar")
```

3. Renomear cada widget **exatamente** como na tabela e marcar **Is Variable**.
4. Os combos **não precisam de opções** no Designer: o C++ preenche (1x1/3x3/5x5, Rodadas/Pontos, Normais/Elite 50).
5. `Btn_RoomStart`: deixe **Visible**; o C++ esconde para quem não é o dono.
6. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Switcher_RoomPages` | `WidgetSwitcher` | Sim | 0 lista, 1 criar, 2 sala atual (o C++ troca) |
| `Box_RoomList` | `VerticalBox` | Sim | Linhas das salas (clique seleciona) |
| `Text_RoomListEmpty` | `TextBlock` | Não | "Nenhuma sala aberta. Crie a sua!" |
| `Edit_RoomJoinPassword` | `EditableTextBox` | Não | Senha da sala selecionada (`[Senha]` no nome) |
| `Btn_RoomRefresh` | `Button` | Não | Pede a lista de novo |
| `Btn_RoomJoin` | `Button` | Sim | Entra na sala selecionada (desligado sem seleção ou com a partida em jogo) |
| `Btn_RoomCreateOpen` | `Button` | Sim | Vai para o formulário |
| `Edit_RoomName` | `EditableTextBox` | Não | Nome (vazio = "Sala de <nome>"; até 48 caracteres) |
| `Edit_RoomPassword` | `EditableTextBox` | Não | Senha opcional (até 16; o C++ esconde os caracteres) |
| `Combo_RoomMode` | `ComboBoxString` | Não | 1x1 / 3x3 / 5x5 (padrão 1x1) |
| `Combo_RoomWinMode` | `ComboBoxString` | Não | Rodadas / Pontos (trocar preenche os padrões: 2 rodadas de 2 min ou 10 pontos em 10 min) |
| `Edit_RoomTarget` | `EditableTextBox` | Não | Rodadas (1–10) ou pontos para vencer |
| `Edit_RoomMinutes` | `EditableTextBox` | Não | Minutos da rodada (Rodadas) ou da partida (Pontos) |
| `Check_RoomBots` | `CheckBox` | Não | Bots completam as vagas ao iniciar |
| `Combo_RoomBotGroup` | `ComboBoxString` | Não | Normais / Elite 50 (desligado sem bots) |
| `Text_RoomCreateHint` | `TextBlock` | Não | Explica o tipo, os bots e "sem rating nem honra" |
| `Btn_RoomCreateConfirm` | `Button` | Sim | Abre a sala |
| `Btn_RoomCreateBack` | `Button` | Não | Volta para a lista |
| `Text_RoomName` | `TextBlock` | Não | Nome da sala |
| `Text_RoomRules` | `TextBlock` | Não | "3x3 · Pontos: 20 · partida de 10 min · bots: Elite 50" |
| `Text_RoomStatus` | `TextBlock` | Não | "Aguardando X iniciar" / "Montando a partida..." / "Partida em andamento." |
| `Text_RoomTeamA` / `Text_RoomTeamB` | `TextBlock` | Não | "Time A (2/3)" |
| `Box_RoomTeamA` / `Box_RoomTeamB` | `VerticalBox` | Sim | Membros (nome, nível, classe; o dono vê "Expulsar") |
| `Btn_RoomTeamA` / `Btn_RoomTeamB` | `Button` | Não | Trocar de time (desligado se cheio ou se já está nele) |
| `Btn_RoomStart` | `Button` | Sim | Só o dono: inicia |
| `Btn_RoomLeave` | `Button` | Sim | Sai da sala |

> **Montado via MCP em 2026-12-14** (WBP_ArenaRooms e as abas do WBP_ArenaQueue já existem com esta árvore). No Designer os Borders aparecem brancos e os botões cinza: o visual do UmbraUIStyle só entra em runtime, pelo C++.

Estilo: design system UmbraUIStyle aplicado pelo C++ pelos nomes (`Border_Section_*` vira cartão, `Btn_*Leave` vermelho, `Btn_*Create*`/`Btn_*Join` dourados, campos e combos escuros). Não use texturas `Gui_parts`.

---

## 2) Designer — abas no `WBP_ArenaQueue`

O conteúdo atual da janela (modos, treino, status, sair da fila) vira a página 0; o `WBP_ArenaRooms` é a página 1.

```
Border_Window
  VB_ArenaQueue
    Border_TitleBar                ← já existe (título + fechar)
    HB_ArenaTabs                   ← NOVO
      Btn_ArenaTabQueue            (texto "Fila")
      Btn_ArenaTabRooms            (texto "Salas")
    Switcher_ArenaPages            ← NOVO (Widget Switcher)
      [0] Border_Clear_ArenaQueueBody   ← o que já existe (arraste para dentro do switcher)
      [1] Panel_ArenaRooms              ← NOVO: WBP_ArenaRooms (Palette → User Created)
```

1. Hierarchy → em `VB_ArenaQueue`, adicione um **Horizontal Box** `HB_ArenaTabs` abaixo do `Border_TitleBar`, com dois **Button** (`Btn_ArenaTabQueue`, `Btn_ArenaTabRooms`), cada um com um TextBlock.
2. Adicione um **Widget Switcher** `Switcher_ArenaPages` e arraste o `Border_Clear_ArenaQueueBody` para dentro dele (fica como página 0).
3. Arraste o `WBP_ArenaRooms` da paleta para dentro do switcher (página 1) e renomeie para `Panel_ArenaRooms`.
4. Aumente a janela para ~560×420 (a aba Salas é maior que a da fila).
5. Marque **Is Variable** nos quatro, **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Btn_ArenaTabQueue` | `Button` | Não | Aba "Fila" (destaque dourado quando ativa) |
| `Btn_ArenaTabRooms` | `Button` | Não | Aba "Salas" (pede a lista ao abrir) |
| `Switcher_ArenaPages` | `WidgetSwitcher` | Sim | 0 = fila, 1 = salas |
| `Panel_ArenaRooms` | `WBP_ArenaRooms` | Sim | Painel das salas |

Quem já está numa sala abre a janela direto na aba **Salas**, e entrar numa sala troca a aba sozinho.

---

## 3) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraArenaRoomsWidget` | `Source/UmbraEternumUE/UI/UmbraArenaRoomsWidget.cpp` | Preenche os combos, monta as linhas da lista e dos times, seleção, expulsar, troca de página, padrões do formulário, texto de ajuda e estilo |
| `UUmbraArenaQueueWidget` | `Source/UmbraEternumUE/UI/UmbraArenaQueueWidget.cpp` | Abas Fila/Salas; abre na aba Salas quando o jogador está numa sala |
| `UUmbraGameInstance` (salas) | `Source/UmbraEternumUE/Core/UmbraGameInstanceArenaRooms.cpp` | Monta o 151 (ações 8–14), lê o 156/157, guarda a lista e a sala atual, dispara `OnArenaRoomListUpdated` / `OnArenaRoomChanged` e mostra os avisos |
| `NetMovementClient` | `Source/UmbraEternumUE/Network/NetMovementClient.cpp` | Encaminha 156/157 ao GameInstance |
| `ArenaQueueService` (zone) | `src/zone/ArenaQueueService.cpp` | Valida (perto do Mestre, nível, fora de fila/partida/sala, senha, times cheios), grava as salas, manda o 157 aos membros quando a sala muda e o 156 a quem pede |
| `ArenaQueueService` (servidor de arena) | `src/zone/ArenaQueueService.cpp` | Sala iniciada: monta a partida com os times fixos e os bots (todos já aceitos), aplica as regras da sala e devolve a sala para "aberta" no fim |
| `ArenaRules::applyRoomRules` | `src/zone/ArenaRules.hpp` | Tipo, meta e tempo do dono dentro dos limites do modo |

> **Não** adicione lógica no Event Graph.

---

## 4) Protocolo

### Opcode 151 (`ArenaQueueRequest`) — ações novas e trailing

| Ação | Nome | Campos usados |
|------|------|---------------|
| 8 | `RoomCreate` | `npcInstanceId`, `mode`, `name`, `botGroup`, `winMode`, `target`, `timeSeconds`, `botsFill`, `password` |
| 9 | `RoomJoin` | `npcInstanceId`, `roomId`, `password` |
| 10 | `RoomLeave` | — |
| 11 | `RoomStart` | — (só o dono) |
| 12 | `RoomList` | — (responde com o 156) |
| 13 | `RoomTeam` | `value` = 1 ou 2 |
| 14 | `RoomKick` | `targetPlayerId` (só o dono) |

Trailing depois de `botGroup`:

| Campo | Tipo | Observação |
|-------|------|------------|
| `roomId` | `u32` | frame antigo → 0 |
| `targetPlayerId` | `u32` | frame antigo → 0 |
| `winMode` | `u8` | 0 Rodadas, 1 Pontos |
| `target` | `u16` | 0 = padrão do modo |
| `timeSeconds` | `u16` | 0 = padrão do modo |
| `botsFill` | `u8` | 0/1 |
| `password` | `u16+utf8` (≤ 16) | vazio = sem senha |

### Opcode 156 (`ArenaRoomList`) — servidor → quem pediu

`[156][count:1]` + `count` × sala (até 40):

| Campo | Tipo |
|-------|------|
| `roomId` | `u32` |
| `state` | `u8` (0 aberta, 1 montando, 2 em jogo) |
| `mode` | `u8` (1, 3, 5) |
| `winMode` | `u8` |
| `target` | `u16` |
| `timeSeconds` | `u16` |
| `botsFill`, `botGroup`, `locked`, `humans` | `u8` cada |
| `ownerId` | `u32` |
| `name`, `ownerName` | `u16+utf8` (≤ 64) |

### Opcode 157 (`ArenaRoomState`) — servidor → membros

A mesma sala do 156 + `[count:1]` + `count` × (`playerId:u32`, `team:u8`, `level:u16`, `classId:u8`, `name:u16+utf8`) + `text:u16+utf8` (≤ 128, aviso).
`roomId` 0 = fora de sala (saiu, foi expulso ou a sala fechou).

Servidor: `src/zone/MovementProtocol.hpp` (`decodeArenaQueueRequest`, `encodeArenaRoomList`, `encodeArenaRoomState`), `ArenaQueueService`.
Cliente: `HandleArenaRoomListMessage` / `HandleArenaRoomStateMessage` em `UmbraGameInstanceArenaRooms.cpp`.

**Último opcode em uso: 157.**

## 5) Manager — passo a passo

1. **UmbraManager** → **Arena** → aba **Modos**.
2. Em cada modo, no bloco **Salas personalizadas**: marque **Salas ativas** e ajuste **Tempo máximo (min)** e **Pontos máximos**.
3. **Salvar** (o Manager manda `reload_arena`).

---

## 6) QA (PIE)

PIE com **Number of Players = 2** (A e B), os dois no mundo, perto do Mestre da Arena; servidor de arena ligado.

| Cenário | Esperado |
|---------|----------|
| A abre o Mestre → aba **Salas** | Lista vazia: "Nenhuma sala aberta" |
| A → **Criar sala** (3x3, Pontos, 5 pontos, 3 min, sem bots, senha "123") | A vai para a sala atual; "Sala aberta..."; regras "3x3 · Pontos: 5 · partida de 3 min" |
| B → **Atualizar** | Vê "[Senha] Sala de A" com 1/6 |
| B entra sem senha / senha errada | "Senha incorreta." |
| B entra com "123" | Os dois veem B no time B; A recebe "B entrou na sala." |
| B → **Ir para o time A** | B muda de time nos dois clientes |
| A inicia com os dois no mesmo time e sem bots | "Cada time precisa de pelo menos um jogador (ou ligue os bots)." |
| A → **Expulsar** B | B volta à lista: "Você foi expulso da sala." |
| B entra de novo (time B) → A **Iniciar** | "Montando a partida...", depois "Partida pronta! Indo para a arena..."; os dois viajam; placar de 5 pontos e 3 min |
| Fim da partida | Os dois voltam; a sala reabre: "Partida encerrada. O dono pode iniciar outra."; **rating e honra não mudam** |
| Sala com bots (1x1, bots Elite) iniciada só pelo A | Partida A + 0 bot × 1 bot Elite |
| A **Sair da sala** com B dentro | B vira o dono (vê o botão Iniciar) |
| Todos saem | A sala some da lista |
| B na fila e tenta entrar numa sala (e vice-versa) | Recusa: "Saia da fila da arena antes." / "... está numa sala de arena." |

Logs esperados (zone): `[ArenaRoom] sala N 'Nome' aberta por P`, `[ArenaRoom] sala N: P iniciou`, `[ArenaRoom] sala N: partida M montada (... sem rating)`.

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| "Salas da arena indisponíveis no momento." | `create_arena_rooms.sql` não rodou ou a zone não reiniciou | Rodar o SQL e reiniciar as zones |
| "Salas fechadas neste modo." | `rooms_enabled = 0` ou modo desligado | Manager → Arena → Modos → **Salas ativas** |
| Aba Salas vazia, sem lista | `Panel_ArenaRooms` não é o `WBP_ArenaRooms` ou o nome está diferente | Conferir os nomes da §2 |
| Lista não aparece, mas o log mostra o 156 | `Box_RoomList` fora do `Switcher_RoomPages` página 0 ou com outro nome | Conferir os nomes da §1 |
| "Nenhum mapa de arena aceita este modo agora." | Nenhum molde de arena com o modo | Manager → Instâncias → marcar Arena e o modo |
| "Sem bots livres no momento" | Poucos bots no pool (ou grupo Elite vazio) | Manager → Arena → Bots → gerar mais |
| Sala fica "Montando a partida..." para sempre | Servidor de arena parado | Subir a zone marcada como Arena (Manager → Canais) |
| Tempo/pontos diferentes do que o dono digitou | Limites do modo (`room_max_minutes`, `room_max_score`; rodadas 1–10) | Ajustar no Manager |
