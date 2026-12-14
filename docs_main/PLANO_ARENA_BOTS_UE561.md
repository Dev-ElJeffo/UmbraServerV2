# PLANO — Arena 1x1 / 3x3 / 5x5, bots por classe e arena de aposta (UE 5.6.1)

Plano de implementação, sem código ainda. Decisões tomadas com o usuário em 2026-12-13:

- **Fila:** global entre zones.
- **Vitória:** dois modos, Rodadas e Pontos, configuráveis.
- **Bots:** personagem real com perfil e opção de espelhar o nível da partida.
- **Rating:** MMR e ranking.
- **Honra:** concedida pela zone.
- **Aposta:**
  - fila por valor **e** desafio direto;
  - valor **por jogador**;
  - taxa da casa;
  - desconectar = derrota;
  - aposta não mexe no rating.

---

## 1) O que já existe e será reaproveitado

| Peça | Onde | Uso na arena |
|------|------|--------------|
| Instâncias lógicas (camadas, cópias distantes, level instance no cliente) | `src/zone/InstanceManager.*`, opcodes 134–137 | Cada partida é uma cópia de um molde de arena dentro do servidor de arena |
| Duelo (contagem, área, 1 de HP, limpeza de efeitos, `duel_results`) | `src/zone/DuelService.*`, opcodes 50–54 | Mesmas regras de limpeza; `DuelRelation` vira modelo para a relação de time |
| Ponto único de PvP | `CombatCoreEngine::canAffectPlayer` | Ganha o ramo da arena: hostil só entre times diferentes; cura e buff só no próprio time |
| Troca de canal com ticket e barreira de gravação | `src/zone/ChannelTransferService.*`, opcodes 141–146 | Base da **viagem até o servidor de arena e de volta** |
| Diretório de servidores | `game_servers` (`map_id`, `public_url`, `state`) | Descobre o servidor de arena e se ele está online |
| Pipeline de skill e ataque do player | `enqueueSkillCast`, `enqueueBasicAttack`, `CharacterStateLoader`, `player_skills` | O bot usa **o mesmo caminho** que o player |
| Player remoto no cliente | opcodes 1/2 (movimento), 4 (`PlayerInfoUpdate`), 117 (visual de equipamento) | O bot aparece no UE como um player comum, sem ator novo |
| Função de NPC (portal da instância) | `NpcManager::PortalInfo`, `getNpcPortalInfo` | Modelo para a função nova "Mestre da Arena" |
| Ouro, honra e PvP | `players.gold`, `players.honor`, `players.pvp` | Recompensas e aposta (a honra hoje não tem nenhuma fonte válida: o `update_pvp_honor.php` está em 410) |

**Não existe hoje e precisa ser criado:**

- viagem entre **mapas diferentes**: a troca de canal só troca de processo no mesmo level;
- matchmaking: `services/Matchmaking` é stub morto e será ignorado;
- jogador controlado pelo servidor.

---

## 2) Arquitetura

```
 zone A (Arraxis c1) ─┐                                      ┌─ servidor de arena (zone_server, map_id = arena)
 zone B (Arraxis c2) ─┼── MySQL: arena_queue / arena_matches ─┤   - ArenaMatchmaker (único com autoridade)
 zone C (outro mapa) ─┘    (polling 1–2 s, como os canais)     │   - ArenaService (partidas = cópias de instância)
                                                               │   - BotService + ArenaBotBrain (bots)
 cliente ──144 (url+ticket+levelPath)──► OpenLevel(arena) ──► conecta com ticket (109)
```

- **Servidor de arena:**
  - é um `zone_server` comum com `arena.host = true` no config e `map_id` próprio (ex.: 900), cadastrado em `game_servers`;
  - o level base é pequeno (`Lvl_Arena_Hub`), e cada partida carrega o mapa da arena como level instance, igual à dungeon.
