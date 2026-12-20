# GUIA — Bots da arena (UE 5.6.1)

Etapa **D** do `docs_main/PLANO_ARENA_BOTS_UE561.md`.

O bot é um **personagem de verdade**: uma linha em `players` com `is_bot = 1`, numa conta de sistema. Ele tem classe, nível, atributos, equipamento e ranks de skill gravados no banco, como um jogador. Por isso o dano, a defesa e as skills dele seguem exatamente as mesmas fórmulas.

Na zone, o bot entra como **player sem conexão** (cid virtual). A arena, o combate e o movimento tratam o bot pelo mesmo caminho do jogador.

Na D1–D3 o cliente UE não muda nada: o bot chega pelos opcodes de sempre. A D4 só acrescenta o pedido de treino (151 ação 7) e o botão `Btn_ArenaQueueTraining` no `WBP_ArenaQueue`.

| Opcode | Conteúdo para o bot |
|--------|---------------------|
| **4** | Nome e título **"[BOT]"** |
| **117** | Visual do kit, montado no servidor |
| **1/2** | Posição |
| **153** | `isBot = 1` no roster |

## Estado das subetapas

| Sub | Entrega | Estado |
|-----|---------|--------|
| **D1** | Banco, pool de bots, perfil aplicado no banco, bot entra na partida **parado** (visual, "[BOT]", toma dano e morre), partida de teste com bots pelo admin | **feito** |
| **D2** | Cérebro: alvo, alcance, kite, escolha de skill, mira com predição, dash de esquiva, tempo de reação (anda pela navmesh) | **feito** |
| **D3** | Manager → Arena → **Bots**: perfis, kit por faixa, prioridade de skills, Fácil/Normal/Difícil, **Gerar bots**; campos de bot nos cards dos modos; bots na partida de teste | **feito** |
| **D4** | Fila completa com bots depois de X s, treino (151 ação 7) e `Btn_ArenaQueueTraining` no `WBP_ArenaQueue` | **feito** |

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `accounts.is_system` | só SQL | Conta de sistema `umbra_bots`. Senha inválida e banida: ninguém entra por ela |
| `players.is_bot` | só SQL | Marca o personagem como bot |
| `arena_bot_profiles` | Manager → Arena → Bots (D3) | Perfil: classe, nível (`mirror`/`fixed` + `level_offset`), peso dos atributos, dificuldade, papel |
| `arena_bot_kits` | Manager (D3) | Item e refino por **faixa de nível**. O slot é o `equipment_slot` do item; se duas faixas cobrem o nível, vence a de `level_min` maior |
| `arena_bot_skill_rules` | Manager (D3) | Lista de skills e prioridade. **Vazia** = todas as skills da classe com rank automático pelo nível |
| `arena_bots` | Gerar bots (D3) | Pool: personagem → perfil |
| `arena_settings.bots_enabled` | Manager → Arena (D3) | Bots podem entrar no modo |
| `arena_settings.bots_fill_after_seconds` | Manager → Arena (D3) | Fila sem par vira partida com bots depois desse tempo (0 = nunca) |
| `arena_settings.rating_with_bots` | Manager → Arena (D3) | Partida da fila com bots mexe no rating e dá honra. Padrão **0** (sem rating e sem honra) |
| `arena_settings.show_bot_tag` | Manager → Arena (D3) | Título **[BOT]** no nameplate (padrão 1) |
| `arena_settings.training_enabled` | Manager → Arena (D3) | Libera o treino no Mestre da Arena |
| `arena_queue.is_training` | só SQL (D4) | Marca a entrada de treino (`add_arena_queue_is_training.sql`) |

