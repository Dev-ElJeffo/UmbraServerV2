# GUIA — Arena: espectadores, regras da sala, mapas e Coliseu (UE 5.6.1)

Fases **F1 a F4** da arena:
- **F1:** espectador em partida normal (fila, treino e sala), com ingresso ou grátis;
- **F2:** o dono da sala muda as regras antes de iniciar; aposta na sala; treino com tipo, meta e tempo;
- **F3:** catálogo de mapas (opcode **159**), com escolha na sala, no treino e no desafio, e sorteio na fila;
- **F4:** novo mapa `Lvl_Arena_Coliseum01`.

**O C++ já resolve tudo.** Os WBPs só recebem os widgets novos com os nomes exatos abaixo, sem Event Graph.

## Objetivo

- **Espectar qualquer partida aberta a espectadores.** Na partida de fila e de treino vale a opção do modo no
  Manager. Na sala, o dono marca "Permitir espectadores". Ingresso 0 = entrada grátis.
- **Regras da sala.** O dono abre **Editar regras** e muda o tipo (Rodadas/Pontos), a meta, o tempo, os bots, o
  mapa, a aposta, os espectadores e o ingresso. O tamanho do time (1x1/3x3/5x5) não muda.
- **Aposta na sala.**
  - Aparece na lista de salas e é conferida ao entrar (nível e ouro).
  - É cobrada de todos ao iniciar (escrow). Se faltar ouro a alguém, a sala volta para "aberta" com
    "Ouro insuficiente: Nome.".
  - Anticonluio por conta e por IP entre times.
  - Bots com aposta só se **Aposta aceita bots** estiver ligado no modo.
- **Treino com escolhas:** tipo, meta, tempo e mapa (vazio = padrão do modo).
- **Mapas.**
  - Na sala, no treino e no desafio, o jogador escolhe o mapa ou "Aleatório".
  - A fila ranqueada sorteia entre os mapas com **Entra no sorteio da fila**. Sem nenhum marcado, sorteia entre
    todos os mapas de arena ativos.
- **Opcodes:**
  - **151:** ações novas 18 (`RoomEdit`) e 19 (`MapList`) e trailing `mapId` + `flags`;
  - **156/157:** extensão da sala no fim do frame;
  - **158:** trailing com tipo e mapa;
  - **159:** novo.
  - O movimento (25B/34B) não muda.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `arena_settings.spectate_open` | Administração → Arena → Modos → "Espectadores em partidas normais (fila e treino)" | Libera a plateia nas partidas de fila e treino do modo |
| `arena_settings.spectate_ticket` | idem → "Ingresso das partidas normais" | 0 = grátis. Fora de 0, precisa ficar entre o mínimo e o máximo da bilheteria |
| `instance_templates.arena_display_name` | NPC e mundo → Instâncias → "Nome do mapa na arena" | Nome no combo, na lista de salas e na lista ao vivo (vazio = nome da instância) |
| `instance_templates.arena_thumb_path` | idem → "Imagem do mapa (/Game/...)" | Imagem de prévia (reservado; o combo ainda é só texto) |
| `instance_templates.arena_in_rotation` | idem → "Entra no sorteio da fila" | Mapas que a fila ranqueada sorteia |
| `arena_rooms.map_id/wager_per_player/ticket_price/spectate_open` | — (a zone grava) | Escolhas do dono da sala |
| `arena_queue.req_win_mode/req_target/req_time/map_id` | — (a zone grava) | Escolhas do treino |