- **Por que MySQL e não o World:**
  - o barramento World é a Fase 2 dos canais e ainda não existe;
  - os canais já coordenam por MySQL com polling (`PLANO_CANAIS_WORLD.md`, Fase 1);
  - a arena segue o mesmo padrão;
  - o matchmaker é **um só processo** (o servidor de arena), então não há corrida entre zones formando partidas.
- **Zone de origem:** só enfileira, mostra o estado ao jogador e faz a transferência. Toda regra da partida roda no servidor de arena.
- **Fluxo:** todo acesso a banco fica nos workers (regra da zone). O recv do WS só enfileira.

---

## 3) Fluxo completo

1. **Entrar na fila** (cliente → zone de origem, opcode **151** `Join`):
   - **Por onde:** só falando com o NPC "Mestre da Arena", e só perto dele (mesma checagem de distância do portal).
   - **Validação:**
     - nível mínimo;
     - fora de instância, duelo, troca e loja;
     - não estar morto nem em combate;
     - o servidor de arena precisa estar `online`.
   - **Em grupo:** só o líder entra, e o grupo inteiro precisa estar online. Membros em outras zones valem, porque a fila é global.
   - **Registro:** cria uma linha em `arena_queue` (uma por grupo ou solo), com modo, rating médio, valor da aposta, `origin_server_id` e os membros.
2. **Matchmaker** (servidor de arena, a cada 2 s):
   - agrupa por modo e por valor de aposta;
   - casa por rating, com janela que **abre com o tempo** (ex.: ±100 e +50 a cada 30 s);
   - monta os times A e B equilibrando o rating médio.
   - **Bots:** passados `bot_fill_after_seconds` (config por modo), preenche as vagas com bots, se o modo permitir.
3. **Partida encontrada:**
   - o matchmaker grava `arena_matches` e `arena_match_players` (status `ready_check`);
   - cada zone de origem vê isso no seu polling e manda o **152** `MatchFound` (contagem de aceite, valor da aposta).
4. **Aceite:**
   - opcode **151** `Accept`/`Decline`;
   - recusa ou tempo esgotado devolve os outros à fila com prioridade e dá ao recusador uma penalidade de fila configurável.
5. **Todos aceitaram:**
   - **na aposta:** o matchmaker debita o ouro de todos numa transação (§6); se alguém não tiver o ouro, a partida cancela e os demais voltam à fila;
   - a zone de origem transfere cada jogador:
     - o motivo novo `ChannelSwitchReason::Arena` permite outro `map_id`, só para o servidor de arena e só com uma partida válida;
     - o **144** ganha o campo trailing `levelPath`;
     - o ponto de retorno (servidor e posição) fica em `arena_match_players`.
6. **Cliente:**
   - com `levelPath` diferente do level atual, faz `OpenLevel` e reconecta com o ticket;
   - a zone de arena coloca o jogador na cópia da partida, no spawn do time (135 com a origem da cópia).
7. **Partida:** fases `Aguardando` → `Preparação` → `Contagem` → `Luta` → (`Fim de rodada` → ...) → `Resultado`, transmitidas no **153**.
8. **Fim:**
   - o 154 vai para cada jogador, com rating, honra e ouro;
   - depois de `result_screen_seconds`, o servidor de arena transfere cada um de volta ao `origin_server_id` (com o `levelPath` do mundo), na posição de onde saiu.
9. **Queda ou crash:**
   - **jogador cai:** no modo Rodadas fica morto até o fim; no modo Pontos, depois de `reconnect_grace_seconds`, conta como desistência. Na aposta, **desconectar = derrota** (o time inteiro fora = o outro time vence).
   - **ao relogar:** se `current_zone` = arena e a partida dele já acabou (ou não existe), a presença o põe no **ponto de retorno**, e não na arena.
   - **o servidor de arena cai:** ao subir de novo, as partidas `running` viram `aborted`, a aposta é **devolvida** e ninguém ganha rating.

---

