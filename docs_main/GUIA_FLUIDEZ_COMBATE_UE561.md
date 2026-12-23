# GUIA — Fluidez e impacto do combate (UE 5.6.1)

Plano completo: `docs_main/PLANO_FLUIDEZ_COMBATE_UE561.md`. Este guia cresce a cada fase; hoje cobre a **F1 (impacto)**.

O golpe agora "pesa": treme a câmera, congela por alguns ms quem bate e quem apanha, e a reação do alvo, o número de dano e o tremor saem **no momento em que a arma encosta**, e não mais quando o servidor responde. A intensidade dos efeitos visuais passa a ser ajustável. **O C++ já resolve tudo**; no editor só entram dois sliders nas Opções e, nos Niagara que você quiser, o parâmetro `UmbraIntensity`.

## Objetivo

- **Tremor de câmera** no acerto: um "tranco" curto (0,16 s) **na direção do golpe**, e não um chacoalhão. Cada acerto sorteia força (±22%), ritmo e lado da torção, então dois golpes seguidos nunca tremem igual. Golpes em sequência **cansam** o tremor (cada um fica ~30% mais fraco, até 35%) e ele se recupera em ~1 s parado. Cheio para quem apanha, 40% para quem bate, e para quem está **perto** do alvo (raio e força configuráveis), caindo até 0 na borda do raio. O crítico treme mais.
- **Hit-stop:** a animação de quem bate e de quem apanha congela por alguns ms no acerto. O movimento continua.
- **Contato do golpe:** o servidor resolve o dano do ataque básico na hora do clique, antes da arma encostar. O cliente segura a reação, o número, o tremor e o hit-stop até o contato:
  - **golpe com rastro de arma** (`_Trail`): o contato **real** da lâmina com o alvo (ou o fundo do arco, ou a chegada do arco do `_Reach`), o mesmo instante em que nasce o VFX de impacto;
  - **sem rastro:** o `hitWindowMs` do clipe (Manager → Skills → **Contato do golpe**). Antes ficava fixo em 300 ms e era ignorado.
- **Intensidade dos VFX:** 0–300% global (Manager) × 0–200% do jogador (Opções). 0% desliga os efeitos.
- Opcodes: **92** e **103** ganham campos no fim; **163** é novo. Movimento, 97 e 99 não mudam de formato.

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.impact_shake` | Manager → Skills → **Sensação de impacto** → “Tremor (0–5)” | Força do tremor ao acertar (1 = normal). Vazio = automático |
| `skills.hit_stop_ms` | Manager → Skills → “Hit-stop (ms, 0–200)” | Congelamento no acerto. Vazio = automático |
| `skills.hit_window_ms` | Manager → Skills → “Contato do golpe (ms)” | **Só ataque básico:** quando a arma encosta, contado do início do clipe. 0 = 300 |
| `npc_skills.impact_shake` / `hit_stop_ms` | Manager → Skills de NPC → “Tremor” / “Hit-stop” | Mesmo efeito para golpes de mob e chefe |
| `combat_formula_settings.feel_shake_scale_pct` | Manager → Fórmulas de combate → **Sensação de combate** | Multiplicador global do tremor (100 = normal) |
| `feel_nearby_radius` / `feel_nearby_scale_pct` | idem | Raio (uu) e força (%) do tremor para quem está perto do alvo. Raio 0 = só quem bate/apanha |
| `feel_crit_bonus_pct` | idem | Tremor extra no crítico (50 = +50%) |
| `feel_hit_stop_scale_pct` | idem | Multiplicador global do hit-stop |
| `feel_vfx_intensity_pct` | idem | Intensidade global dos VFX |
| `feel_npc_basic_shake` / `feel_npc_basic_hit_stop_ms` | idem | Sensação do ataque básico dos NPCs (não tem linha de skill) |

**Automático (campo vazio):** dano em área 1,2 / 60 ms; dano em alvo único 0,8 / 45 ms; ataque básico 0,4 / 35 ms; skill sem dano 0. Digitar **0** desliga a sensação daquela skill.

SQL (já aplicado no banco de dev):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\add_combat_impact_feel.sql
```

---

## 0) Pré-requisitos