SQL (uma vez, é idempotente):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_arena_spectate_maps.sql
```

> Sem esse SQL a zone continua funcionando como antes: sem mapa, aposta ou ingresso na sala, e sem edição de regras.

---

## 0) Pré-requisitos

1. **SQL** acima aplicado.
2. **PHP sincronizado** com o WAMP (`scripts_main\sync_umbra_api_to_wamp.bat`):
   - `api/admin/arena_admin_helpers.php`;
   - `api/admin/create_instance_template.php`;
   - `api/admin/update_instance_template.php`;
   - `api/admin/list_instance_templates.php`.
3. **Zones reiniciadas**, inclusive o servidor de arena, com o `zone_server` desta versão.
4. **Rebuild do módulo** `UmbraEternumUE`, porque há binds novos.
5. **Manager reaberto** (build novo).
6. **PIE parado** antes de mexer nos WBPs e no level.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| WBP_ArenaRooms (binds novos) | `/Game/Widgets/UI/Arena/WBP_ArenaRooms` | `UmbraArenaRoomsWidget` |
| WBP_ArenaQueue (painel do treino) | `/Game/Widgets/UI/Arena/WBP_ArenaQueue` | `UmbraArenaQueueWidget` |
| WBP_ArenaWager (mapa do desafio) | `/Game/Widgets/UI/Arena/WBP_ArenaWager` | `UmbraArenaWagerWidget` |
| WBP_ArenaLive (sem bind novo) | `/Game/Widgets/UI/Arena/WBP_ArenaLive` | `UmbraArenaLiveWidget` |
| Lvl_Arena_Coliseum01 (novo, já criado) | `/Game/Maps/Arena/Lvl_Arena_Coliseum01` | — |

---

## 1) Designer — `WBP_ArenaRooms`

### 1.1 Página "Criar" (índice 1 do `Switcher_RoomPages`)

A mesma página serve para **criar** e para **editar** as regras. Na edição, o C++ trava o modo, o nome e a senha e
troca o texto do botão.

```
... (campos que já existem: Edit_RoomName, Edit_RoomPassword, Combo_RoomMode, Combo_RoomWinMode,
     Edit_RoomTarget, Edit_RoomMinutes, Check_RoomBots, Combo_RoomBotGroup)
Combo_RoomMap            ← NOVO (ComboBoxString)
Edit_RoomWager           ← NOVO (EditableTextBox)
Horizontal Box
  Check_RoomSpectate     ← NOVO (CheckBox) + TextBlock "Permitir espectadores" ao lado
  Edit_RoomTicket        ← NOVO (EditableTextBox)
Text_RoomCreateHint      ← já existe
Horizontal Box
  Btn_RoomCreateConfirm  ← já existe
    Text_RoomCreateConfirm ← NOVO (TextBlock dentro do botão; o C++ escreve "Criar sala"/"Salvar regras")
  Btn_RoomCreateBack     ← já existe
```

### 1.2 Página "Sala" (índice 2)

```
Horizontal Box (botões do dono)
  Btn_RoomStart          ← já existe
  Btn_RoomEditOpen       ← NOVO (Button) + TextBlock "Editar regras" dentro
```

Passos para cada widget novo:
1. Hierarchy → botão direito no container → **Add** o tipo da tabela.
2. Renomear **exatamente** para o nome do bind.
3. Marcar **Is Variable**.

As opções dos combos são preenchidas em C++: **não** adicione opções no Designer. **Compile** + **Save**.

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Combo_RoomMap` | `ComboBoxString` | "Aleatório" + mapas que aceitam o modo; "· arquibancada" indica que dá para assistir |
| `Edit_RoomWager` | `EditableTextBox` | Aposta por jogador: `5000`, `5k`, `1,5kk` (vazio ou 0 = sem aposta) |
| `Check_RoomSpectate` | `CheckBox` | Permite espectadores (ligado por padrão) |
| `Edit_RoomTicket` | `EditableTextBox` | Ingresso (vazio ou 0 = grátis); desligado sem espectadores |
| `Text_RoomCreateConfirm` | `TextBlock` | Texto do botão de confirmar |
| `Btn_RoomEditOpen` | `Button` | Só o dono vê, com a sala aberta: abre o formulário com as regras atuais |

A lista de salas e o texto de regras da sala já mostram o mapa, a aposta e a plateia, por exemplo
"3x3 · Pontos: 10 · partida de 10 min · mapa: Coliseu · aposta 5k · plateia grátis".

---

## 2) Designer — `WBP_ArenaQueue` (painel do treino)

Na página da fila, logo abaixo de `Btn_ArenaBotGroup`:

