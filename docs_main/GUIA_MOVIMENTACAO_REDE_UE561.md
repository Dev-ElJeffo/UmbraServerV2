# GUIA — Movimentação em rede: medição (M0) (UE 5.6.1)

Primeira fase do plano de movimentação. Antes de mudar como o movimento é enviado, validado ou exibido, o jogo passa a **medir** a rede:
- RTT e jitter reais, pelo opcode **160**;
- frames por segundo de cada opcode;
- a qualidade da interpolação de cada remoto;
- as recusas da zone, por motivo.

Há ainda um **simulador de lag**, para testar 150 ms com jitter no PIE local. Tudo é C++; nada no Editor.

## Objetivo

- Ter números para comparar o antes e o depois de cada fase seguinte (M1–M7).
- **Opcode novo:** **160** `NetTimeSync` (cliente ↔ zone).
- **O que não muda:**
  - frames de movimento 1/2 (25B/34B), 147, 149, 150 e 123;
  - envio do movimento local;
  - interpolação dos remotos;
  - validação da zone. O M0 só conta.

### Plano completo (fases)

| Fase | O que faz |
|------|-----------|
| **M0** | Medir (este guia) |
| **M1** | Envio do movimento local em C++ (sai do timer do BP): 30 Hz andando, na hora ao parar/pular/virar, heartbeat parado |
| **M2** | Zone: correção 123 após 3 recusas/250 ms (hoje 30) e snapshot só como heartbeat. (A tolerância ao fim de buff de velocidade já entrou no M0: validador pelo último 118 + 1 s de folga na queda) |
| **M3** | Dash com predição local + correção pequena por blend (sem teleporte) |
| **M4** | Remotos: atraso pelo jitter medido, erro de extrapolação absorvido, giro limitado, pés no chão |
| **M5** | NPC (102) com timestamp e o mesmo buffer de interpolação (seção 11) |
| M6 | Anti-cheat de colisão pela navmesh (`log` → `enforce`) |
| M7 | Banda (taxa por distância, quantização), só se o M0 mostrar que precisa |

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE`.
2. `zone_server` recompilado e reiniciado. Sem isso, o 160 fica sem resposta e o painel mostra "sem resposta do 160".
3. Não há SQL, PHP, Manager ou Editor nesta fase.

---

## 1) Como medir (console do PIE)

Abra o console com a tecla **`** (crase) na janela do client.

| Comando | Efeito |
|---------|--------|
| `umbra.net.stats 1` | Painel de rede no canto da tela, atualizado a cada 1 s. `0` desliga |
| `umbra.net.debugremote 1` | Desenha, em cada remoto: amostras recebidas (**verde**), pose exibida (**amarelo**), linha até a última amostra (**vermelho**) e o trajeto do 147 em curso (**laranja**) |
| `umbra.net.simlag 150 30 2` | +150 ms de RTT (75 em cada sentido), até +30 ms de jitter por frame e 2% de chance de pico de +200 ms a cada 100 ms (~1 pico a cada 5 s em cada sentido) |
| `umbra.net.simlag 0` | Desliga o simulador. O que estava na fila ainda sai, na ordem |

> O simulador vale para o **processo inteiro**. No PIE com 2 players, os dois clients ficam com o lag.
> Como o WebSocket é TCP, nada se perde nem chega fora de ordem: a "perda" vira **pico**, que segura a fila inteira atrás dele.

### 1.1 Lendo o painel

```
[Umbra Net] Player 12  |  RTT 48 ms (média 47, mín 41, jitter 4)  |  SIMLAG +150 ms ±30, picos 2.0%
Enviado/s: move(1) 30 | total 32 frames, 1.3 KB/s
Recebido/s: remotos(2) 41 | NPC(102) 35 | 147 0.0 | 123 0.0 (total 1) | total 90 frames, 3.4 KB/s
Remotos 1: atraso médio 60 ms | extrap 3% | congelado 0% | snaps 0
  #34  30 fr/s  jitter 6 ms  atraso 50 ms  extrap 3%  congelado 0%  snaps 0
```

