# GUIA — Fluidez e impacto do combate (UE 5.6.1)

Plano completo: `docs_main/PLANO_FLUIDEZ_COMBATE_UE561.md`. Este guia cresce a cada fase; hoje cobre a **F1 (impacto)**.

O golpe agora "pesa": treme a câmera, congela por alguns ms quem bate e quem apanha, e a reação do alvo, o número de dano e o tremor saem **no momento em que a arma encosta**, e não mais quando o servidor responde. A intensidade dos efeitos visuais passa a ser ajustável. **O C++ já resolve tudo**; no editor só entram dois sliders nas Opções e, nos Niagara que você quiser, o parâmetro `UmbraIntensity`.

## Objetivo

- **Tremor de câmera** no acerto (modelo novo, §11.3): cada golpe soma "trauma", que vira um tremor de ruído suave e cai sozinho, mais um tranco curto para cima. Golpes encadeados se fundem num tremor só, sem recomeçar do zero. Golpes em sequência **cansam** o tremor (cada um fica ~30% mais fraco, até 35%) e ele se recupera em ~1 s parado. Cheio para quem apanha, 40% para quem bate, e para quem está **perto** do alvo (raio e força configuráveis), caindo até 0 na borda do raio. O crítico treme mais.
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
| `UUmbraImpactCameraShake` + `UUmbraImpactKickPattern` | `Source/UmbraEternumUE/Systems/UmbraImpactCameraShake.cpp` | Tremor por trauma (ruído Perlin × trauma²) + tranco de mola amortecida, instância única, sem asset. A força vem do subsystem por `AddHit` (§11.3) |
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

## 10) F3 — Combo do ataque básico em 5 golpes

O básico vira uma sequência de golpes. A **zone decide a etapa** do combo, e todos os clientes tocam o mesmo golpe. O 5º golpe é a finalização: só muda o visual, sem multiplicador de dano. Sem atacar por mais que **Combo volta ao golpe 1 (ms)**, o próximo básico recomeça no golpe 1.

### 10.1 Como os golpes se ligam

Cada golpe termina numa **pose de ligação** (hub) e o seguinte começa nela. **Todo golpe é de ida**: o machado nunca refaz o caminho para bater. Depois do corte, a arma segue o arco e dá a volta por cima da cabeça até o golpe seguinte.

| Golpe | Começa em | Movimento | Contato | Termina em |
|-------|-----------|-----------|---------|------------|
| 1 | guarda | o machado sobe por trás do ombro direito, o corpo enrola e desce numa diagonal da direita alta para a esquerda baixa com o passo do pé da frente | f8 (267 ms) | E (machado baixo à esquerda) |
| 2 | E | o machado segue o arco pela esquerda, passa por trás da cabeça, o corpo arqueia e a machadada desce na vertical com o pé da frente avançando | f10 (333 ms) | C (machado baixo à frente) |
| 3 | C | o machado é puxado baixo para a direita e a ceifada gira 360° na altura da cintura; termina com o machado baixo à esquerda | f10 (333 ms) | E |
| 4 | E | a mesma volta por cima vai até o ombro direito, o corpo enrola e desce num afundo com diagonal da direita alta para a esquerda baixa | f10 (333 ms) | E |
| 5 | E | salto curto: o machado sobe pela esquerda por cima da cabeça e bate no chão ao aterrissar (finalização) | f11 (367 ms) | guarda |

- Os golpes são feitos para a cadência de **700 ms** (cooldown do básico): o contato fica entre 267 e 367 ms, o corpo desacelera até o hub até o f19 (633 ms), sem passar dele e voltar, e o golpe seguinte entra no f21. Com cooldown maior, o golpe assenta na guarda (f30) e o seguinte parte dela.
- **O impacto sai na marca `UmbraContact` do clipe que está tocando** (básico e skills), encostando a lâmina ou não; não depende do `combo_hit_ms` do servidor nem de reiniciar a zone. O `combo_hit_ms` continua valendo para o momento do dano no servidor.
- **Golpes 1, 2, 4 e 5 acertam descendo** (vertical ou diagonal de cima para baixo); o 3 é o giro na cintura. Depois do contato o machado fica baixo (pose E: cabeça a ~60 cm do chão), sem rebote para cima.
- O detector de contato da lâmina ignora toque com a lâmina subindo.
- O impacto (número, faísca, hit-stop, tremor) só vale a partir de 80 ms antes do contato previsto (`UUmbraWeaponTrailComponent::ContactEarlySeconds`): na preparação a lâmina sobe e desce sem bater.
- Se nada vier, o golpe **assenta** na guarda até o fim do clipe (1,47 s; o 5º tem 1,73 s).
- Andar depois do `UmbraCancel` corta o assentar (F2).
- **Clique no meio do golpe não se perde**: se faltar menos que a **Fila de comando** para o cooldown liberar, o golpe seguinte sai sozinho na hora em que libera.

