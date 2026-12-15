# GUIA — Arena, etapa C: fila global, Mestre da Arena, ready check, rating, temporadas e honra (UE 5.6.1)

O jogador fala com o **Mestre da Arena** no mundo aberto, escolhe **1x1, 3x3 ou 5x5** e entra na fila (sozinho ou com o grupo). A fila é **global**: junta jogadores de todos os canais. Quando a partida fecha, todos precisam **aceitar**. Com todos aceitos, eles viajam ao servidor de arena e jogam a partida da etapa B.

Partida da fila é **ranqueada**: mexe no rating (Elo) do modo na temporada e dá honra.

**O C++ já resolve** a validação (distância do NPC, nível, grupo, condições de saída do canal), o matchmaking por rating, o ready check, a penalidade de quem recusa, a viagem, o rating, a temporada e a honra. No Editor só é preciso montar **dois widgets** (só layout) e marcar um NPC como Mestre da Arena no Manager.

Plano completo: `docs_main/PLANO_ARENA_BOTS_UE561.md`. Esta é a etapa C. As anteriores são `GUIA_ARENA_VIAGEM_UE561.md` (A) e `GUIA_ARENA_UE561.md` (B).

## Objetivo

- **Mestre da Arena:** NPC do mundo aberto com `is_arena_master = 1`.
  - Conversar com ele abre `WBP_ArenaQueue`.
  - Fica fora de instância, layer 0. Não pode ser portal nem NPC de molde.
- **Entrar na fila (151 Join), recusado com aviso se algo falhar:**
  - o jogador precisa estar até **raio de interação do NPC + 400 uu**;
  - o modo precisa estar ativo, com **Fila ativa**;
  - o servidor de arena precisa estar no ar, e o canal atual não pode ser ele;
  - as condições de saída do canal valem (sem combate, duelo ou loja etc.);
  - em **grupo**, só o líder entra, com o grupo inteiro (os membros podem estar em outros canais, mas online);
  - o grupo cabe no modo (até 3 no 3x3);
  - todos têm o **nível mínimo** do modo;
  - ninguém está na fila, numa partida ou **penalizado**.
- **Matchmaking (no servidor de arena, a cada 2 s):**
  - âncora = a entrada mais antiga da fila do modo;
  - entram só as entradas dentro da **janela de rating** da âncora; a janela começa em `rating_window` e abre `rating_window_growth` a cada `rating_window_growth_seconds` de espera;
  - entre as combinações que fecham N x N, fica a de **médias mais próximas**; grupo nunca é separado;
  - precisa de um molde de arena que aceite o modo (senão, aviso no log a cada 60 s).
- **Ready check:**
  - aparece "Partida encontrada!" com `ready_check_seconds` (padrão 20 s), Aceitar/Recusar e "Aceitaram x/N";
  - **todos aceitaram:** a partida abre no servidor de arena e cada um viaja ("Partida pronta! Indo para a arena...");
  - **alguém recusou ou o tempo acabou:** quem não aceitou leva **penalidade** de `decline_penalty_seconds` (padrão 120 s) e sai da fila com o grupo dele; os outros **voltam à fila com a prioridade de antes** ("Alguém não aceitou a partida. Você voltou à fila.").
- **Sair:**
  - **Sair da fila** no indicador ou na janela;
  - durante o ready check, sair ou desconectar **vale como recusar**;
  - trocar de canal ou de mapa tira da fila;
  - se o canal de origem cair (sem heartbeat por 30 s), a entrada some da fila.
- **Rating (Elo por modo e temporada):**
  - começa em `rating_initial` (1500);
  - delta = K × (resultado − esperado), com a média de cada time;
  - entre iguais, com K = 32: **+16 / −16**;
  - quem saiu da partida sempre leva o delta de derrota;
  - partida de teste (Manager) não mexe em rating.
- **Temporadas:**
  - só uma ativa;
  - na **primeira partida** da nova temporada, o rating vira `inicial + (anterior − inicial) × soft_reset_percent / 100`; com 50%, quem tinha 1900 começa com 1700;
  - as zones releem a temporada ativa a cada 30 s.
