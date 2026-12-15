# GUIA — Arena, etapa B: partidas (Rodadas e Pontos), times e resultado (UE 5.6.1)

Partida de arena **1x1, 3x3 ou 5x5** no servidor de arena, com dois modos de vitória:

- **Rodadas:** melhor de N; quem morre fica fora até a rodada acabar;
- **Pontos:** abate e assistência valem pontos, com renascimento.

**O C++ já resolve** as fases, a coleira no spawn, quem pode atacar quem, a morte e o renascimento, o placar, o fim e a volta ao mapa de origem. No Editor só é preciso montar o mapa da partida e dois widgets (só layout).

Plano completo: `docs_main/PLANO_ARENA_BOTS_UE561.md` (esta é a etapa B; a etapa A é `GUIA_ARENA_VIAGEM_UE561.md`).

## Objetivo

- **Partida:** cada partida é uma **cópia de instância** do molde de arena, dentro do servidor de arena.
  - O cliente carrega o level do molde pelo **135** (mesmo fluxo das instâncias).
  - O "Sair" da instância é recusado: a partida decide quando todos saem.
- **Fases:** Aguardando → Preparação → Contagem → Luta → (Fim da rodada → Contagem → Luta...) ou Morte súbita → Resultado.
  - **Preparação e Contagem:** o jogador fica preso ao raio do seu spawn (`spawn_radius` + 150 uu); se sair, volta ao ponto. Aliados podem se curar e buffar.
  - **Luta / Morte súbita:** inimigos podem se atacar. Aliado nunca causa dano em aliado.
- **Rodadas:**
  - morto fica morto até a rodada acabar;
  - time sem ninguém vivo perde a rodada;
  - tempo esgotado: vence o time com mais HP% somado (`hp_percent`) ou a rodada empata (`draw`);
  - a cada rodada todos voltam ao spawn com HP/MP cheios e sem efeitos (recargas zeradas se a regra pedir).
- **Pontos:**
  - abate e assistência dão pontos;
  - quem morre renasce no spawn do time após `respawn_seconds`;
  - tempo esgotado com empate: morte súbita (próximo abate vence) ou empate.
- **Assistência:** quem causou dano no morto dentro da janela (`assist_window_seconds`) e não deu o golpe final.
- **Fim:**
  - tela de resultado (**154**) com K/D/A;
  - todos são revividos e cheios;
  - depois de `result_screen_seconds` a cópia fecha (**135** Left) e cada jogador volta ao mapa de origem (viagem da etapa A).
- **Opcodes novos:** **153** `ArenaMatchState` e **154** `ArenaMatchResult` (servidor → cliente). Movimento não muda.
- **Ainda não existe:** fila (C), bots (D), rating, honra e aposta (E). O 154 já traz os campos de rating/honra/ouro, por enquanto zerados.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `arena_settings.*` (uma linha por modo 1, 3, 5) | Manager → **Administração → Arena → Modos** | Regras da partida (tabela abaixo) |
| `instance_templates.is_arena` | **NPC e mundo → Instâncias** → "É mapa de arena" | Marca o molde como mapa de arena (portal e sala recusam) |
| `instance_templates.arena_modes` | **Instâncias** → "Modos aceitos (1,3,5)" | Modos que usam esse mapa |
| `instance_templates.team_a_spawns_json` / `team_b_spawns_json` | **Instâncias** → "Spawns do time A/B (JSON)" | Pontos LOCAIS do level `[{"x":..,"y":..,"z":..,"yaw":..}]`, até 10 |
| `instance_templates.spawn_radius` | **Instâncias** → "Raio do spawn (uu)" | Coleira na Preparação/Contagem |
| `instance_templates.floor_z` / `obstacles_json` | **Instâncias** | Para os bots (etapa D) |
| `arena_matches` / `arena_match_players` | **Arena → Partidas → Histórico** (só leitura) | Histórico, placar e K/D/A |

**Regras por modo (Arena → Modos):**

| Campo no Manager | Coluna | Padrão | Limites |
|------------------|--------|--------|---------|
| Ativo | `enabled` | 1 | 0/1 |
| Vitória por | `win_mode` | 1x1/3x3 `rounds`, 5x5 `points` | rounds, points |
| Nível mínimo | `min_level` | 20 | 1–1000 |
| Espera jogadores (s) | `wait_players_seconds` | 60 | 10–600 |
| Preparação (s) | `prep_seconds` | 15 | 0–120 |
| Contagem (s) | `countdown_seconds` | 5 | 0–30 |
| Rodadas para vencer | `rounds_to_win` | 2 (melhor de 3) | 1–10 |
| Tempo da rodada (s) | `round_time_seconds` | 120 | 15–1800 |
| Pausa entre rodadas (s) | `round_end_seconds` | 4 | 1–30 |
| Tempo esgotado | `timeout_rule` | hp_percent | hp_percent, draw |
| Zerar recargas a cada rodada | `reset_cooldowns_each_round` | 1 | 0/1 |
| Pontos para vencer | `score_to_win` | 10 (5x5: 30) | 1–10000 |
| Tempo da partida (s) | `match_time_seconds` | 600 | 30–7200 |
| Pontos por abate / assistência | `points_per_kill` / `points_per_assist` | 1 / 0 | 0–100 |
| Renascimento (s) | `respawn_seconds` | 5 | 1–120 |
| Empate no tempo | `tie_rule` | sudden_death | sudden_death, draw |
| Morte súbita (s) | `sudden_death_seconds` | 60 | 10–600 |
| Assistência até (s) | `assist_window_seconds` | 10 | 1–60 |
| Tela de resultado (s) | `result_screen_seconds` | 10 | 3–120 |