| Campo | O que significa |
|-------|-----------------|
| FPS (ms/frame) | Frames deste client. O RTT inclui até ~2 frames (envio no tick, resposta entregue no frame seguinte): a 30 FPS, até ~66 ms do RTT são frame, não rede |
| RTT / média / mín / jitter | Eco do 160 a cada 1 s. Inclui a espera até o tick da zone, a mesma que um move sofre |
| `perdidos` | 160 sem resposta em 10 s (zone antiga ou conexão ainda sem o 109) |
| `move(1)` | Frames de movimento que este client envia por segundo (hoje é o timer do BP) |
| `remotos(2)` | StateUpdates recebidos/s: o repasse dos moves **mais** o snapshot de 10 Hz da zone |
| `123 (total)` | Correções de posição do pawn local. Em jogo normal, deve ficar perto de 0 |
| `fr/s` | Frames por segundo daquele remoto |
| `jitter` | Erro médio entre a chegada local e o espaçamento do remetente |
| `atraso` | Quanto no passado o remoto é desenhado |
| `extrap` | % do tempo em movimento sem frame novo (andando "no chute") |
| `congelado` | % do tempo parado além de `MaxExtrapolationMs`: o "trava e pula" |
| `snaps` | Recomeços da trilha (teleporte, gap > 5 s, ator trocado) |
| `[147]` | Deslize de dash/investida em curso |

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Simulador de lag e tráfego | `Network/UmbraWSClient.cpp` | Atrasa entrada e saída por fila ordenada (ticker); conta frames e bytes por opcode. Desligado = mesmo caminho de antes |
| 160 | `Network/NetMovementClient.cpp` (`SendTimeSync`, `HandleNetTimeSyncReply`) | Envia a 1 Hz, a partir de 3 s após conectar; calcula RTT, média, mínimo e jitter, e o relógio da zone pela amostra de menor RTT (base do M4/M5) |
| Painel | `NetMovementClient.cpp` (`CloseStatsWindow`) | Janela de 1 s; mensagem na tela via `AddOnScreenDebugMessage` (sem WBP) |
| Interpolação medida | `RecordRemoteMoveFrame`, `HandleWorldPostActorTick` | Conta frames, jitter de chegada, extrapolação, congelamento e snaps por remoto, sem alterar a pose |
| Debug visual | `DrawRemoteDebug` | `DrawDebugPoint/Sphere/Line` com duração de 1 frame |

> **Não** adicione lógica no Event Graph. Desde o M1, o envio do movimento é do C++ e o timer do BP fica barrado (seção 7).

---

## 3) Zone — `move_stats` (admin TCP)

Contadores por player, desde a última leitura com `reset`:

| Campo | Significado |
|-------|-------------|
| `accepted`, `rejected`, `moves_per_s` | Moves aceitos, recusados e taxa total |
| `rej_blocked` | Loja aberta, morto, STUN/ROOT |
| `rej_bad_coord` | NaN/Inf ou fora do mundo |
| `rej_guard` | Move obsoleto durante a trava pós teleporte/respawn |
| `rej_teleport` | Distância acima de `maxTeleportDist` |
| `rej_budget` | Orçamento de distância pelo relógio da zone |
| `rej_speed` | Velocidade pelo `tsMs` do cliente |
| `corr_desync`, `corr_budget`, `corr_anchor` | 123 mandados por causa dessas recusas |
| `teleports` | 123 legítimo (skill, respawn, repulsão) |
| `max_gap_ms`, `gaps_over_250ms` | Maior intervalo entre dois moves aceitos **andando** e quantos passaram de 250 ms (rede/rajada). O heartbeat parado do M1 não conta |

Também traz, por zone: `relay_frames_per_s` (repasse dos moves) e `snapshot_frames_per_s` (snapshot de 10 Hz).

Argumentos: `{}` (todos), `{"player_id": 12}` e `{"reset": true}`. O Manager ainda não tem botão para ele: no QA, o Claude manda o comando pela porta de admin da zone (zone 0 = 9102) e mostra o resultado.

---

## 4) Protocolo

### Opcode 160 (`NetTimeSync`)

| Sentido | Formato | Tamanho |
|---------|---------|---------|
| Cliente → zone | `[160][seq:u32][clientMs:u32]` | 9 B |
| Zone → cliente | `[160][seq:u32][clientMs:u32 eco][serverMs:u32]` | 13 B |

- `serverMs` = relógio monotônico da zone, truncado em 32 bits.
- A zone responde no tick, sem DB, no máximo 1 a cada 200 ms por conexão. Sem o 109 autenticado, ignora (log `aguardando SessionAuthNotify`).
- **Zone antiga:** ignora o opcode; o painel mostra "sem resposta". **Cliente antigo:** nunca manda.

Servidor: `src/zone/MovementProtocol.hpp` (`encode/decodeNetTimeSyncRequest/Reply`), `MovementServer::handleInboundBinary`.
Cliente: `ANetMovementClient::HandleWebSocketBinaryMessage` (o 160 é tratado ali, sem ir ao GameInstance).

---

## 5) QA (PIE com 2 players)

**Number of Players = 2**, zone reiniciada.