```
Panel_ArenaTraining          ← NOVO (Vertical Box; o C++ mostra só com o treino ligado)
  Combo_TrainingWinMode      ← NOVO (ComboBoxString: "Padrão do modo" / "Rodadas" / "Pontos")
  Horizontal Box
    Edit_TrainingTarget      ← NOVO (EditableTextBox)
    Edit_TrainingMinutes     ← NOVO (EditableTextBox)
  Combo_TrainingMap          ← NOVO (ComboBoxString)
```

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Panel_ArenaTraining` | `VerticalBox` (qualquer painel) | Some com o treino desligado |
| `Combo_TrainingWinMode` | `ComboBoxString` | "Padrão do modo" usa as regras do Manager; os outros ligam meta e tempo |
| `Edit_TrainingTarget` | `EditableTextBox` | Rodadas ou pontos para vencer |
| `Edit_TrainingMinutes` | `EditableTextBox` | Minutos da rodada (Rodadas) ou da partida (Pontos) |
| `Combo_TrainingMap` | `ComboBoxString` | "Aleatório" + todos os mapas. O modo sai do botão 1x1/3x3/5x5, e a zone recusa mapa que não aceita esse modo |

**Compile** + **Save**.

## 3) Designer — `WBP_ArenaWager`

Abaixo de `Edit_TicketPrice`, adicionar `Combo_ChallengeMap` (**ComboBoxString**, **Is Variable**). Ele lista
"Aleatório" + os mapas que aceitam o modo escolhido em `Combo_WagerMode`. **Compile** + **Save**.

## 4) `WBP_ArenaLive`

Não tem bind novo. As linhas passam a mostrar o tipo da partida (ranqueada, treino, sala ou desafio) e o mapa, e o
botão mostra "Assistir (grátis)" quando não há ingresso.

---

## 5) Level — `Lvl_Arena_Coliseum01` (criado pelo MCP)

Coliseu redondo, em coordenadas **locais** (chão z = 0). Assim como o Ring01, **não** tem luz, céu, Player Start nem
GameMode: vira level instance dentro do `Lvl_Arena_Hub`, e a luz vem do Hub.

| Grupo (Outliner) | Atores | Medidas |
|------------------|--------|---------|
| `Arena` | `Col_Piso` (Cylinder) | Diâmetro 6050 uu (≈ 60 m), topo em z = 0, `MI_Flagstone_Floor_vl1iaf0lw_2K` |
| `Arena` | `Col_Pilar1..4` (Cylinder) | Ø 300, altura 400, em (±1100, ±1100) |
| `Arena/Muro` | `Col_Muro01..23` | Anel r = 3050, altura 300 (3 m), 24 segmentos de 15° sem os de 0° e 180° (entradas) |
| `Arena/Arquibancada` (tag `arena_stands`) | `Arq_Plat*`, `Arq_Mureta*`, `Arq_Degrau1_*`, `Arq_Degrau2_*`, `Arq_Fundo*` | Anel de r 3075 a 4325, topo z = 600; mureta 120 na borda; degraus em r ≥ 3800 (z 700) e r ≥ 4100 (z 800); fundo até z 1200 |
| `Arena/Entradas` | `EntL_*` (+X) e `EntO_*` (−X) | Corredor curto até um portão fechado (decorativo), com laterais e arco |
| `Arena` | `NavMeshBounds_Coliseum` | Volume da navmesh (ajustar abaixo) |

### 5.1 O que você faz no Editor

1. Abrir `/Game/Maps/Arena/Lvl_Arena_Coliseum01`.
2. **Navmesh: já feita pelo MCP em 2026-12-15.**
   - O volume `NavMeshBounds_Coliseum` é uma caixa de 6400 × 6400 × 800 uu, com centro em (0, 0, 100). Ele cobre o
     piso e **não** chega no topo da arquibancada (z 600), para os bots não terem malha lá em cima.
   - Já foram feitos o Build Paths, o `Umbra.Nav.Export` (`data/navmesh/Lvl_Arena_Coliseum01.navgeo`) e o
     `reload_navmesh` na zone.
   - Para conferir, aperte **P** no viewport: o piso fica verde, com buracos nos pilares.
3. **Para refazer à mão** (se mudar o piso ou os pilares):
   1. Na janela **Place Actors**, busque **Nav Mesh Bounds Volume** e arraste para o level. Ou use o volume que já
      existe.
   2. Em **Details → Transform**: **Location** (0, 0, 100) e **Scale** (32, 32, 4). A caixa padrão tem 200 uu, então
      essa escala dá 6400 × 6400 × 800.
   3. **Build → Build Paths**, depois **Save**.
   4. No console do editor (tecla **`** ou a barra *Cmd* embaixo), rodar `Umbra.Nav.Export`.
   5. Reiniciar a zone pelo Manager (ou mandar o comando de admin `reload_navmesh`).