## 4) Regras da partida (configuráveis por modo no Manager)

| Campo | Rodadas | Pontos |
|------|---------|--------|
| `win_mode` | `rounds` | `points` |
| Nível mínimo | `min_level` (padrão 20) | Idem |
| Rodadas para vencer | `rounds_to_win` (melhor de 2N−1) | — |
| Tempo da rodada / partida | `round_time_seconds` | `match_time_seconds` |
| Pontos | — | `points_per_kill`, `points_per_assist`, `score_to_win` |
| Morte | Fica fora até a rodada acabar (câmera em aliado) | Respawn no spawn do time após `respawn_seconds` |
| Tempo esgotado | Vence a rodada quem tiver mais % de HP somado (`timeout_rule`: `hp_percent` ou `draw`) | Maior placar vence; empate = `draw` ou morte súbita (`sudden_death_seconds`) |
| Início de rodada/partida | HP/MP cheios, cooldowns zerados, DOTs/buffs limpos (`reset_cooldowns_each_round`) | Idem no início; respawn volta com HP/MP cheios |
| Preparação | `prep_seconds`: buffs liberados, dano bloqueado; sair do raio do spawn devolve ao spawn | Idem |
| Contagem | `countdown_seconds` | Idem |
| Penalidade | Morte na arena **não** dá perda de EXP nem de durabilidade | Idem |

**Times e alvo:**

- **No combate:** `canAffectPlayer` pergunta ao `ArenaService` a relação `Aliado`/`Inimigo`/`Fora`.
  - Inimigo: só ação hostil.
  - Aliado: só cura e buff.
  - Fora (preparação ou outra partida): nada.
- **Contagem de kill e assist:**
  - o golpe letal dá o kill;
  - dano nos últimos 10 s dá assist.

**Rating e recompensas:**

- **Rating:** Elo por modo e temporada (`k_factor`, rating inicial). O time usa a média. Aposta não mexe no rating.
- **Partida com bot:** o rating só muda se `rating_with_bots = 1` (padrão 0, contra farm).
- **Honra:** `honor_win`, `honor_loss`, `honor_per_kill` e um teto diário (`honor_daily_cap`). Concedida pelo servidor de arena, nunca pelo cliente.
- **Recompensa opcional:** ouro, EXP e itens por vitória e derrota (`reward_*`), com multiplicador menor quando há bot.

---

## 5) Bots

### 5.1 O bot é um personagem real

- **Conta de sistema:** cada bot é uma linha em `players`, numa conta de sistema (`accounts.is_system = 1`, sem login), com `players.is_bot = 1`.
- **Mesmos status do jogador:**
  - o `CharacterStateLoader` carrega classe, nível, atributos e **equipamento** exatamente como para um jogador;
  - o rank das skills vem de `player_skills`.
- **Perfil** (`arena_bot_profiles`, Manager):
  - classe e padrão de nome;
  - modo de nível: `fixed` (nível X) ou `mirror` (média da partida ± `level_offset`);
  - **kit por faixa de nível** (`arena_bot_kits`): item e refino por slot;
  - rank das skills por faixa;
  - **prioridade de skills** e condições (§5.3);
  - dificuldade (§5.4).
- **Pool:** 10 bots por classe. O botão **Gerar bots** no Manager cria mais personagens por perfil, para partidas simultâneas. Antes da partida, o `BotService` aplica nível, kit e ranks do perfil no banco (worker) e aquece o `CharacterStateLoader`.

### 5.2 Como o bot existe na zone

- **Player virtual:** entra no `players_` do `MovementServer` como um player **sem cliente** (cid 0), na camada da partida. O servidor gera:
  - o 4 (nome, título "[BOT]" se `show_bot_tag`, classe, cabelo e cabeça);
  - o **117** com os paths de visual do kit, resolvidos no servidor a partir do `item_templates` (hoje é o cliente que manda o 117 dele);
  - o movimento (1/2) a 10 Hz, com velocidade para a animação.