### 10.2 Assets (Barbarian, já importados)

| Asset | Marcas (quadro a 30 fps) |
|-------|--------------------------|
| `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_1` | `UmbraContact` 8, `UmbraLink` 11, `UmbraCancel` 14 |
| `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_2` | 10, 13, 16 |
| `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_3` | 10, 13, 16 |
| `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_4` | 10, 13, 16 |
| `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Combo_5` | 11, 14, 17 |

O machado da Barbarian é **girado 180° no cabo** no soquete `HandGrip_R_Barbarian` (roll 38,76) para o fio largo da lâmina dupla ir na frente nos golpes de ida. O soquete vem do `tools/ue/set_weapon_sockets.py`; não editar à mão no esqueleto, porque o script sobrescreve.

- Gerados por `tools/blender/umbra_anim_barbarian.py` (`Combo_1`…`Combo_5`; QA e folhas em `D:/UmbraArt/anim/barbarian_f/qa/Combo_*.png`).
- Importados por `tools/ue/import_combo_anims.py` (esqueleto do `BasicAttack_A`, Retarget Source = `SK_UmbraF_Barbarian_Body`).
- As marcas foram postas pelo EngineWire (`edit_animation add_notify`). À mão: abrir o clipe → trilha **Notifies** → botão direito no quadro → **Add Notify → New Notify...** → nome exato.
- Os clipes antigos `A_Barb_F_BasicAttack_A/B` continuam no projeto, mas a skill 91 não usa mais.

### 10.3 Manager

1. **Skills** → ataque básico da classe:
   - **Caminho da animação**: os 5 clipes, na ordem, separados por `;` (até 8; cabem 1024 caracteres);
   - **Contato de cada golpe do combo (ms)**: um valor por golpe, na mesma ordem (Barbarian: `267,333,333,333,367`). Vazio ou 0 = **Contato do golpe**;
   - **Salvar** → **Recarregar skills**.
2. **Fórmulas de combate** → **Fases do golpe** → **Combo volta ao golpe 1 (ms)** (padrão 1600; a zone nunca usa menos que o cooldown do básico + 200 ms) → **Salvar** (vai aos clientes pelo 163 na hora).

SQL: `www/umbra_api/scripts/add_basic_combo.sql` (idempotente; já rodado no dev). Ele cria `skills.combo_hit_ms` e `combat_formula_settings.feel_combo_reset_ms`, amplia `skills.cast_anim_path` para 1024 e grava os 5 golpes da Barbarian. A zone precisa ser **reiniciada** para ler as colunas novas.

### 10.4 Outras classes (depois)

1. Criar `Combo_1..5` no `tools/blender/umbra_anim_<classe>.py` com os hubs da arma da classe (molde: Barbarian).
2. Exportar, acrescentar a classe em `STRIKES` no `tools/ue/import_combo_anims.py` e rodar no editor.
3. Pôr as marcas e atualizar a skill básica no Manager (caminhos + contatos).

### 10.5 O que o C++ já faz (F3)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Etapa do combo | `src/zone/CombatCoreEngine.cpp` (`advanceBasicCombo`, `processBasicAttack`) | Avança a etapa por player (volta ao 0 depois do reset), troca o contato pelo da etapa e manda a etapa no 99 |
| Contatos por etapa | `CombatCoreEngine::loadBasicAttacks` + `parseComboHitList` | Lê `skills.combo_hit_ms` |
| Golpe tocado | `Components/UmbraCombatComponent.cpp` (`PickBasicAttackVariant`) | Remoto: toca a etapa da zone. Local: prevê com a mesma regra e corrige pela zone no eco |
| Reset do combo | `Systems/UmbraCombatFeelSubsystem` (`GetComboResetSeconds`) | Vem do 163 |
| Clique guardado | `Components/UmbraBasicAttackComponent.cpp` (`CooldownRetryTimer`) | Clique durante o cooldown sai quando ele libera |