SQL (depois de `create_arena.sql` e `create_arena_queue.sql`):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\create_arena_bots.sql
```

O script é idempotente: rodar de novo não duplica nada. Ele cria a conta `umbra_bots`, um perfil **"<Classe> Normal"** por classe e **10 bots por classe** (`BotBarbarian01`…`BotMartial10`), com a última linha mostrando o total do pool (60 com 6 classes).

**Peso dos atributos padrão** (o atributo principal leva 60, VIT 30 e LUCK 10):

| Classe | Atributo principal |
|--------|--------------------|
| Barbarian, Templar | STR |
| DarkMage, Alchemist | INT |
| Assassin, Martial | DEX |

---

## 0) Pré-requisitos

1. SQL acima aplicado.
2. `zone_server` recompilado e **reiniciado** no servidor de arena (o pool é lido na subida e no `reload_arena`).
3. Um molde de arena ativo (etapa B, `GUIA_ARENA_UE561.md`).

Nada de Editor UE nem de compilar o cliente nesta etapa.

---

## 1) Como a D1 funciona

### 1.1 Perfil aplicado antes da partida

Ao reservar um bot, o `BotService` grava no banco, numa **transação só**:

| O quê | Regra |
|-------|-------|
| Nível | `bot_level` do pedido > 0; senão o perfil: `fixed_level`, ou `mirror` = média dos jogadores humanos da partida + `level_offset` (sem humanos = `fixed_level`). Limitado ao maior nível de `player_levels` |
| Experiência | `exp_required` do nível (a barra de EXP fica coerente) |
| Atributos | Soma de `stat_points_gained` dos níveis 2…N (o que um jogador do mesmo nível teria), dividida pelo peso do perfil. As sobras vão para o maior resto; a soma é sempre exata |
| Kit | O inventário do bot é apagado e o kit da faixa entra **equipado**, com `refinement_level` e o bônus de atributos do refino (mesma conta do refino de um jogador) |
| Skills | `player_skills` do bot é refeito: rank = 1 no `required_level`, +1 a cada `rank_level_step` níveis, até `max_rank`. Uma regra com `skill_rank > 0` fixa o rank |

Depois disso, o cache do combate é invalidado. O bot entra na zone com o estado novo, e o **117** é montado do que ficou equipado, pela mesma regra do PHP `aggregate_player_equipped_visual`:

- `by_class` vence `default`, que vence o `skeletal_mesh_path` legado;
- por slot visual, vence o item do próprio slot; no empate, a maior ordem de slot;
- no máximo 6 peças por slot;
- `hide_hair` e `hide_body_slots` são respeitados.

**Refino do kit:** vale por completo, com visual, atributos e HP/MP %. Até dezembro de 2026 ele dava só o visual.

### 1.2 Bot na zone

- **Entrada:** entra fora do mundo visível (camada 0, ponto distante). No próximo tick, a arena leva o bot ao spawn do time na cópia, como faz com o jogador.
- **Envio de rede:** tudo que seria enviado ao bot é descartado (o cid virtual não tem conexão).
- **Exceções:**
  - fica fora da trava de presença, do autosave (o servidor de arena já não grava) e da contagem de online do heartbeat;
  - o 153/154 não é enviado ao bot.
- **Fim da partida:** a cópia fecha, o bot sai da zone (PlayerDisconnected para quem está na camada) e volta ao pool. Uma partida cancelada também devolve os bots.
- **Morte e rodadas:** o bot toma dano, morre e conta no placar. Na Prep e nas rodadas ele é revivido pela arena, como o jogador.

---

## 1.3) Cérebro (D2)

`ArenaBotBrain` roda a **10 Hz** no tick da zone e só age em partida que tem bot. Na **Prep** e na **contagem** o bot fica no spawn olhando o inimigo mais perto; na **luta** (e na morte súbita), a cada tick:

| Passo | O que faz | Campos do perfil |
|-------|-----------|------------------|
| 1. Percepção | Inimigos e aliados da partida: posição, velocidade (suavizada), HP%, se estão conjurando; telegraphs (forma travada do 97 e do 148) | — |
| 2. Esquiva | Se o bot está dentro da forma de um golpe inimigo: sorteia **uma vez por golpe**; se passar e o dash estiver pronto (cooldown real do 149), dá o dash **perpendicular** à linha/projétil/investida, ou **para longe** do centro do círculo/cone, em metade do tempo de reação. Só dá o dash se a navmesh deixar andar ≥ 70% da distância (senão tenta o lado oposto) | `dodge_chance`, `reaction_ms` |
| 3. Alvo | Reavalia a cada `reaction_ms` ±30%: `nearest` (mais perto), `lowest_hp`, `healer_first` (classe com cura em aliado), `threat` (quem mais bateu nele). Com foco alto, só troca se o novo for claramente melhor | `target_policy`, `focus_discipline` |
| 4. Skill | No mesmo ritmo, com chance `skill_usage_rate`. Lista do perfil **na ordem** (com as condições da regra) ou automática: cura se alguém do time está abaixo de `heal_ally_below_pct` → controle (stun/silence/interrupt) se o alvo está conjurando → dano pelo maior `power_coef` → buffs. Pula o que está em cooldown, sem mana ou fora de alcance | `skill_usage_rate`, `heal_ally_below_pct`, `arena_bot_skill_rules` |
| 5. Mira | Skill shot mira onde o alvo **vai estar** (velocidade × tempo de cast + viagem do projétil/investida/salto) com erro gaussiano: `aim_error_deg` no ângulo e `aim_error_uu` no ponto do chão | `aim_error_deg`, `aim_error_uu` |
| 6. Básica | No alcance da básica da classe, no cooldown da classe (`basic_attacks`) | — |
| 7. Movimento | Pela **navmesh da cópia**: melee cola no alvo (70% do alcance da básica); ranged mantém distância (80% do maior alcance, 300–900 cm, ou `preferred_range`), recua (kite) quando o alvo chega a menos de 55% dela e faz strafe curto de vez em quando. Para durante cast sem mover, CC (stun/root) e por 350 ms depois de ser deslocado (knockback, puxão, dash) | `role`, `preferred_range` |

Tudo sai pelo **mesmo caminho do jogador** (`enqueueSkillCast`, `enqueueBasicAttack`, `enqueuePlayerDash`): cooldown, mana, alcance, cast time, CC, skill shot e projéteis valem igual. Sem `.navgeo` do level da arena, o bot anda em linha reta (como os mobs).

**Config** (`config/server.json`, opcional):

| Chave | Padrão | Uso |
|-------|--------|-----|
| `arena.bots.move_speed` | 600 | Velocidade de corrida do bot (cm/s). Deixe igual ao `MaxWalkSpeed` do personagem do jogador |
| `arena.bots.pivot_z` | 96 | Altura do pivô do bot sobre o chão da navmesh (cm), igual à meia altura da cápsula do personagem. Parado (spawn, respawn), o bot é encostado no chão a cada 0,5 s |
| `arena.bots.tick_hz` | 30 | Frequência do cérebro, que também é a dos `StateUpdate` do bot (10–60). Abaixo de 20 o bot anda em saltos no cliente |

**Ainda não na D2** (fica para a D3/D4 ou depois):

- `not_if_target_has_buff` é gravado, mas o cérebro não lê;
- telegraph de alvo clássico (aim 0) não tem forma, então não há esquiva para ele;
- o bot não desvia de projétil em voo que mudou de alvo depois de lançado.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `BotRules` | `src/zone/BotRules.hpp` | Visual do 117, divisão de atributos, rank automático e nível. Puro, testado em `tests/test_arena_bots.cpp` |
| `BotService` | `src/zone/BotService.{hpp,cpp}` | Pool (`reload`), reserva com alternância de classes, perfil no banco, entrada e saída da zone |
| Player virtual | `src/zone/MovementServer.hpp` | `addVirtualPlayer` / `moveVirtualPlayer` (D2) / `removeVirtualPlayer`; descarte de envio para cid virtual |
| Arena | `src/zone/ArenaService.cpp` | Marca `isBot` no roster e no `arena_match_players`; devolve os bots no fim; `snapshotBotMatches` para o cérebro |
| `BotBrainRules` | `src/zone/BotBrainRules.hpp` | Alvo com histerese, mira com predição, telegraph e direção de esquiva, papel e distância. Puro, testado |
| `ArenaBotBrain` | `src/zone/ArenaBotBrain.{hpp,cpp}` | Cérebro a 10 Hz (§1.3) |
| Combate | `src/zone/CombatCoreEngine.*` | `getBasicAttackInfo`, `getDashReadyAtMs`, `getDashDistance`, `setPlayerCastObserver` (telegraph para a esquiva) |
| Admin | `src/admin/ServiceAdminRegister.cpp` | `arena_test_match` com `bots_a`/`bots_b`, `arena_bots_status`, `reload_arena` relê o pool |

> Não adicione lógica no Event Graph: o nameplate já mostra o título do 4 e a lista da partida já tem o `isBot` do 153.

---

## 3) Admin (Manager → console admin da zone de arena)

| Comando | Argumentos | Resultado |
|---------|-----------|-----------|
| `arena_bots_status` | — | `bots.total`, `free`, `in_use`, `by_class[]` |
| `arena_test_match` | `mode`, `team_a`, `team_b`, **`bots_a`**, **`bots_b`**, `bot_profile_id` (0 = alterna classes), `bot_level` (0 = perfil), `template_id` | `match_id`, `bots[]` (ids reservados), `message` |
| `reload_arena` | — | Também relê perfis e pool (`bots_reloaded`) |

Exemplo (você contra 1 bot nível 20):

```json
{"command": "arena_test_match", "args": {"mode": 1, "team_a": [SEU_PLAYER_ID], "bots_b": 1, "bot_level": 20}}
```

## 3.1) Manager → Arena → Bots (D3)

Sem SQL novo: a D3 usa as tabelas do `create_arena_bots.sql`. Depois de atualizar o PHP no WAMP e abrir o Manager, a aba **Arena** carrega os perfis junto com as regras (**F5** também).

### Perfis

1. Abra **Arena → Bots**. A lista da esquerda mostra os perfis, quantos bots cada um tem no pool e se está ativo.
2. Selecione um perfil, ou clique em **Novo perfil** / **Duplicar**.
3. Preencha o editor da direita:

| Bloco | Campos | Observação |
|-------|--------|------------|
| Identidade | **Nome do perfil**, **Classe**, **Prefixo do nome**, **Ativo** | A classe não muda depois de gerar bots (crie outro perfil). Prefixo vazio = `Bot<Classe>` |
| Nível | **Regra do nível** (`mirror`/`fixed`), **Nível fixo**, **Ajuste** | `mirror` = média dos jogadores da partida + ajuste (−100 a 100); `fixed` = 1 a 200 |
| Atributos | **FOR, DES, INT, VIT, SOR** | Pesos (0-100) da divisão dos pontos; todos 0 = divisão igual |
| Comportamento | **Reação (ms)**, **Erro de mira (graus)**, **Erro de mira no chão (uu)**, **Chance de desviar**, **Uso de skill**, **Foco no alvo**, **Escolha de alvo**, **Papel**, **Distância do ranged**, **Cura aliado abaixo de (%)** | Decimais com **ponto** (ex.: `0.35`) |
| Kit | Grade **Nível mín. / Nível máx. / Item (id) / Refino** | **+ Item** e **Remover**. Nome e slot aparecem depois de salvar. Item sem `equipment_slot` é recusado |
| Prioridade de skills | Grade com **Skill (id)**, **Rank**, **Nív. mín.** e as condições | **+ Regra**, **↑**, **↓**, **Remover**. A ordem da lista é a prioridade. Só skills da classe do perfil |

4. Clique em **Salvar perfil**. O Manager grava perfil, kit e regras numa transação e manda `reload_arena` às zones. Vale na **próxima** vez que um bot desse perfil entrar numa partida; bots já em luta seguem como estão.

**Predefinições.** Os botões **Fácil**, **Normal** e **Difícil** só mudam o bloco de comportamento. Depois de clicar, você ainda pode ajustar à mão:

| Campo | Fácil | Normal | Difícil |
|-------|-------|--------|---------|
| Reação (ms) | 700 | 400 | 200 |
| Erro de mira (graus) | 18 | 9 | 3 |
| Erro de mira no chão (uu) | 120 | 60 | 20 |
| Chance de desviar | 0.10 | 0.35 | 0.70 |
| Uso de skill | 0.50 | 0.80 | 1.00 |
| Foco no alvo | 0.30 | 0.60 | 0.90 |

**Condições da regra** (0 = ignorada; todas as preenchidas precisam bater):

| Coluna | Usa a skill só se... |
|--------|----------------------|
| **Alvo HP < %** | o alvo tem menos que X% de vida (finalizador) |
| **Meu HP < %** | o próprio bot está abaixo de X% (autocura, fuga) |
| **Aliado HP < %** | algum aliado está abaixo de X% (cura) |
| **Inimigos ≥** + **no raio** | há pelo menos N inimigos no raio (0 = raio da skill) |
| **Alvo conjurando** | o alvo está conjurando (interrupção/CC) |
| **Não se o alvo tem** | gravado para a próxima versão do cérebro (a D2 ainda não lê) |

Lista vazia = ordem automática: cura, controle se o alvo conjura, dano (mais forte primeiro) e buffs.

**Excluir** só funciona com o perfil sem bots no pool. Com bots, desmarque **Ativo**.

### Gerar bots

1. Selecione um perfil **já salvo**.
2. Informe **Quantos** (1 a 50 por vez; até 200 por perfil) e clique em **Gerar bots**.
3. O Manager cria os personagens na conta `umbra_bots` (nível 1, atributos base da classe; o perfil é aplicado a cada partida) e manda `reload_arena`. Nome:
   - **com prefixo** no perfil: `<prefixo><NN>`, continuando do maior número já usado;
   - **sem prefixo**: um nome com cara de jogador, sorteado por sílabas (às vezes com número ou `_` no fim), sem repetir nome de ninguém.

**Ver pool (zones)** consulta `arena_bots_status` em cada zone: total, em uso e livres por classe.

### Campos de bot nos cards dos modos (Arena → Modos)

| Campo | Padrão | Efeito |
|-------|--------|--------|
| **Bots ativos** | ligado | Desligado: o modo nunca usa bots |
| **Completar a fila com bots após (s)** | 60 | 0 = nunca (D4) |
| **Partida com bot mexe no rating** | desligado | D4 |
| **Mostrar [BOT] sobre o bot** | ligado | Título no nameplate (opcode 4) |
| **Treino contra bots no Mestre da Arena** | ligado | D4 |

### Partida de teste com bots (Arena → Partidas)

O card **Partida de teste** ganhou **Bots no time A**, **Bots no time B**, **Perfil (0 = alterna)**, **Nível do bot (0 = perfil)** e **Grupo de bots** (`normais` / `elite`, §3.3). Jogadores + bots ≤ tamanho do modo em cada time, e pelo menos um jogador na partida. Perfil informado tem prioridade sobre o grupo.

### PHP (WAMP)

| Arquivo | Papel |
|---------|-------|
| `api/admin/list_arena_bot_profiles.php` | Perfis + kits + regras + tamanho do pool + classes |
| `api/admin/save_arena_bot_profile.php` | `action = save` (cria/grava; kit e regras substituídos) ou `delete` |
| `api/admin/generate_arena_bots.php` | Cria N personagens bot para o perfil |
| `api/admin/arena_admin_helpers.php` | Campos de bot do `arena_settings` + validação de perfil, kit e regra |
| `api/admin/get_arena_settings.php` | Devolve também `has_bot_columns` |
| `api/admin/arena_admin_helpers.php` (§3.3) | `pool_tag` do perfil (`''`/`elite`) e `respawn_protect_seconds` dos modos |

## 3.2) Fila com bots e treino (D4)

**SQL (uma vez):**

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_arena_queue_is_training.sql
```