1. **Rebuild** do módulo `UmbraEternumUE`. O `Build.cs` ganhou a dependência `EngineCameras`, então use rebuild do editor, não Live Coding.
2. SQL acima aplicado.
3. PHP sincronizado com o WAMP: `scripts_main\sync_umbra_api_to_wamp.bat`.
4. `zone_server` recompilado (já feito) e **reiniciado**.
5. **Parar o PIE** antes de editar o Designer.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| WBP_Options | `/Game/Widgets/UI/Settings/WBP_Options` | `UmbraOptionsWidget` |

---

## 1) Designer — WBP_Options

### 1.1 Hierarquia

**Já montado (2026-12-23)**, como cópia da linha do Campo de visão:

```
VB_Gameplay (aba Jogo), logo abaixo de HB_FieldOfView
  HB_ImpactShake
    SB_ImpactShake / Text_ImpactShake   ("Tremor de tela")
    Slider_ImpactShake                  ← bind (Slider)
    SB_ImpactShakeValue / Txt_ImpactShake  ← bind (mostra "100%" / "Desligado")
VB_Graphics (aba Gráficos), logo abaixo de HB_Effects
  HB_VfxIntensity
    SB_VfxIntensity / Text_VfxIntensity ("Intensidade dos efeitos")
    Slider_VfxIntensity                 ← bind (Slider)
    SB_VfxIntensityValue / Txt_VfxIntensity ← bind (mostra "100%")
```

Para refazer à mão em outro WBP, siga o passo 1.2.

### 1.2 Criar os widgets

1. Copie uma linha existente (ex.: a do `Slider_FieldOfView`) com **Ctrl+C / Ctrl+V**.
2. Renomeie **exatamente** para os nomes da tabela (maiúsculas importam) e troque o rótulo.
3. Details: **Is Variable** = ligado. Não precisa mexer em Min/Max/Step: o C++ define 0–2 com passo 0,05.
4. **Compile** + **Save**.

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Slider_ImpactShake` | `USlider` | Não (`BindWidgetOptional`) | Tremor de tela do jogador, 0–200% (0 = desligado) |
| `Txt_ImpactShake` | `UTextBlock` | Não | Valor em % |
| `Slider_VfxIntensity` | `USlider` | Não | Intensidade dos efeitos, 0–200% |
| `Txt_VfxIntensity` | `UTextBlock` | Não | Valor em % |

## 1.3 Niagara — parâmetro `UmbraIntensity` (opcional, por efeito)

Todo Niagara que o cliente cria recebe o parâmetro de usuário **`UmbraIntensity`**: 1 = normal, 0,5 = metade, 2 = dobro. Em **0%** o C++ desliga o componente (não gasta CPU/GPU), e isso vale para qualquer efeito, mesmo sem o parâmetro. Para o efeito também **variar** entre 0 e 2:

1. Abra o sistema (ex.: `/Game/VFX/...NS_X`).
2. Painel **User Parameters** → **+** → **Float**, com o nome exato **`UmbraIntensity`** e o valor padrão **1,0**.
3. Use-o onde a intensidade faz sentido:
   - **Spawn Rate / Spawn Burst Count** → multiplicar por `User.UmbraIntensity`;
   - **Color** (alpha ou emissivo) → multiplicar por `User.UmbraIntensity`.
4. **Não** multiplique tamanho nem raio: o efeito precisa continuar do tamanho da área real.
5. **Save**. Sem o parâmetro, o efeito só reage ao 0% (desliga).

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraCombatFeelSubsystem` | `Source/UmbraEternumUE/Systems/UmbraCombatFeelSubsystem.cpp` | Guarda o início do golpe de cada ator e o contato (`NotifySwingStarted`), adia a apresentação do dano até o contato (`RunAtContact`), calcula e dispara o tremor (`PlayImpact`), aplica o hit-stop e a intensidade dos VFX |
| `UUmbraImpactCameraShake` + `UUmbraImpactKickPattern` | `Source/UmbraEternumUE/Systems/UmbraImpactCameraShake.cpp` | Tranco direcional amortecido de 0,16 s, sem asset, com variação sorteada por acerto. A força vem do subsystem; a direção (origem → alvo na tela) entra por `SetKick` |
| `UUmbraWeaponTrailComponent` | `Source/UmbraEternumUE/Components/UmbraWeaponTrailComponent.cpp` | Detecta o contato da lâmina em todo golpe com rastro (`DetectContact`) e avisa o subsystem (`NotifyWeaponContact`) junto com o VFX de impacto |
| Opcode 92 | `Core/UmbraGameInstance.cpp` | Lê o tremor e o hit-stop do fim do frame; o número, a reação local e o `OnCombatEvent` saem no contato. "Morto por" continua imediato |
| Opcode 103 | idem | Reação do mob, número e tremor no contato |
| Opcode 99 | `Components/UmbraCombatComponent.cpp` + GI (NPC) | Marca o início do golpe, usando a predição local quando foi ela que tocou |
| Opcode 163 | `Core/UmbraGameInstance.cpp` | Aplica os valores globais do Manager |
| Opções | `UI/UmbraOptionsWidget.cpp`, `Core/UmbraClientSettings.h` | `ImpactShakeScale` e `VfxIntensity` salvos no SaveGame do cliente |
| VFX | GI (`SpawnSkillNiagara*`, `PlaySkillCastVfx`), `UmbraWeaponTrailComponent`, `UmbraPersistentVfxComponent` | `UmbraIntensity` em todo Niagara criado; 0% = desligado (o rastro nem é criado) |

