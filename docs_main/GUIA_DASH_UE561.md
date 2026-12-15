# GUIA — Dash universal: toque duplo na direção, i-frames contra skill shot e ícone de cooldown (UE 5.6.1)

Qualquer classe dá um dash curto em qualquer direção tocando duas vezes rápido uma tecla de movimento (W/A/S/D ou setas). O **C++ já resolve tudo**: detecção do toque duplo, envio do pedido, validação no servidor (cooldown, CC, loja), deslize com colisão, i-frames contra skill shots, anim de esquiva e o ícone com cooldown. O Blueprint só define a parent class, o layout e os assets.

## Objetivo

- O jogador desvia de skill shots (áreas, linhas, cones e projéteis de mobs e de outros players no duelo) com um dash de 450 uu e cooldown de 5 s.
- Opcodes novos: **149** (`PlayerDashRequest`, cliente → zone) e **150** (`PlayerDashResult`, zone → dono). O **147** ganhou o kind **4 = Esquiva**.
- **Não muda:** frames de movimento (25B/34B), o 123 e as skills de investida/salto (kinds 2 e 3).

## Dados / Configuração

**Manager → Fórmulas de combate → seção "Dash (esquiva)"** → ajustar → **Salvar**. O Manager grava em `combat_formula_settings` e manda `reload_combat_formulas` para as zones: vale no próximo dash, **sem reiniciar a zone**. O ícone recebe o cooldown novo no 150.

SQL (uma vez):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_combat_formula_settings_dash.sql
```

| Campo no Manager | Coluna | Padrão | Limite | Uso |
|------------------|--------|--------|--------|-----|
| Distância (uu) | `dash_distance` | 450 | 100–1500 | Distância do dash (para antes de parede; atravessa mobs e players) |
| Duração do deslize (ms) | `dash_duration_ms` | 200 | 80–1000 | Duração do deslize e do estado Dodge do ABP |
| Cooldown (ms) | `dash_cooldown_ms` | 5000 | 500–120000 | Cooldown (o ícone recebe o valor no 150) |
| Invulnerabilidade (ms) | `dash_dodge_ms` | 200 | 0–1000 | i-frames contra skill shot (0 = só desvio pela posição) |

**Ordem de prioridade:** banco (Manager) > `config/server.json` `combat.dash.*` > padrão do código. Sem o SQL, a zone usa o `server.json` (exemplo em `config/server.json.example`) e o Manager avisa ao salvar.

A zone loga a origem dos valores no boot e a cada reload: `[CombatCoreEngine] dash (banco): distância=450 duração=200ms cooldown=5000ms i-frames=200ms`.

-------|---------|--------|-----|
| `combat.dash.distance` | 450 | 100–1500 uu | Distância do dash (para antes de parede no cliente) |
| `combat.dash.duration_ms` | 200 | 80–1000 | Duração do deslize e do estado Dodge do ABP |
| `combat.dash.cooldown_ms` | 5000 | 500–120000 | Cooldown (o ícone recebe o valor no 150) |
| `combat.dash.dodge_ms` | 200 | 0–1000 | i-frames contra skill shot (0 = só desvio pela posição) |

A zone loga os valores no boot: `[CombatCoreEngine] dash: distância=450 duração=200ms cooldown=5000ms i-frames=200ms`.

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (classe `UmbraDashIndicatorWidget`, variáveis `bIsDodging`/`DodgeDirIndex` no anim instance).
2. **Parar o PIE** antes de editar o Designer.
3. `zone_server` recompilado e **reiniciado**.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| `WBP_DashIndicator` (novo) | `/Game/UI/HUD/WBP_DashIndicator` | `UmbraDashIndicatorWidget` |
| Ícone do dash (provisório) | `/Game/Widgets/UI/CharacterInfo/CharacterInfo_Icons/dodge` | — |
| HUD que recebe o ícone | `/Game/Widgets/HUD/WBP_PlayerHUD` (em `HB_VitalsRow`, depois do `BTN_AutoAttack`) | `UmbraPlayerHudWidget` |
| ABP do player | `/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid` | `UmbraNpcAnimInstance` |

---

## 1) Designer — `WBP_DashIndicator`

> **Já criado via MCP (2026-12-11):** `WBP_DashIndicator` com a hierarquia abaixo (40 × 40, ícone `dodge`, overlay preto 60 %), já colocado no `WBP_PlayerHUD` dentro de `HB_VitalsRow`, depois do `BTN_AutoAttack` (padding 6/0/4/0, centralizado). Os passos do §1.2 ficam como referência para refazer ou trocar o ícone.
>
> O preview do Designer mostra o "5" e a barra porque não roda o C++; no jogo o `NativeConstruct` esconde os dois até haver cooldown.

### 1.1 Hierarquia

```
[RootCanvas — Canvas Panel]
  DashRoot           ← Size Box 40 x 40 (slot do canvas 40 x 40)
    DashOverlay      ← Overlay
      DashIcon         ← Image (ícone do dash)            BindWidgetOptional
      CooldownOverlay  ← Image (escurecido por cima)      BindWidgetOptional
      CooldownBar      ← ProgressBar (opcional)           BindWidgetOptional
      CooldownText     ← TextBlock centralizado           BindWidgetOptional