Sem esse script, a fila e o preenchimento com bots funcionam, mas o treino responde "Treino indisponível no momento" e a zone avisa no log (`arena_queue.is_training ausente`).

**Depois:** recompilar e reiniciar `zone_server` em **todos** os canais (a origem valida o treino; o servidor de arena abre a partida). Compilar o cliente UE.

### Como funciona

| Caso | O que o servidor de arena faz | Rating e honra |
|------|-------------------------------|----------------|
| **Fila sem par** | A cada 2 s, depois do matchmaking normal: a entrada mais antiga que esperou **Completar a fila com bots após (s)** vira o time A, puxando outras entradas que ainda cabem no time A. As vagas restantes do A e o time B inteiro são bots (classes alternadas, nível espelhando os humanos). Até 5 partidas assim por modo e rodada | Só com **Partida com bot mexe no rating**; o bot entra na média do time com o rating médio dos humanos e não ganha rating |
| **Treino** (151 ação 7) | Abre na hora: o grupo (ou você) no time A, bots no resto e no time B | Nunca |

- O ready check continua: os bots já entram aceitos. No treino, quem pediu também já entra aceito (solo vai direto); o resto do grupo confirma.
- Se alguém recusar ou o tempo acabar, os bots voltam ao pool. O treino que não abriu sai da fila, sem voltar sozinho.
- Sem bots livres no pool, a fila continua esperando e o log avisa uma vez por minuto (`[ArenaQueue] modo N: fila sem bots: ...`). Gere mais bots no Manager.
- **Bots ativos** desligado no modo: nem preenchimento nem treino.