- **Ações:** chama `combat->enqueueSkillCast(botId, payload)` e `enqueueBasicAttack`, o **mesmo** caminho do jogador. Cooldown, mana, alcance, cast time, CC, skill shot (aim 0–7), dash e projéteis valem igual.
- **CC e deslocamento:**
  - antes de mover, o bot consulta `canPlayerMove` e `getPlayerMovementSpeedPercent`;
  - knockback, pull, dash e leap (147) atualizam a posição do bot no servidor.
- **Exceções:** o bot fica fora de presença, autosave, troca de canal, ExpZones, quests, loot, companheiros e da lista de online do Manager (aparece com marcação). Um `isBot(playerId)` em poucos ganchos cobre isso.
- **Limitação aceita (sem navmesh no servidor):**
  - a arena precisa ter piso plano (`floor_z` do molde) e obstáculos simples (círculos em `obstacles_json`) para o bot desviar;
  - não há checagem de linha de visão na v1.

### 5.3 Cérebro (`ArenaBotBrain`, tick 10 Hz no servidor de arena)

1. **Percepção:**
   - inimigos e aliados da partida, com posição, HP%, se está conjurando e telegraphs ativos;
   - forma travada do 97 e projéteis do 148, que o servidor já conhece.
2. **Alvo**, por `target_policy`: `nearest`, `lowest_hp`, `healer_first` ou `threat` (quem mais causou dano a ele). Troca de alvo com histerese.
3. **Papel**, deduzido das skills e sobrescrevível no perfil:
   - `melee` (alcance da básica);
   - `ranged`, que mantém `preferred_range` e faz kite;
   - `support`, que prioriza `HEAL`/`HOT`/`SHIELD` em aliado abaixo de `heal_ally_below_pct`.
4. **Escolha de skill:** percorre a lista de prioridade e usa a primeira pronta cujas condições batem:
   - `target_hp_below`, `self_hp_below`, `ally_hp_below`;
   - `enemies_in_radius >= N`;
   - `target_casting` (para `INTERRUPT`/`STUN`/`SILENCE`);
   - `range_ok`;
   - `not_if_target_has_buff`.

   Sem lista configurada, gera uma automática pelos efeitos (`EffectType`): CC em quem conjura, cura no aliado ferido, dano pelo maior coeficiente, com a básica como fallback.
5. **Mira** (skill shot):
   - prevê a posição do alvo pela velocidade (tempo do projétil ou cast time);
   - erro gaussiano `aim_error_deg` e `aim_error_uu`.
6. **Esquiva:**
   - ao ver um telegraph que cobre o bot, usa o dash (149) com `dodge_chance`;
   - o dash é limitado pelo cooldown real.
7. **Reação:** `reaction_ms` entre perceber e agir, com ±30% de variação para não parecer robô.

### 5.4 Dificuldade (sliders no Manager, por perfil)

| Campo | Fácil | Normal | Difícil |
|------|------|--------|---------|
| `reaction_ms` | 700 | 400 | 200 |
| `aim_error_deg` | 18 | 9 | 3 |
| `dodge_chance` | 0,1 | 0,35 | 0,7 |
| `skill_usage_rate` | 0,5 | 0,8 | 1,0 |
| `focus_discipline` (não trocar de alvo à toa) | 0,3 | 0,6 | 0,9 |

Esses três níveis são só predefinições: todos os campos continuam editáveis.

**Uso dos bots:**

- preencher a fila depois de X segundos;
- **treino** (1x1 ou time contra bots, sem rating e sem honra), pelo NPC da arena;
- partida de teste pelo Manager.

---

## 6) Arena de aposta