### 10.6 Protocolo (campos trailing)

| Opcode | Mudança | Observação |
|--------|---------|------------|
| 99 `BasicAttackBroadcast` | `comboStep:u8` depois do `cancelMs` | 255 = sem combo (NPC, path com 1 clipe, zone antiga) |
| 99 `BasicAttackBroadcast` | `castAnimPath` aceita até 1024 bytes (antes 255) | O tamanho já ia em `u16`; o cliente não corta |
| 163 `CombatFeelSync` | `comboResetMs:u16` | Frame passa de 15 para 17 bytes; o decoder aceita 13 e 15 (reset = 1600) |

Testes: `tests/test_arena_rules.cpp` (`BasicComboProtocol.*`, `StrikePhaseProtocol.*`, `CombatFeelProtocol.FeelSyncRoundTrip`).

### 10.7 QA (PIE, Number of Players ≥ 2)

| Cenário | Esperado |
|---------|----------|
| P1 clica básico seguido no mob (ritmo do cooldown) | Golpes 1 → 2 → 3 → 4 → 5 → 1 ..., cada um saindo da pose em que o anterior parou |
| P2 olhando o P1 | Vê exatamente o mesmo golpe que o P1 (etapa da zone) |
| P1 clica rápido várias vezes no meio do golpe | Nenhum clique "perdido": o golpe seguinte sai assim que o cooldown libera |
| P1 para de atacar por ~2 s e volta | Recomeça no golpe 1 |
| P1 para no golpe 2 sem andar | O machado assenta na guarda sozinho |
| P1 anda logo depois do contato | O assentar é cortado; anda na hora |
| Golpe 5 | Machadada no chão; dano igual aos outros |
| Manager → Combo volta ao golpe 1 = 5000 | Dá para pausar uns segundos e continuar o combo |

Logs: zone `"... combo volta em 1600ms"`; cliente `"[UmbraCombatFeel] 163: ... combo 1600ms"` e, em Verbose, `"[UmbraCombat] combo corrigido pela zone"` quando a predição local errou a etapa.

### 10.8 Troubleshooting (F3)

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Ainda alterna só A/B | Zone sem reload ou skill 91 com o path antigo | Rodar `add_basic_combo.sql`, reiniciar a zone, relogar |
| P1 e P2 veem golpes diferentes | Zone antiga (sem o byte do combo) | Reiniciar a zone com o build novo |
| Combo volta ao 1 no meio da sequência | Reset menor que o ritmo de ataque | Aumentar **Combo volta ao golpe 1** |
| Golpe "pula" de pose ao trocar | Clipe sem as marcas ou Inertialization desligada | Conferir os notifies (10.2) e a §9.5 |
| Dano sai antes/depois da arma no 5º golpe | Contato do combo errado | Ajustar o 5º valor de **Contato de cada golpe** |
| Caminho da animação cortado no Manager/banco | Coluna ainda em 255 | Rodar `add_basic_combo.sql` |

## 11) Skills da Barbarian — salto real, impacto no chão e ligação

### 11.1 Objetivo

- **Impacto Esmagador (salto):**
  - a personagem **decola no meio do cast** e o **dano sai no pouso**; antes ela batia primeiro e saltava depois;
  - o clipe tem um salto real (~1 m de quadril) e o machado bate com força no chão no f24.
- **Batida no chão sem alvo:** a machadada no chão treme a câmera e dá hit-stop mesmo sem acertar ninguém.
- **As 11 skills** movem o tronco e os pés, recuperam mais rápido até a guarda e têm marcas de ligação e cancelamento, como os golpes do combo (§9.4). Assim uma skill emenda na próxima ou no básico.
- **Tremor refeito:**
  - o tremor encadeado não fica mais "picado";
  - golpes em área e troca de alvo não dão mais o tranco lateral.