### WBP_ArenaQueue (Editor)

Asset: `/Game/Widgets/UI/Arena/WBP_ArenaQueue` (Parent Class `UmbraArenaQueueWidget`, já existe da etapa C).

1. Abra o WBP e adicione um **Button** com o nome exato **`Btn_ArenaQueueTraining`** (perto dos botões de modo).
2. Dentro dele, adicione um **TextBlock** com o nome exato **`Text_ArenaQueueTraining`** (opcional; o C++ escreve "Treino: desligado" / "Treino: ligado").
3. **Compile** e **salve**. Nada no Event Graph.

| Bind | Tipo | Função |
|------|------|--------|
| `Btn_ArenaQueueTraining` | Button | Liga/desliga o treino. Ligado, `Btn_ArenaJoin1/3/5` pedem treino (151 ação 7) em vez da fila |
| `Text_ArenaQueueTraining` | TextBlock | Estado do botão |
| `Btn_ArenaBotGroup` | Button | Só aparece com o treino ligado: alterna os bots entre **Normais** e **Elite 50** (§3.3) |
| `Text_ArenaBotGroup` | TextBlock | Dentro do botão: "Bots: Normais" / "Bots: Elite 50" |

O texto de status (`Text_ArenaQueueStatus`) muda para "Treino contra bots: escolha o modo..." com o treino ligado. O botão fica desligado enquanto você está na fila.

