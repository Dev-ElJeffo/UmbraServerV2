# GUIA — Estamina, corrida e guarda (combate action A2/A3, UE 5.6.1)

Estamina e guarda são as duas barras novas do combate action. A **zone** é a autoridade das duas, e o cliente só prevê entre um pacote e outro.

**Estamina:**
- O **dash** gasta estamina: as cargas são o máximo dividido pelo custo (100 ÷ 25 = 4 dashes seguidos).
- A **corrida** (Shift) gasta por segundo.
- Ela volta depois de uma pausa sem gastar.

**Guarda** (botão direito segurado, no modo de ação):
- Reduz o dano **frontal** e gasta guarda pelo que segura.
- Também **se esgota sozinha** enquanto está erguida.
- Erguer bem na hora do golpe faz o **parry**: dano zero e o atacante fica atordoado.
- Se um golpe zera a guarda, ela **quebra**: o defensor fica atordoado.

Plano e decisões: `docs_main/PLANO_COMBATE_ACTION_UE561.md`. O básico action (cápsulas) está em `GUIA_COMBATE_ACTION_UE561.md`.

## Objetivo

- **Estamina** (barra amarela):
  - dash = 1 carga;
  - Shift segurado andando = corrida mais rápida, que para sozinha quando a estamina acaba;
  - a barra some quando fica cheia.
- **Guarda** (barra azul), só no modo de ação, com a cruz e a arma sacada:
  - **botão direito segurado** ergue a guarda; soltar baixa;
  - **Alt + botão direito** abre o menu de contexto, como antes;
  - atacar, usar skill ou dar dash baixa a guarda.
- **HUD:** barras, ícone de guarda, ícone de guarda quebrada, ícone de corrida e as cargas do dash.
- **Tudo regulável** no Manager → **Fórmulas de combate** → seções **Estamina** e **Guarda**.
- **Opcodes novos:** **164** (cliente → zone), **165** (zone → dono) e **166** (zone → AOI).

---

## 0) Pré-requisitos

1. SQL aplicado (**já rodado no banco de desenvolvimento em 2026-12-23**):
   ```bat
   mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_action_stamina_guard.sql
   ```
2. PHP sincronizado com o WAMP (**feito em 2026-12-23**): `save_combat_formulas.php` e `combat_formula_helper.php`.
3. `zone_server` recompilado e reiniciado.
4. Manager recompilado.
5. Rebuild do módulo `UmbraEternumUE`.
   - Arquivos novos: `Core/UmbraActionVitals.h`, `Components/UmbraActionVitalsComponent.*` e `UI/UmbraActionStatusWidget.*`.
   - Depois do rebuild, **feche e abra o editor**: o componente novo entra no CDO do PlayerController.

**Assets:** `WBP_ActionStatus`, montado pelo EngineWire depois da sua compilação (§1). As animações novas da §3 são opcionais.

---

## 1) Editor — HUD

### Criar `WBP_ActionStatus`

1. **Content Browser** → `/Game/UI/HUD/` → **botão direito** → **User Interface → Widget Blueprint**.
2. Em **Parent Class**, escolher `UmbraActionStatusWidget` e dar o nome `WBP_ActionStatus`.
3. Montar o layout com os nomes exatos (todos opcionais):

| Nome | Tipo | Uso |
|------|------|-----|
| `StaminaGroup` | qualquer painel | Some quando a estamina fica cheia e parada |
| `StaminaBar` | ProgressBar | Estamina (fica vermelha abaixo do mínimo da corrida) |
| `StaminaText` | TextBlock | "75 / 100" |
| `GuardGroup` | qualquer painel | Some quando a guarda fica cheia e baixada |
| `GuardBar` | ProgressBar | Guarda (pisca no bloqueio, parry e quebra) |
| `GuardText` | TextBlock | "100 / 100" |
| `BlockIcon` | Image | Aparece com a guarda erguida |
| `GuardBrokenIcon` | Image | Aparece com a guarda quebrada |
| `SprintIcon` | Image | Aparece correndo |
| `DashChargesBox` | HorizontalBox | O C++ põe um ícone por carga do dash |
| `DashChargesText` | TextBlock | "3/4" |

4. **Class Defaults** (opcional): `DashChargeTexture` (ícone de cada carga), as cores e `bHideWhenFull`.
5. **Compile** → **Save**.

> **Já montado (2026-12-23, via EngineWire):** `/Game/UI/HUD/WBP_ActionStatus` com a árvore
> `ActionRoot` (SizeBox 230) → `VB_Action` → `StaminaGroup` / `GuardGroup` (barra 170×8 + texto) e
> `HB_ActionIcons` (`BlockIcon` = `T_CC_Shield`, `GuardBrokenIcon` = `T_CC_Stun` em vermelho,
> `SprintIcon` = `T_CC_Knockback` provisório, `DashChargesBox`, `DashChargesText`). Os ícones vêm de
> `/Game/Widgets/UI/Status/Source/`; troque a textura do `SprintIcon` quando houver uma própria.

### Colocar no HUD