| # | Passo | Esperado |
|---|-------|----------|
| 1 | `umbra.net.stats 1` nos dois clients | Em ~3 s aparece RTT (local: < 20 ms) e `perdidos` não aparece |
| 2 | B anda em círculos; olhar o painel do A | `#<id de B>` com ~30 fr/s, `congelado 0%`, `snaps 0` |
| 3 | B dá dash | `[147]` aparece por um instante na linha de B; `123` do B sobe 1 (correção do dash) |
| 4 | `umbra.net.simlag 150 30 2` e repetir o 2 | RTT ≈ 150–200 ms; `jitter` e `extrap` sobem. **Anotar os números**: é a linha de base do M4 |
| 5 | `umbra.net.debugremote 1` | Pontos verdes à frente da esfera amarela; a linha vermelha encurta quando B para |
| 6 | `umbra.net.simlag 0` | Volta ao RTT local em poucos segundos, sem travar nem desconectar |
| 7 | Pedir ao Claude o `move_stats` depois de 1 min andando | `rejected` perto de 0; anotar `relay_frames_per_s` e `snapshot_frames_per_s` |

### 5.1 Linha de base (preencher e guardar)

| Medida | Local | simlag 150/30/2 |
|--------|-------|-----------------|
| RTT médio / mín / jitter | 133–136 / 79–82 / 37–42 ms | 441–466 / 79–82 / 67–93 ms (picos ainda por frame) |
| `move(1)` enviados/s | 19–20 (timer do BP a 20 Hz) | 20 |
| fr/s de um remoto andando | 28–29 (≈ 20 moves + 10 snapshot repetido) | 25–28 |
| atraso de exibição | 90 ms | 93–94 ms |
| extrap % / congelado % (remoto andando) | 0 / 0 | **50 / 37** |
| NPC(102) recebidos/s | 156 | 205–228 |
| Banda recebida | 6,2 KB/s | 7,4–8,2 KB/s |
| 123 por minuto (jogo normal) | ~1–3 no teste (dashes) | — |

Medida em 2026-12-15, PIE com 2 players. Percepção com lag: remoto atrasado e com "pequenos teleportes"; dash ainda teleporta.

**Depois do ajuste de latência** (`ThreadTargetFrameTimeInSeconds=0.002` no LWS + timer de 1 ms na zone + picos do simulador por tempo), mesmo PC a 15–17 FPS:

| Medida | Local | simlag 150/30/2 |
|--------|-------|-----------------|
| RTT médio / mín / jitter | **23–38 / 19–32 / 2–3 ms** (antes 133 / 80 / 40) | 343–351 / — / 52–65 ms (inclui ~1 frame de 62 ms por sentido do próprio simulador) |
| fr/s de um remoto / atraso | 26 / 91 ms | 25–27 / 93–110 ms |
| extrap % / congelado % | 0 / 0 | **0 / 0** (antes 50 / 37, inflado pelos picos por frame) |
| NPC(102) recebidos/s | ~180 | ~175 |

`move_stats` (player 1, ~10 min): 5444 aceitos; 66 recusados (57 `rej_speed`, 9 `rej_budget`); 12 `teleports` (dashes). As recusas acompanham os dashes: os moves que o dono manda durante o deslize local passam da velocidade máxima. Isso entra no M2/M3. `gaps_over_250ms` (202) ainda mistura parada e recomeço com atraso de rede, porque hoje o cliente não manda move parado; o heartbeat do M1 deixa essa medida limpa.

**Metas do plano** (conferidas a cada fase):
- remoto liso com 150 ms ± 40 e 2% de picos (`congelado` ~0%, sem snaps);
- dash responde no frame do toque (M3);
- menos de 1 correção 123 visível por minuto em jogo normal.

## 6) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| RTT local acima de ~20 ms | Thread do LibWebSockets a 30 Hz, ou zone sem timer de 1 ms | Conferir `ThreadTargetFrameTimeInSeconds=0.002` em `[WebSockets.LibWebSockets]` do `Config/DefaultEngine.ini` (reabrir o editor) e o log da zone `resolução do timer do Windows em 1 ms: ok` |
| Dash do outro jogador "vai, volta e para" com lag (rubber band) | Zone antiga: a trava do deslize aceitava qualquer ponto do trajeto, inclusive um move de antes do dash ainda em trânsito | Reiniciar a `zone_server` nova (trava só aceita a 120 uu do destino); no `move_stats`, `rej_speed` deixa de subir junto com `teleports` |
| Personagem rápido (buffs + acessórios de velocidade) "teleporta" no outro client, mesmo sem lag | Zone antiga: o validador usava o % do cache de stats (ausente = 100%), diferente do % mandado no 118; os moves eram recusados (`rej_speed`/`rej_budget`) e não repassados | Reiniciar a `zone_server` nova: o validador usa o maior entre o cache e o último 118 enviado, e mantém o % anterior por 1 s quando a velocidade cai |
| Painel não aparece | Comando no client errado ou módulo não recompilado | Rodar o comando com o foco na janela do client; rebuild |
| "sem resposta do 160" | Zone antiga, ou o client ainda não autenticou | Reiniciar a `zone_server` nova; esperar 3 s após entrar |
| Log da zone `msg tipo 160 ignorada (aguardando SessionAuthNotify)` | 160 antes do 109 (reconexão lenta) | Esperado de vez em quando; o client tenta de novo a cada 1 s |
| Os dois clients do PIE com lag | O simulador é por processo | Esperado; para lag só em um, usar um client standalone |
| Painel dos dois clients aparece nas duas janelas | Mensagens de tela do engine são globais | Ler pela linha `Player <id>` |
| `remotos(2)` ~40/s com um remoto a 30 fr/s | Repasse + snapshot de 10 Hz da zone | Esperado hoje; o M2 corta o snapshot redundante |