- **Quem pode apostar:** só com `wager_enabled` e acima do nível mínimo de aposta (`wager_min_level`, padrão 30). O líder do grupo (ou o solo no 1x1) liga **Aposta** e escolhe o valor **por jogador**, entre `wager_min` e `wager_max` (ambos `BIGINT UNSIGNED`, editáveis no Manager, padrão 1.000 e 1.000.000.000).
- **Valores grandes:** valor, pote, taxa e prêmio são 64 bits em tudo. O cliente mostra o valor abreviado (`1,5kk`, `2kkk`) e o número cheio no tooltip.
- **Fila por valor:** só casa times do mesmo modo **e** do mesmo valor. O 152 `MatchFound` mostra o valor e o pote, e cada jogador confirma.
- **Desafio direto:**
  - o líder desafia o líder de outro grupo pelo nome (151 `Challenge`), com modo e valor;
  - o desafio vale entre zones, por `arena_challenges` e polling;
  - o outro recebe o 152 `ChallengeReceived` e aceita ou recusa;
  - os dois grupos precisam ter o tamanho do modo.
- **Garantia (escrow):** no aceite de todos, o servidor de arena faz uma transação:
  - `UPDATE players SET gold = gold - ? WHERE id = ? AND gold >= ?` para cada um, mais a linha em `arena_wagers` (`escrowed`);
  - se qualquer débito falhar, faz rollback, cancela a partida e mostra o motivo ("ouro insuficiente: Fulano").
- **Pagamento:**
  - o pote soma os valores de todos;
  - a taxa da casa (`wager_tax_pct`) sai do pote;
  - o resto vai **dividido igualmente** entre os jogadores do time vencedor que estavam conectados no fim (quem caiu e não voltou a tempo perde a parte dele), e o resto da divisão inteira fica na taxa;
  - **empate:** devolve tudo, sem taxa.
- **Desconectar = derrota:** o time inteiro fora encerra a partida a favor do outro.
- **Sem rating.** Honra conforme o modo (configurável à parte: `wager_honor_mult`).
- **Bots na aposta:** controlados por `wager_allow_bots` (padrão 0). Se ligado, o bot não aposta e não recebe; o pote é só dos jogadores reais.
- **Crash e cancelamento:** `escrowed` sem conclusão é devolvido (ao subir o servidor de arena e numa varredura periódica). Tudo fica registrado em `arena_wagers` (auditoria no Manager).

---

## 7) Protocolo (zone WS)

Último opcode em uso: **150**. Novos: **151–154**, mais um campo trailing no **144**.

| Opcode | Direção | Conteúdo |
|--------|---------|----------|
| **151** `ArenaQueueRequest` | C→S | `[action:1]` (1 Join, 2 Leave, 3 Accept, 4 Decline, 5 Challenge, 6 ChallengeRespond, 7 Training) `[npcInstanceId:4]` (Mestre da Arena) `[mode:1]` (1/3/5) `[wagerPerPlayer:u64]` `[name:u16+utf8]` (desafio) `[value:1]` (aceita/recusa) |
| **152** `ArenaQueueState` | S→dono | `[state:1]` (0 fora, 1 na fila, 2 partida encontrada, 3 cancelada, 4 desafio recebido, 5 transferindo) `[mode:1]` `[elapsedS:u16]` `[readySecondsLeft:1]` `[accepted:1][total:1]` `[wager:u64][pot:u64]` `[reason/nome:u16+utf8]` |
| **153** `ArenaMatchState` | S→camada | `[matchId:4][mode:1][winMode:1][phase:1][phaseMsLeft:u32][round:1][roundsToWin:1][scoreA:u16][scoreB:u16][scoreToWin:u16][count:1]` + por jogador `[playerId:4][team:1][classId:1][isBot:1][alive:1][kills:u16][deaths:u16][assists:u16]` |
| **154** `ArenaMatchResult` | S→cada um | `[matchId:4][winnerTeam:1 (0 empate)][yourTeam:1][reason:1][ratingBefore:u16][ratingAfter:u16][honor:i32][gold:i64][wager:1]` |
| **144** (trailing) | S→dono | `[levelPath:u16+utf8]`: vazio = mesmo level (comportamento atual) |