### O que o C++ já faz (sem Graph)

- `UUmbraArenaQueueWidget`: liga o clique, alterna o modo treino, muda os textos e desliga o botão na fila.
- `UUmbraGameInstance::StartArenaTraining(Mode)`: confere instância, fila e Mestre da Arena e manda o 151 ação 7.
- `UUmbraRemoteNameplateWidget`: durante a partida (153), pinta o nome (`TB_CharacterName` / `TXT_CharacterName`) de **aliado em azul** (`NameplateAlly`) e de **inimigo em vermelho** (`NameplateHostile`), pelo time do roster contra o `LocalTeam`. Fora da partida, volta ao neutro. As cores ficam em **Umbra / Style / Nameplate** (`UUmbraUIStyle`). Não precisa mexer no WBP.
- Servidor: valida o pedido na origem (Mestre perto, nível, grupo, penalidade, **Bots ativos** e **Treino** do modo), grava a entrada de treino, abre a partida com bots no servidor de arena e leva todos pela mesma viagem da fila.

### Protocolo

| Opcode | Mudança |
|--------|---------|
| **151** `ArenaQueueRequest` | Ação **7** `Training`. Mesmo trailing do Join: `[npcInstanceId:4][mode:1][wager:u64 = 0][name:u16 = 0][value:1 = 0]` + **`[botGroup:1]`** (novo, trailing: 0 = normais, 1 = Elite; frame antigo sem o campo = normais; o Join manda 0) |
| **152** `ArenaQueueState` | Sem mudança. O treino aparece como `Queued` com o texto "Treino contra bots: preparando a partida..." e segue o fluxo normal (`MatchFound` → `Transferring`) |

## 3.3) Bots Elite 50 e grupos de bots

Bots de nível 50 montados como um jogador: atributos de um nível 50, todas as skills da classe com o rank do nível, kit cheio e refino +5, cérebro de jogador bom. Servem para os testes de combate e, na próxima etapa, para testar equipamentos, conjuntos e acessórios com efeitos únicos. Como o bot é um personagem de verdade, ele passa pelo **mesmo cálculo de atributos, equipamento e conjunto** de um jogador.

**SQL (uma vez, nesta ordem):**

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_arena_bot_groups.sql
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_arena_bots_elite50.sql
```

O seed cria, por classe, o perfil **"<Classe> Elite 50"** (grupo `elite`, nível fixo 50), o kit e 10 bots com nome de jogador. A última consulta do script mostra, por perfil, quantos itens o kit tem e quantos bots ele tem. **Kit com 0 ou poucos itens** = não há itens até o nível 50 para aquela classe/slot: cadastre o kit no Manager.

**Kit automático:** em cada slot, o item de maior `required_level` (até 50), depois a maior raridade. Arma: só a da classe (`allowed_class_ids` com a classe ou, sem lista, o subtipo padrão: Barbarian machado, Templar espada, DarkMage foice, Cleric cajado, Assassin adaga, Monk cestus). Depois troque as peças à vontade em **Arena → Bots → Kit**: rodar o seed de novo **não** mexe em kit já existente.

**Grupos (`pool_tag`):**

| Grupo | Onde entra |
|-------|-----------|
| vazio (normal) | Fila completada com bots, treino com "Bots: Normais", teste com grupo `normais` |
| `elite` | Só no treino com "Bots: Elite 50" e no teste com grupo `elite`. **A fila normal nunca usa Elite** |

**Como escolher:**

- **No jogo:** Mestre da Arena → **Treino: ligado** → botão **Bots: Normais / Elite 50** → 1x1/3x3/5x5. Os Elite entram no nível 50, seja qual for o seu nível.
- **No Manager:** **Arena → Partidas → Partida de teste** → **Grupo de bots = elite**.
- **Perfil novo no grupo:** **Arena → Bots** → perfil → **Grupo = elite** → **Salvar** → **Gerar bots**.

**Comportamento de jogador (cérebro):**

- Na **contagem**, o bot usa os buffs de si mesmo (um de cada, com o tempo de reação do perfil), como um jogador faz antes da luta.
- Fora da luta, o bot fica encostado no chão do navmesh (antes ficava na altura do spawn e o cliente tocava a queda em loop).
- Cabelo e rosto não são sorteados: hoje o corpo vem só da classe (`hair`/`head` não mudam o visual).
- Ainda não usam poção (próxima etapa: consumíveis no kit pelo mesmo caminho do jogador).

**O que o C++ já faz:**

- `BotService`: carrega o `pool_tag` a cada `reload_arena`; `reserve()` filtra os perfis pelo grupo (perfil dado tem prioridade).
- `ArenaQueueService`: grava `arena_queue.bot_group` na entrada de treino e repassa o grupo ao montar a partida.
- `ArenaBotBrain`: buff pré-luta (`preBuff`) e chão fora da luta (`snapToGround`).
- Cliente: `UUmbraArenaQueueWidget` alterna o grupo (guardado no GameInstance enquanto o jogo estiver aberto) e o 151 leva o `botGroup`.

### QA (Elite 50)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Rodar os 2 SQL e reiniciar a zone de arena | Consulta final com 6 perfis Elite, kits e 10 bots cada; log `[Bots]` sem erro |
| 2 | Mestre da Arena → Treino ligado → **Bots: Elite 50** → 1x1 | Bot com nome de jogador, nível 50, equipado; log `[Bots] perfil N no bot ...: nível 50` |
| 3 | Treino com **Bots: Normais** | Bots do perfil "Normal" (nível espelhando o seu) |
| 4 | Fila normal 1x1 esperando o preenchimento com bots | Só bots normais |
| 5 | Contagem com bot que tem buff | Bot conjura o buff antes de "Lutem!" (log `[BotBrain] ... buff pré-luta`, nível debug) |
| 6 | Preparação e contagem | Bots parados em pé, sem animação de queda |
| 7 | Manager → teste com **Grupo de bots = elite** | Bots Elite no time pedido |

---

## 3.4) Elite com os conjuntos nível 50 e rodízio

Os bots Elite usam os conjuntos nível 50 (`docs_main/GUIA_CONJUNTOS_EQUIPAMENTO_UE561.md`) no lugar dos itens de teste. Cada classe tem **4 perfis** no grupo `elite`:

| Perfil | Armadura e arma | Acessórios | Estilo |
|--------|-----------------|------------|--------|
| **<Classe> Elite Fúria** (antigo "Elite 50") | Fúria | Fúria | Dano |
| **<Classe> Elite Bastião** | Bastião | Bastião | Mais vitalidade; ataca o alvo mais perto |
| **<Classe> Elite Gladiador** | Gladiador | Gladiador | PvP |
| **<Classe> Elite Misto** | Gladiador | Fúria | Dano com defesa PvP |

- Os 60 bots Elite que já existiam foram divididos: 3 em Fúria, 3 em Bastião, 2 em Gladiador e 2 em Misto por classe. Nenhum personagem novo.
- Todas as peças entram em **+7**. Para mudar: **Arena → Bots** → perfil → **Kit**.
- Caçador ficou de fora: os bônus dele são contra monstros.

**SQL** (depois dos SQL de conjuntos):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\seed_arena_bot_sets.sql
```