## 7) M1 — Envio do movimento local em C++

Antes, o timer `SendMoveUpdate` do `BP_NetMovementClient2` mandava o frame 1 a 20 Hz, inclusive parado.
- Não mandava nada na hora de parar, pular ou girar.
- Marcava "no ar" em rampa (`isInAir` = |velocidade Z| > 0,1).
- Usava o Game Time, que zera a cada viagem de level.

Agora o `ANetMovementClient` manda depois que o pawn se moveu no frame.

| Quando | Envio |
|--------|-------|
| Andando (ou no ar, ou deslizando por 147/123) | `SendRateMovingHz` (30), no máximo 1 por frame do jogo: a 16 FPS saem ~16/s |
| Começou ou parou de andar, pulou ou aterrissou | Na hora, com a pose exata (o remoto para no ponto certo) |
| Parado, girou mais que `TurnSendThresholdDeg` (10°) | Na hora |
| Parado | Heartbeat a `SendRateIdleHz` (2/s) |

- `isInAir` = `CharacterMovement::IsFalling()`. O timestamp é o relógio monotônico do processo, que não zera na viagem.
- Na troca de envio (primeiro login com o M1), a zone vê um salto no timestamp uma vez e aceita (`Large move gap`).
- Nos remotos, a média de intervalo usada no atraso de exibição só conta frames em movimento. Assim, o heartbeat parado não deixa o remoto atrasado ao voltar a andar.

### 7.1 Ajustes (Details do `BP_NetMovementClient2` ou da instância no level, categoria **Umbra | Net | Send**)

| Propriedade | Padrão | Efeito |
|-------------|--------|--------|
| `bCppLocalSend` | ligado | Desligado = volta o timer do BP (20 Hz), sem recompilar |
| `SendRateMovingHz` | 30 | Frames/s andando |
| `SendRateIdleHz` | 2 | Heartbeat parado |
| `TurnSendThresholdDeg` | 10 | Giro parado que dispara envio |

### 7.2 O Blueprint

**Não precisa mexer.** Com `bCppLocalSend` ligado, o socket barra o frame 1 que vem do timer do BP. No painel aparece `move(1) N [C++] (BP barrado ~20/s)`.

Limpeza **opcional**, depois de validar: abra `BP_NetMovementClient2` → **Event Graph** → **Evento OnWSConnected** → apague o nó **Set Timer by Function Name** (`SendMoveUpdate`) e **Compile** + **Save**. O "BP barrado" some do painel. Se apagar, desligar `bCppLocalSend` deixa o jogador **sem envio**.

### 7.3 QA do M1 (PIE com 2 players)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | `umbra.net.stats 1`; B anda | `move(1) ~FPS..30 [C++]` andando; ~2 parado |
| 2 | B corre e solta a tecla; olhar pelo A com `umbra.net.debugremote 1` | A vê B parar no mesmo ponto, sem deslizar além |
| 3 | B pula e desce uma rampa andando | Pulo e aterrissagem na hora; sem animação de queda descendo a rampa |
| 4 | B parado gira a câmera/personagem | A vê o giro (antes só saía no próximo frame de 20 Hz) |
| 5 | Pedir o `move_stats` ao Claude | `gaps_over_250ms` perto de 0; `rejected` perto de 0 |
| 6 | Desligar `bCppLocalSend` na instância | Painel mostra `[BP]`, ~20/s como antes |

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Painel mostra `[BP]` | `bCppLocalSend` desligado ou módulo antigo | Ligar na categoria **Umbra / Net / Send**; recompilar |
| Ninguém vê o B andar | Timer do BP apagado e `bCppLocalSend` desligado | Religar `bCppLocalSend` |
| Remoto atrasado ao voltar a andar | Cliente que recebe sem o M1 | Recompilar os dois clients |

## 8) M2 — Zone enxuta e correção rápida