- **Encode/decode:** em `MovementProtocol.hpp`, com decoders tolerantes a frame antigo.
- **No UE:** forward dos 152–154 no `NetMovementClient.cpp` e handlers no GameInstance.

---

## 8) Dados (SQL idempotente em `www/umbra_api/scripts/`)

| Script | Conteúdo |
|--------|----------|
| `create_arena.sql` | `arena_settings` (linha por modo: 1/3/5, regras do §4, nível mínimo, bots, rating, honra, recompensas, aposta), `arena_seasons`, `arena_ratings` (player, modo, temporada, rating, vitórias, derrotas), `arena_queue`, `arena_matches`, `arena_match_players` (time, bot, K/D/A, rating antes/depois, retorno: servidor e posição), `arena_challenges`, `arena_wagers` |
| `create_arena_bots.sql` | `arena_bot_profiles`, `arena_bot_kits`, `arena_bot_skill_rules`, `arena_bots` (pool: profile → player_id) |
| `add_instance_templates_arena.sql` | `instance_templates.is_arena`, `team_a_spawns_json`, `team_b_spawns_json`, `spawn_radius`, `floor_z`, `obstacles_json`, `arena_modes` (quais modos usam o mapa) |
| `add_npc_arena_master.sql` | Função de NPC "Mestre da Arena" no template/instância (mesmo padrão do portal) |
| `add_players_is_bot.sql` | `players.is_bot`, `accounts.is_system` |
| `add_game_servers_arena.sql` | `game_servers.level_path` (para o 144 `levelPath`) e `is_arena_host` |

---

## 9) Servidor C++ (arquivos)

| Arquivo | O que muda |
|---------|-----------|
| `src/zone/ArenaQueueClient.{hpp,cpp}` (novo) | **Zone de origem:** 151 → validação (NPC perto) e `arena_queue`. Polling de 1 s dos seus jogadores (152). Aceite. Pedido de transferência |
| `src/zone/ArenaMatchmaker.{hpp,cpp}` (novo) | **Servidor de arena:** formação de partidas, janela de rating, preenchimento com bots, desafios, escrow |
| `src/zone/ArenaService.{hpp,cpp}` (novo) | **Servidor de arena:** partidas (cópia de instância), fases, rodadas e pontos, morte e respawn, K/D/A, 153/154, rating, honra, pagamento, retorno |
| `src/zone/ArenaRules.hpp` (novo, puro) | Elo, janela de rating, divisão do pote, desempate, relação de time (testado em `tests/test_arena_rules.cpp`) |
| `src/zone/BotService.{hpp,cpp}` (novo) | Pool, aplicação do perfil (nível, kit, ranks), player virtual no `MovementServer`, visual do 117 pelo servidor |
| `src/zone/ArenaBotBrain.{hpp,cpp}` (novo) | IA do §5.3 (parte pura testável em `tests/test_arena_bot_brain.cpp`: escolha de skill, mira com predição, esquiva) |
| `src/zone/ChannelTransferService.*` | `ChannelSwitchReason::Arena`, transferência entre `map_id` (só para o host de arena, ou de volta ao `origin_server_id`), `levelPath` no 144, retorno ao relogar |
| `src/zone/InstanceManager.*` | `createArenaCopy(templateId, ...)`: cópia sem sala e sem portal, spawns por time, fechamento pelo `ArenaService` |
| `src/zone/NpcManager.*` | Função "Mestre da Arena" (como `PortalInfo`) |
| `src/zone/CombatCoreEngine.*` | Ramo da arena no `canAffectPlayer`; gancho de morte de player → `ArenaService`; sem perda de EXP na arena; reset de cooldown e HP/MP por rodada |
| `src/zone/MovementServer.hpp` | Player virtual (sem cid); branch do 151; filtro `isBot` nos ganchos citados |
| `src/zone/MovementProtocol.hpp` | 151–154 e trailing do 144 |
| `src/zone/ZoneServer.*`, `main_zone.cpp` | Liga os serviços conforme `arena.host` |
| `src/admin/ServiceAdminRegister.cpp` | `reload_arena`, `list_arena_matches`, `end_arena_match`, `arena_queue_status`, `arena_test_match` (Manager cria partida de teste com IDs e bots) |

