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
| `WBP_ArenaResult` (novo) | `/Game/Widgets/UI/Arena/WBP_ArenaResult` | `UmbraArenaResultWidget` |

---

## 1) Editor — mapa da partida `Lvl_Arena_Ring01`

É um level de **instância** (como em `GUIA_INSTANCIAS_UE561.md` §1), carregado dentro do `Lvl_Arena_Hub`.

1. **File → New Level → Empty Level**. Salvar como `/Game/Maps/Arena/Lvl_Arena_Ring01`.
2. Chão em (0, 0, 0): um **Cube** escala 80×80×0,2 (8000×8000 uu, 80×80 m), com o topo em Z = 0. Paredes a ±4020 (escala 80,8×0,4×3 / 0,4×80×3), 4 pilares 3×3×4 em (±1200, ±1200) e `NavMeshBoundsVolume` com escala 2×2×1 (cobre ±4200). Depois de mudar o tamanho: **Build → Build Paths** (ou **P** para conferir), `Umbra.Nav.Export` e `reload_navmesh` na zone de arena.
3. Paredes ou pilares, se quiser (servem de cobertura; anote o centro e o raio de cada um para `obstacles_json` da etapa D).
4. **Não** adicionar Player Start, GameMode (World Settings → GameMode Override = **None**), Directional Light, Sky Atmosphere, Sky Light nem Height Fog: o `Lvl_Arena_Hub` já tem.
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
      Horizontal Box       → HB_ArenaRoster (abaixo do placar)
        Vertical Box       → Box_ArenaAllies
        Vertical Box       → Box_ArenaEnemies
  Text_ArenaCountdown      (centro da tela, fonte grande)
  Text_ArenaSelf           (abaixo do centro)
