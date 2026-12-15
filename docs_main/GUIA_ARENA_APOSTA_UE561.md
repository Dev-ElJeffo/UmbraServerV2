# GUIA — Arena: aposta, desafio, bilheteria e espectadores (UE 5.6.1)

Etapa E do plano da arena (`PLANO_ARENA_BOTS_UE561.md`): **E1** aposta (fila com aposta e desafio por nome) e
**E2** bilheteria (quem não luta paga um ingresso, assiste da arquibancada e o ouro vai para quem luta).
O ouro é sempre autoritativo no banco: o servidor retém, devolve e paga. O C++ do cliente só pede, mostra o estado
e relê o ouro. O Blueprint define só a parent class e o layout.

## Objetivo

- **Fila com aposta:** o jogador escolhe o modo e o valor por jogador. Só cruza com quem apostou **o mesmo valor**.
  Aposta nunca mexe no rating, e a honra é multiplicada por `wager_honor_mult_pct`.
- **Desafio por nome** no Mestre da Arena:
  - valor 0 = **amistoso** (sem rating e sem honra);
  - com valor, vale como aposta;
  - grupos com o mesmo tamanho, e só o líder desafia ou aceita;
  - o desafio expira em 30 s.
- **Valor alto** (acima de 10× a aposta mínima do modo):
  - quem pede confirma antes de o pedido valer;
  - quem recebe o desafio vê o aviso em vermelho.
- **Anticonluio:** mesma conta ou mesmo IP em times opostos não podem apostar.
- **Pote:** a casa tira a taxa (`wager_tax_pct`), e quem venceu e terminou a partida divide o resto.
  Empate, partida cancelada ou sem vencedor presente **devolvem** o ouro.
- **Bilheteria:** vale em qualquer desafio direto que tenha ingresso.
  - Espectadores pagam o ingresso e vão para a arquibancada da cópia da partida.
  - Na arquibancada não usam skill, ataque nem consumível e não viram alvo.
  - A bilheteria, menos a taxa (`ticket_tax_pct`), é dividida igualmente entre os combatentes **humanos que
    terminaram** a partida. Quem desconectou perde a parte.
- **Opcodes:** **151** (ações 1, 5, 6, 15, 16 e 17 e trailing), **152** (estados 4, 7 e 8 e trailing),
  **153** (trailing de espectadores) e **158** (novo, `ArenaLiveList`). O último opcode em uso passa a ser **158**.
- **O que não muda:** os modos normais, o treino, as salas e o 154. O 154 já trazia `gold` e `wager`, e agora o
  servidor preenche esses dois campos.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `arena_settings.wager_enabled` | Manager → Arena → Modos → **Aposta ativa** | Liga a fila com aposta e o desafio valendo ouro no modo |
| `wager_min` / `wager_max` | **Aposta mínima** / **Aposta máxima** | Ouro por jogador. O jogo pede confirmação acima de 10× a mínima |
| `wager_min_level` | **Nível mínimo** | Nível para apostar (padrão 30) |
| `wager_tax_pct` | **Taxa da casa (%)** | 0–50. Sai do pote, e o resto da divisão também fica com a casa |
| `wager_honor_mult_pct` | **Honra (% da normal)** | Honra da partida com aposta (0–1000) |
| `wager_allow_bots` | **Completar fila com aposta usando bots** | O bot não paga nem recebe |
| `wager_block_same_ip` | **Bloquear mesmo IP em times opostos** | Anticonluio. **Desligue só para testar** com 2 clientes na mesma máquina |
| `ticket_min` / `ticket_max` | **Ingresso mínimo** / **Ingresso máximo** | `ticket_max = 0` desliga a bilheteria no modo |
| `ticket_tax_pct` | **Taxa da bilheteria (%)** | 0–50 |
| `spectator_max` | **Espectadores por partida** | 0–100 |
| `instance_templates.spectator_spawns_json` | Manager → Instâncias → molde da arena → **Arquibancada dos espectadores (JSON)** | Pontos locais `[{x,y,z,yaw}]`. Vazio = sem espectadores nesse mapa |
| `instance_templates.spectator_radius` | **Raio da arquibancada (uu)** | O espectador fica preso a esse raio do ponto mais próximo (200–20000) |
| `arena_wagers` / `arena_tickets` | Manager → Arena → **Apostas** | Auditoria: valor, retorno, estado (retido/pago/perdido/devolvido) |