Pode ser repetido: kit que já tem peça de conjunto não é tocado, e os bots só são divididos uma vez. Se você **renomear** um desses perfis, rodar o SQL de novo cria outro com o nome original.

**Rodízio (a cada partida):** o servidor escolhe nesta ordem:

1. a classe menos repetida na partida e, entre elas, a parada há mais tempo;
2. dentro da classe, o conjunto menos repetido e parado há mais tempo;
3. o bot parado há mais tempo.

Vale também para os bots normais. Os bots **não** trocam entre os rounds da mesma partida. Ao ligar a zone, a ordem inicial é sorteada.

### QA (conjuntos e rodízio)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Reiniciar a zone de arena com o executável novo | Log `[Bots] 30 perfil(is) e 160 bot(s) no pool` |
| 2 | Treino Elite 1x1, quatro vezes seguidas | Classe diferente a cada partida |
| 3 | Treino Elite 5x5 | Classes e conjuntos variados; log `[Bots] perfil N no bot ...: 11 item(ns)` |
| 4 | Lutar contra um bot Elite completo | Os efeitos do conjunto dele ativam, com visual |
| 5 | Manager → teste com **Perfil** = um "Elite Bastião" | Só bots desse perfil, sempre o parado há mais tempo |

---

## 4) QA (D1)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Rodar o SQL duas vezes | 2ª execução sem erro e o total do pool igual (60) |
| 2 | `arena_bots_status` | `total = 60`, `free = 60`, 10 por classe |
| 3 | `arena_test_match` com `team_a` = você e `bots_b = 1` (`bot_level` 20) | `ok = true`, `bots` com 1 id. Log `[Bots] perfil ... nível 20, atributos ...` |
| 4 | PIE: entrar na arena | Bot no spawn do time B, nameplate com **[BOT]**, equipamento do kit (se houver kit) |
| 5 | Bater no bot até morrer | HP cai no nameplate; morte conta 1 kill para você no 153; rodada termina |
| 6 | Próxima rodada | Bot revive cheio no spawn |
| 7 | Fim da partida | Bot some para você; `arena_bots_status` volta a `in_use = 0` |
| 8 | 3x3: `team_a` = você + `bots_a = 2`, `bots_b = 3` | 5 bots de classes alternadas; log com 5 linhas `[Bots] bot ... pronto` |
| 9 | Pedir mais bots do que há livres (ex.: `bot_profile_id` de uma classe com 2 em uso e `bots_b = 5`) | `ok = false`, "Bots livres insuficientes", e nada fica em uso |
| 10 | PIE com 2 clients na mesma partida contra bot | Os dois veem o bot no mesmo lugar, com o mesmo visual |

Conferência no banco depois do passo 3 (troque o id):

```sql
SELECT level, experience FROM players WHERE id = <bot>;
SELECT strength_points, dexterity_points, intelligence_points, vitality_points, luck_points
  FROM player_stat_points WHERE player_id = <bot>;
SELECT COUNT(*), MAX(current_rank) FROM player_skills WHERE player_id = <bot>;
```

### QA (D2)

| # | Passo | Esperado |
|---|-------|----------|
| 11 | Você contra 1 bot de cada classe (`bot_profile_id` do perfil da classe), 3 min cada | O bot vem até você (melee) ou mantém distância e recua quando você chega perto (ranged) |
| 12 | Log a cada 30 s: `[BotBrain] bot X: N skill(s), M básica(s), K dash(es)` | N cresce; na subida do bot, `[BotBrain] bot X: S skill(s) (automática)` mostra quantas ele tem. Meta do plano: ≥ 80% das skills da lista usadas em 3 min |
| 13 | Andar de lado enquanto um bot ranged usa skill shot | A mira vai na frente de você (predição), com erro maior no perfil Fácil |
| 14 | Usar uma skill de linha/círculo em cima do bot (perfil com `dodge_chance` 1) | O bot dá o dash para fora; com `dodge_chance` 0 ele nunca desvia |
| 15 | Stun/root no bot | Ele para de andar e de agir até o efeito acabar |
| 16 | Knockback no bot | Ele é empurrado e só volta a andar depois (sem "puxar" de volta) |
| 17 | 3x3 com bots dos dois lados (só bots no time B e você + 2 no A) | Bots do seu time atacam os inimigos, não você; curandeiro cura aliado ferido |
| 18 | Arena com pilar (`Lvl_Arena_Ring01`) | Bot contorna o pilar para chegar até você |