| Mudança | Onde | Efeito |
|---------|------|--------|
| Correção 123 por dessincronia com 3 recusas **e** ≥ 250 ms desde a primeira, no máximo 1 a cada 500 ms (antes: 30 recusas seguidas) | `MovementServer::shouldCorrectDesyncUnlocked` | O jogador volta ao lugar certo em ~0,3 s, sem o "congela e pula" de ~1,5 s |
| Snapshot de 10 Hz só como reserva: pula quem teve frame repassado nos últimos 450 ms; cid por mapa (antes: varredura por player) | `MovementServer::broadcastSnapshot` | Bem menos frames repassados. Morto, em loja ou parado sem cliente novo continua visível em até 0,5 s |
| Sem eco do move para o próprio remetente | `MovementServer::handleMoveUpdate` | −1 frame por move |
| 1º frame do cliente 0,3 s depois do connect | `ANetMovementClient::TickLocalSend` | Sem âncora/123 no login (o pawn já está na posição salva) |

### 8.1 QA do M2 (PIE com 2 players)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Logar os dois | Sem pulo ao entrar; `move_stats`: `corr_anchor` 0 |
| 2 | B anda, para, morre e renasce; A olha | Tudo visível como antes; B morto continua aparecendo para quem chega perto |
| 3 | A se afasta (fora da AOI) e volta com B parado | B aparece em até ~0,5 s |
| 4 | Pedir o `move_stats` | `snapshot_frames_per_s` bem abaixo de 12,9; `relay_frames_per_s` sem o eco |

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Remoto parado some ou demora para aparecer ao chegar perto | Cliente dele sem o M1 (sem heartbeat) e snapshot a cada 450 ms | Recompilar o client dele; o snapshot ainda cobre em até 0,5 s |
| Jogador "puxado de volta" com frequência | Recusas reais (velocidade/orçamento) | Ver `rej_*` no `move_stats`; o 123 agora vem em ~0,3 s em vez de ~1,5 s |

## 9) M3 — Dash previsto e correções suaves

| Mudança | Onde | Efeito |
|---------|------|--------|
| O dash local começa no frame do toque: varre o trajeto (parede/vão param, mobs e players atravessados), desliza e toca o Dodge na hora; o 149 sai junto | `UUmbraGameInstance::RequestPlayerDash` | O dash responde sem o atraso do ping |
| Distância e duração aprendidas do 147 kind 4 do próprio dash (antes do 1º: 450 uu / 200 ms, os padrões de `combat.dash.*`) | `HandleActorDisplacedMessage` | Mudou no Manager: vale a partir do 2º dash |
| O 123 do dash só confere: diferença até 100 uu segue; acima disso o deslize é redirecionado ao destino da zone | `HandlePlayerPositionCorrectionMessage` | Sem tranco quando bate |
| Recusa (150 status 1/2/3) volta deslizando ao ponto de saída em 0,15 s | `HandlePlayerDashResultMessage` | Sem esperar a correção da zone |
| Antes do 149 sai um frame 1 com a posição atual; durante o dash previsto o envio para até o 123 (no máximo 1 s) e durante qualquer deslize local | `ANetMovementClient::SendLocalMoveNow` / `TickLocalSend` | A zone não vê "velocidade impossível" nem pontos do meio do trajeto (`rej_guard`) |
| Trava do deslize aceita o ponto onde o cliente parou (parede/vão) se estiver no corredor do trajeto (≤ 120 uu da reta) e a trava tiver ≥ 300 ms | `MovementServer::isSweepStopPoint` | Antes: 3 s de recusa (`rej_guard`) e o player congelado para os outros depois de dash na parede |
| 123 com campo trailing `reason` (byte 22): 0 = teleporte/skill/âncora, 1 = correção de dessincronia. Correção ≤ 250 uu desliza em 0,1 s | `encodePlayerPositionCorrection` + handler do 123 | O "pulinho" de correção vira deslize; blink continua instantâneo |

**Protocolo:** opcode 123 = `[123][playerId:u32][x][y][z][yaw:f32][mode:u8][reason:u8]` (23 B). Cliente antigo lê 21/22 B; frame antigo sem o byte 22 vale `reason = 0`. Sem opcode novo (último em uso: 160).

**Console:** `umbra.net.dashpredict 1` (padrão) / `0` (comportamento antigo, para comparar). O painel `umbra.net.stats` mostra `Dash previsto (M3): N | erro médio X uu | redirecionados R | voltaram V`.