6. (Opcional) Refinar à mão: trocar os blocos por meshes, mudar materiais, pôr bandeiras. Regras:
   - o topo da arquibancada fica a **600 uu ou mais** do piso;
   - **sem escada** entre o piso e a arquibancada;
   - nada dentro do raio 3000, a não ser os pilares.

### 5.2 Cadastro do molde no Manager

**NPC e mundo → Instâncias → Nova**:
- Código `ARENA_COLISEUM01`, Nome "Coliseu", **Zone** = id da zone do servidor de arena (ou 0).
- Level `/Game/Maps/Arena/Lvl_Arena_Coliseum01.Lvl_Arena_Coliseum01`.
- Origem longe do Hub e do Ring01, dentro de ±1.000.000: X −600000, Y −900000, Z 0; espaçamento 150000; cópias 12 (faixas por mapa em `GUIA_INSTANCIA_CEU_ARENAS_UE561.md` §5).
- Entrada local (0, 0, 150).
- Marcar **É mapa de arena**. Modos `1,3,5`. Raio do spawn `500`. Z do chão `0`.
- **Nome do mapa na arena:** `Coliseu`. **Entra no sorteio da fila:** ligado.
- Spawns do time A: `[{"x":-2400,"y":0,"z":150,"yaw":0}]`
- Spawns do time B: `[{"x":2400,"y":0,"z":150,"yaw":180}]`
- **Arquibancada dos espectadores (JSON)**, 8 pontos a 3450 uu do centro (sem as entradas), virados para o centro:

  ```json
  [{"x":2988,"y":1725,"z":750,"yaw":-150},{"x":1725,"y":2988,"z":750,"yaw":-120},{"x":-1725,"y":2988,"z":750,"yaw":-60},{"x":-2988,"y":1725,"z":750,"yaw":-30},{"x":-2988,"y":-1725,"z":750,"yaw":30},{"x":-1725,"y":-2988,"z":750,"yaw":60},{"x":1725,"y":-2988,"z":750,"yaw":120},{"x":2988,"y":-1725,"z":750,"yaw":150}]
  ```

- **Raio da arquibancada:** `300`. Cada ponto deixa andar de r 3150 a 3750, entre a mureta e o 1º degrau.
- **Obstáculos para os bots:** vazio (os bots usam a navmesh).
- **Salvar.** O Manager manda `reload_instances`.

No `ARENA_RING01` existente, preencha também **Nome do mapa na arena** (ex.: "Ringue") e deixe **Entra no sorteio
da fila** ligado.

---

## 6) Manager — modos da arena

**Administração → Arena → Modos**, em cada modo:
- **Espectadores em partidas normais (fila e treino):** ligado = a partida aparece na aba "Ao vivo".
- **Ingresso das partidas normais:** 0 = grátis. Acima de 0, precisa da bilheteria ligada e de um valor entre o
  mínimo e o máximo da bilheteria (o PHP recusa fora disso).

**Salvar arena** manda `reload_arena`.

> A aba "Ao vivo" só lista partidas em mapa **com arquibancada** (JSON de espectadores preenchido).

---

## O que o C++ já faz

- **GameInstance:**
  - envia o 151 com o trailing `mapId:u32` + `flags:u8`: flag 1 = regras do treino, flag 2 = sala com
    espectadores;
  - funções `EditArenaRoom`, `RequestArenaMapList`, `StartArenaTrainingWithRules`, e `ChallengeArenaPlayer(..., MapId)`.
- **Leitura dos frames:**
  - 156/157 com a extensão (mapa, aposta, ingresso, espectadores);
  - 158 com tipo e mapa;
  - 159, guardado em `ArenaMaps` e avisado por `OnArenaMapListUpdated`.
- **Catálogo de mapas:** é pedido ao abrir o Mestre da Arena. Os combos se refazem sozinhos quando ele chega ou
  quando o modo muda.
- **Formulário da sala:** é o mesmo para criar e para editar. A edição vem preenchida com a sala atual, com modo,
  nome e senha travados.