SQL (rodar na ordem):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_arena_wagers.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_arena_spectators.sql
```

Os dois são idempotentes. Sem eles, a zone sobe normal e recusa aposta e bilheteria com aviso no log
(`[ArenaQueue] ... ausente`).

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`. Arquivos:
   `api/admin/list_arena_wagers.php` (novo), `arena_admin_helpers.php`, `create_instance_template.php`,
   `update_instance_template.php` e `list_instance_templates.php`.
3. `zone_server` recompilado e **todas** as zones reiniciadas, inclusive o servidor de arena.
4. Manager recompilado: `dotnet build tools/UmbraManagerWpf/UmbraManager.sln`.
5. Rebuild do módulo `UmbraEternumUE`. As classes `UmbraArenaWagerWidget` e `UmbraArenaLiveWidget` precisam
   existir antes de criar as WBPs.
6. **Parar o PIE** antes de editar o Designer ou o level.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| WBP_ArenaWager (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaWager` | `UmbraArenaWagerWidget` |
| WBP_ArenaLive (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaLive` | `UmbraArenaLiveWidget` |
| WBP_ArenaQueue (abas novas) | `/Game/Widgets/UI/Arena/WBP_ArenaQueue` | `UmbraArenaQueueWidget` |
| WBP_ArenaQueueTracker (1 bind opcional) | `/Game/Widgets/UI/Arena/WBP_ArenaQueueTracker` | `UmbraArenaQueueTrackerWidget` |
| WBP_ArenaScoreboard (faixa do espectador) | `/Game/Widgets/UI/Arena/WBP_ArenaScoreboard` | `UmbraArenaScoreboardWidget` |
| Lvl_Arena_Ring01 (arquibancada) | `/Game/Maps/Arena/Lvl_Arena_Ring01` | — |

> **Os espectadores ficam na cópia da partida.** A arquibancada vai no **Lvl_Arena_Ring01** (molde
> `ARENA_RING01`), e **não** no Lvl_Arena_Hub. O Hub é só o lobby do servidor de arena; quem compra ingresso vai para
> a mesma cópia em que os combatentes lutam.

---

## 1) Designer — WBP_ArenaWager (página "Aposta")

**Content Browser** → `/Game/Widgets/UI/Arena` → botão direito → **User Interface → Widget Blueprint** → parent
**UmbraArenaWagerWidget** → nome `WBP_ArenaWager`.

### 1.1 Hierarquia

```
[Root — VerticalBox]
  Border_Section_Wager (Border)          ← moldura de seção (o C++ aplica o estilo pelo nome)
    VerticalBox
      Combo_WagerMode        (ComboBoxString)   ← opções preenchidas em C++
      Edit_WagerAmount       (EditableTextBox)
      Text_WagerHint         (TextBlock)
      Btn_WagerQueue         (Button) → TextBlock "Entrar na fila com aposta"
  Border_Section_Challenge (Border)
    VerticalBox
      Edit_ChallengeName     (EditableTextBox)
      Edit_TicketPrice       (EditableTextBox)
      Btn_Challenge          (Button) → TextBlock "Desafiar"
  Text_WagerRules            (TextBlock)        ← texto preenchido em C++
```

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Combo_WagerMode` | `UComboBoxString` | Não | 1x1 / 3x3 / 5x5 (o C++ preenche e escolhe 1x1) |
| `Edit_WagerAmount` | `UEditableTextBox` | Não | Ouro por jogador. Aceita `5000`, `5k` e `1,5kk`. Vazio = amistoso no desafio |
| `Text_WagerHint` | `UTextBlock` | Não | "1x1 valendo 5k por jogador · pote 10k (menos a taxa)" |
| `Btn_WagerQueue` | `UButton` | Não | Fila com aposta (151 ação 1). Desligado com a fila ativa |
| `Edit_ChallengeName` | `UEditableTextBox` | Não | Nome do personagem desafiado |
| `Edit_TicketPrice` | `UEditableTextBox` | Não | Ingresso. Vazio ou 0 = sem bilheteria |
| `Btn_Challenge` | `UButton` | Não | Envia o desafio (151 ação 5) |
| `Text_WagerRules` | `UTextBlock` | Não | Regras fixas (o C++ escreve) |

**Compile** + **Save**.

## 2) Designer — WBP_ArenaLive (página "Ao vivo")

Parent **UmbraArenaLiveWidget**, nome `WBP_ArenaLive`.

```
[Root — VerticalBox]
  HorizontalBox
    Text_LiveHint     (TextBlock, Fill)
    Btn_LiveRefresh   (Button) → TextBlock "Atualizar"
  Text_LiveEmpty      (TextBlock)
  ScrollBox (Fill)
    Box_LiveList      (VerticalBox)     ← linhas montadas em C++ ("Fulano x Ciclano", "Assistir (1k)")
```

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Box_LiveList` | `UVerticalBox` | Não | Linhas montadas em C++ (nomes, modo, aposta, plateia e botão **Assistir**) |
| `Text_LiveEmpty` | `UTextBlock` | Não | "Nenhuma partida com bilheteria agora." |
| `Btn_LiveRefresh` | `UButton` | Não | Pede a lista de novo (151 ação 15) |
| `Text_LiveHint` | `UTextBlock` | Não | Explica o ingresso (o C++ escreve) |

## 3) Designer — WBP_ArenaQueue (duas abas novas)

Na barra de abas (ao lado de `Btn_ArenaTabQueue` e `Btn_ArenaTabRooms`):

```
  Btn_ArenaTabWager   (Button) → TextBlock "Aposta"      ← NOVO
  Btn_ArenaTabLive    (Button) → TextBlock "Ao vivo"     ← NOVO
Switcher_ArenaPages (WidgetSwitcher)
  [0] conteúdo da fila          ← já existe
  [1] Panel_ArenaRooms          ← já existe
  [2] Panel_ArenaWager  (WBP_ArenaWager)   ← NOVO; a ordem dos filhos importa
  [3] Panel_ArenaLive   (WBP_ArenaLive)    ← NOVO
```

Para pôr as WBPs no Switcher: **Palette → User Created** → arraste `WBP_ArenaWager` e `WBP_ArenaLive` para dentro do
`Switcher_ArenaPages`, **depois** do `Panel_ArenaRooms`. Renomeie exatamente para `Panel_ArenaWager` e
`Panel_ArenaLive`.

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Btn_ArenaTabWager` | `UButton` | Abre a página 2 |
| `Btn_ArenaTabLive` | `UButton` | Abre a página 3 e pede a lista (158) |
| `Panel_ArenaWager` | `UUmbraArenaWagerWidget` | Página "Aposta" |
| `Panel_ArenaLive` | `UUmbraArenaLiveWidget` | Página "Ao vivo" |

## 4) Designer — WBP_ArenaQueueTracker (opcional)

O desafio recebido e a confirmação de valor alto **reaproveitam o painel do ready check**: `Panel_ArenaReadyCheck`,
título, contagem, barra e **Aceitar/Recusar**. Não precisa de nada novo. Para um texto mais legível, acrescente
dentro do `Panel_ArenaReadyCheck`, abaixo do título:

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Text_ArenaPromptMessage` | `UTextBlock` (Auto Wrap) | Texto do desafio ou da confirmação. Sem ele, o C++ usa `Text_ArenaReadyAccepted` |

Hook cosmético opcional: **OnChallengeShown** (som de desafio). Sem lógica.

## 5) Designer — WBP_ArenaScoreboard (espectador)

```
Border_ArenaTop                  ← já existe
  ...
  Text_ArenaSpectators (TextBlock)      ← NOVO: "Plateia: 5 · bilheteria 12k"
Panel_ArenaSpectator (Border, embaixo-centro)   ← NOVO: só aparece para quem assiste
  HorizontalBox
    Text_ArenaSpectator      (TextBlock)  "Você está assistindo · sem skills e sem ataque"
    Btn_ArenaSpectatorLeave  (Button) → TextBlock "Sair"
```

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Text_ArenaSpectators` | `UTextBlock` | Plateia e bilheteria. Some sem espectadores e sem bilheteria |
| `Panel_ArenaSpectator` | `UBorder` (ou qualquer `UWidget`) | Faixa do espectador (o C++ mostra e esconde) |
| `Text_ArenaSpectator` | `UTextBlock` | Texto da faixa |
| `Btn_ArenaSpectatorLeave` | `UButton` | Sai da arquibancada (151 ação 17), sem reembolso |

---

## 6) Level — arquibancada no Lvl_Arena_Ring01

**Esboço automático (MCP):** com o editor aberto e o **PIE parado**, peça ao Claude para rodar o script da
arquibancada. Ele abre o `Lvl_Arena_Ring01`, cria os blocos na pasta **Arena/Arquibancada** do Outliner (tag
`arena_stands`) e salva.

| Ator | Centro (x, y, z) | Tamanho (uu) | Material |
|------|------------------|--------------|----------|
| `Arq_Plataforma` | 0, 6100, 300 | 6000 × 1800 × 600 (topo z = 600) | `MI_Flagstone_Floor_vl1iaf0lw_2K` |
| `Arq_Mureta` | 0, 5225, 660 | 6000 × 50 × 120 | `MI_FlatStoneWall` |
| `Arq_Fundo` | 0, 7025, 900 | 6000 × 50 × 600 | `MI_FlatStoneWall` |
| `Arq_LadoEsq` / `Arq_LadoDir` | ±3025, 6100, 750 | 50 × 1850 × 300 | `MI_FlatStoneWall` |
| `Arq_Degrau1` | 0, 6600, 650 | 6000 × 400 × 100 | `MI_FlatStoneWall` |
| `Arq_Degrau2` | 0, 6900, 700 | 6000 × 200 × 200 | `MI_FlatStoneWall` |

Regras para o refinamento à mão:
- Mantenha o topo **a 600 uu ou mais** do chão do ringue e **sem escada** até o ringue. O combatente não sobe, e o
  espectador não cai para dentro da luta (o servidor também prende o espectador à arquibancada).
- Mantenha a arquibancada **fora do ringue** (ringue ±4000; arquibancada em y ≥ 5200).
- Pode trocar os blocos por mesh de arquibancada, mudar o material ou pôr cobertura e bandeiras. O que importa para o
  servidor são os **pontos** do Manager (abaixo), não os atores.

**Pontos no Manager** (Instâncias → `ARENA_RING01` → **Arquibancada dos espectadores (JSON)**):

```json
[{"x":-1500,"y":6200,"z":750,"yaw":-90},{"x":0,"y":6200,"z":750,"yaw":-90},{"x":1500,"y":6200,"z":750,"yaw":-90}]
```

**Raio da arquibancada:** `800`. Com os pontos em y = 6200, o espectador anda de y 5400 a 7000 e de x −2300 a 2300,
sempre em cima da plataforma. Se mudar a arquibancada, ajuste os pontos e o raio para o círculo não passar da mureta.

**Salvar** → o Manager manda `reload_instances`.

---

## 7) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Pedidos 151 | `Core/UmbraGameInstanceArenaWager.cpp` | Fila com aposta, desafio, resposta, lista ao vivo, assistir e sair (trailing completo via `SendArenaRoomRequest`) |
| 152 estados 4, 7 e 8 | `Core/UmbraGameInstanceArenaWager.cpp` (`HandleArenaWagerQueueState`) | Desafio e confirmação viram **prompt** no tracker, que some sozinho quando o desafio expira. "Ingresso comprado" fecha a janela e relê o ouro |
| Confirmação de valor alto | `RespondArenaPrompt` | Reenvia o **mesmo** pedido com `value = 1` |
| 158 | `HandleArenaLiveListMessage` | Lista → `OnArenaLiveListUpdated` → `WBP_ArenaLive` remonta as linhas |
| 153 trailing | `Core/UmbraGameInstanceArena.cpp` | Plateia, bilheteria, aposta, `youAreSpectator` e ids dos espectadores |
| Espectador local | `ApplyArenaSpectatorHud` + `UmbraPlayerHudWidget::SetSkillBarHidden` | Esconde a barra de skills, mostra a faixa "Sair" e a devolve no fim |
| Espectador remoto | `GetArenaRelationTo` (3), `UmbraRemoteNameplateWidget`, `UmbraPlayerSelectionComponent::SelectPlayer` | Nome cinza; não vira alvo de clique nem de Tab |
| Ouro | `ScheduleArenaGoldRefresh` | Relê o ouro (`LoadGold`) depois do escrow (viagem), da compra do ingresso, do resultado (~6 s, depois do acerto) e da saída do espectador |
| Placar | `UmbraArenaScoreboardWidget` | "valendo 5k" no modo, plateia e bilheteria |
| Resultado | `UmbraArenaResultWidget` | "Ouro +9,5k (aposta)" com o saldo líquido |
| Servidor | `ArenaQueueService` (escrow, acerto idempotente, anticonluio, ingressos), `ArenaService` (arquibancada e prisão, bloqueio de relação, divisão), `CombatCoreEngine` (espectador sem skill e sem ataque) | Tudo autoritativo |

> **Não** adicione lógica no Event Graph. Se algo parecer exigir nó, avise; o caminho é expor no C++.

---

## 8) Protocolo

### 151 `ArenaQueueRequest` (trailing novo no fim)

`[151][action][npc:4][mode:1][wager:u64][name:u16+utf8 ≤64][value:1][botGroup:1][roomId:4][targetPlayerId:4]`
`[winMode:1][target:u16][timeSeconds:u16][botsFill:1][password:u16+utf8 ≤16]` + **`[ticketPrice:u64][refId:4]`**

| Ação | Campos usados |
|------|---------------|
| 1 Join | `npc`, `mode`, `wager` (0 = fila normal), `value` (1 = valor alto confirmado) |
| 5 Challenge | `npc`, `mode`, `name` (desafiado), `wager` (0 = amistoso), `ticketPrice`, `value` |
| 6 ChallengeReply | `refId` = desafio, `value` 1 aceita / 0 recusa |
| 15 LiveList | `npc` (responde com o 158) |
| 16 Spectate | `npc`, `refId` = partida |
| 17 SpectateLeave | — |

Frame antigo sem o trailing = `ticketPrice 0`, `refId 0`.

### 152 `ArenaQueueState` (trailing novo)

`... [text:u16+utf8 ≤128]` + **`[refId:4][ticketPrice:u64][flags:1]`** (`flags` bit0 = valor alto)

| Estado | Significado | `refId` |
|--------|-------------|---------|
| 4 ChallengeIn | Desafio recebido (`readySecondsLeft` = prazo) | id do desafio |
| 7 ConfirmWager | Valor alto: confirmar e reenviar | ação original (1 ou 5) |
| 8 Spectating | Ingresso pago, indo para a arquibancada | id da partida |

### 153 `ArenaMatchState` (trailing novo depois de `flags`)

`[spectators:u16][ticketPot:u64][youAreSpectator:1][wagerPerPlayer:u64][specCount:1][specId:4 × n ≤ 100]`

Quem assiste recebe um frame próprio com `youAreSpectator = 1`.

### 158 `ArenaLiveList` (novo; zone → quem pediu)

`[158][count:1 ≤ 20]` + por partida
`[matchId:4][mode:1][status:1 (0 esperando, 1 em andamento)][spectators:u16][spectatorMax:u16][ticketPrice:u64]`
`[wager:u64][nameA:u16+utf8][nameB:u16+utf8]`

Servidor: `src/zone/MovementProtocol.hpp`, `ArenaQueueService.cpp` e `ArenaService.cpp`.
Cliente: `NetMovementClient.cpp` (forward do 158) e `UmbraGameInstanceArenaWager.cpp`.

---

## 9) Manager — passo a passo

1. **Arena → Modos:** em cada modo, preencha o bloco **Aposta** (ligue **Aposta ativa**) e o bloco **Bilheteria e
   espectadores** → **Salvar** (manda `reload_arena`).
2. **Instâncias → ARENA_RING01:** cole o JSON da arquibancada e o raio `800` → **Salvar** (manda `reload_instances`).
3. **Arena → Apostas:** **Atualizar** mostra apostas e ingressos de cada partida, com o total que entrou e o que
   voltou. Filtros: tipo, partida e jogador.

---

## 10) QA (PIE)

PIE com **Number of Players ≥ 2** (3 para testar o espectador). Para testar na mesma máquina, desligue **Bloquear
mesmo IP em times opostos** no modo (`wager_block_same_ip = 0`) e **ligue de novo** depois do teste. Use personagens
de **contas diferentes**: mesma conta nunca aposta.

| Cenário | Esperado |
|---------|----------|
| A entra na fila 1x1 com 5k e B também com 5k | Partida encontrada "valendo 5k". Ao aceitarem, o ouro dos dois cai 5k (relido na viagem) |
| A com 5k e B com 6k | Não cruzam (valor exato) |
| A vence | A recebe o pote menos a taxa ("Ouro +4,5k (aposta)" com taxa 5% e 2 jogadores). B "Ouro −5k". Sem mudança de rating |
| Empate ou partida cancelada | Os dois recebem os 5k de volta |
| Valor acima de 10× o mínimo | O tracker mostra **Confirmar aposta alta**; Aceitar reenvia, Recusar cancela |
| A desafia B pelo nome, valor 0 | B vê o "Desafio 1x1 · amistoso" com contagem de 30 s. Aceitar → partida sem rating e sem honra |
| B não responde | O prompt some em 30 s, e A recebe "B não respondeu ao desafio." |
| Desafio com ingresso 500; C abre **Ao vivo** | A partida aparece com "Assistir (500)". C paga, vai para a arquibancada, perde a barra de skills e vê a faixa **Sair** |
| C tenta sair da arquibancada | O servidor devolve C para dentro do raio |
| C tenta atacar ou usar skill | "Espectadores não usam habilidades"; o ataque é ignorado |
| A e B olham para C | Nome cinza; clique e Tab não selecionam C |
| Fim da partida | A e B (se terminaram) dividem a bilheteria menos a taxa. C volta ao canal de origem |
| Mesma conta ou mesmo IP nos dois lados (bloqueio ligado) | A aposta é recusada com o motivo |
| Frame antigo (cliente sem rebuild) | Sem crash. Aposta e espectador só não aparecem |

Logs esperados:
- cliente: `"[UmbraGameInstance] ArenaLiveList (158)"`, `"[UmbraGameInstance] Arena: modo espectador ligado"`;
- zone: `"[ArenaQueue] desafio"`, `"[ArenaQueue] partida N: ingresso de"`.

## 11) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| "Aposta indisponível no momento." | `add_arena_wagers.sql` não rodou | Rodar o SQL e reiniciar as zones |
| "Este mapa ainda não tem arquibancada." | `spectator_spawns_json` vazio no molde | Preencher o JSON (§6) e salvar |
| A aba Ao vivo está sempre vazia | O desafio não tinha ingresso, ou `ticket_max = 0` no modo | Desafiar com ingresso ≥ `ticket_min`; conferir o modo no Manager |
| A aposta é recusada entre 2 PIE na mesma máquina | Anticonluio por IP | `wager_block_same_ip = 0` só para o teste |
| O ouro não atualiza depois do resultado | O acerto roda ~3 s depois, no servidor de arena | Esperar; o cliente relê em ~6 s. Conferir a aba Apostas (estado "retido" = ainda não acertou) |
| A aba Aposta/Ao vivo não aparece | Bind com nome diferente ou fora do `Switcher_ArenaPages` | Conferir os nomes da §3 e a ordem dos filhos (2 e 3) |
| O espectador cai na arena | Pontos ou raio passam da mureta | Diminuir `spectator_radius` ou mover os pontos para o fundo |

**Riscos conhecidos (v1):**
- A viagem do espectador é assíncrona. Se a troca de canal falhar **depois** da compra, o ingresso fica pago; se
  falhar antes, é devolvido na hora.
- O acerto espera ~3 s depois do fim e só roda quando não há resultado `pending` na partida.