- **Honra (só partida da fila, não cancelada):**
  - `honor_win` (vitória) ou `honor_loss` (derrota/empate), mais `honor_per_kill` × abates;
  - limitada ao **teto diário** `honor_daily_cap` (0 = sem teto);
  - soma em `players.honor`;
  - o 154 mostra "Rating 1500 → 1516" e "Honra +26" na tela de resultado da etapa B.

## Dados / Manager

| Onde | O quê |
|------|-------|
| `www/umbra_api/scripts/create_arena_queue.sql` (novo) | `arena_settings` + 12 colunas (fila, rating, honra); `arena_matches` + `ready_check`, `is_ranked`, `season_id`, `ready_deadline`; `arena_match_players` + `origin_server_id`, `queue_id`, `accept_state`, `transfer_state`, `rating_before/after`, `honor`; tabelas `arena_seasons` (cria "Temporada 1" ativa), `arena_ratings`, `arena_queue`, `arena_queue_players`, `arena_queue_penalties`, `arena_honor_daily` |
| `www/umbra_api/scripts/add_npc_arena_master.sql` (novo) | `npc_instances.is_arena_master` |
| Manager → **Arena → Modos** | Novas seções "Fila e rating" e "Honra (só fila)" em cada card |
| Manager → **Arena → Ranking** (nova) | Ranking por modo e temporada; temporadas e **Nova temporada** |
| Manager → **Arena → Fila** (nova) | Quem está na fila agora (espera, rating, canal de origem) e penalidades ativas |
| Manager → **NPC e mundo → Instâncias no mundo** | Caixa **Mestre da Arena** no vínculo do NPC; coluna "Arena" na grade |

Campos novos de `arena_settings` (por modo):

| Coluna | Padrão | Faixa | Card (Manager) |
|--------|--------|-------|----------------|
| `queue_enabled` | 1 | 0–1 | Fila ativa |
| `ready_check_seconds` | 20 | 5–120 | Tempo p/ aceitar (s) |
| `decline_penalty_seconds` | 120 | 0–3600 | Penalidade (s) |
| `rating_initial` | 1500 | 0–5000 | Rating inicial |
| `k_factor` | 32 | 1–200 | Fator K |
| `rating_window` | 100 | 0–5000 | Janela de rating |
| `rating_window_growth` | 50 | 0–1000 | Janela abre + |
| `rating_window_growth_seconds` | 30 | 5–600 | A cada (s) |
| `honor_win` | 20 | 0–10000 | Vitória |
| `honor_loss` | 5 | 0–10000 | Derrota/empate |
| `honor_per_kill` | 2 | 0–10000 | Por abate |
| `honor_daily_cap` | 500 | 0–1000000 | Teto diário (0 = sem teto) |

SQL (nesta ordem, depois dos da etapa B):

```
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_arena_queue.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_npc_arena_master.sql
```

Os dois são idempotentes. Sem eles, a zone sobe normalmente e o 151 responde "Fila da arena indisponível no momento."

---

## 0) Pré-requisitos

1. Etapas A e B funcionando (viagem de ida e volta e partida de teste).
2. SQL acima aplicado.
3. PHP sincronizado com o WAMP (`/sync-wamp`):
   - **novos:** `api/admin/list_arena_ratings.php`, `list_arena_seasons.php`, `save_arena_season.php`, `list_arena_queue.php`; `api/arena/arena_bootstrap.php`, `get_ranking.php`, `get_my_arena_stats.php`;
   - **alterados:** `api/admin/arena_admin_helpers.php`, `get_arena_settings.php`, `save_arena_settings.php`, `instance_admin_helpers.php`, `list_npc_instances.php`, `update_npc_instance.php`, `spawn_npc.php`.