```

3. Renomear cada widget **exatamente** como na tabela e marcar **Is Variable**.
4. `Text_ArenaCountdown` e `Text_ArenaSelf`: **Visibility = Collapsed** (o C++ mostra quando precisa).
5. Nas `Box_ArenaAllies`/`Box_ArenaEnemies` **não** coloque filhos: as linhas são montadas em C++.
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
| `Box_ArenaAllies` | `VerticalBox` (qualquer painel) | Não | Uma linha por aliado: nome, (morto)/(saiu), K/D/A |
| `Box_ArenaEnemies` | `VerticalBox` (qualquer painel) | Não | Uma linha por inimigo |

**Class Defaults** (opcional): `Roster Font Size` (12), `Roster Name Max Chars` (14), `Roster Column Gap` (24), `Hide Quest Tracker In Match` (ligado), `Ally Color`, `Enemy Color`, `Dead Color`.

**Layout compacto (já aplicado no WBP via MCP):** os dois painéis ficam lado a lado no `HB_ArenaRoster`, dentro da moldura do topo. O C++ cuida do resto:
- centraliza o `HB_ArenaRoster`;
- separa as colunas;
- encosta os nomes dos aliados no centro pela direita e os dos inimigos pela esquerda;
- corta nome longo com "…".

Enquanto o placar está na tela, o rastreador de missões do HUD (`UUmbraQuestHudTrackerWidget`) fica escondido e volta ao sair da arena.

## 3) Designer — `WBP_ArenaResult`

1. Mesmo caminho → **Parent Class** = `UmbraArenaResultWidget` → nome `WBP_ArenaResult`.
2. Hierarquia sugerida: um **Border** central com uma **Vertical Box** contendo os textos abaixo e o botão.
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
| Menu de contexto | `UI/UmbraPlayerHudWidget.cpp` | Não abre na partida nem sobre jogador inimigo (time adversário ou oponente de duelo); o clique só seleciona o alvo |
| HUD da instância | `Core/UmbraGameInstanceInstances.cpp` | Escondido na partida (o "Sair" seria recusado) |
| Saída | `Core/UmbraGameInstanceInstances.cpp` / `UmbraGameInstance.cpp` | 135 Left ou troca de mapa limpam o estado e os widgets da arena |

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

Todos little-endian. Opcodes **151/152** ficam reservados para a fila (etapa C). Último em uso: **154**.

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
2. **Administração → Arena → Modos**: ajustar e **Salvar arena** (manda `reload_arena`).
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

---

## 8) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| "Nenhuma zone conectada é o servidor de arena" | Servidor de arena fora do AdminHub ou sem "Servidor de arena" em **Canais** | Conectar a zone no AdminHub; marcar em **Canais** e reiniciar |
| "Nenhum mapa de arena ativo para o modo" / "O mapa '...' não aceita o modo" | Molde sem "É mapa de arena", inativo, de outra zone ou sem o modo | Conferir o molde em **Instâncias** e Salvar (reload) |
| "Sem cópia livre do mapa de arena" | Todas as cópias do molde em uso | Aumentar "Cópias simultâneas" do molde ou encerrar partidas |
| "O jogador N já está numa partida" | Partida anterior ainda aberta | **Ao vivo** → **Encerrar selecionada** |
| Campos de arena somem ao salvar o molde | `add_instance_templates_arena.sql` não rodou | Rodar o SQL e salvar de novo |
| "Tabela arena_settings não existe" na aba Modos | `create_arena.sql` não rodou | Rodar o SQL |
| Partida fica em "Aguardando jogadores" e cancela | Jogador não foi levado à arena antes (a partida não confere isso na criação) ou não terminou de carregar o level (135) | **Levar à arena** primeiro; ver o log do cliente; conferir o path do level no molde |
| Jogador cai no vazio | Spawn fora do chão do level | Ajustar `z`/posição dos spawns (coordenadas locais) |
| Placar de KDA dividido nas laterais, em cima das missões | WBP antigo, com os painéis direto no Canvas | Pôr `Box_ArenaAllies`/`Box_ArenaEnemies` dentro de um Horizontal Box no `VB_ArenaTop` (árvore acima) |
| Rastreador de missões continua na arena | `Hide Quest Tracker In Match` desligado no WBP | Ligar nos Class Defaults do `WBP_ArenaScoreboard` |
| HUD da arena não aparece | `WBP_ArenaScoreboard` fora de `/Game/Widgets/UI/Arena/` ou parent errado | Mover/renomear ou definir **Arena Scoreboard Widget Class** no GameInstance |
| Tela de morte aparece na arena | Módulo UE não recompilado | Rebuild do `UmbraEternumUE` |
| Ícones de recarga continuam após a rodada | Regra "Zerar recargas a cada rodada" desligada | Esperado; ligar a regra se quiser |

---

## 9) Referência de código

- **Servidor:** `src/zone/ArenaRules.hpp`, `src/zone/ArenaService.{hpp,cpp}`, `src/zone/InstanceManager.{hpp,cpp}` (`createArenaCopy`, `placeInArenaCopy`), `src/zone/CombatCoreEngine.{hpp,cpp}`, `src/zone/MovementProtocol.hpp` (153/154), `src/zone/MovementServer.hpp` (`serverRespawnPlayer`), `src/zone/ZoneServer.{hpp,cpp}`, `src/admin/ServiceAdminRegister.cpp`.
- **Testes:** `tests/test_arena_rules.cpp` (`ArenaRulesTests`).
- **SQL:** `www/umbra_api/scripts/create_arena.sql`, `add_instance_templates_arena.sql`.
- **PHP:** `api/admin/arena_admin_helpers.php`, `get_arena_settings.php`, `save_arena_settings.php`, `list_arena_matches.php`, `*_instance_template.php`.
- **Manager:** `ViewModels/MainViewModel.Arena.cs`, `Views/Admin/ArenaView.xaml`, `Models/ArenaModeSettingsRow.cs`, `Models/ArenaMatchRow.cs`, `MainViewModel.Instances.cs`, `Views/InstancesEditorView.xaml`.
- **UE:** `Data/UmbraArenaTypes.h`, `Core/UmbraGameInstanceArena.cpp`, `UI/UmbraArenaScoreboardWidget.*`, `UI/UmbraArenaResultWidget.*`, `Network/NetMovementClient.cpp` (forward 153/154).