---

## 10) PHP (`www/umbra_api/api/admin/` e `api/arena/`)

- **Admin:**
  - `get_arena_settings.php` / `save_arena_settings.php`;
  - `list_arena_bot_profiles.php` / `save_arena_bot_profile.php` / `generate_arena_bots.php`;
  - `list_arena_matches.php` (histórico);
  - `list_arena_wagers.php`;
  - `list_arena_ratings.php` (ranking);
  - `save_arena_season.php`.
- **Jogador** (só leitura, JWT): `api/arena/get_ranking.php`, `get_my_arena_stats.php`.
- **Regras:** nada que dê honra, ouro ou rating pelo cliente. Seguem as regras de sempre: prepared statements, `requireAdminAuth`, `auditAdminWrite`.
- **Ajuste no fluxo existente:** os personagens bot ficam fora das listas de personagens, do ranking geral e da busca de players.

---

## 11) Manager (aba nova **Arena**)

| Sub-aba | Conteúdo |
|---------|----------|
| **Modos** | Um cartão por 1x1/3x3/5x5 com todos os campos do §4 (inclusive o nível mínimo), bots (permitir, preencher após X s, rating com bots), honra, recompensas |
| **Mapas** | Lista de `instance_templates` com `is_arena`; spawns dos times (lista de pontos), raio, `floor_z`, obstáculos, modos aceitos |
| **Bots** | Perfis por classe: nível (fixo/espelho e offset), kit por faixa (seletor de item com busca), ranks de skill, **lista de prioridade de skills com condições**, sliders de dificuldade com predefinições Fácil/Normal/Difícil; botão **Gerar bots** |
| **Aposta** | Ligado, nível mínimo, valor mínimo e máximo, taxa %, honra na aposta, bots na aposta; tabela de `arena_wagers` (auditoria) |
| **Temporadas e ranking** | Temporada atual, início e fim, reset suave do rating; ranking por modo |
| **Partidas** | Ao vivo (admin TCP: fase, placar, jogadores, **Encerrar**); histórico; **Partida de teste** (escolher players e bots) |
| **NPC** (aba NPC existente) | Função "Mestre da Arena" no template, ao lado do portal |

Depois do save, chama `reload_arena` pelo helper único `ReloadZonesAfterEditAsync`.

---

## 12) Cliente UE

| Peça | O que faz |
|------|-----------|
| `UmbraGameInstanceArena.cpp` (novo) | Handlers 152–154, cache do estado, delegates (`OnArenaQueueChanged`, `OnArenaMatchStateChanged`, `OnArenaMatchResult`) |
| Transferência com `levelPath` | No 144 com `levelPath` diferente do level atual: guarda url e ticket, faz `OpenLevel` e conecta com o ticket no `BeginPlay` do novo level (mesmo caminho do login). Na volta, faz o inverso |
| Interação com o NPC | Clicar no "Mestre da Arena" abre a janela da arena (mesmo fluxo de interação do portal) |
| `UUmbraArenaQueueWidget` | Modo, solo ou grupo, Treino, Aposta (valor), Desafiar (nome), tempo na fila |
| `UUmbraArenaReadyCheckWidget` | Partida encontrada: aceitar ou recusar, contagem, aceitos x/N, valor e pote |
| `UUmbraArenaScoreboardWidget` (HUD) | Tempo da fase, rodada, placar, lista dos dois times (classe, vivo, K/D/A, marca de bot) |
| `UUmbraArenaResultWidget` | Vitória, derrota ou empate, rating antes → depois, honra, ouro |
| Nameplates por time | Aliado azul e inimigo vermelho, pelo roster do 153 (componente de seleção e nameplate existentes) |
| Espectador (modo Rodadas) | Morto na rodada: a câmera segue um aliado vivo (troca com clique) |