### QA (D3)

| # | Passo | Esperado |
|---|-------|----------|
| 19 | Abrir **Arena → Bots** | 6 perfis "<Classe> Normal", 10 bots cada |
| 20 | **Novo perfil** Templar "Templar Difícil", clicar **Difícil**, **Salvar perfil** | Status "Perfil #N salvo"; reação 200, mira 3/20, desvio 0.70, uso 1.00, foco 0.90 |
| 21 | Gerar 3 bots no perfil novo (prefixo `TplHard`) | `TplHard01`, `TplHard02`, `TplHard03`; coluna **Bots** = 3; **Ver pool** soma 3 ao Templar |
| 22 | Gerar mais 2 | `TplHard04` e `TplHard05` (continua a numeração) |
| 23 | Kit: item de arma nível 1-999, refino 7; salvar; partida de teste com `bot_profile_id` do perfil | Bot com a arma e o brilho de refino +7; **Slot** preenchido na grade depois de salvar |
| 24 | Regra com skill de outra classe | Erro "skill X é de outra classe" e nada gravado |
| 25 | Regra 1 = finalizador com **Alvo HP < %** 30; regra 2 = dano comum | No log/visual, o finalizador só sai com você abaixo de 30% |
| 26 | Mudar a classe de um perfil com bots | Erro "a classe não pode mudar" |
| 27 | **Excluir** perfil com bots | Erro "ainda tem bots no pool"; sem bots, some da lista |
| 28 | Arena → Modos: desmarcar **Mostrar [BOT]** no 1x1, salvar, nova partida de teste 1x1 com bot | Bot sem "[BOT]" no nameplate |
| 29 | Partida de teste: time A = você, **Bots no time B** = 1, **Nível do bot** = 30 | Partida criada; log `[Bots] perfil ... nível 30` |


### QA (D4)

Pré: SQL do `is_training` aplicado, zones reiniciadas, UE compilado, `Btn_ArenaQueueTraining` no WBP, molde de arena aceitando o modo.

| # | Passo | Esperado |
|---|-------|----------|
| 30 | Entrar sozinho na fila 1x1 com **Completar após** = 20 s | Com ~20 s (até +2 s): "Partida encontrada" com 2/2 aceitos depois do seu aceite; log `[ArenaQueue] ready check N: modo 1 com bots (1 jogador(es) + 0 bot(s) x 1 bot(s), sem rating)` |
| 31 | Aceitar | Viagem para a arena; bot no time B com [BOT]; luta normal |
| 32 | Fim da partida com `rating_with_bots` = 0 | Tela de resultado sem mudança de rating e sem honra; `arena_bots_status` volta a `in_use = 0` |
| 33 | `rating_with_bots` = 1, repetir 30–32 | Rating muda (Elo contra a média dos bots = seu rating) e honra entra |
| 34 | Recusar o ready check com bots | Penalidade normal; `arena_bots_status` sem bots presos em uso |
| 35 | **Completar após** = 0 | Fica na fila sem bots indefinidamente |
| 36 | Treino ligado no `WBP_ArenaQueue`, clicar **1x1** | Texto "Treino: ligado"; viagem em até ~3 s sem aceitar; partida contra 1 bot |
| 37 | Treino 3x3 em grupo de 2 (líder pede) | O outro membro recebe "Partida encontrada" e aceita; time A = vocês 2 + 1 bot, time B = 3 bots |
| 38 | Treino no fim | Sem rating e sem honra |
| 39 | Desmarcar **Treino contra bots** no modo, salvar, pedir treino | Aviso "Treino contra bots fechado neste modo." |
| 40 | Pool vazio (desativar todos os perfis), entrar na fila 1x1 | Continua na fila; log avisa "fila sem bots: Bots livres insuficientes..." uma vez por minuto |
| 41 | PIE com 2 clients: um na fila 1x1 sozinho com 20 s, o outro entra na fila 1x1 aos 10 s | Os dois se enfrentam (matchmaking normal tem prioridade sobre bots) |
| 42 | Treino 3x3 | Nome dos 2 aliados em azul e dos 3 inimigos em vermelho; ao sair da arena, nomes voltam ao branco |
| 43 | Observar um bot correndo | Movimento contínuo, sem saltos (30 frames/s) |
| 45 | Treino 5x5 | Os 9 bots com nome e cor de time; pés no chão parados e correndo |
| 44 | Dois treinos seguidos com o mesmo modo | O 2º treino abre a partida igual ao 1º (não fica parado na fila) |

---