> **Não** adicione lógica no Event Graph.

---

## 4) Protocolo

### Opcode 92 (`CombatEventNotify`): campos no fim

| Campo | Tipo | Observação |
|-------|------|------------|
| `impactShakeTenths` | `u8` | Tremor × 10 (12 = 1,2). **Trailing:** só vai quando tremor ou hit-stop > 0; frame antigo = 0 |
| `hitStopMs` | `u8` | ms (0–200) |
| `impactFlags` | `u8` | bit0 = a origem é NPC |

### Opcode 103 (`NpcCombatEvent`): campos no fim, depois do `animIndex`

| Campo | Tipo | Observação |
|-------|------|------------|
| `impactShakeTenths` | `u8` | idem; só vai quando > 0 |
| `hitStopMs` | `u8` | idem |

### Opcode 163 (`CombatFeelSync`, novo, servidor → cliente)

`[msgType][shakeScalePct:u16][nearbyRadius:u16][nearbyScalePct:u16][hitStopScalePct:u16][critBonusPct:u16][vfxIntensityPct:u16]` = 13 bytes. Vai na entrada na zone e a todos no `reload_combat_formulas`.

Servidor:
- `src/zone/MovementProtocol.hpp` (encode/decode);
- `src/zone/CombatImpactFeel.hpp`: o escopo do golpe em resolução. Skill, básico, skill de NPC e básico de NPC abrem o escopo; DoT, reflexo e ambiente ficam sem sensação;
- `CombatCoreEngine::loadFeelTuning`.

Cliente: o handler fica no `ProcessSocialWebSocketMessage`. O 163 também está na lista de forward do `NetMovementClient.cpp`.

## 5) Manager — passo a passo

1. **Fórmulas de combate** → seção **Sensação de combate** → ajustar → **Salvar**. O Manager envia `reload_combat_formulas`, e os clientes online recebem o 163 na hora.
2. **Skills** → selecionar a skill → **Sensação de impacto**:
   - deixar vazio para usar o automático;
   - ou digitar Tremor e Hit-stop.
3. **Skills** → **ataque básico** de cada classe → **Contato do golpe (ms)**:
   - abra o clipe no editor e veja o quadro em que a arma encosta;
   - converta para ms: quadro ÷ 30 × 1000 (ex.: quadro 9 = 300 ms);
   - **Salvar**, depois **Recarregar skills**.
4. **Skills de NPC**: tremor e hit-stop dos golpes de mob e chefe (o chefe pode tremer forte para quem está perto).

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2**, os dois perto um do outro e de um mob.

