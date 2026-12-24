# Plano — Combate action (UE 5.6.1)

Origem (2026-12-23): testando a câmera de ação (V), o usuário decidiu levar o combate para um estilo action:
- sem auto-ataque;
- o LMB ataca;
- cada golpe tem uma cápsula de acerto;
- mais tarde: bloqueio, parry, estamina, corrida e mecânicas próprias de cada classe.

Começa pela Barbarian; as outras classes herdam a cápsula padrão.

Guia do usuário: `docs_main/GUIA_COMBATE_ACTION_UE561.md`.

## 1) Decisões do usuário

| Tema | Decisão |
|------|---------|
| Quem decide o acerto | **Servidor**: cápsula + compensação de latência. O teste é com o lagsim |
| Clique direito | Vira **bloqueio** (A3); o menu de contexto vai para **Alt + RMB** |
| Modos | O modo ação (V) liga o combate action; o clássico (alvo + auto-ataque) fica intacto até o teste aprovar |
| Dash | Mais cargas: o dash passa a gastar **estamina**, que também alimenta a **corrida** (nova) |
| Bloqueio | Barra de guarda de **100**, separada da estamina. Ela é gasta pelo dano bloqueado **e se esgota sozinha, devagar, enquanto o bloqueio está ativo**, para ninguém ficar sempre em guarda |
| Animações | Novas por classe: corrida, bloqueio, parry e quebra de guarda |
| Ajustes | **Tudo configurável no Manager** |

## 2) Fases

| Fase | Conteúdo | Estado |
|------|----------|--------|
| A0 | Magnetismo da mira: alvo perto da cruz, o alvo atual fica, a cruz muda de cor | Codada (2026-12-23), aguardando compilar e testar no PIE |
| A1 | Básico action: o LMB golpeia na direção da cruz, a zone testa as cápsulas da etapa do combo no contato e volta no tempo o atraso de visão do cliente. Skill de alvo único usa o alvo da cruz. Sem auto-ataque no modo action | Codada (2026-12-23): zone, testes, SQL, PHP, Manager e UE; aguardando SQL, compilação e PIE |
| A2 | Estamina (100): o dash gasta estamina (cargas), corrida com Shift e regeneração após uma pausa. Opcodes 164 (corrida) e 165 (estamina e guarda). Barra no HUD. Animação de corrida | Código feito (sem commit); animações na fila (§6) |
| A3 | Bloqueio (RMB segurado): reduz o dano frontal; a guarda é gasta pelo dano bloqueado e se esgota devagar enquanto ativa; quebra de guarda (atordoamento curto) e parry no início do bloqueio. Opcode 166. Menu de contexto em Alt + RMB | Código feito (sem commit); animações na fila (§6) |
| A4 | Mecânicas por classe (golpe carregado, esquiva perfeita, escudo...) | A desenhar com o usuário |
| A5 | NPCs: aviso visual e tempo fixo de golpe para dar para bloquear e aparar | A fazer |

## 3) A1 em detalhe

### Protocolo (campos no fim; frames antigos continuam valendo)

| Opcode | Campo novo | Uso |
|--------|------------|-----|
| 98 (cliente → zone) | `[flags:u8][aimYawCdeg:i16][viewDelayMs:u16]` | bit0 = golpe action (o alvo é ignorado); direção da mira em centésimos de grau; atraso de visão do cliente |
| 99 (zone → clientes) | `[aimYawCdeg:i16][hitShapesJson:u16+UTF-8]` depois do `comboStep` | Direção do golpe; cápsulas só com a depuração ligada |

### Zone

- `processBasicAttack`, no golpe action: sem alvo e sem teste de alcance; mesmo cooldown, combo e fases. O dano sai no contato (`scheduleBasicHit` guarda a etapa).
- `resolveActionBasicHit`:
  - usa a posição atual do atacante e a direção do clique;
  - pega as cápsulas da etapa (`skills.hit_shapes_json`, ou a padrão pelo `range_max`);
  - testa os alvos na posição de `min(viewDelayMs, action_lagcomp_max_ms)` atrás (`PositionHistory`);
  - aplica o dano em até `action_max_targets` alvos (`applyBasicHitToTarget`, o mesmo dano do básico com alvo).
- `PositionHistory` (`src/zone/LagCompensation.hpp`): posições de players e NPCs a cada ~50 ms, gravadas no worker, com 1 s de memória e interpolação entre amostras.
- `StrikeHitShapes.hpp`: lê o JSON (com limites) e testa as cápsulas (segmento + raio + altura; o raio do corpo do NPC conta).