- **Avisos:** os do 157 (regras novas, ouro insuficiente) saem por `ShowSystemBroadcast`, por cima das janelas.
- **Servidor:** confere mapa × modo, ouro, nível, anticonluio, bots com aposta, limites de regras e lotação da
  plateia.

## Protocolo

Tudo little-endian. Strings = `u16` de tamanho + UTF-8.

| Opcode | Direção | Mudança |
|--------|---------|---------|
| 151 | C→S | Ação **18** `RoomEdit` (dono; usa winMode/target/timeSeconds/botsFill/botGroup/wager/ticketPrice + trailing). Ação **19** `MapList`. Trailing depois de `refId`: `[mapId:4][flags:1]` (0x01 = regras do treino, 0x02 = sala com espectadores). Frame antigo = 0 |
| 156 | S→C | Depois das N salas: N × `[mapId:4][wager:u64][ticketPrice:u64][spectate:1][mapName ≤64]`, na mesma ordem |
| 157 | S→C | Depois do `text`: a mesma extensão da sala atual |
| 158 | S→C | Depois das N partidas: N × `[kind:1][mapName ≤64]`; kind 0 = fila, 1 = treino/sem rating, 2 = sala, 3 = desafio |
| **159** | S→C | `ArenaMapList`: `[159][count:1]` + count × `[mapId:4][modesMask:1 (bit0 1x1, bit1 3x3, bit2 5x5)][inRotation:1][hasStands:1][name ≤64][code ≤64][thumbPath ≤255]`; máx. 32 |

Último opcode em uso: **159**.

---

## QA (PIE com 2 clients, mais um 3º para espectador)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Abrir o Mestre da Arena | Combos de mapa com "Aleatório", "Ringue" e "Coliseu · arquibancada" |
| 2 | A cria sala 1x1 com mapa Coliseu, aposta 1k e ingresso 0 | Na lista de B: "... · mapa: Coliseu · aposta 1k · plateia grátis" |
| 3 | A clica **Editar regras**, troca para Pontos 5 e salva | Aviso "Regras: Pontos 5 · mapa Coliseu ..." para os dois; texto das regras atualizado |
| 4 | B sem 1k de ouro tenta entrar | Recusa "Ouro insuficiente para a aposta da sala (1k)." |
| 5 | B com ouro entra; A inicia | 1k sai de cada um; partida no Coliseu; spawns em ±2400 |
| 6 | 3º client → aba **Ao vivo** | Linha "1x1 · sala · em andamento · Coliseu", botão "Assistir (grátis)" → vai para a arquibancada |
| 7 | Treino com "Pontos", meta 3, mapa Coliseu | Partida contra bots no Coliseu, com placar até 3 |
| 8 | Treino 5x5 escolhendo um mapa só com modo `1` | Recusa "O mapa X não aceita 5x5." |
| 9 | Fila ranqueada com só o Coliseu no sorteio | Partida sempre no Coliseu |
| 10 | Modo com "Espectadores em partidas normais" desligado | A partida de fila não aparece em Ao vivo |

## Problemas comuns

| Sintoma | Causa | Ação |
|---------|-------|------|
| "Mapa, aposta e ingresso na sala indisponíveis no momento." | SQL não aplicado | Rodar `add_arena_spectate_maps.sql` e reiniciar a zone |
| Combo de mapa só com "Aleatório" | 159 não chegou ou não há mapa de arena ativo com level | Reabrir o Mestre; conferir **É mapa de arena**, **Ativa** e o level no molde |
| Bots não andam no Coliseu | `.navgeo` não exportado ou volume pequeno | §5.1 passos 2–5 |
| Espectador cai no piso | Pontos ou raio da arquibancada errados | Usar o JSON e o raio 300 do §5.2 |
| Partida não aparece em Ao vivo | Mapa sem arquibancada ou plateia desligada | Preencher o JSON de espectadores; ligar a opção do modo ou da sala |
| Manager recusa "Ingresso das partidas normais" | Valor fora do mínimo/máximo da bilheteria ou bilheteria desligada | Usar 0 (grátis) ou ajustar a bilheteria |
| Botão "Editar regras" não aparece | Bind `Btn_RoomEditOpen` faltando ou você não é o dono | Conferir o nome no WBP |