### 11.2 Como funciona o salto (aim_mode 7)

| Momento | O que acontece |
|---------|----------------|
| Início do cast (f0) | Agacha. O servidor agenda a decolagem |
| `leap_takeoff_ms` (200 ms = f6–7) | A zone manda o deslocamento (opcode **147**, kind 3 = Leap) com a duração do voo = tempo até o fim do cast. A personagem viaja até o ponto mirado (limitado pelo alcance e pela malha) |
| Fim do cast (800 ms = f24) | Pouso: o dano sai **no ponto de chegada**, com o VFX de choque no chão, tremor e hit-stop |

- Se o jogador andar **depois** da decolagem, o golpe não é cancelado.
- **Sem valor no banco:** a decolagem fica em 1/4 do cast e sempre pelo menos 150 ms antes do pouso.

### 11.3 Tremor (modelo de trauma)

A referência é a palestra de Squirrel Eiserloh (GDC 2016) e o "tranco" do Vlambeer. Cada acerto soma **trauma** (0–1).

- **A tela treme com ruído suave** (Perlin):
  - a força é o trauma ao quadrado;
  - o trauma cai em linha reta (~0,6 s do máximo até zero).
- **O tranco é uma mola amortecida**, só para cima (pitch). Um tranco novo soma à mola que já está em movimento, sem reiniciar.
- **Acertos a menos de 80 ms um do outro contam como um**: por exemplo, uma skill em área que pega cinco mobs.
- **Uma instância só:** o golpe seguinte engrossa o tremor que já está rodando.
- Ajustes finos ficam nas propriedades de `UUmbraImpactKickPattern` (`MaxPitch`, `MaxYaw`, `MaxRoll`, `NoiseFrequency`, `TraumaPerHit`, `TraumaDecayPerSecond`, `KickPitch`). A força global continua no Manager (`feel_shake_scale_pct`).

### 11.4 Manager / SQL

| Campo | Onde | Uso |
|-------|------|-----|
| `skills.leap_takeoff_ms` | Manager → Skills → **Decolagem do salto (ms)** | Só para skills de salto (aim_mode 7): quando a personagem sai do chão, contado do início do cast. Vazio = 1/4 do cast |

Rodar **uma vez** `www/umbra_api/scripts/add_skills_leap_takeoff_ms.sql`. Ele é idempotente e já põe 200 ms em `BARB_CRUSHING_IMPACT`. Depois, **reiniciar a zone**.

### 11.5 Assets (já importados e marcados)

As animações estão em `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_<Clipe>`, a 30 fps. As marcas vêm de `tools/ue/set_skill_strike_notifies.py`.

| Clipe | Quadros | UmbraContact | UmbraLink | UmbraCancel |
|-------|---------|--------------|-----------|-------------|
| `CrushingImpact` | 48 | 24 | 30 | 34 |
| `RuinStrike` | 40 | 15 | 21 | 25 |
| `WildCharge` | 30 | 9 | 16 | 19 |
| `WarCry` | 54 | 30 | 44 | 47 |
| `Stomp` | 36 | 9 | 15 | 20 |
| `RendingCut` | 32 | 9 | 19 | 22 |
| `ChainThrow` | 36 | 9 | 22 | 25 |
| `InstinctRecovery` | 60 | 45 | 50 | 53 |
| `PrimalRetaliation` | 30 | 9 | 16 | 19 |
| `CrimsonFrenzy` | 45 | 15 | 24 | 28 |
| `AvatarRuin` | 75 | 60 | 66 | 69 |

O contato é o tempo de cast ou hit do banco: **não mudar um sem o outro**.

Para reimportar, no Output Log > Python, com o PIE fechado:

```python
UMBRA_SKILL_CLIPS = ['RuinStrike']
exec(open('D:/UmbraServerV2/tools/ue/set_skill_strike_notifies.py', encoding='utf-8').read())
```

Ele apaga as marcas antigas. Recoloque as marcas pelo EngineWire ou à mão (**Add Notify > New Notify...**) com os quadros da tabela.

### 11.6 O que o C++ já faz

- **Zone:**
  - `CombatCoreEngine` agenda a decolagem e manda o 147 no meio do cast;
  - move a personagem e grava o ponto de pouso no golpe pendente;
  - lê `leap_takeoff_ms` (`SkillService::loadLeapColumns`).