1. Abrir o WBP do HUD principal (o mesmo onde fica o `WBP_DashIndicator`).
2. Arrastar o `WBP_ActionStatus` para perto da barra de skills, acima ou ao lado do dash.
3. **Compile** → **Save**.

> **Já feito:** em `/Game/Widgets/HUD/WBP_PlayerHUD`, o `WBP_ActionStatus` é o último filho do
> `VB_Vitals`, logo abaixo da barra de EXP, com padding superior 4.

### Ícone do dash (opcional)

No `WBP_DashIndicator`, adicione um TextBlock chamado `ChargesText`: ele mostra quantas cargas restam. Sem carga, o `CooldownOverlay` enche até a próxima.

---

## 2) Manager — Estamina e Guarda

Manager → **Fórmulas de combate** → seções **Estamina (dash e corrida)** e **Guarda (bloqueio e parry)** → **Salvar fórmulas**. A zone aplica na hora (`reload_combat_formulas`) e manda os ajustes a quem está online.

| Campo | Padrão | Efeito |
|-------|--------|--------|
| Estamina máxima | 100 | Tamanho da barra |
| Regeneração (/s) | 20 | Volta por segundo depois da pausa |
| Pausa antes da regeneração | 800 ms | Sem gastar até voltar |
| Custo do dash | 25 | Cargas = máximo ÷ custo |
| Intervalo mínimo entre dashes | 350 ms | Substitui o **Cooldown** antigo do dash (que deixa de valer) |
| Gasto da corrida (/s) | 12 | ~8 s correndo com a barra cheia |
| Mínimo para correr | 10 | Abaixo disso não começa a correr |
| Velocidade da corrida | 150% | Sobre a velocidade normal (com itens) |
| Guarda máxima | 100 | Tamanho da barra |
| Mínimo para erguer | 20 | Não ergue com a barra quase vazia |
| Gasto erguida (/s) | 5 | A guarda se esgota sozinha (20 s com a barra cheia) |
| Redução do dano bloqueado | 70% | Quanto do golpe frontal a guarda segura |
| Cone do bloqueio | 120° | Ângulo total à frente; pelas costas passa direto |
| Gasto por dano segurado | 50% | Guarda gasta = dano segurado × % |
| Regeneração da guarda (/s) | 15 | Com a guarda baixada, depois da pausa |
| Pausa antes da regeneração | 1500 ms | |
| Atordoamento da quebra | 1200 ms | Defensor com a guarda zerada por golpe |
| Janela do parry | 150 ms | Golpe frontal até este tempo depois de erguer = parry |
| Atordoamento do parry | 800 ms | No atacante (chefe imune a CC não sofre) |
| Andar em guarda | 50% | Velocidade com a guarda erguida |

---

## 3) Animações (opcionais, `anim_set_json` da classe)

Sem estas chaves, a guarda usa a idle e o andar de combate, e a corrida usa o run, mais rápido. As chaves entram no JSON de animação da classe (Manager → **Classes**), com o mesmo formato de `combat_walk`:

| Chave | Formato | Quando |
|-------|---------|--------|
| `guard_idle` | path | Parado com a guarda erguida |
| `guard_walk` | path ou `{fwd,bwd,left,right}` | Andando em guarda |
| `sprint` | path ou `{fwd,bwd,left,right}` | Correndo (Shift) |
| `guard_block` | path | Golpe segurado (reação curta) |
| `parry` | path | Parry (vazio = `guard_block`) |
| `guard_break` | path | Guarda quebrada (vazio = `hit_heavy`) |

Exemplo:
```json
"guard_idle": "/Game/Animations/Combat/Barbarian/A_Barb_M_GuardIdle.A_Barb_M_GuardIdle",
"guard_walk": {"fwd": "/Game/.../A_Barb_M_GuardWalk_F.A_Barb_M_GuardWalk_F"},
"sprint": "/Game/.../A_Barb_M_Sprint.A_Barb_M_Sprint"
```

A fila de animações por classe para o Blender está na §6 do plano.

---

## 4) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Regras | `src/zone/ActionVitals.hpp` | Estamina, corrida, guarda, cone frontal, parry e quebra (testado em `tests/test_action_vitals.cpp`) |
| Zone | `src/zone/CombatCoreEngine.cpp` | Estado por player; dash por estamina; guarda nos 4 golpes diretos (básico/skill de player e de NPC; DoT passa direto); atordoamento garantido; 165/166 |
| Velocidade | `CombatCoreEngine::getPlayerMovementSpeedPercent` | Correndo, o teto do movimento aceita a corrida |
| Estado no cliente | `Core/UmbraGameInstance.cpp` | 165/166, previsão local, envio do 164, dash sem carga nem é pedido |
| Entrada | `Components/UmbraActionVitalsComponent.cpp` (no PlayerController) | Shift = corrida; RMB segurado = guarda; velocidade local; pose do pawn local |
| RMB | `UmbraEternumUEPlayerController.cpp` | `OnGuardKeyPressed` (sem consumir a tecla); o menu só com Alt |
| Anim | `Animation/UmbraNpcAnimInstance.cpp` | `SetGuardPose`/`SetSprintPose` trocam as sequências; `PlayGuardReaction` nas reações |
| HUD | `UI/UmbraActionStatusWidget.cpp` | Barras, ícones, cargas e o brilho da barra |
| Dash | `UI/UmbraDashIndicatorWidget.cpp` | Cargas e a recarga pela estamina |