### Cliente

- **Cruz:** `UUmbraPlayerSelectionComponent::FindAimAssistTarget` (A0). A cruz muda de cor.
- **Golpe:** `UUmbraBasicAttackComponent::TryBasicAttack`, com a câmera de ação:
  - mira no alvo do magnetismo ou no ponto sob a cruz;
  - vira o personagem e manda o 98 action;
  - o atraso vem de `ANetMovementClient::GetViewDelayMs` (RTT/2 + atraso de exibição dos remotos).
- **Controller:** no modo action o LMB golpeia e só seleciona quem estiver na cruz. Ligar o modo solta o engajamento do auto-ataque.
- **Skills:** a de alvo único (`aim_mode 0`) troca a seleção para o alvo da cruz antes de resolver o alvo.
- **Depuração:** `umbra.ShowHitCapsules 1` desenha as cápsulas que chegam no 99.

## 4) A2/A3: rascunho do desenho

- **Estamina:** o servidor é a autoridade. A zone soma e gasta; o cliente só mostra e prevê.
  - Manager: máximo, regen/s, pausa antes da regen, custo do dash, gasto da corrida por segundo, velocidade da corrida.
  - O dash continua com i-frames; o cooldown fixo passa a ser só um intervalo mínimo entre dois dashes.
- **Corrida:** Shift segurado manda o 164 (liga/desliga). A zone aplica o multiplicador de velocidade e o anti-cheat de velocidade aceita o novo teto. Acabou a estamina, a corrida para.
- **Guarda:** 100 pontos.
  - Enquanto o RMB está segurado, gasta X/s.
  - Dano bloqueado (frontal, ângulo no Manager) é reduzido em % e gasta guarda × fator.
  - A regeneração começa depois de uma pausa sem bloquear.
  - Guarda zerada = quebra de guarda (atordoamento de N ms).
  - Parry: golpe recebido nos primeiros N ms do bloqueio = dano zero e atordoamento curto no atacante.
- **Sincronia:** o 165 leva estamina e guarda ao dono, quando mudam e a cada ~250 ms.

## 5) A2/A3: como ficou (2026-12-23)

Guia do usuário: `docs_main/GUIA_ESTAMINA_GUARDA_UE561.md`.

- **Opcodes:** 164 (cliente → zone, corrida/guarda), 165 (zone → dono, estado kind 0 e ajustes kind 1) e 166 (zone → AOI: eventos de guarda e corrida).
- **Zone:** regras puras em `src/zone/ActionVitals.hpp`.
  - O dash gasta estamina; o cooldown fixo virou só o intervalo mínimo `dash_min_interval_ms`.
  - A guarda entra só nos golpes diretos: básico e skill de player, básico e skill de NPC. DoT e reflexo passam direto.
  - Parry e quebra atordoam por um caminho próprio: garantido, sem resistência a CC nem retorno decrescente, e respeitando chefe imune. O buff usa id na faixa dos efeitos de conjunto e fica só em memória.
- **Cliente:**
  - a previsão mora no `UUmbraGameInstance`;
  - a entrada fica no `UUmbraActionVitalsComponent` (Shift; RMB direto no `InputComponent`, sem consumir);
  - a pose sai do `anim_set_json` (`guard_*`, `sprint`), sem mexer no ABP.

**Limites da v1:**
- Erguer a guarda exige a arma sacada, como o golpe action.
- O parry de uma skill de NPC zera o dano, mas os efeitos da skill (CC, DoT) ainda se aplicam.
- Player remoto que entra na AOI com a guarda já erguida só mostra a pose no próximo evento.
- Sprint fica no Shift fixo; um Shift+tecla de skill andando também corre.

## 6) Fila de animações (Blender)

Para cada classe (Barbarian, DarkMage, Martial, Templar, Alchemist, Assassin), no rig do Manequim:

| Clipe | Chave no `anim_set_json` | Notas |
|-------|--------------------------|-------|
| Guarda parada (loop) | `guard_idle` | Arma à frente do corpo; o Martial com os braços |
| Guarda andando (loop, 4 direções) | `guard_walk` | Passos curtos (velocidade em guarda 50%) |
| Corrida (loop) | `sprint` | Mais inclinada que o run; arma junto ao corpo |
| Golpe segurado (≤ 0,4 s) | `guard_block` | Recuo curto do tronco |
| Parry (≤ 0,5 s) | `parry` | Desvio da arma para o lado |
| Guarda quebrada (~1,2 s) | `guard_break` | Desequilíbrio, braços abertos; casa com o atordoamento |