- **Cliente:**
  - `UmbraCombatFeelSubsystem::PlayGroundImpact` dispara tremor e hit-stop no ponto de impacto das skills de chão (aim 1 e 7), com ou sem alvo;
  - quem está perto sente menos.
- **Tremor:** `UUmbraImpactKickPattern` faz o trauma, o ruído, a mola e a fusão de acertos.

### 11.7 QA (PIE, Number of Players ≥ 2)

| Cenário | Esperado |
|---------|----------|
| P1 usa o Impacto Esmagador mirando a 600 uu | Agacha, decola no ~f7, voa ~0,6 s e o machado bate no chão no pouso. Dano e VFX no ponto de chegada |
| P2 olhando o P1 | Vê o mesmo arco e o pouso no mesmo lugar |
| P1 salta no vazio | Tremor e hit-stop no pouso mesmo sem alvo |
| P1 anda logo depois da decolagem | O golpe não é cancelado |
| P1 encadeia 3 skills seguidas | Tremor contínuo, sem "recarregar picado" |
| P1 com um alvo no básico vira e usa skill em outro / acerta 5 mobs | Sem tranco lateral brusco (ver a pendência abaixo) |
| Cada skill da Barbarian | O golpe sai na arma descendo, com o pé de apoio no chão. Ao clicar outra skill ou o básico depois do UmbraLink, a pose emenda sem pulo |

**Pendente:** os tilts do tremor ainda estão fortes. O próximo ajuste é em `MaxYaw`, `MaxRoll` e `MaxPitch`.

### 11.8 Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Ainda bate e depois salta | Zone antiga ou sem reinício | Rebuild do `zone_server` e reiniciar |
| Decola tarde ou cedo demais | `leap_takeoff_ms` errado | Ajustar no Manager (200 = f6) e recarregar as skills |
| Campo "Decolagem do salto" não salva | Coluna não existe | Rodar `add_skills_leap_takeoff_ms.sql` |
| Pouso sem tremor | Cliente sem o build novo | Recompilar o UE |
| A pose "pula" ao emendar skills | Clipe sem as marcas | Conferir a tabela 11.5 |

## 12) Câmera de ação (V), virada para o alvo e mira

### 12.1 Objetivo

- **Câmera de ação (tecla V), estilo Guild Wars 2 / Black Desert:**
  - o cursor some, e o mouse gira a câmera sem segurar botão;
  - uma cruz no centro da tela vira a mira: o clique seleciona o que está sob a cruz, e as skills de mira (linha, cone, área, salto) caem onde ela aponta;
  - segurar **Alt** mostra o cursor (barra de skills, janelas); soltar volta à cruz;
  - abrir uma janela mostra o cursor sozinho; ao fechar, volta à cruz.
  - V de novo volta ao modo de cursor livre (o mouse só gira a câmera com o botão segurado, como antes).
- **Virada para o alvo segura:** ao golpear, a personagem vira para o alvo e fica virada até a marca UmbraCancel do golpe (ou 0,35 s). Andar nesse meio-tempo não a gira de volta. Antes ela alternava o rosto entre o alvo e a direção do movimento a cada golpe.
- **Skill mirada:** o efeito (arco do `_Reach`, impacto) segue a direção da mira, mesmo com outro alvo selecionado.
- **Campo de visão:** Opções → até **125°** (antes 110°). Acima de ~110° as bordas da tela esticam.
- **Braço da câmera com rotação absoluta:** virar a personagem de uma vez não arrasta a câmera por um quadro (o "tilt" de antes).
- **Personagem fora do centro (por cima do ombro):** na câmera de ação a personagem fica à esquerda e um pouco abaixo, e a cruz fica livre no centro. Entra e sai suave ao apertar V. A posição é proporcional ao zoom, então não muda ao afastar a câmera.
- **Ajuste fino nas Opções (como no Black Desert):** Opções → Jogabilidade → posição horizontal e vertical da personagem. Mostra na hora enquanto ajusta; fechar sem aplicar volta à posição salva. Os limites (±1 na horizontal, −0,5 a +1 na vertical) guardam a personagem na área útil da tela, sem ir para o canto.
- **Qualquer interface pausa a câmera de ação:** janelas (inventário, loja, popups, confirmações), menu ESC e menu de contexto. A câmera volta para a normal (cursor no centro) e, quando tudo fecha, volta sozinha para a de ação, mesmo se a janela fechar sem avisar.
- **Menu de contexto do jogador na câmera de ação:** botão direito com a cruz num jogador seleciona e abre o menu no centro da tela; mexer o mouse passeia pelas opções e o esquerdo escolhe. Botão direito de novo fecha o menu e volta para a cruz.