### 9.1 QA do M3 (PIE com 2 players)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | A dá dash em campo aberto (sem simlag) | Sai no toque; painel: erro médio < 30 uu, redirecionados 0 |
| 2 | `umbra.net.simlag 150` e repetir | O dash de A continua saindo no toque; B vê o dash de A ~75 ms depois (normal) |
| 3 | Dash contra parede e na beira de um vão | Para antes, como antes; sem volta |
| 4 | Dash em cooldown (forçar: dois toques rápidos depois do 1º) | O ícone barra; se passar, volta suave ("voltaram" sobe) |
| 5 | Dash atravessando mobs/players | Atravessa |
| 6 | `umbra.net.dashpredict 0` e repetir o 2 | O dash volta a esperar o ping (para comparar) |
| 7 | `move_stats` | `rej_guard`/`rej_speed` por dash ~0 (antes ~3–4 de guard por dash); `corr_desync` 0 |

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| "redirecionados" sobe sempre | Distância do Manager ≠ aprendida (1º dash) ou zone partindo de outro ponto | Ver o log `dash previsto conferido, erro X uu`; mandar o print do painel |
| Outro jogador vê você congelado ~3 s depois de dash na parede | Zone antiga (sem `isSweepStopPoint`) | Reiniciar a zone com o build do M3 |
| Dash não sai | `umbra.net.dashpredict 0` ou movimento travado (CC/loja) | Conferir o CVar e o 150 no log |

## 10) M4 — Remotos suaves

Tudo no cliente (`ANetMovementClient`, `HandleWorldPostActorTick` + `SmoothRemotePose`); sem mudança na zone nem no protocolo.

| Mudança | Antes | Agora |
|---------|-------|-------|
| Atraso de exibição | 1,5 × intervalo entre frames | igual (`InterpDelayFrames` 1,5). Opcional: + jitter × `InterpJitterMultiplier` + `InterpDelayMarginMs` (padrão 0 = desligado; ver 10.2). Quando muda, anda aos poucos (relógio de exibição a 0,9×–1,05×) |
| Frame atrasado | segue reto 120 ms e para seco | segue freando até parar em `MaxExtrapolationMs` (120): metade do alcance, menos "passo a mais" na parada |
| Jitter do painel | o snapshot de reserva (mesmo `tsMs`) contava como chegada | ignorado: o jitter mostra só a rede |
| "Pulo" da pose (frame chegou, extrapolação errou) | pula | o excesso vira desvio que some em `RemoteCorrectionBlendSec` (0,1 s). Acima de `SnapDistance` (teleporte) continua pulando |
| Giro | de frame em frame | no máximo `RemoteMaxTurnRateDeg` (720°/s), pelo caminho mais curto |
| Altura | reta entre dois frames | fora do ar, o Z segue o chão (`bRemoteGroundSnap`, ajuste até `RemoteGroundSnapMaxUu` = 60 uu) |

**Editor:** as opções ficam no BP do NetMovementClient → Details → **Umbra|Net|Interpolation**. Clique na **seta amarela (Reset to Default)** de qualquer opção com valor salvo para usar os padrões do C++ (`InterpDelayFrames` 1,5, `InterpJitterMultiplier` 0, `InterpDelayMarginMs` 0, `MaxExtrapolationMs` 120).

### 10.2 Primeira tentativa (revertida)

A 1ª versão usava atraso = intervalo + 2 × jitter + 10 ms e extrapolação de 250 ms. No teste (2 clients a ~12 FPS) o remoto ficou com 200–250 ms de atraso e dava passos a mais ao parar. Duas causas: o jitter do painel estava inflado pelo snapshot de reserva (358 ms sem lag, corrigido) e, a 12 FPS, o próprio quadro (80 ms) entra no jitter. O 1,5 frame já não congelava com simlag ±30, então a adaptação ficou desligada por padrão.

**Console `umbra.net.remotesmooth`** (soma dos bits, padrão 15): 1 = correção suave, 2 = giro limitado, 4 = pés no chão, 8 = extrapolação freando. `0` = remotos como antes do M4. Serve para comparar no PIE sem recompilar (ex.: `umbra.net.remotesmooth 14` desliga só a correção suave).

**Correção suave (2ª versão):** só entra no desvio o que é descontinuidade da pose calculada (pose deste frame × pose do frame anterior + velocidade do trecho). A 1ª versão comparava com a pose exibida e, a 12 FPS, tratava o andar normal como erro: o boneco ficava para trás e continuava deslizando depois de parar.

**Painel `umbra.net.stats`:** cada remoto ganhou `corr X uu (N/s)` = tamanho médio e frequência das correções suavizadas (o que antes era pulo).