```

**Trocar o ícone:** selecionar `DashIcon` → **Brush → Image** → sua textura → **Compile** + **Save**.

### 1.2 Criar o widget

1. Content Browser → `/Game/UI/HUD` → botão direito → **User Interface → Widget Blueprint** → escolher a parent **UmbraDashIndicatorWidget** → nome `WBP_DashIndicator`.
2. Montar a hierarquia acima. Renomear **exatamente** como na tabela (maiúsculas importam) e deixar **Is Variable** ligado.
3. `DashIcon`: Brush = `T_Icon_Dash`, alinhamento **Fill/Fill**.
4. `CooldownOverlay`: Brush = cor preta com **Alpha 0,6** (ou um material com o escalar `Percent` para o efeito de "relógio"), Visibility = **Collapsed**.
5. `CooldownText`: fonte 18, **Justification = Center**, sombra ligada, Visibility = **Collapsed**.
6. `CooldownBar` (opcional, alternativa ao overlay): Fill Type **Bottom to Top**, Visibility = **Collapsed**.
7. **Compile** + **Save**.
8. Abrir o HUD do jogo → arrastar `WBP_DashIndicator` da Palette (**User Created**) para perto da skillbar → **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `DashIcon` | `UImage` | Não | Fica cinza (`CooldownTint`) durante o cooldown, branco quando pronto |
| `CooldownOverlay` | `UImage` | Não | Aparece no cooldown; com material, recebe `Percent` (1 = cheio → 0 = pronto) |
| `CooldownBar` | `UProgressBar` | Não | `Percent` = fração que falta |
| `CooldownText` | `UTextBlock` | Não | Segundos que faltam (`4`, `3`... `0,4`) |

Ajustes no **Class Defaults** do WBP: `Cooldown Tint` (cor do ícone em cooldown) e `Overlay Percent Param` (nome do escalar, padrão `Percent`).

### 1.3 Material do overlay (opcional, "relógio" radial)

`/Game/UI/HUD/M_DashCooldown` — Material Domain **User Interface**, Blend **Translucent**. Grafo:

```
TexCoord → (U-0,5, V-0,5) → Atan2 → (/ 2π + 0,5) = ângulo 0..1
ângulo  → If (A < Percent) → 1 / 0 → × 0,6 → Opacity
Cor final: preto
ScalarParameter "Percent" (default 1)
```

Usar o material no Brush do `CooldownOverlay`. Sem ele o overlay só aparece e some.

---

## 1.4) ABP — estado de esquiva

Montado via MCP no `ABP_PlayerHumanoid` pelo mesmo método do knockback/puxão (árvore de blends, sem state machine; ver `GUIA_ANIMACAO_LOCOMOCAO_UE561.md` §1.1):

```
DodgeAnim = Blend by Int (DodgeDirIndex)  [DodgeFwd, DodgeBwd, DodgeLeft, DodgeRight]  0,05 s (sem loop)
Dodging   = Bool bIsDodging   T: DodgeAnim   F: Shoved     0,05 / 0,15 s   [reset]
Stun      = Bool bIsStunned   T: StunLoop    F: Dodging    (antes: F = Shoved)
```

- Cada Sequence Player tem o pino **Sequence** ligado a `DodgeFwdSequence`, `DodgeBwdSequence`, `DodgeLeftSequence`, `DodgeRightSequence` (C++). Nenhum tem asset fixo.
- `DodgeDirIndex`: **0** frente, **1** trás, **2** esquerda, **3** direita, em relação ao facing.
- Clipes: chaves `dodge_fwd`, `dodge_bwd`, `dodge_left`, `dodge_right` do `anim_set_json`. Direção vazia usa `dodge_fwd`; sem nenhuma, `/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash`.
- **Manager:** **Classes** → selecionar a classe → grupo **"Esquiva do dash (toque duplo na direção)"**, logo abaixo de "CC e status" → colar o path do AnimSequence (`/Game/.../A_Dodge_Fwd`) em cada direção → **Salvar**. Relogue o personagem no PIE para carregar os clipes novos.
- O estado dura `combat.dash.duration_ms` (200 ms) e volta com blend de 0,15 s; um clipe longo é cortado. Para o clipe inteiro caber, ajuste o **Play Rate** do Sequence Player (Details) ou exporte o clipe com ~0,3 s.
- Pré-requisito: o módulo recompilado com as 4 variáveis (senão o Get não encontra o membro).

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Toque duplo | `Core/UmbraSkillbarInputProcessor.cpp` | Mesma tecla de direção 2× dentro da janela (250 ms); ignora repetição de tecla segurada, foco de texto e a janela do outro client do PIE. Diagonal: soma as outras teclas de direção seguradas |
| Pedido | `Core/UmbraGameInstance.cpp` → `RequestPlayerDash` | Bloqueia localmente em cooldown, CC, loja ou deslize em curso; converte a direção pela câmera (mesmo referencial do `DoMove`); envia o **149**; liga o cooldown otimista no ícone; para de seguir player |
| Resposta | `UmbraGameInstance.cpp` → `HandlePlayerDashResultMessage` | **150**: ok/cooldown ajustam o tempo; recusa (CC, morto, loja) libera o ícone. Dispara `OnDashCooldownChanged` |
| Deslize | `HandleActorDisplacedMessage` + `TickLocalDisplacement` | 147 kind 4 + 123 varrido: o pawn local desliza e para antes de parede. Nos remotos, o mesmo 147 chama `ANetMovementClient::BeginRemoteDisplacement`: o boneco desliza de onde está até o destino na duração do dash (ease-out), e os StateUpdates que chegam no meio só entram na trilha, sem teleporte |
| Anim | `Animation/UmbraNpcAnimInstance.cpp` → `BeginDodge` | `bIsDodging` pela duração + `DodgeDirIndex` |
| Ícone | `UI/UmbraDashIndicatorWidget.cpp` | Ouve o delegate; só faz tick durante o cooldown; hook cosmético `OnDashReadyCosmetic` (som/brilho) |
| Preferência | `Core/UmbraGameInstanceClientSettings.cpp` | `IsDashDoubleTapEnabled`, `GetDashDoubleTapWindowMs`, `SetDashDoubleTapAndSave(bEnabled, WindowMs)` (120–500 ms), salvos no slot de settings |
| Servidor | `src/zone/CombatCoreEngine.cpp` → `processPlayerDash` | No combat worker: cooldown, posição, loja, vivo, `canMove` (stun/root); cancela o cast em curso (devolve mana/CD, como andar); 147 kind 4 + `teleportPlayer` varrido; 150 ao dono |
| i-frames | `collectShapeEnemies` / `collectShapePlayersForNpc` | Durante `dodge_ms` o player some das formas e projéteis (skill shot). **Skill com alvo e ataque básico continuam acertando** |

> **Não** adicione lógica no Event Graph. O único evento de BP é `OnDashReadyCosmetic`, só para som/animação de UI.

---

## 4) Protocolo

### Opcode 149 (`PlayerDashRequest`, cliente → zone) — **novo**

```
[149][yawDeg:f32]   5 bytes, little-endian
```

`yawDeg` = direção no mundo (0 = +X, 90 = +Y). NaN/Inf é descartado. Rate-limit por conexão de 150 ms no `MovementServer` (só enfileira; a validação é no worker).

### Opcode 150 (`PlayerDashResult`, zone → dono) — **novo**

```
[150][status:u8][cooldownMs:u32][totalCooldownMs:u32]   10 bytes
```

| status | Significado | cooldownMs |
|--------|-------------|------------|
| 0 Ok | Dash feito | cooldown cheio |
| 1 OnCooldown | Recusado: em cooldown | quanto falta |
| 2 Blocked | Recusado: stun/root | 0 |
| 3 Unavailable | Recusado: morto, loja aberta ou sem posição | 0 |

### Opcode 147 (`ActorDisplaced`) — kind novo

`kind = 4` (**Dodge**): o dash universal. Mesmo layout de 33 bytes. Cliente antigo não toca anim de knockback para kind ≥ 2.

### Regras do servidor (resumo)

- Cooldown e i-frames em memória por player (sem DB).
- Durante o cast: o dash **cancela** o cast (opcode 122, motivo "andou": mana e CD devolvidos).
- O dash não passa pelo orçamento de velocidade do movimento: usa `teleportPlayer` com a trava de posição, igual à investida.

---

## 6) QA (PIE, 2 players)

1. **Básico:** W W → dash para a frente da câmera; S S, A A, D D nas outras direções. Segurando W e tocando D D → diagonal.
2. **Cooldown:** ícone escurece com contagem; um novo toque duplo antes de 5 s não faz nada; no fim o ícone volta ao branco.
3. **Outro client:** o player 2 vê o player 1 deslizar (e a anim de esquiva, se o 1.4 foi feito).
4. **Parede:** dash contra parede para antes dela, sem atravessar.
4.1 **Mob/player no caminho:** o dash **passa direto** por mobs e outros players (só parede e vão sem chão param).
4.2 **Manager:** mudar o cooldown para 2000 → **Salvar** → o próximo dash já usa 2 s, sem reiniciar a zone.
5. **Skill shot de mob:** mob `tg_*` (templates 28, 23, 24, 18, 17, 22, 11) com telegraph → dash para fora antes do fim do cast → sem dano. Dash **dentro** da área no instante do impacto também não leva dano (i-frames).
6. **Projétil (duelo):** player 2 lança Lâmina Precisa → player 1 faz dash através → sem dano.
7. **Skill com alvo:** skill de alvo único durante o dash → **acerta** (correto).
8. **CC:** stunado ou enraizado → nada acontece; log `PlayerDashResult (150): status=2` se o cliente enviou.
9. **Cast:** começar uma skill com cast time e fazer dash → cast cancelado, mana devolvida.
10. **Chat:** digitando "ww" no chat → **não** dá dash.

---

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Toque duplo não faz nada | Preferência desligada ou janela curta | `SetDashDoubleTapAndSave(true, 300)`; conferir log `Dash (149) enviado` |
| Log do 149 sai mas não há deslize | Zone antiga (sem o opcode) | Recompilar e reiniciar a `zone_server` |
| Ícone não aparece | WBP sem a parent ou fora do HUD | Parent = `UmbraDashIndicatorWidget`; arrastar para o HUD |
| Ícone entra em cooldown e volta na hora | Servidor recusou (status 2/3) | Ver o log `PlayerDashResult (150): status=` |
| Personagem anda de costas no dash | ABP sem o estado Dodge | Fazer o §1.4 ou aceitar a anim de corrida |
| Dash vira teleporte no outro client | Client sem o deslize remoto (UE não recompilado) ou `bCppRemoteInterpolation` desligado | Recompilar o UE; conferir **Umbra / Net / Interpolation** no `BP_NetMovementClient2`. O log `BeginRemoteDisplacement` deve aparecer no client que assiste |
| Levou dano de skill shot durante o dash | Impacto depois dos i-frames, ainda dentro da área | Aumentar `combat.dash.dodge_ms` ou a distância |
| Dash muito curto/longo | Config | Manager → Fórmulas de combate → Dash → **Salvar** |
| Manager: "o dash precisa do SQL" | Colunas `dash_*` ausentes | Rodar `add_combat_formula_settings_dash.sql` e salvar de novo |
| Dash ainda para em mob | Mesh/cápsula do mob com tipo de objeto diferente de Pawn | Conferir **Collision → Object Type = Pawn** na cápsula do BP do mob |

---

## 8) Fora da v1

- Custo de stamina, cargas (2 dashes), cooldown por classe ou pelo Manager.
- Checkbox na tela de Opções (as funções de settings já existem em C++; falta o bind no `UmbraOptionsWidget`).
- Chaves de anim de esquiva por classe no `anim_states_json`.