Tudo em C++, com WBPs só de layout e `BindWidgetOptional`, conforme o guia.

---

## 13) Etapas de entrega (cada uma com QA própria)

| Etapa | Entrega | QA com números |
|-------|---------|----------------|
| **A. Viagem até a arena** | Servidor de arena dedicado, `levelPath` no 144, `OpenLevel` + ticket, retorno ao ponto de origem, recuperação ao relogar | Comando GM leva o player à arena e de volta 10 vezes sem perder item, ouro ou posição (±1 m) |
| **B. Partida** | `ArenaService`, molde de arena, times, Rodadas e Pontos, morte e respawn, 153/154, partida de teste pelo Manager | 1x1 e 3x3 entre players reais; placar, tempo e desempate conferidos |
| **C. Fila global e rating** | NPC Mestre da Arena, `arena_queue`, matchmaker, ready check, penalidade, Elo, temporadas, honra, ranking | 2 zones, 6 players: partida forma em ≤ 4 s; rating ±K/2 no 1x1 de mesmo rating |
| **D. Bots** | Personagens bot, player virtual, cérebro, perfis no Manager, preenchimento e treino | Bot de cada uma das 6 classes usa ≥ 80% das skills da lista em 3 min; mesmo dano que um player de mesmo nível e kit (±7% de variação) |
| **E. Aposta** | Fila por valor, desafio direto, escrow, taxa, pagamento, devolução | Soma do ouro antes = depois + taxa em 20 partidas; crash no meio devolve 100% |
| **F. Polimento** | Nameplates por time, espectador, guia `GUIA_ARENA_UE561.md` | PIE com 2 clients + bots |

Ordem: A → B → C → D → E → F. A **D** depende só da B, então pode vir antes da C se você quiser testar contra bots mais cedo.

---

## 14) Riscos e decisões

| Risco | Mitigação |
|-------|-----------|
| Viagem entre mapas é infra nova (troca de level + ticket) | Etapa A isolada, com QA de exploits do plano de canais (C04/C05/C18) |
| Servidor de arena fora do ar | O NPC recusa a fila ("Arena indisponível") pelo `game_servers.state` |
| Bot sem navmesh | Mapas de arena planos e obstáculos em círculo; documentado no guia do mapa |
| Player virtual esbarrar em código que supõe cliente | `isBot` nos ganchos listados no §5.2 e teste de regressão de presença e autosave |
| Farm de ouro e honra | Aposta sem rating, `honor_daily_cap`, bots fora da aposta por padrão, rating com bot desligado por padrão |
| Conluio na aposta (mesmo dono nos dois times) | Fora do escopo v1; o registro em `arena_wagers` permite auditar por conta e IP |

**Decisões (fechadas em 2026-12-13):**

1. Nível mínimo para a arena e para a aposta: configurável no Manager (padrão **20** e **30**).
2. Partida com bot não conta rating por padrão (`rating_with_bots = 0`, configurável).
3. Bots fora da aposta por padrão (`wager_allow_bots = 0`, configurável).
4. Taxa da casa e mínimo/máximo da aposta: **configuráveis** no Manager, sem teto fixo no código. Padrão: 5%, mínimo **1.000**, máximo **1.000.000.000** (1kkk) por jogador. O teto técnico é o do `players.gold` (`BIGINT UNSIGNED`). Por isso valor, pote e ouro são **64 bits** no banco, no C++ e no protocolo; a soma do pote é checada contra overflow.
5. Pool de **10 bots por classe** (o botão **Gerar bots** cria mais).
6. Entrada na fila **só pelo NPC** "Mestre da Arena" (função de NPC nova, como o portal da instância). Sem atalho no menu.