### 10.1 QA do M4 (PIE com 2 players)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Sem simlag: B anda em zigue-zague e para; A olha | Movimento liso; `atraso` como no M0; para sem passos a mais; `jitter` baixo (< 20 ms) |
| 2 | `umbra.net.simlag 150 30` e repetir | Sem pulos visíveis; `congelado` ~0% |
| 3 | `umbra.net.simlag 150 30 2` (picos) | Nos picos o boneco desacelera e retoma deslizando; `corr` sobe, mas sem "teleporte" |
| 4 | B sobe e desce rampa/morro | Pés no chão, sem flutuar nem afundar |
| 5 | B parado gira com a mira | Giro liso, sem degraus de 10° |
| 6 | B dá dash e pula | Dash como no M3; no pulo o Z é o recebido (sem grudar no chão) |

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Remoto atrasado demais sem lag | Valores salvos no BP (`InterpDelayFrames` > 1,5, `InterpJitterMultiplier` > 0) | **Reset to Default** nas opções de **Umbra\|Net\|Interpolation** |
| Passos a mais quando o remoto para | `MaxExtrapolationMs` alto salvo no BP | **Reset to Default** (120) |
| Remoto "patina" (desliza sem andar) após pico | `RemoteCorrectionBlendSec` alto | Baixar para 0,05–0,1 |
| Remoto afunda em ponte/escada | Trace achou o chão de baixo dentro do limite | Baixar `RemoteGroundSnapMaxUu` ou desligar `bRemoteGroundSnap` e avisar |
| Giro lento demais | `RemoteMaxTurnRateDeg` baixo | Subir (0 = sem limite) |

## 11) M5 — NPCs no buffer de interpolação

Antes, cada 102 virava um alvo: o NPC andava até ele numa velocidade estimada pela distância ÷ tempo desde o pacote anterior. Com jitter, a velocidade oscilava ("anda, para, anda"). Num pico, o NPC chegava ao alvo e ficava parado esperando. O giro era instantâneo, em degraus.

Agora o 102 entra no **mesmo buffer dos remotos** (M4), extraído para `Network/UmbraInterpBuffer.h`.

| Mudança | Onde | Efeito |
|---------|------|--------|
| 102 com `serverMs` e `flags` trailing | `MovementProtocol.hpp`, `NpcManager::toStatePayload` | O espaçamento entre frames vem do relógio da zone, sem o jitter da rede |
| 102 na hora quando o NPC **para** ou muda de `aiState` | `NpcAiSystem::tick` (throttle) | O NPC para no ponto exato. As taxas continuam 8 Hz passeando e 16 Hz em Chase/Return |
| Pose no instante "agora − 1,5 intervalo", extrapolação que freia (120 ms), correção suave (0,1 s) e giro limitado (720°/s) | `AUmbraNpcCharacter::ApplyMovementSample` / `TickInterpolation` | NPC liso com lag e picos |
| Frame de parada (bit "andando" = 0) não extrapola | idem | Sem "passo a mais" ao parar |
| Saída do repouso: amostra parada um intervalo antes do 1º frame andando | `ApplyMovementSample` | O NPC não "desliza" desde a última parada |
| Golpe/cast do NPC (`PlayBasicAttackMontage` / cast 97): o atraso vai até a parada; a diferença vira deslize de 0,1 s | `CatchUpInterpolation` (handlers no `UmbraGameInstance.cpp`) | O mob não bate antes de chegar |
| Alcance do auto-ataque pelo último XY do servidor | `UmbraAutoAttackComponent` (`GetServerLocation`) | O atraso de exibição não gera recusa de alcance |
| Trace de chão só em objetos de cenário (WorldStatic/WorldDynamic) | `TrySampleFloorCapsuleZ` | Antes, a cada chamada montava a lista de **todos** os personagens do mundo (N² por frame) |
| NPC parado não faz trace nem `SetActorLocation` | `TickInterpolation` | Menos custo com muitos NPCs |
| Deslize 147 (repulsão/puxão) continua com prioridade; no fim, a trilha recomeça no destino | `Tick` | Igual ao M4 dos remotos |
| Spawn/refresh (100) zera a trilha | `ApplySpawnRefresh` / `ApplyStateUpdate` | O buffer não puxa o NPC de volta |

**Relógio:** igual ao dos remotos: o deslocamento zone→local é o **menor visto** e sobe devagar (deriva por tempo, ~0,6/s). Ele não depende do 160. Há um relógio só para todos os NPCs (`FUmbraSenderClock`).

**Zone antiga** (102 de 29/30 B): o buffer usa a hora de chegada e deduz "andando" pela distância. Funciona, mas com o jitter da rede.

**Editor:** nada. Tudo em C++.

### 11.1 Protocolo — opcode 102 (`NpcStateUpdate`)

| Byte | Campo |
|------|-------|
| 0 | `102` |
| 1–4 | `npcId:u32` |
| 5–12 | `hp:i32`, `maxHp:i32` |
| 13–28 | `x`, `y`, `z`, `yaw` (`f32`) |
| 29 | `aiState:u8` |
| 30–33 | **M5** `serverMs:u32`: relógio monotônico da zone (o mesmo do 160) na hora da pose |
| 34 | **M5** `flags:u8`: bit 0 = andando neste tick da IA |