### 12.2 Editor

**WBP_Options** (`/Game/Widgets/UI/Settings/WBP_Options`), página de Jogabilidade: copie a linha do `Slider_FieldOfView` (**Ctrl+C / Ctrl+V**) duas vezes e renomeie:

| Nome exato | Tipo | Rótulo sugerido |
|------------|------|-----------------|
| `Slider_ActionCamX` + `Txt_ActionCamX` | Slider + TextBlock | "Câmera de ação: posição horizontal" |
| `Slider_ActionCamY` + `Txt_ActionCamY` | Slider + TextBlock | "Câmera de ação: posição vertical" |

Mínimo, máximo e passo vêm do C++. Sem os sliders, vale o padrão (esquerda 35%, abaixo 35%).

A cruz é desenhada em C++ (`UUmbraCrosshairWidget`, sem WBP). As teclas V e Alt já funcionam: V vem do `IA_ToggleCameraMode` no `IMC_Default`, e o Alt é ligado em C++ no controller.

Ajustes opcionais no BP da personagem (`BP_ThirdPersonCharacter`), categoria **Umbra|Combat**:

| Propriedade | Padrão | Uso |
|-------------|--------|-----|
| `FaceTargetHoldSeconds` | 0,35 | Quanto tempo a personagem segura a virada para o alvo além do golpe em curso |
| `ActionCameraMaxSide` (Umbra\|Camera) | 0,32 | Deslocamento lateral máximo (fração da distância da câmera) com o ajuste em ±1 |
| `ActionCameraMaxUp` (Umbra\|Camera) | 0,22 | Subida máxima da câmera com o ajuste vertical em +1 |
| `ActionCameraOffsetBlendSpeed` (Umbra\|Camera) | 6 | Velocidade da transição ao ligar/desligar a câmera de ação |

### 12.3 O que o C++ já faz

- `AUmbraEternumUEPlayerController`:
  - `SetActionCamera`: liga o modo GameOnly com o cursor escondido e mostra a cruz;
  - `RestoreGameplayInputMode`: devolve a câmera de ação ao fechar janelas;
  - `GetAimScreenPosition` / `DeprojectAimToWorld`: ponto de mira (centro da tela ou cursor), usado pela seleção e pela mira das skills;
  - Alt alterna o cursor: aperta uma vez para a seta livre, aperta de novo para voltar ao action.
  - `PlayerTick` / `IsAnyUiOpen`: pausa a câmera de ação com janela, menu ESC ou menu de contexto aberto e volta quando tudo fecha;
  - `HandlePlayerSelectionClick`: na câmera de ação, o direito com o menu aberto fecha o menu (o HUD registra o menu por `SetActiveContextMenu`).
- `AUmbraEternumUECharacter::UpdateActionCameraOffset`: desloca o braço (SocketOffset) pela posição das Opções, proporcional ao zoom.
- `AUmbraEternumUECharacter`:
  - `IsFacingLocked` segura a virada durante o golpe (`UUmbraCombatComponent::IsStrikeBeforeCancel`);
  - a câmera de combate não gira sozinha na câmera de ação.
- `UUmbraGameInstance` (opcode 97): linha/cone usam sempre o ponto mirado para o efeito.

### 12.4 QA (PIE, Number of Players ≥ 2)