| Cenário | Esperado |
|---------|----------|
| P1 dá ataque básico no mob | Câmera do P1 treme de leve no **contato** (não no clique); o mob reage e o número sobe junto; a animação dos dois "trava" ~35 ms |
| P2 olhando o P1 bater | P2 vê o hit-stop e a reação no contato. P2 a até ~1500 uu do mob treme bem pouco |
| P1 usa skill de área | Tremor mais forte, **um** só mesmo com vários alvos |
| Crítico | Tremor visivelmente maior |
| Mob bate no P1 | Câmera do P1 treme (0,3) no contato do golpe do mob |
| Opções → Tremor = 0% | Sem tremor algum para esse jogador; o outro continua com o dele |
| Opções → Efeitos = 0% | Nenhum VFX de skill, rastro ou buff aparece; voltar para 100% faz os próximos aparecerem |
| Manager → Tremor global 0 → Salvar | Tremor some para todos sem reiniciar a zone |
| Skill com Tremor = 0 e Hit-stop = 0 | Sem sensação nessa skill |
| Cliente antigo / zone antiga | Sem crash; sem tremor (campos ausentes = 0) |

Logs esperados:
- zone: `"[CombatCoreEngine] sensação de combate (banco): tremor 100% perto 1500uu/35% ..."`;
- cliente: `"[UmbraCombatFeel] 163: tremor x1.00 ..."`.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Nenhum tremor | Zone antiga, SQL não rodado ou tremor global/do jogador em 0 | Reiniciar a zone; conferir o log "sensação de combate"; Opções → Tremor |
| Tremor antes da arma encostar | Golpe sem rastro com Contato do golpe errado para o clipe | Ajustar Skills → ataque básico → Contato do golpe (com rastro, quem manda é a lâmina) |
| Tremor forte demais | Tremor global ou da skill alto | Manager → Fórmulas → Tremor global (ex.: 60); ou o campo Tremor da skill |
| Skill instantânea treme antes da animação | Skill sem rastro e sem tempo de cast: o dano chega na hora | Desde a F2 o tremor espera o contato do 97 (tempo de cast ou Contato do golpe); preencher um deles, ou usar rastro `_Trail` |
| Tremor/reação atrasados demais | Contato do golpe alto demais (teto 1,2 s) | Reduzir o valor |
| Mob não reage mais | `RemoteNpcActorsMap` sem o mob no contato (morreu e sumiu antes) | Esperado em golpe final; se acontecer sempre, avisar |
| Efeito não muda entre 50% e 150% | Niagara sem `User.UmbraIntensity` | Seção 1.3 |
| Editor não compila: `PerlinNoiseCameraShakePattern.h` não encontrado | Plugin **Engine Cameras** desligado | Edit → Plugins → Engine Cameras → ligar e reiniciar |
| Salvar Fórmulas dá 409 "precisa do SQL" | `add_combat_impact_feel.sql` não rodou | Rodar o SQL |

## 8) Referência de código