4. `zone_server` recompilado e **todas** as zones reiniciadas (servidor de arena e canais do mundo).
5. Rebuild do módulo `UmbraEternumUE`.
6. Manager recompilado.
7. Um molde de arena ativo que aceite os modos testados (etapa B, §6).

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| `WBP_ArenaQueue` (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaQueue` | `UmbraArenaQueueWidget` |
| `WBP_ArenaQueueTracker` (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaQueueTracker` | `UmbraArenaQueueTrackerWidget` |

Com esses nomes e paths, nada precisa ser configurado no GameInstance. Em outro lugar, defina **Arena Queue Widget Class** e **Arena Queue Tracker Widget Class** no `BP_UmbraGameInstance` (categoria `Umbra|Arena`).

---

## 1) Designer — `WBP_ArenaQueue` (janela do Mestre da Arena)

1. **Content Browser** → `/Game/Widgets/UI/Arena/` → botão direito → **User Interface → Widget Blueprint** → **Parent Class** = `UmbraArenaQueueWidget` → nome `WBP_ArenaQueue`.
2. Hierarquia sugerida (janela pequena, ~420×260, como as outras janelas do jogo):

```
[Canvas Panel]
  Border_Window (moldura pelo C++, Size To Content)
    VB_ArenaQueue
      Border_TitleBar
        HB_ArenaQueueHeader
          Text_ArenaQueueTitle  (papel Title, Fill)
          SB_ArenaQueueClose (24x22)
            Btn_ArenaQueueClose   (texto "✕", estilo fantasma)
      Border_Clear_ArenaQueueBody
        Border_Section_ArenaQueue
          VB_ArenaQueueBody
            HB_ArenaQueueModes
              Btn_ArenaJoin1  (texto "1x1")
              Btn_ArenaJoin3  (texto "3x3")
              Btn_ArenaJoin5  (texto "5x5")
            Btn_ArenaQueueTraining  (Text_ArenaQueueTraining)
            Btn_ArenaBotGroup       (Text_ArenaBotGroup; Collapsed, só com treino ligado)
            Text_ArenaQueueStatus   (centralizado, Wrap Text At 380)
            Btn_ArenaQueueLeave     (texto "Sair da fila")
```

Estilo visual: design system UmbraUIStyle, aplicado pelo C++ pelos nomes; ver `GUIA_ARENA_UE561.md` §3.1.

> **Salas personalizadas:** a janela ganhou as abas **Fila / Salas** (`Btn_ArenaTabQueue`, `Btn_ArenaTabRooms`, `Switcher_ArenaPages`, `Panel_ArenaRooms`). A árvore acima vira a página 0 do switcher. Ver `GUIA_ARENA_SALAS_UE561.md` §2.

3. Renomear cada widget **exatamente** como na tabela e marcar **Is Variable**.
4. `Btn_ArenaQueueLeave`: **Visibility = Collapsed** (o C++ mostra quando está na fila).
5. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Text_ArenaQueueTitle` | `TextBlock` | Não | "Mestre da Arena" (o C++ escreve) |
| `Btn_ArenaJoin1` | `Button` | Sim* | Entra na fila 1x1 |
| `Btn_ArenaJoin3` | `Button` | Sim* | Entra na fila 3x3 |
| `Btn_ArenaJoin5` | `Button` | Sim* | Entra na fila 5x5 |
| `Text_ArenaQueueStatus` | `TextBlock` | Não | "Escolha um modo..." / "Na fila 3x3 · 1:05" / "Partida encontrada! Aceite em 14 s (3/6)" |
| `Btn_ArenaQueueLeave` | `Button` | Não | Sai da fila (some fora da fila) |
| `Btn_ArenaQueueClose` | `Button` | Não | Fecha a janela; a fila continua e o indicador do HUD fica |

\* Sem o botão o modo não pode ser escolhido; deixe de fora o que não quiser oferecer.

Os botões de modo ficam **desligados** enquanto o jogador está na fila. A janela abre pelo gerenciador de janelas (Esc fecha), igual às janelas de instância.

---

## 2) Designer — `WBP_ArenaQueueTracker` (indicador no HUD + ready check)

O GameInstance cria esse widget quando o jogador entra na fila e remove quando sai, viaja ou troca de mapa.

1. **Content Browser** → `/Game/Widgets/UI/Arena/` → **Widget Blueprint** → **Parent Class** = `UmbraArenaQueueTrackerWidget` → nome `WBP_ArenaQueueTracker`.
2. Hierarquia sugerida:

```
[Canvas Panel]  (Visibility = Not Hit-Testable (Self Only))
  Border Panel_ArenaQueued        (canto superior direito, pequeno)
    Horizontal Box
      Text_ArenaQueuedInfo
      Btn_ArenaQueuedLeave        (texto "Sair")
  Border Panel_ArenaReadyCheck    (centro da tela, ~420×200)
    Vertical Box
      Text_ArenaReadyTitle        (fonte grande)
      ProgressBar_ArenaReady
      Horizontal Box
        Text_ArenaReadyCountdown
        Spacer (fill)
        Text_ArenaReadyAccepted
      Horizontal Box
        Btn_ArenaReadyAccept      (texto "Aceitar")
        Btn_ArenaReadyDecline     (texto "Recusar")
```

3. Renomear e marcar **Is Variable**.
4. `Panel_ArenaQueued` e `Panel_ArenaReadyCheck`: **Visibility = Collapsed** (o C++ mostra um ou outro).
5. Root (Canvas) → **Visibility = Not Hit-Testable (Self Only)**, para o HUD não bloquear clique no mundo.
6. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Panel_ArenaQueued` | qualquer painel (`Border`) | Não | Painel "na fila" |
| `Text_ArenaQueuedInfo` | `TextBlock` | Não | "Arena 3x3 · na fila 1:05" (conta no cliente) |
| `Btn_ArenaQueuedLeave` | `Button` | Não | Sai da fila |
| `Panel_ArenaReadyCheck` | qualquer painel (`Border`) | Sim | Painel "Partida encontrada" |
| `Text_ArenaReadyTitle` | `TextBlock` | Não | "Partida encontrada! (3x3)" |
| `Text_ArenaReadyCountdown` | `TextBlock` | Não | "14 s" |
| `Text_ArenaReadyAccepted` | `TextBlock` | Não | "Aceitaram 3/6" ou "Você aceitou · 3/6" |
| `ProgressBar_ArenaReady` | `ProgressBar` | Não | Tempo restante (1 → 0) |
| `Btn_ArenaReadyAccept` | `Button` | Sim | Aceitar (desliga depois de aceitar) |
| `Btn_ArenaReadyDecline` | `Button` | Sim | Recusar (penalidade) |

**Cosmético opcional:** o evento `On Ready Check Shown` (BlueprintImplementableEvent) dispara quando a partida é encontrada. Ele serve **só** para tocar um som ou uma animação de UI; não ponha lógica nele.

---

## 3) O que o C++ já faz (não precisa de Graph)

- **Spawn do NPC:** lê o `npcRoleFlags` (trailing do opcode 100) e guarda quem é Mestre da Arena.
- **Interação:** clicar ou interagir com o Mestre da Arena chama `OpenNpcDialog`, que abre `WBP_ArenaQueue` em vez do diálogo comum. A distância é checada no cliente, e a posição vai ao servidor antes do Join.
- **Pedidos:** os botões mandam o 151 (Join com NPC e modo; Leave, Accept e Decline só com a ação).
- **152:**
  - atualiza o estado da fila e dispara `OnArenaQueueChanged`;
  - cria ou remove `WBP_ArenaQueueTracker`;
  - atualiza a janela aberta;
  - mostra o texto do servidor no toast de feedback ("Você entrou na fila.", "Alguém não aceitou...", "Você está longe do Mestre da Arena.").
- **Tempos:** o tempo na fila e a contagem do ready check correm no cliente entre um 152 e outro (o servidor reenvia a cada 10 s ou na mudança).
- **Troca de mapa ou canal:** limpa a fila no cliente; a zone tira da fila no servidor.
- **Fim da fila:** a viagem e a partida seguem o fluxo das etapas A e B. A tela de resultado já mostra rating e honra (154).

---

## 4) Protocolo

### Opcode 151 (`ArenaQueueRequest`, cliente → zone)

`[151][action:1]` + trailing (só o Join manda) `[npcInstanceId:u32][mode:1][wagerPerPlayer:u64 (2× u32 LE)][name:u16 + UTF-8 ≤ 64][value:1]`

| action | Significado |
|--------|-------------|
| 1 | Join (npcInstanceId = Mestre da Arena, mode = 1/3/5) |
| 2 | Leave (no ready check = recusar) |
| 3 | Accept |
| 4 | Decline |
| 5–7 | Reservados (desafio e aposta, etapa E); hoje respondem "Opção ainda não disponível." |

A zone limita um pedido a cada 300 ms por jogador. O recv só enfileira; o worker da fila valida e grava.

### Opcode 152 (`ArenaQueueState`, zone → jogador)

`[152][state:1][mode:1][elapsedS:u16][readySecondsLeft:1][accepted:1][total:1][youAccepted:1][wager:u64][pot:u64][text:u16 + UTF-8 ≤ 128]`

| state | Significado | Cliente |
|-------|-------------|---------|
| 0 Idle | Fora da fila (text = motivo, se houver) | Remove o indicador |
| 1 Queued | Na fila (elapsedS) | Indicador "na fila" |
| 2 MatchFound | Ready check (readySecondsLeft, accepted/total, youAccepted) | Painel Aceitar/Recusar |
| 3 Cancelled | Saiu da fila (recusa, penalidade, grupo saiu, viagem falhou) | Remove o indicador + toast |
| 4 ChallengeIn | Reservado (etapa E) | — |
| 5 Transferring | Todos aceitaram; viagem agendada | Remove o indicador + toast |
| 6 Notice | Pedido recusado (longe do NPC, já na fila, nível...) | Só o toast; o estado não muda |

`wager` e `pot` ficam 0 até a etapa E.

### Opcode 100 (`NpcSpawnNotify`): campo trailing

Depois de `portalInstanceTemplateId:u32` vem `npcRoleFlags:u8`; o bit0 indica Mestre da Arena. Frame antigo = 0.

---

## 5) Manager — passo a passo

1. **NPC e mundo → Templates:** criar (ou reaproveitar) um template não atacável para o Mestre (ex.: "Mestre da Arena") e spawnar uma instância no mundo aberto, perto de uma cidade.
2. **NPC e mundo → Instâncias no mundo:**
   - selecionar o NPC;
   - no vínculo, **Molde = 0**, **Portal = 0** e marcar **Mestre da Arena**;
   - **Salvar vínculo** (manda `reload_instances` e `reload_npc_instances`);
   - a coluna **Arena** fica marcada;
   - jogadores já conectados precisam ver o NPC de novo (sair e voltar à área, ou relogar).
3. **Administração → Arena → Modos:**
   - em cada card, conferir **Fila ativa**, **Tempo p/ aceitar**, **Penalidade**, rating e honra;
   - **Salvar arena** (manda `reload_arena`).
4. **Arena → Ranking:** escolher modo e temporada → **Ranking**.
   - **Nova temporada:** nome + Reset suave (%) → confirmar.
   - Começar uma nova temporada encerra a ativa; as zones mudam em até 30 s.
5. **Arena → Fila:** **Atualizar fila** mostra quem espera, há quanto tempo, o rating e o canal de origem (`@id`); ao lado, as penalidades.

---

## 6) QA (PIE com 2 jogadores; 4 para grupo)

Prepare: dois personagens nível ≥ 20 no mesmo canal do mundo, longe um do outro; servidor de arena no ar; Mestre da Arena marcado.

| # | Passo | Esperado |
|---|-------|----------|
| 1 | A clica no Mestre da Arena a 300 uu | Abre `WBP_ArenaQueue` com "Escolha um modo..." |
| 2 | A clica no Mestre a 3000 uu | Toast "Você está longe demais do NPC." (janela não abre) |
| 3 | A clica **1x1** | Toast "Você entrou na fila."; botões de modo desligados; "Na fila 1x1 · 0:01" contando; indicador no HUD; Manager → Fila mostra A (rating 1500, `@canal`) |
| 4 | A clica **1x1** de novo (abrindo a janela outra vez) | Botões desligados (nada acontece) |
| 5 | B (fora do grupo) entra no 1x1 | Em ≤ 3 s os dois veem "Partida encontrada! (1x1)", 20 s, barra descendo, "Aceitaram 0/2" |
| 6 | A aceita | A: botões desligados, "Você aceitou · 1/2"; B: "Aceitaram 1/2" em ≤ 1 s |
| 7 | B recusa | B: toast "Você não aceitou a partida: fora da fila por 120 s." e indicador some; A: "Alguém não aceitou a partida. Você voltou à fila." e o tempo de fila **continua** do valor anterior |
| 8 | B tenta entrar de novo | Toast "B não pode entrar na fila por mais ~118 s (recusou uma partida)." (estado não muda) |
| 9 | Manager → Fila | A na fila; B nas penalidades com o tempo caindo |
| 10 | Zerar a penalidade (Penalidade 0 no Manager ou esperar) e repetir até os dois aceitarem | "Partida pronta! Indo para a arena..."; os dois viajam e a partida da etapa B começa |
| 11 | A vence | Resultado: "Rating 1500 → 1516" (A) / "1500 → 1484" (B); honra A = 20 + 2 × abates, B = 5; Manager → Ranking 1x1: A 1516 (1 V), B 1484 (1 D) |
| 12 | Repetir até passar do teto diário (ex.: teto 30 no Manager) | Honra para de crescer no dia; `arena_honor_daily` não passa do teto |
| 13 | A sozinho na fila 3 min | Janela abre (100 + 6 × 50 = 400): A encontra um B com até 400 de diferença |
| 14 | A na fila; durante o ready check A desconecta | B volta à fila; A fica penalizado |
| 15 | A na fila e troca de canal | A sai da fila (Manager → Fila vazia) |
| 16 | Grupo A+C (C membro) no 3x3: C fala com o Mestre | Toast "Só o líder do grupo pode entrar na fila." |
| 17 | Líder A entra no 3x3 com C em outro canal | "Seu grupo entrou na fila."; C vê o indicador em ≤ 1 s no canal dele |
| 18 | Desligar **Fila ativa** do 1x1 e salvar | Join 1x1 → "Este modo está fechado no momento." |
| 19 | **Nova temporada** com 50% | Na próxima partida de A, o rating começa em `1500 + (1516 − 1500) × 50%` = 1508 na nova temporada |

---

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Chega no mapa da arena e "um não vê o outro", sem HUD; a zone loga "aguardando SessionAuthNotify" | O mapa de destino usa o ator antigo `/Game/Maps/BP_NetMovementClient` (conecta pelo Blueprint e não manda o 109 com o ticket) | No level, trocar pelo `/Game/Blueprints/BP_NetMovementClient2`. O HUD o C++ cria sozinho 3 s depois de conectar, se o mapa não criar |
| Viagem recusada; log "level_path vazio" | Canal de origem ou de destino sem Level no Manager → Canais | Preencher o Level dos canais do mundo aberto e do servidor de arena |
| Clicar no Mestre abre o diálogo comum | NPC sem `is_arena_master` ou cliente viu o NPC antes da mudança | Marcar no Manager; sair e voltar à área (o spawn traz o flag) |
| "Fila da arena indisponível no momento." | `create_arena_queue.sql` não rodou ou a zone não foi reiniciada | Rodar o SQL; `reload_arena` ou reiniciar a zone |
| "Fale com o Mestre da Arena para entrar na fila." | O NPC não é Mestre no servidor ou o jogador está numa instância | Salvar o vínculo (reload); sair da instância |
| "Arena indisponível no momento." | Nenhum servidor de arena vivo em **Canais** | Subir a zone de arena e marcar "Servidor de arena" |
| "Você já está no servidor de arena." | Tentou entrar na fila de dentro do hub da arena | Esperado: a fila é pelo mundo |
| Fila parada (ninguém é pareado) | Sem molde de arena para o modo ou ratings muito distantes | Log do servidor de arena: "há fila mas nenhum mapa de arena aceita o modo"; criar o molde; ou aumentar a janela |
| Indicador não aparece | `WBP_ArenaQueueTracker` fora do path ou parent errado | Mover ou definir **Arena Queue Tracker Widget Class** |
| Janela não abre ("Janela da arena não configurada.") | `WBP_ArenaQueue` fora do path | Mover ou definir **Arena Queue Widget Class** |
| Tela de resultado sem rating | Partida de teste (Manager) ou SQL sem as colunas | Esperado no teste; rodar `create_arena_queue.sql` |
| Aba Modos: "fila/rating/honra sem colunas" | SQL da etapa C não rodou | Rodar `create_arena_queue.sql` |
| Ranking vazio | Ninguém jogou partida ranqueada nessa temporada | Esperado |

---

## 8) Referência de código

- **Servidor:**
  - `src/zone/ArenaQueueService.{hpp,cpp}` (novo);
  - `src/zone/ArenaRules.hpp` (`formMatch`, `eloDelta`, `softReset`, `honorFor`, `ratingWindowFor`);
  - `src/zone/ArenaService.{hpp,cpp}` (`startQueuedMatch`, `applyRankedResultLocked`);
  - `src/zone/MovementProtocol.hpp` (151/152, `npcRoleFlags`);
  - `src/zone/MovementServer.hpp` (`setArenaQueueHook`);
  - `src/zone/NpcManager.{hpp,cpp}` (`isArenaMaster`);
  - `src/zone/ChannelTransferService.{hpp,cpp}` (`checkArenaQueueConditions`);
  - `src/zone/ZoneServer.{hpp,cpp}`, `src/admin/ServiceAdminRegister.cpp`.
- **Testes:** `tests/test_arena_rules.cpp` (fila, Elo, honra, 151/152, trailing do 100) e `tests/test_instances.cpp`.
- **SQL:** `create_arena_queue.sql`, `add_npc_arena_master.sql`.
- **PHP:**
  - admin: `arena_admin_helpers.php`, `get_arena_settings.php`, `save_arena_settings.php`, `list_arena_ratings.php`, `list_arena_seasons.php`, `save_arena_season.php`, `list_arena_queue.php`, `instance_admin_helpers.php`, `list_npc_instances.php`, `update_npc_instance.php`, `spawn_npc.php`;
  - jogador (JWT, só leitura, para a etapa F): `api/arena/get_ranking.php` (top N + sua posição) e `api/arena/get_my_arena_stats.php` (rating por modo, honra de hoje/total, penalidade, últimas 20 partidas).
- **Manager:**
  - `ViewModels/MainViewModel.Arena.cs`, `MainViewModel.ArenaRanking.cs` (novo);
  - `Views/Admin/ArenaView.xaml`;
  - `Models/ArenaModeSettingsRow.cs`, `ArenaRatingRow.cs`, `ArenaSeasonRow.cs`, `ArenaQueueRow.cs`;
  - `MainViewModel.Instances.cs`, `MainViewModel.NpcSpawn.cs`, `Models/NpcInstanceRow.cs`, `Views/Npcs/NpcEditorView.xaml`, `Services/PhpAdminClient.cs`.
- **UE:**
  - `Core/UmbraGameInstanceArenaQueue.cpp` (novo);
  - `Core/UmbraGameInstance.{h,cpp}` (spawn trailing, `OpenNpcDialog`, dispatch 152, reset na troca de mapa);
  - `Data/UmbraArenaTypes.h`;
  - `UI/UmbraArenaQueueWidget.*`, `UI/UmbraArenaQueueTrackerWidget.*`;
  - `Network/NetMovementClient.cpp` (forward 152).