> **Não** adicione lógica no Event Graph. O único hook é `OnGuardEventCosmetic` (som/brilho), opcional.

### Ajustes no BP (opcionais)

`BP_ThirdPersonPlayerController` → componente **ActionVitalsComponent**:
- `SprintKeys` (padrão Shift esquerdo/direito);
- `GuardKey` (padrão botão direito);
- `bSprintInClassicMode`.

---

## 5) Protocolo

| Opcode | Direção | Formato |
|--------|---------|---------|
| 164 | cliente → zone | `[kind:u8 0=corrida 1=guarda][active:u8]` (3 bytes). Só o "liga" tem limite de taxa (60 ms) |
| 165 kind 0 | zone → dono | `[0][stamina10:u16][guard10:u16][flags:u8]` (7 bytes). Flags: bit0 correndo, bit1 guarda, bit2 quebrada. Vai quando muda (bits na hora, valores a cada ≥ 200 ms) |
| 165 kind 1 | zone → dono | `[1]` + 15 × u16 (ajustes do Manager; 32 bytes). Na entrada e no reload |
| 166 | zone → AOI | `[playerId:u32][event:u8][sourceType:u8][sourceId:u32]` (11 bytes) |

Eventos do 166:

| Valor | Evento |
|-------|--------|
| 0 | Guarda baixada |
| 1 | Guarda erguida |
| 2 | Golpe bloqueado |
| 3 | Parry |
| 4 | Guarda quebrada |
| 5 | Corrida começou |
| 6 | Corrida parou |

O 150 (resultado do dash) agora leva no total a espera real: o intervalo mínimo ou o tempo até ter estamina.

---

## 6) QA (PIE, Number of Players ≥ 2)

**Preparação:** zone reiniciada, UE recompilado, `WBP_ActionStatus` no HUD e câmera de ação (V).

1. **Cargas do dash:** dar 4 dashes seguidos.
   - O 5º não sai.
   - Os ícones de carga esvaziam e voltam um a um, depois de 0,8 s parado.
2. **Corrida:** segurar Shift andando.
   - O personagem acelera e a barra amarela cai.
   - Ao zerar, ele volta a andar normal.
   - Shift parado não gasta nada.
3. **Guarda erguida:** com a arma sacada, segurar o botão direito.
   - O ícone de guarda aparece e a barra azul cai devagar.
   - O personagem anda mais devagar.
   - Soltar baixa a guarda. Com a arma guardada, nada acontece.
4. **Alt + botão direito em um player:** o menu de contexto abre e não ergue a guarda.
5. **Bloqueio (PvP em duelo):**
   - O player B ergue a guarda de frente para A, e A golpeia.
   - O dano em B fica em ~30% e a barra de guarda de B cai e pisca.
   - Golpe pelas **costas** de B tira o dano cheio.
6. **Parry:** B ergue a guarda **no instante** do golpe de A.
   - O dano é zero, a barra de B pisca dourado e A fica atordoado ~0,8 s.
7. **Quebra:** A golpeia B em guarda até zerar.
   - B fica atordoado ~1,2 s e não consegue erguer a guarda até a barra passar do mínimo.
8. **Monstro:** ficar em guarda de frente para um mob. O dano cai, e o parry atordoa o mob (chefe imune não).
9. **Outro cliente:** em A, a pose de guarda/corrida de B troca quando B ergue ou corre (se a classe tiver as animações).
10. **Lagsim 150 ms:** as barras não "pulam" (previsão) e a corrida não é corrigida pela zone (sem 123 de dessincronia).

---

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Barras não aparecem | Nenhum 165 recebido (zone antiga) ou WBP fora do HUD | Reiniciar a zone nova; conferir o `WBP_ActionStatus` no HUD |
| Dash não sai nunca | Estamina abaixo do custo | Ver a barra; conferir **Custo do dash** no Manager |
| Botão direito abre o menu em vez da guarda | Cursor livre (Alt) ou fora do modo de ação | Soltar o Alt; ligar o V |
| Guarda não ergue | Arma guardada, guarda abaixo do mínimo ou guarda quebrada | Sacar a arma; esperar a barra voltar |
| Correndo, o personagem dá "tranco" | Zone antiga (sem o teto da corrida) | Recompilar e reiniciar o `zone_server` |
| Pose não muda na guarda | Classe sem `guard_idle`/`guard_walk` no `anim_set_json` | Normal até as animações novas (§3) |
| Log da zone sem "estamina/guarda (banco)" | SQL não aplicado | Rodar `add_action_stamina_guard.sql` e salvar no Manager |
| Manager: "estamina/guarda precisam do SQL" | Colunas ausentes | Rodar o SQL |

**Fim do guia.**