| Cenário | Esperado |
|---------|----------|
| Apertar V | Cursor some, cruz no centro; o mouse gira a câmera sem botão |
| Skill de área/linha na câmera de ação | O indicador segue a cruz; o clique esquerdo lança onde ela aponta |
| Clique esquerdo com a cruz num mob | Seleciona o mob |
| Segurar Alt | Cursor aparece no centro e dá para clicar na barra; soltar volta à cruz |
| Abrir o inventário (I) e fechar | Cursor durante a janela; cruz de volta ao fechar |
| Andar golpeando um mob ao lado | A personagem fica virada para o mob durante o golpe e só depois volta para a direção do movimento |
| Mirar uma skill de linha/cone longe do alvo selecionado | O efeito vai para onde foi mirado (o P2 vê o mesmo) |
| Opções → campo de visão 125 | Aplica e salva |
| Opções → posição horizontal/vertical com V ligado | A personagem se move na tela enquanto arrasta; fechar sem aplicar volta à posição salva |
| V ligado, abrir o inventário | Cursor no centro, sem a cruz; fechar volta à cruz sozinho |
| V ligado, botão direito num jogador (P2) | Menu de contexto no centro; mexer o mouse passa pelas opções; direito de novo fecha e volta à cruz |

### 12.5 Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Cursor some e não volta depois de uma janela | A janela não chama `RestoreGameplayInputMode` ao fechar | Segurar Alt ou apertar V duas vezes; avisar qual janela |
| A cruz não aparece | Cursor visível (janela aberta ou Alt) | Fechar a janela ou soltar o Alt |
| A personagem anda de lado logo depois de golpear | Virada segura até o UmbraCancel | Normal; reduzir `FaceTargetHoldSeconds` se incomodar |

### 12.6 Magnetismo da mira (combate action A0)

> O combate action (LMB golpeia, cápsulas, compensação de latência) está em `GUIA_COMBATE_ACTION_UE561.md`.

Na câmera de ação, o clique não precisa cair exatamente em cima do alvo. Vale qualquer alvo perto da cruz.

**O que o C++ já faz** (`UUmbraPlayerSelectionComponent::FindAimAssistTarget`):
- Procura NPC atacável vivo e jogador remoto num raio em volta da cruz (px numa tela de 1080, escala com a resolução). Mede a distância até o centro, o topo e a base da cápsula.
- Ganha o mais perto da cruz. Jogador não hostil leva uma penalidade, então o inimigo perto ganha. Na arena só entra inimigo, como no Tab.
- O alvo já selecionado tem raio maior e bônus: dois inimigos juntos não trocam a cada quadro.
- Parede entre a câmera e o alvo descarta o candidato.
- O traço exato continua tendo prioridade. Com a mira no céu, o magnetismo ainda funciona.
- A cruz (`UUmbraCrosshairWidget`) fica avermelhada e abre um pouco quando há alvo.

**Ajustes** (no `BP_ThirdPersonPlayerController`, componente **PlayerSelectionComponent**, categoria **Umbra|AimAssist**; nada precisa ser montado):

| Propriedade | Padrão | Efeito |
|---|---|---|
| `bAimAssistEnabled` | ligado | Liga o magnetismo |
| `bAimAssistOnlyInActionCamera` | ligado | Só com a cruz (desligado = vale também para o cursor) |
| `AimAssistRadiusPx` | 70 | Raio em volta da cruz |
| `AimAssistStickyRadiusPx` | 110 | Raio para manter o alvo atual |
| `AimAssistMaxDistance` | 3000 | Distância máxima (30 m) |
| `AimAssistFriendlyPenaltyPx` | 30 | Penalidade do jogador não hostil |

A cor da cruz com alvo fica em `TargetColor` e `TargetGapExtra`, no próprio widget (não tem WBP: ela é criada pelo PlayerController).

**QA:** com V ligado, mire perto de um mob (sem cobrir ele com a cruz) e clique: ele deve ser selecionado. Com dois mobs juntos, o selecionado não deve trocar ao mexer pouco a câmera. Atrás de uma parede, a cruz não deve ficar vermelha.

| Sintoma | Causa | Ação |
|---|---|---|
| Pega alvo longe demais da cruz | Raio grande para a resolução | Reduzir `AimAssistRadiusPx` |
| Troca de alvo entre dois mobs juntos | Raio de manutenção curto | Aumentar `AimAssistStickyRadiusPx` |
| Não pega o mob atrás de outro mob | Normal: ganha o mais perto da cruz | Mirar no de trás |

**Fim do guia.**