## 5) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Log `[Bots] tabelas de bot ausentes` | SQL não aplicado | Rodar `create_arena_bots.sql` e `reload_arena` |
| "Bots livres insuficientes" | Pool menor que o pedido (ou perfil desativado) | `arena_bots_status`; gerar mais bots (D3) ou pedir menos |
| "falha ao aplicar o perfil no banco (passo N)" | Item do kit inexistente ou skill removida | Conferir `arena_bot_kits.item_template_id` e `arena_bot_skill_rules.skill_id` |
| Bot sem equipamento | Perfil sem kit na faixa do nível | Cadastrar kit (D3) ou usar `bot_level` dentro de uma faixa |
| Bot sem "[BOT]" | `show_bot_tag = 0` no modo | Ligar no `arena_settings` e `reload_arena` |
| "[grupo elite] Bots livres insuficientes" | Seed não rodou, perfil Elite desativado ou bots todos em uso | Rodar `seed_arena_bots_elite50.sql`; ativar o perfil; **Gerar bots** no perfil Elite |
| Treino com "Elite 50" vem com bots normais | `add_arena_bot_groups.sql` não rodou (sem `arena_queue.bot_group`) ou zone antiga | Rodar o SQL e reiniciar a zone de arena |
| Campo **Grupo** some ao salvar o perfil | Coluna `pool_tag` ausente | Rodar `add_arena_bot_groups.sql` |
| Elite sem arma ou com poucas peças | Não há item até o nível 50 para a classe/slot | Cadastrar o kit no Manager (Arena → Bots → Kit) |
| Elite ainda com itens de teste | `seed_arena_bot_sets.sql` não rodou ou rodou antes dos SQL de conjuntos | Rodar na ordem do §3.4 e mandar `reload_arena` |
| "Bots livres insuficientes" ao pedir um perfil Elite | Cada perfil tem só 2 ou 3 bots | Pedir o grupo `elite` ou **Gerar bots** no perfil |
| Bot não aparece na cópia | Zone não é o servidor de arena | `arena_test_match` só funciona no servidor marcado como Arena |
| Bot parado na luta | Sem alvo (inimigo em outra camada ou desconectado) ou perfil sem skills e fora do alcance da básica | Log `[BotBrain] bot X:` na subida; conferir se você está na cópia |
| Bot atravessa o pilar | Sem `.navgeo` do level da arena | Exportar a navmesh do level (`GUIA_NAVMESH_UE561.md`) e `reload_navmesh` |
| Bot desliza sem animar | `arena.bots.move_speed` diferente do personagem, ou BP do jogador remoto sem blend por velocidade | Ajustar a chave; o frame 1/2 do bot leva a velocidade real |
| Aba Bots: "Tabelas de bots ausentes" | `create_arena_bots.sql` não rodou | Rodar o SQL e **Atualizar** |
| Gerar bots: "Conta de sistema umbra_bots ausente" | SQL parcial | Rodar `create_arena_bots.sql` de novo (idempotente) |
| Perfil salvo, mas o bot não mudou | Bot já estava numa partida, ou zone sem `reload_arena` | Esperar a próxima partida; conferir a mensagem de reload no status |
| Campo decimal fica vermelho e não salva o valor | Vírgula em vez de ponto | Usar ponto (`0.35`) |
| Treino: "Treino indisponível no momento" | Falta `arena_queue.is_training` | Rodar `add_arena_queue_is_training.sql` e reiniciar as zones |
| Fila não completa com bots | **Completar após** = 0, **Bots ativos** desligado, pool sem bots livres ou sem mapa para o modo | Conferir o card do modo; log `[ArenaQueue] modo N: fila sem bots` ou "nenhum mapa de arena aceita o modo" |
| Botão de treino não aparece | Nome do botão diferente no WBP | Nome exato `Btn_ArenaQueueTraining` |
| 2º treino fica parado na fila | Zone antiga: o perfil reaplicado com os mesmos valores contava 0 linhas e desfazia a transação (log `falha ao aplicar o perfil no banco (passo 0)`) | Usar o `zone_server` desta versão |
| Bot flutua acima do chão | Zone antiga: a altura era tirada do Z de entrada (150) e não da cápsula | Zone desta versão; ajustar `arena.bots.pivot_z` se a cápsula do personagem mudar |
| Bots (ou jogadores) sem placa nenhuma, só alguns com nome | `BP_RemotePlayer` com `Criar Widget` + `Set Widget` + `Add to Viewport` no BeginPlay: a mesma instância com dois pais no Slate | BeginPlay do `BP_RemotePlayer` vazio (o WidgetComponent cria o `WBP_PlayerNameplate`); o C++ religa ao WC se achar o widget no viewport (log `religado ao WC`) |
| Só um bot mostra o nome (texto vazio nos outros) | O `Evento Construct` do `WBP_PlayerNameplate` chamava `LoadCharacterInfo` → `UpdateNameplate` com os pinos vazios. O Construct roda quando a placa entra na tela, depois de o C++ aplicar o nome, e o apagava | Event Graph do `WBP_PlayerNameplate` **sem** o Construct (só o On Clicked da loja). O C++ religa o nome do cache no `NativeConstruct` (log `Nome vazio reaplicado do cache`) |
| Nome sem a cor do time / sem reaplicar | O widget do WidgetComponent tem a GameInstance como outer, e o dono (PlayerID) não era achado | Corrigido no C++: `ResolveOwningRemotePlayerId` acha o WidgetComponent que exibe o widget |
| Bot anda em saltos | `arena.bots.tick_hz` baixo (ou zone antiga, fixa em 10 Hz) | Padrão 30; reiniciar a zone |
| Nomes sem cor de time | UE sem a versão nova do `UmbraRemoteNameplateWidget`, ou o WBP do nameplate não usa essa Parent Class | Compilar o UE; Parent Class `UmbraRemoteNameplateWidget` com `TB_CharacterName` |
| Bot preso "em uso" sem partida | Zone de arena caiu no meio do ready check | `reload_arena` não solta; reiniciar a zone de arena zera o pool em memória |
| Bot nunca usa skill | Perfil com `skill_usage_rate` 0, sem mana ou skills fora de alcance | Ver `skill_usage_rate`; `[BotBrain] bot X: 0 skill(s)` no log |

## 6) Referências

- Plano: `docs_main/PLANO_ARENA_BOTS_UE561.md` §5.
- Partidas: `docs_main/GUIA_ARENA_UE561.md`. Fila: `docs_main/GUIA_ARENA_FILA_UE561.md`.
- Navmesh (usada na D2): `docs_main/GUIA_NAVMESH_UE561.md`.