- Servidor:
  - `src/zone/CombatImpactFeel.hpp`;
  - `src/zone/CombatCoreEngine.cpp` (`loadFeelTuning`, `impactFeelForSkill`, `processBasicAttack`, `resolveSkillDamageOnTarget`, `processNpcBasicAttack`, `resolveNpcSkillOnPlayer`, `broadcastNpcCombatEvent`, `onPlayerJoinedZone`);
  - `src/zone/MovementServer.hpp` (`handleVitalsBroadcastUnlocked`);
  - `src/services/SkillService.cpp` (`loadFeelColumns`).
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Systems/UmbraCombatFeelSubsystem.*`, `Systems/UmbraImpactCameraShake.*`.
- PHP/SQL:
  - `www/umbra_api/scripts/add_combat_impact_feel.sql`;
  - `helpers/combat_formula_helper.php`;
  - `api/admin/save_combat_formulas.php`;
  - `api/admin/skill_admin_helpers.php`;
  - `api/admin/npc_skill_admin_helpers.php`.
- Manager: `ViewModels/MainViewModel.CombatFormulas.cs`, `MainViewModel.Skills.cs`, `MainViewModel.NpcSkills.cs`, `Views/Admin/CombatFormulasView.xaml`, `Views/SkillsEditorView.xaml`, `Views/MobSkillsEditorView.xaml`.
- Testes: `tests/test_arena_rules.cpp` (`CombatFeelProtocol.*`).

## 9) F2 — Fases do golpe (conexão, fila e cancelamento)

Cada golpe (ataque básico ou skill) passa por **antecipação → contato → ligação → recuperação → assentar**. O C++ calcula os tempos; o editor só entra se você quiser ajustar um clipe por marca ou ligar a Inertialization.

### 9.1 De onde vem cada tempo (ordem de prioridade)

| Fase | 1º: marca no clipe | 2º: servidor (Manager) | 3º: padrão |
|------|--------------------|------------------------|------------|
| Contato | notify `UmbraContact` | Skills → **Contato do golpe** (básico) ou **Tempo de cast** (skill) | duração ÷ 3 |
| Ligação | notify `UmbraLink` | Skills → **Fases do golpe → Ligação (ms)** | contato + 0,09 s |
| Recuperação (cancelável) | notify `UmbraCancel` | Skills → **Fases do golpe → Recuperação (ms)** | contato + 45% do resto do clipe |

Os campos de Ligação e Recuperação podem ficar **vazios** (= padrão). Os tempos são contados a partir do início do clipe, em ms.

### 9.2 O que acontece em cada fase

| Fase | Comportamento |
|------|---------------|
| Antecipação | **Dash cancela o golpe**: a zone descarta o dano pendente do básico. Com **Super armor** marcado, a reação de dano (hit react) não interrompe a skill |
| Contato | A zone aplica o dano do básico aqui (não no clique), revalidando vida, stun, alcance (+150 uu de folga) e permissão de PvP. Falhou → "Errou" |
| Até a ligação | Comando apertado (básico ou skill) fica **na fila** por até **Fila de comando (ms)** e sai exatamente na ligação |
| Recuperação | **Andar corta a animação** (blend de 0,12 s) |
| Assentar | Fim natural do clipe |

### 9.3 Manager

1. **Skills** → skill → seção **Fases do golpe**: **Ligação (ms)**, **Recuperação (ms)** (vazio = automático) e **Super armor** (marcar só em golpe pesado). **Salvar** → **Recarregar skills**.
2. **Fórmulas de combate** → seção **Fases do golpe**:
   - **Fila de comando (ms)**: padrão 450; 0 desliga a fila;
   - **Dano do básico no contato**: ligado = o dano sai no contato e o dash cancela; desligado = comportamento antigo (dano no clique).
   - **Salvar** (vai para os clientes pelo 163 na hora).

SQL: `www/umbra_api/scripts/add_strike_phases.sql` (idempotente; já rodado no dev). A zone precisa ser **reiniciada** (ou `reload_skills` + `reload_combat_formulas`) para ler as colunas novas.

### 9.4 Editor — marcas no clipe (opcional, por clipe)

Use quando o tempo automático não casar com a animação.

1. Abrir a **AnimSequence** do golpe (ex.: `/Game/Characters/.../A_Barbarian_BasicAttack_A`).
2. Na trilha **Notifies**: botão direito no quadro desejado → **Add Notify → New Notify...** → nome exato `UmbraContact` (ou `UmbraLink`, `UmbraCancel`).
3. **Save**. A marca vale também se estiver na montagem (`AM_*`) em vez da sequence.

> Nome errado = marca ignorada (vale o servidor/padrão). Não precisa de Blueprint para tratar o notify: o C++ lê o tempo direto do asset.

### 9.5 Editor — Inertialization

Deixa a troca de golpe/skill sem "estalo". **Já feito em 2026-12-23:** nó `Deixar Inerte` (Inertialization) entre `Mesclar poses por booleano` (bUpperBodyLayer) e a `Pose de Saída`, e o flag ligado no `DefaultGame.ini`. Os passos abaixo servem para refazer ou para outro ABP. Sem o nó, o flag faria a montagem tocar sem blend algum.

1. Abrir `/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid` (o ABP do jogador) → **AnimGraph**.
2. Entre o último nó (o que liga no **Output Pose**) e o **Output Pose**: botão direito → **Inertialization** → ligar `último nó → Inertialization → Output Pose`.
3. **Compile** → **Save**.
4. Em `UmbraEternumUE/Config/DefaultGame.ini`, acrescentar:

```ini
[/Script/UmbraEternumUE.UmbraCombatComponent]
bUseInertialization=True
```

5. Reiniciar o editor. Tempo do blend: `InertializationBlendSeconds` (0,15) no componente.

### 9.6 O que o C++ já faz (F2)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Máquina de fases | `Components/UmbraCombatComponent.cpp` (`BeginStrike`, `TickComponent`, `TryBufferCommand`, `IsSuperArmorActive`) | Calcula contato/ligação/cancelamento (marca > servidor > padrão), guarda o comando na fila, corta a recuperação ao andar, ignora o hit react em super armor |
| Fila do básico | `Components/UmbraBasicAttackComponent.cpp` | Clique durante o golpe entra na fila em vez de ser descartado |
| Fila da skill | `Core/UmbraGameInstance.cpp` (`UseSkill`) | Skill apertada durante o golpe entra na fila com a mira capturada |
| Tempos do servidor | `Systems/UmbraCombatFeelSubsystem.cpp` (`SetStrikeTiming`) | Guarda os tempos que chegam no 97/99 por ator |
| Dano no contato | `src/zone/CombatCoreEngine.cpp` (`scheduleBasicHit`, `resolveBasicAttackHit`, `cancelPendingBasicHit`) | Agenda o dano do básico para o contato; o dash cancela |

### 9.7 Protocolo (campos trailing; cliente/servidor antigos continuam funcionando)

| Opcode | Campos novos no fim | Observação |
|--------|---------------------|------------|
| 97 `SkillCastBroadcast` | `contactMs:u16` `linkMs:u16` `cancelMs:u16` `strikeFlags:u8` (bit0 = super armor) | Vão depois do `telegraphKind`; o bloco de mira passa a ir sempre que houver fases (+33 bytes) |
| 99 `BasicAttackBroadcast` | `linkMs:u16` `cancelMs:u16` | Depois do `hitVfxPath`; contato = `hitMs` que já existia. 0 = padrão |
| 163 `CombatFeelSync` | `inputBufferMs:u16` | Frame passa de 13 para 15 bytes; o decoder aceita 13 (fila = 450) |

Testes: `tests/test_arena_rules.cpp` (`CombatFeelProtocol.*`, `StrikePhaseProtocol.*`).

### 9.8 QA (PIE, Number of Players ≥ 2)

| Cenário | Esperado |
|---------|----------|
| P1 dá básico no mob e dá dash antes da arma encostar | Sem dano e sem número; a animação é cortada pelo dash |
| P1 dá básico e não se mexe | Dano/número no contato (igual à F1) |
| P1 aperta skill no meio do básico | A skill sai logo depois do contato (na ligação), sem precisar apertar de novo |
| P1 clica básico várias vezes rápido | Golpes encadeados, sem cliques "perdidos" |
| P1 anda depois do contato | O fim da animação é cortado; o personagem anda na hora |
| Skill com Super armor + mob batendo | A skill não é interrompida pela reação de dano |
| P2 olhando o P1 | Vê os mesmos cortes (remoto usa a velocidade do P1) |
| Manager → Fila 0 | Comando durante o golpe volta a ser executado na hora (comportamento antigo) |
| Manager → Dano no contato desligado | Dash não cancela mais o dano |

Logs: zone `"[CombatCoreEngine] sensação de combate (banco): ... | fila 450ms, dano do básico no contato"`; cliente `"[UmbraCombatFeel] 163: ... fila 450ms"`.

### 9.9 Troubleshooting (F2)

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Skill sai atrasada demais depois do básico | Ligação tarde (clipe longo, contato alto) | Preencher **Ligação (ms)** menor ou pôr `UmbraLink` no clipe |
| Andar não corta a animação | Ainda antes do ponto de cancelamento | Reduzir **Recuperação (ms)** ou pôr `UmbraCancel` mais cedo |
| Básico "erra" com o alvo colado | Alvo saiu do alcance + 150 uu até o contato | Esperado (fugiu); se for constante, reduzir o Contato do golpe |
| Montagem troca sem blend nenhum | `bUseInertialization=True` sem o nó no ABP | Pôr o nó (9.5) ou voltar o flag para False |
| Salvar Fórmulas dá 409 citando `add_strike_phases.sql` | SQL da F2 não rodou | Rodar o SQL |
| Campos Ligação/Recuperação não fazem efeito | Zone sem reload | Recarregar skills ou reiniciar a zone |

**Fim do guia.**