SQL (rodar uma vez, nesta ordem):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_arena.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_instance_templates_arena.sql
```

---

## 0) Pré-requisitos

1. Etapa A funcionando (`GUIA_ARENA_VIAGEM_UE561.md`): servidor de arena marcado em **Canais**, `Lvl_Arena_Hub` criado e viagem de ida e volta testada.
2. SQL acima aplicado.
3. PHP sincronizado com o WAMP (`/sync-wamp`):
   - `api/admin/arena_admin_helpers.php`, `get_arena_settings.php`, `save_arena_settings.php` e `list_arena_matches.php` (novos);
   - `api/admin/create_instance_template.php`, `update_instance_template.php` e `list_instance_templates.php` (alterados).
4. `zone_server` recompilado e **todas** as zones reiniciadas (o servidor de arena e o mundo).
5. Rebuild do módulo `UmbraEternumUE`.
6. Manager recompilado.

**Assets:**

| Asset | Path | Parent Class / conteúdo |
|-------|------|-------------------------|
| `Lvl_Arena_Ring01` (novo) | `/Game/Maps/Arena/Lvl_Arena_Ring01` | Mapa da partida (vira level instance). Sem PlayerStart, sem GameMode, sem sol/céu |
| `WBP_ArenaScoreboard` (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaScoreboard` | `UmbraArenaScoreboardWidget` |
| `WBP_ArenaRoster` (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaRoster` | `UmbraArenaRosterWidget` (painel de K/D/A arrastável) |
| `WBP_ArenaResult` (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaResult` | `UmbraArenaResultWidget` |

---

## 1) Editor — mapa da partida `Lvl_Arena_Ring01`

É um level de **instância** (como em `GUIA_INSTANCIAS_UE561.md` §1), carregado dentro do `Lvl_Arena_Hub`.

1. **File → New Level → Empty Level**. Salvar como `/Game/Maps/Arena/Lvl_Arena_Ring01`.
2. Chão em (0, 0, 0): um **Cube** escala 80×80×0,2 (8000×8000 uu, 80×80 m), com o topo em Z = 0. Paredes a ±4020 (escala 80,8×0,4×3 / 0,4×80×3), 4 pilares 3×3×4 em (±1200, ±1200) e `NavMeshBoundsVolume` com escala 2×2×1 (cobre ±4200). Depois de mudar o tamanho: **Build → Build Paths** (ou **P** para conferir), `Umbra.Nav.Export` e `reload_navmesh` na zone de arena.
3. Paredes ou pilares, se quiser (servem de cobertura; anote o centro e o raio de cada um para `obstacles_json` da etapa D).
4. **Não** adicionar Player Start, GameMode (World Settings → GameMode Override = **None**), Directional Light, Sky Atmosphere, Sky Light nem Height Fog: o `Lvl_Arena_Hub` já tem. A luz, o céu, as nuvens, a névoa e o pós-processamento do Hub são cópias dos da pasta **Ambient Light and Atmosphere** do `Lvl_Tutorial_` (copiados pelo MCP em 2026-12-14).
5. Anotar os pontos de spawn em coordenadas **locais** do level, por exemplo:
   - time A em X = −3000 (de frente para +X, yaw 0);
   - time B em X = +3000 (de frente para −X, yaw 180).
6. **Save All**.

> Sem spawns no molde, o C++ usa a entrada do molde ±600 em X. Com menos pontos que jogadores, os extras ficam a 150 uu em Y do último ponto.

---

## 2) Designer — `WBP_ArenaScoreboard`

1. **Content Browser** → `/Game/Widgets/UI/Arena/` → botão direito → **User Interface → Widget Blueprint** → **Parent Class** = `UmbraArenaScoreboardWidget` → nome `WBP_ArenaScoreboard`.
2. Hierarquia sugerida:

```
[Canvas Panel]
  Border (topo, centro)
    Vertical Box
      Text_ArenaMode
      Horizontal Box
        Text_ArenaScore
        Text_ArenaTimer
      Text_ArenaPhase
      Text_ArenaRound
  Text_ArenaCountdown      (centro da tela, fonte grande)
  Text_ArenaSelf           (abaixo do centro)
  Vertical Box             (centro, um pouco acima do meio)
    Text_ArenaKillBanner   (fonte grande, negrito: "ABATE", "ASSISTÊNCIA", "ELIMINADO")
    Text_ArenaKillDetail   (fonte média: "Você eliminou Fulano · +1 ponto · 3 abates na partida")
  Box_ArenaKillFeed        (Vertical Box, canto superior direito, abaixo do minimapa; vazio)
```

3. Renomear cada widget **exatamente** como na tabela e marcar **Is Variable**.
4. `Text_ArenaCountdown`, `Text_ArenaSelf`, `Text_ArenaKillBanner`, `Text_ArenaKillDetail` e `Box_ArenaKillFeed`: **Visibility = Collapsed** (o C++ mostra quando precisa).
5. No `Box_ArenaKillFeed` **não** coloque filhos: as linhas são montadas em C++.
6. Root (Canvas) → **Visibility = Not Hit-Testable (Self Only)**, para o HUD não bloquear clique no mundo.
7. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Text_ArenaMode` | `TextBlock` | Não | "Arena 3x3 · Rodadas (melhor de 3)" |
| `Text_ArenaPhase` | `TextBlock` | Não | Fase: "Preparação", "Luta", "Fim da rodada"... |
| `Text_ArenaTimer` | `TextBlock` | Não | Tempo da fase (mm:ss), contado no cliente |
| `Text_ArenaScore` | `TextBlock` | Não | "2 x 1", com o seu time à esquerda |
| `Text_ArenaRound` | `TextBlock` | Não | "Rodada 2" (Rodadas) ou "Meta: 30" (Pontos) |
| `Text_ArenaCountdown` | `TextBlock` | Não | "3", "2", "1" e "Lutem!" |
| `Text_ArenaSelf` | `TextBlock` | Não | "Você morreu. Aguarde a próxima rodada." / "Renascendo em instantes..." |
| `Text_ArenaKillBanner` | `TextBlock` | Não | Aviso do 155 por 2,5 s: "ABATE", "ABATE DUPLO", "ABATE TRIPLO", "MASSACRE" (abates em até 10 s), "ASSISTÊNCIA" ou "ELIMINADO". Cor pelo tipo |
| `Text_ArenaKillDetail` | `TextBlock` | Não | Dados: "Você eliminou Fulano · +1 ponto · 3 abates na partida", "Você ajudou Beltrano a eliminar Fulano", "Você foi eliminado por Fulano" |
| `Box_ArenaKillFeed` | `VerticalBox` | Não | Feed de todas as mortes da partida: "Autor (+2)  »  Vítima" (azul = seu time matou, vermelho = o outro). Máx. 5 linhas, 6 s cada |

**Class Defaults** (opcional): `Hide Quest Tracker In Match` (ligado); aviso e feed: `Kill Banner Seconds` (2,5), `Multi Kill Window Seconds` (10), `Kill Feed Max Lines` (5), `Kill Feed Line Seconds` (6), `Kill Feed Font Size` (12) e as cores `Kill`, `Assist`, `Death`, `Ally Feed`, `Enemy Feed`.

Hook cosmético opcional: **Event On Arena Kill Banner** (`Kind`: 1 abate, 2 duplo, 3 triplo, 4 massacre, 10 assistência, 20 eliminado), só para som ou animação do aviso.

Enquanto o placar está na tela, o rastreador de missões do HUD (`UUmbraQuestHudTrackerWidget`) fica escondido e volta ao sair da arena. O K/D/A fica no painel próprio (§2.1).

## 2.1) Designer — `WBP_ArenaRoster` (painel de K/D/A arrastável)

1. **Compilar o UE** antes (a classe `UmbraArenaRosterWidget` é nova).
2. `/Game/Widgets/UI/Arena/` → **User Interface → Widget Blueprint** → **Parent Class** = `UmbraArenaRosterWidget` → nome `WBP_ArenaRoster`.
3. Hierarquia (mesmo padrão do rastreador de missões):

```
[Canvas Panel — raiz, tela cheia, Not Hit-Testable (Self Only)]
  Border_Window            (painel que se move; âncora canto superior direito, ~360 x 220)
    Vertical Box
      Border_TitleBar      (área de arraste)
        Text_WindowTitle   ("Placar")
      Horizontal Box
        Vertical Box  → Box_ArenaAllies   (Fill)
        Vertical Box  → Box_ArenaEnemies  (Fill)
```

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Border_Window` | `Border` | Painel que se move (preso à tela, posição salva) |
| `Border_TitleBar` | `Border` | Arraste |
| `Text_WindowTitle` | `TextBlock` | "Placar" |
| `Box_ArenaAllies` | `VerticalBox` | Uma linha por aliado: "» Nome (morto)  K/D/A" (montada em C++) |
| `Box_ArenaEnemies` | `VerticalBox` | Uma linha por inimigo |

No asset criado pelo MCP, a raiz é `RootCanvas` > `Canvas_Root` (os dois em **Not Hit-Testable (Self Only)**). O `Border_Window` fica ancorado no canto superior direito, em (−24, 180), com 340 x 200.

**Class Defaults** (opcional): `Roster Font Size` (12), `Roster Name Max Chars` (16), `Ally Color`, `Enemy Color`, `Dead Color`. ESC não fecha; o painel some com a partida.

## 3) Designer — `WBP_ArenaResult`

1. Mesmo caminho → **Parent Class** = `UmbraArenaResultWidget` → nome `WBP_ArenaResult`.
2. Hierarquia: `Border_ArenaResult` (central, Size To Content) → `VB_ArenaResult` → `Border_ArenaResultTitleBar` (texto fixo `Text_ArenaResultWindowTitle` = "Resultado da arena") + `Border_ArenaResultClearBody` → `Border_ArenaResultSectionBody` → `VB_ArenaResultBody` com os textos abaixo e o botão. Estilo na §3.1.
3. Root → **Not Hit-Testable (Self Only)**; o `Btn_ArenaResultClose` fica **Visible**.
4. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Text_ArenaResultTitle` | `TextBlock` | Não | "Vitória!", "Derrota", "Empate" ou "Partida cancelada" (cor pelo resultado) |
| `Text_ArenaResultReason` | `TextBlock` | Não | "Por rodadas", "Pontuação atingida", "Tempo esgotado", "Morte súbita"... |
| `Text_ArenaResultScore` | `TextBlock` | Não | Placar final, seu time à esquerda |
| `Text_ArenaResultKda` | `TextBlock` | Não | "Abates 3 · Mortes 1 · Assistências 2" |
| `Text_ArenaResultRating` | `TextBlock` | Não | "Rating 1500 → 1516 (+16)"; some sem rating (até a etapa E) |
| `Text_ArenaResultRewards` | `TextBlock` | Não | "Honra +20 · Ouro +500"; some sem recompensa |
| `Text_ArenaResultReturn` | `TextBlock` | Não | "Voltando ao mapa de origem em instantes..." |
| `Btn_ArenaResultClose` | `Button` | Não | Fecha a tela (a volta é automática) |

**Class Defaults** (opcional): `Win Color`, `Loss Color`, `Draw Color`.

> Paths padrão: se os WBP ficarem em outro lugar, defina **Arena Scoreboard Widget Class** e **Arena Result Widget Class** no Class Defaults do GameInstance (categoria **Umbra|Arena**).

---

## 3.1) Padrão visual dos widgets da arena (design system UmbraUIStyle)

Os WBP da arena seguem o **design system** do jogo (`UUmbraUIStyle` + `UmbraUI::ApplyWidgetChrome`), o mesmo do inventário, do storage e das demais janelas. Detalhes em `docs_main/GUIA_DESIGN_SYSTEM_UE561.md`. **Não use** texturas de `/Game/Widgets/Gui_parts/` nem o estilo antigo de dungeon.

O estilo vem do **C++**: em `NativeOnInitialized`, cada widget chama `UmbraUI::ApplyWidgetChrome(this)`, que pinta as peças **pelo nome**. Depois aplica os papéis de texto (Title, Body, Meta, Value). No Designer basta manter os **nomes** abaixo; cores, fontes e brushes do Designer são sobrescritos.

| Nome no WBP | O que o C++ aplica |
|-------------|--------------------|
| `Border_Window` | Moldura da janela (fundo escuro 0,96, contorno dourado suave, raio) |
| `Border_TitleBar` | Barra de título (branco 0,035) |
| `Text_WindowTitle` ou título da arena | Papel **Title** (Cinzel) |
| `Border_Section_*` / `Border_Panel*` | Cartão de superfície (branco 0,03, contorno 0,08) |
| `Border_Clear_*` / `Border_Row_*` | Transparente |
| Botões | Tipo pelo nome: `Close` → fantasma; `Leave`/`Sair`/`Decline` → perigo; `Join`/`Accept`/`Confirm` → primário; demais → secundário |
| Qualquer nome com `NoChrome` | Ignorado pelo chrome |

**Nomes atuais na arena**

| WBP | Janela / barra | Corpo |
|-----|----------------|-------|
| `WBP_ArenaQueue` | `Border_Window`, `Border_TitleBar` | `Border_Clear_ArenaQueueBody` → `Border_Section_ArenaQueue` → `VB_ArenaQueueBody` |
| `WBP_ArenaResult` | `Border_Window`, `Border_TitleBar`, `Text_WindowTitle` | `Border_Clear_ArenaResultBody` → `Border_Section_ArenaResult` → `VB_ArenaResultBody` |
| `WBP_ArenaQueueTracker` (ready check) | `Panel_ArenaReadyCheck` (moldura via C++), `Border_TitleBar` | `Border_Clear_ArenaReadyBody` → `Border_Section_ArenaReady` → `VB_ArenaReadyBody` |
| `WBP_ArenaRoster` | `Border_Window`, `Border_TitleBar` | `Border_Clear_RosterBody` → `Border_Section_Roster` → `VB_RosterBody` |

**Painéis de HUD** (`Border_ArenaTop` do `WBP_ArenaScoreboard`, `Panel_ArenaQueued` do tracker): `UmbraUI::ApplyHudPanel` com raio 8 (preto 0,72).

**Papéis de texto aplicados pelo C++**

| Widget | Textos |
|--------|--------|
| Queue | Título = Title; status = Body |
| Result | Título = Title 24 (a cor de vitória/derrota vem do opcode 154); motivo = Meta; placar = Value Accent; K/D/A e rating = Body; recompensas = Body dourado; retorno = Meta |
| Tracker | Info da fila = Value; título do ready check = Title; contagem = Value Accent; aceitos = Meta; barra = Accent |
| Scoreboard | Modo = Meta; placar = Value dourado 18; tempo = Value; fase = Body; rodada = Meta |

**Texto de centro de tela** (fora do chrome, contorno próprio): `Text_ArenaCountdown` (60, contorno 3), `Text_ArenaKillBanner` (36, contorno 2), `Text_ArenaKillDetail` (15), `Text_ArenaSelf` (18, contorno 2).

As linhas montadas em C++ (kill feed e K/D/A) saem em Bold; as cores delas ficam nos Class Defaults de cada widget.

## 4) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regras puras | `src/zone/ArenaRules.hpp` | Relação aliado/inimigo por fase, vencedor por tempo/rodadas/pontos, abate e assistência, coleira, limites |
| Partidas | `src/zone/ArenaService.{hpp,cpp}` | Cria a cópia, coloca cada jogador no spawn do time, roda as fases, conta K/D/A, grava `arena_matches`, encerra e devolve todos |
| Combate | `src/zone/CombatCoreEngine.cpp` | `canAffectPlayer` consulta a arena antes do duelo; dano/cura/abate avisam a arena; `enqueueArenaReset` revive, limpa efeitos, zera recargas e enche HP/MP |
| Renascer | `src/zone/ZoneServer.cpp` + `MovementServer.hpp` | Pedido de renascer do cliente é recusado na partida; a zone revive no spawn (91) |
| Admin TCP | `src/admin/ServiceAdminRegister.cpp` | `arena_test_match`, `list_arena_matches`, `end_arena_match`, `reload_arena` |
| Estado no cliente | `Core/UmbraGameInstanceArena.cpp` | Lê 153/154, guarda `ArenaState`, cria os dois WBP, limpa ícones de recarga, dispara `OnArenaMatchStateChanged` / `OnArenaMatchResult` |
| HUD | `UI/UmbraArenaScoreboardWidget.*` | Fase, tempo, placar, contagem, roster (linhas montadas em C++) |
| Resultado | `UI/UmbraArenaResultWidget.*` | Título, motivo, placar, K/D/A, rating e recompensas |
| Tela de morte | `UI/UmbraPlayerHudWidget.cpp` | Não abre durante a partida (o servidor revive sozinho) |
| Aviso de abate e feed | `UI/UmbraArenaScoreboardWidget.cpp` (`ShowKillEvent`) | No 155: aviso grande e linha de dados para quem matou, ajudou ou morreu; série de abates em até 10 s; feed de todas as mortes. Relógio da plataforma (não zera na troca de mapa) |
| Proteção ao renascer | servidor (`ArenaService` + `CombatCoreEngine::enqueueArenaSpawnProtection`) | Modo Pontos: invulnerável por **Proteção ao renascer (s)** ao renascer, com o ícone de invulnerável (`T_CC_Invulnerable`) na barra de buffs e o estado 118. Acaba no tempo ou quando o jogador ataca (básico em alvo ou skill de inimigo/área) |
| K/D/A | `UI/UmbraArenaRosterWidget.*` | Painel próprio, arrastável pela barra, posição salva (`ArenaRoster`) |
| Tab na arena | `Components/UmbraPlayerSelectionComponent.cpp` | Só inimigos no ciclo; fora da arena o oponente de duelo vem primeiro |
| Grupo da arena | `Core/UmbraGameInstanceArena.cpp` (`ApplyArenaParty`) | No 153, o painel de grupo (`WBP_PartyPanel`) mostra os aliados do time, bots inclusive, com HP/MP pelos vitals remotos. Sem líder e sem "Sair do grupo". O grupo real fica guardado (recargas do PHP também) e volta ao sair da partida; o banco não muda |
| Menu de contexto | `UI/UmbraPlayerHudWidget.cpp` | Não abre na partida nem sobre jogador inimigo (time adversário ou oponente de duelo); o clique só seleciona o alvo |
| HUD da instância | `Core/UmbraGameInstanceInstances.cpp` | Escondido na partida (o "Sair" seria recusado) |
| Saída | `Core/UmbraGameInstanceInstances.cpp` / `UmbraGameInstance.cpp` | 135 Left ou troca de mapa limpam o estado e os widgets da arena |
| Estilo das janelas | `UI/UmbraArena*Widget.cpp` (`NativeOnInitialized`) | `UmbraUI::ApplyWidgetChrome` + papéis de texto do design system (§3.1) |
| CC e buffs sobre a cabeça | `UI/UmbraRemoteNameplateWidget.cpp` (`TryResolveStatusWidgets`) | Se o WBP do nameplate não tiver `IMG_CcBreak`/`HBX_BuffBar`, o C++ monta os dois no topo do `VB_Nameplate`. Mostra stun/root/silêncio (118) e buffs/debuffs (104) de jogadores e bots. Tamanho do ícone: **Class Defaults → Cc Icon Size** (32) |

---

## 5) Protocolo

### Opcode 153 (`ArenaMatchState`, servidor → jogadores da partida)

Enviado em toda mudança de fase, placar ou roster (e a cada poucos segundos).

```
[153][matchId:u32][mode:u8][winMode:u8 (0 rodadas, 1 pontos)][phase:u8][phaseMsLeft:u32]
[round:u8][roundsToWin:u8][scoreA:u16][scoreB:u16][scoreToWin:u16][count:u8 ≤ 10]
  por jogador: [playerId:u32][team:u8 (1 A, 2 B)][classId:u8][isBot:u8][state:u8 (0 morto, 1 vivo, 2 saiu)]
               [kills:u16][deaths:u16][assists:u16][name:u16 + UTF-8 ≤ 64]
+ trailing [flags:u8] (bit0 = recargas zeradas a cada rodada; ausente = 0)
```

`phase`: 0 Aguardando, 1 Preparação, 2 Contagem, 3 Luta, 4 Fim da rodada, 5 Morte súbita, 6 Resultado.

### Opcode 154 (`ArenaMatchResult`, servidor → cada jogador)

```
[154][matchId:u32][winnerTeam:u8 (0 empate)][yourTeam:u8][reason:u8][ratingBefore:u16][ratingAfter:u16]
[honor:i32][gold:i64 (dois u32 LE)][wager:u8] + trailing [kills:u16][deaths:u16][assists:u16]
```

`reason`: 1 rodadas, 2 pontuação, 3 tempo esgotado, 4 abandono, 5 empate, 6 cancelada, 7 morte súbita.

### Opcode 155 (`ArenaKillEvent`, servidor → jogadores da partida) — novo

Uma mensagem por morte em fase de combate.

```
[155][matchId:u32][victimId:u32][killerId:u32 (0 = sem autor inimigo)][victimTeam:u8]
[points:u16 (pontos do time de quem matou; 0 em Rodadas)][assistCount:u8 ≤ 9][assistId:u32 × n]
```

Os nomes saem do roster do 153. O cliente ignora 155 de outra partida.

Todos little-endian. Opcodes **151/152** são da fila (etapa C; o 151 ganhou o trailing `botGroup`, ver `GUIA_ARENA_BOTS_UE561.md` §3.3). Último em uso: **155**.

---

## 6) Manager — passo a passo

1. **NPC e mundo → Instâncias → Nova**:
   - Código `arena_ring01`, Nome "Ringue", **Zone = id da zone do servidor de arena** (ou 0);
   - Level `/Game/Maps/Arena/Lvl_Arena_Ring01.Lvl_Arena_Ring01`;
   - Origem longe do `Lvl_Arena_Hub` (padrão 600000 / −900000 serve), espaçamento 150000, cópias 12;
   - Entrada local (0, 0, 150);
   - marcar **É mapa de arena**; Modos `1,3,5`; Raio do spawn 600;
   - Spawns do time A: `[{"x":-3000,"y":0,"z":150,"yaw":0}]`;
   - Spawns do time B: `[{"x":3000,"y":0,"z":150,"yaw":180}]`;
   - (ringue de 80×80 m; no ringue antigo de 40×40 m eram ±1500);
   - **Salvar** (manda `reload_instances`).
2. **Administração → Arena → Modos**: ajustar e **Salvar arena** (manda `reload_arena`). No bloco **Pontos**, **Proteção ao renascer (s)** (padrão 3; 0 = desligado; máx. 30) precisa do SQL `add_arena_settings_respawn_protect.sql`:

   ```bat
   mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_arena_settings_respawn_protect.sql
   ```
3. **Arena → Partidas → Partida de teste**:
   - "Personagem (id)" → **Levar à arena** (um de cada vez; espere cada um chegar no `Lvl_Arena_Hub`);
   - Modo 1, Molde 0, Time A `id1`, Time B `id2` → **Criar partida de teste**;
   - **Ao vivo** mostra fase, placar e K/D/A; **Encerrar selecionada** cancela;
   - **Histórico** lê `arena_matches`.

---

## 7) QA (PIE com 2 jogadores; 4 para 3x3 parcial)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Levar A e B à arena; criar partida 1x1 (Rodadas) | Os dois entram no `Lvl_Arena_Ring01`, cada um no seu spawn (A em −3000, B em +3000), HUD da instância não aparece, `WBP_ArenaScoreboard` com "Preparação" e 00:15 |
| 2 | Na Preparação, andar para longe | Volta ao spawn quando passa de ~750 uu do ponto (600 + 150) |
| 3 | Na Preparação, atacar o inimigo | Recusado (sem dano) |
| 4 | Contagem | "3", "2", "1" no centro, depois "Lutem!" por ~1,5 s |
| 5 | A mata B na Luta | Sem tela de morte para B; B vê "Você morreu. Aguarde a próxima rodada."; "Fim da rodada" com 1 x 0 (A) / 0 x 1 (B) |
| 6 | Rodada 2 | Os dois no spawn, HP/MP cheios, sem buffs/DOTs, ícones de recarga zerados (com a regra ligada) |
| 7 | A vence de novo | `WBP_ArenaResult` "Vitória!" (A) / "Derrota" (B), "Por rodadas", 2 x 0, K/D/A correto |
| 8 | Esperar 10 s | Partida fecha, cada um volta ao canal e à posição de origem; Histórico mostra a partida "Encerrada", Time A, rodadas |
| 9 | Modo Pontos (mudar 1x1 para `points`, meta 3) | Cada abate soma 1; morto renasce no spawn em ~5 s; chegando a 3, resultado "Pontuação atingida" |
| 10 | Pontos com tempo 30 s e placar empatado | "Morte súbita"; o próximo abate vence ("Morte súbita") |
| 11 | Rodadas: deixar o tempo da rodada (15 s) acabar com A em 100% e B em 50% | Rodada para A (`hp_percent`) |
| 12 | Jogador desconecta no meio | Roster mostra "(saiu)"; o time vazio perde por abandono |
| 13 | **Encerrar selecionada** no Manager | "Partida cancelada" para os dois; todos voltam |
| 14 | Reiniciar o servidor de arena com partida aberta | Na subida, partidas `running`/`waiting` antigas ficam `aborted` |
| 15 | 3x3 com bots, A num grupo real com C fora da arena | Na partida, o painel de grupo mostra A e os 2 aliados (sem C); aliado morto com barra zerada; ao sair, o grupo A+C volta |
| 16 | Tab na partida | Só inimigos (jogadores e bots), do mais perto ao mais longe |
| 17 | Entrar na arena 2+ vezes seguidas e usar skill com conjuração | Sem "Conjurando habilidade" preso; a skill sai |
| 18 | Arrastar o `WBP_ArenaRoster` pela barra e sair/voltar | O painel volta na posição salva |
| 19 | A mata B | A vê "ABATE" + "Você eliminou B · ..."; B vê "ELIMINADO" + "Você foi eliminado por A"; os dois veem "A  »  B" no feed |
| 20 | A mata dois em até 10 s | Segundo aviso "ABATE DUPLO" |
| 21 | 3x3: C bate no alvo e A mata | C vê "ASSISTÊNCIA" e "Você ajudou A a eliminar ..."; o feed mostra "A (+1)  »  ..." |
| 22 | Pontos, proteção 3 s: B renasce e A ataca na hora | Sem dano em B; ícone de invulnerável em B; some em 3 s |
| 23 | Pontos: B renasce e ataca A no primeiro segundo | A proteção de B some no ataque; A já consegue causar dano |

---

## 8) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Bot ou jogador remoto "corre" rápido demais na tela | Trecho curto entre frames gerava velocidade alta na animação | Já corrigido no cliente: a velocidade da animação tem teto na velocidade do frame (+25%) (`NetMovementClient::HandleWorldPostActorTick`) |
| Personagem fica mais rápido ao receber um debuff | `DEBUFF_STAT` cadastrado com valor positivo somava como bônus | Já corrigido na zone (`CombatEffectRuntime::recompose`): debuff sempre reduz. Reiniciar a zone |
| Bots muito mais rápidos que o jogador; jogador "acelera" só na largada/fim do round | O cliente recalculava a velocidade local em cada buff (104) a partir de 100%, sem os itens, e ignorava o 118 do servidor. Os bots sempre usam o % real | Já corrigido: o cliente usa o último 118 e a zone manda o 118 ao entrar no mapa e ao trocar equipamento |
| Velocidade alta com itens | Cada ponto de `movement` (classe + item + refino + encanto) = +1% sobre 600 uu/s, igual para jogador e bot | Ajustar o `movement` dos itens no Manager (ex.: peças "do Mestre" dão 25, 39 com refino) |
| "Nenhuma zone conectada é o servidor de arena" | Servidor de arena fora do AdminHub ou sem "Servidor de arena" em **Canais** | Conectar a zone no AdminHub; marcar em **Canais** e reiniciar |
| "Nenhum mapa de arena ativo para o modo" / "O mapa '...' não aceita o modo" | Molde sem "É mapa de arena", inativo, de outra zone ou sem o modo | Conferir o molde em **Instâncias** e Salvar (reload) |
| "Sem cópia livre do mapa de arena" | Todas as cópias do molde em uso | Aumentar "Cópias simultâneas" do molde ou encerrar partidas |
| "O jogador N já está numa partida" | Partida anterior ainda aberta | **Ao vivo** → **Encerrar selecionada** |
| Campos de arena somem ao salvar o molde | `add_instance_templates_arena.sql` não rodou | Rodar o SQL e salvar de novo |
| "Tabela arena_settings não existe" na aba Modos | `create_arena.sql` não rodou | Rodar o SQL |
| Partida fica em "Aguardando jogadores" e cancela | Jogador não foi levado à arena antes (a partida não confere isso na criação) ou não terminou de carregar o level (135) | **Levar à arena** primeiro; ver o log do cliente; conferir o path do level no molde |
| Jogador cai no vazio | Spawn fora do chão do level | Ajustar `z`/posição dos spawns (coordenadas locais) |
| Rastreador de missões continua na arena | `Hide Quest Tracker In Match` desligado no WBP | Ligar nos Class Defaults do `WBP_ArenaScoreboard` |
| HUD da arena não aparece | `WBP_ArenaScoreboard` fora de `/Game/Widgets/UI/Arena/` ou parent errado | Mover/renomear ou definir **Arena Scoreboard Widget Class** no GameInstance |
| Tela de morte aparece na arena | Módulo UE não recompilado | Rebuild do `UmbraEternumUE` |
| "Conjurando habilidade" preso e skills não saem ao reentrar na arena | Fim da conjuração era medido no tempo do mundo, que zera a cada troca de mapa | Corrigido (relógio da plataforma); recompilar o UE |
| Painel de grupo vazio ou com o grupo real na partida | Módulo UE não recompilado ou o 153 ainda não chegou | Recompilar; o painel troca no primeiro 153 |
| K/D/A não aparece | `WBP_ArenaRoster` não criado ou com parent errado | Criar conforme §2.1 ou definir **Arena Roster Widget Class** no GameInstance |
| Aviso de abate não aparece | `Text_ArenaKillBanner`/`Text_ArenaKillDetail` fora do WBP, módulo UE sem recompilar ou zone antiga (sem 155) | Conferir os binds (§2); recompilar UE; reiniciar a zone de arena |
| Renasce sem proteção | `respawn_protect_seconds` = 0, SQL não rodou ou modo Rodadas (só vale no Pontos) | Rodar o SQL; ajustar em **Arena → Modos**; o log da zone não avisa quando a coluna falta |
| Bots caindo em loop na contagem | Zone antiga (o bot só encostava no chão durante a luta) | Recompilar e reiniciar `zone_server` |
| Ícones de recarga continuam após a rodada | Regra "Zerar recargas a cada rodada" desligada | Esperado; ligar a regra se quiser |

---

## 9) Referência de código

- **Servidor:** `src/zone/ArenaRules.hpp`, `src/zone/ArenaService.{hpp,cpp}`, `src/zone/InstanceManager.{hpp,cpp}` (`createArenaCopy`, `placeInArenaCopy`), `src/zone/CombatCoreEngine.{hpp,cpp}`, `src/zone/MovementProtocol.hpp` (153/154), `src/zone/MovementServer.hpp` (`serverRespawnPlayer`), `src/zone/ZoneServer.{hpp,cpp}`, `src/admin/ServiceAdminRegister.cpp`.
- **Testes:** `tests/test_arena_rules.cpp` (`ArenaRulesTests`).
- **SQL:** `www/umbra_api/scripts/create_arena.sql`, `add_instance_templates_arena.sql`.
- **PHP:** `api/admin/arena_admin_helpers.php`, `get_arena_settings.php`, `save_arena_settings.php`, `list_arena_matches.php`, `*_instance_template.php`.
- **Manager:** `ViewModels/MainViewModel.Arena.cs`, `Views/Admin/ArenaView.xaml`, `Models/ArenaModeSettingsRow.cs`, `Models/ArenaMatchRow.cs`, `MainViewModel.Instances.cs`, `Views/InstancesEditorView.xaml`.
- **UE:** `Data/UmbraArenaTypes.h`, `Core/UmbraGameInstanceArena.cpp`, `UI/UmbraArenaScoreboardWidget.*`, `UI/UmbraArenaResultWidget.*`, `Network/NetMovementClient.cpp` (forward 153/154).