- **Total:** 35 B.
- **Cliente antigo:** exige pelo menos 29 B e ignora os bytes 30–34.
- **Cliente novo com zone antiga:** sem `serverMs`, usa a hora de chegada.
- **Opcodes:** nenhum novo; o último em uso continua sendo o 160.

### 11.2 Console

| Comando | Efeito |
|---------|--------|
| `umbra.net.npcinterp 1` (padrão) / `0` | Buffer do M5 / comportamento antigo (para comparar no PIE sem recompilar) |
| `umbra.net.stats 1` | Nova linha `NPCs N (buffer M5): atraso médio X ms \| extrap % \| congelado % \| corr X uu (N/s) \| teleportes N`. `extrap` e `congelado` são % do tempo **em movimento** |
| `umbra.net.debugremote 1` | Também desenha os NPCs: amostras (verde), pose exibida (amarelo), linha até a última amostra (vermelho) |

> As estatísticas são por mundo. O relógio dos NPCs é um só por processo: no PIE com 2 players os dois clients o compartilham, o que é inofensivo porque a zone é a mesma.

### 11.3 QA do M5 (PIE com 2 players)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Zone e módulo novos; `umbra.net.stats 1`; puxar um mob e correr em círculo | Mob persegue liso, sem "anda e para"; linha NPCs com `congelado` ~0% |
| 2 | `umbra.net.simlag 150 30 2` e repetir o 1 | Sem degraus nem pausas; nenhum `102 teleporte` no log fora de respawn |
| 3 | Parar e deixar o mob bater | Ele para no ponto certo e o golpe sai depois de chegar |
| 4 | Repulsão/puxão no mob | Deslize do 147 como antes; depois segue sem voltar |
| 5 | `umbra.net.npcinterp 0` e repetir o 2 | Volta o comportamento antigo (para comparar) |
| 6 | Auto-ataque num mob que se aproxima | Sem "Fora de alcance" a mais |
| 7 | Mob passeando (Wander) e voltando ao home (Return) | Anda e para sem deslizar além; gira liso |
| 8 | Comparar `NPC(102) recebidos/s` com a linha de base (§5.1) | Parecido; sobe só pelos frames de parada |

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Linha "NPCs: nenhum no buffer" | `umbra.net.npcinterp 0` ou módulo antigo | `umbra.net.npcinterp 1`; recompilar |
| Mob "passo a mais" ao parar | Zone antiga (sem o bit andando) | Reiniciar a `zone_server` nova |
| Mob atrasado demais (~200 ms) passeando | Atraso é 1,5 × intervalo: Wander manda a 8 Hz | Esperado; em Chase cai para ~94 ms |
| Mob bate antes de chegar | Golpe veio sem frame de parada (mob atacando andando) | Mandar o log; o catch-up só atua quando a última amostra é de parada |
| Mob afunda/flutua em ponte | Trace de chão agora pega WorldStatic e WorldDynamic | Conferir a colisão do piso; avisar |
| Log `102 teleporte` repetido | Respawn, volta ao home forçada ou NPC > 500 uu do último frame | Normal em respawn; se repetir em perseguição, mandar o log |

## 12) Referência de código

- Servidor:
  - `src/zone/MovementProtocol.hpp` (160);
  - `src/zone/MovementServer.hpp` (`MoveStats`, `moveStatsJson`, branch do 160);
  - `src/admin/ServiceAdminRegister.cpp` (`move_stats`);
  - `tests/test_zone.cpp` (`NetTimeSyncProtocolTest`).
- Cliente:
  - `UmbraEternumUE/Source/UmbraEternumUE/Network/UmbraWSClient.{h,cpp}`;
  - `UmbraEternumUE/Source/UmbraEternumUE/Network/NetMovementClient.{h,cpp}`;
  - `UmbraEternumUE/Source/UmbraEternumUE/Network/UmbraInterpBuffer.h` (M5: buffer compartilhado);
  - `UmbraEternumUE/Source/UmbraEternumUE/Actors/UmbraNpcCharacter.{h,cpp}` (M5: NPC no buffer).
- Servidor (M5): `src/zone/NpcAiSystem.cpp` (frame de parada), `src/zone/NpcManager.cpp` (`toStatePayload`), `tests/test_zone.cpp` (`NpcStateProtocolTest`).
- Relacionados: `GUIA_INTERPOLACAO_REMOTOS_UE561.md`, `GUIA_DASH_UE561.md`, `GUIA_NAVMESH_UE561.md`.

**Fim do guia.**
