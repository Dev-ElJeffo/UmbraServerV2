# Plano: fluidez e impacto do combate (UE 5.6.1)

Origem: primeiro teste de jogo focado em combate (2026-12-22). Conclusão do tester: falta impacto, falta ligação entre as habilidades, o ataque básico é monótono, os idles são curtos e iguais, há braços curvados em algumas classes e as animações shared estão fracas.

Guia do usuário: `docs_main/GUIA_FLUIDEZ_COMBATE_UE561.md` (cresce a cada fase).

## 1) Diagnóstico

| # | Queixa | Causa encontrada |
|---|--------|------------------|
| 1 | Falta impacto | Sem tremor de câmera nem hit-stop no cliente. O momento do dano do básico é fixo: `hitWindowMs = 300` no opcode 99, para qualquer clipe. |
| 2 | Habilidades não se ligam | Toda montagem usa fusão fixa de 0,15 s (`CreateSlotAnimationAsDynamicMontage`), sem janela de cancelamento, fila de comando nem inertialization; cada skill começa e termina numa pose própria. |
| 3 | Sem combo rotativo | Não existe. |
| 4 | Básico monótono | Só 2 clipes de 30 quadros (`BasicAttack_A/B`); cada cliente escolhe a variação por conta própria (o remoto pode ver outro golpe); sem golpe final. |
| 5 | Idle rápido e único | `Idle_Combat` 120 quadros (4 s) e `Idle_Relaxed` 180 (6 s), um loop só, sem variações. |
| 6 | Braços curvados | Cotovelo fechado em algumas classes (meta: ≥ 140° em idle/andar). Medição na F0. |
| 7 | Falta fluxo | Soma de 2 e 4: os golpes não começam onde o anterior terminou. |
| 8 | Shared fracas | 12 clipes `A_Shared_F_*` feitos antes do motor novo; o script não está no repo. |

## 2) Decisões do usuário

1. **Fluxo do combo (F4):** o ataque básico tem 5 golpes encadeados. Usar uma habilidade no meio da sequência (ex.: depois do 2º golpe) toca a habilidade **fluindo a partir da pose do golpe atual**, e o próximo ataque básico **continua a sequência** (3º golpe), em vez de recomeçar. Ou seja: as habilidades ativas se intercalam no ciclo do básico, e tudo se liga.
2. **Golpe final (5º):** só visual e sensação, sem multiplicador de dano.
3. **Tremor de câmera:** também para quem está perto (golpes grandes, chefe), com raio e força configuráveis no Manager.
4. **Novo:** controle de **intensidade dos efeitos (VFX)**, para aumentar ou diminuir: global no Manager e preferência do jogador nas Opções.

## 3) Fases

| Fase | Conteúdo | Camadas | Estado |
|------|----------|---------|--------|
| F0 | Auditoria das animações: `tools/blender/umbra_anim_qa.py` mede cotovelo, clavícula, velocidade da mão, salto no loop e pose de início/fim de todos os clipes das 6 classes e das shared | Blender (só leitura) | Feito (§5) |
| F1 | Impacto: tremor de câmera (quem acerta, quem é atingido e quem está perto), hit-stop, momento do dano do básico por dado, intensidade dos VFX | SQL, C++ zone, protocolo, PHP, Manager, UE, guia | Testado; correção do tremor (F1.1, §6) aguardando compilar e testar |
| F2 | Motor de conexão: fases do golpe (marcas `UmbraContact`/`UmbraLink`/`UmbraCancel` > servidor > padrão), fila de comando, corte da recuperação ao andar, super armor, dano do básico no contato com cancelamento por dash, Inertialization opcional | SQL, C++ zone, protocolo (97/99/163 trailing), PHP, Manager, UE, guia §9 | Codada (2026-12-23); aguardando compilar e testar (§8) |
| F3 | Ataque básico em 5 golpes: etapa do combo autoritativa (u8 no fim do 99), reset configurável, 5 clipes por classe encadeados, momento do dano por golpe | C++ zone, protocolo, UE, Blender, Manager | Barbarian codada e importada (2026-12-23); aguardando compilar e testar (§9); outras classes depois |
| F4 | Fluxo do combo com as habilidades (decisão 1): a etapa do combo sobrevive ao uso de skill; a skill entra pela pose do golpe atual; o básico seguinte continua | C++ zone, UE, Blender | A fazer |
| F5 | Idles: loops de 8–10 s mais lentos, 2–3 variações de relaxado e 2 de combate por classe, sorteadas a cada N–M s parado (`idle_breaks` no `anim_set_json`) | Blender, UE, Manager | A fazer |
| F6 | Braços e repasse das skills por classe, com início e fim na guarda | Blender | A fazer |
| F7 | Shared: script no repo (`tools/blender/umbra_anim_shared.py`), refazer as 12 e criar HitLeft, HitRight, levantar e entrada/saída do stun | Blender, UE | A fazer |
| F8 | Guia final e QA com PIE de 2 players | Docs | A fazer |

Ordem: F0 → F1 → F2 → F3 → F4 → F5 → F6 (com F3 nas outras classes) → F7 → F8.

O detalhe das fases F2–F7 depois do rework de animação está na §7.5.

## 4) F1 em detalhe

### Dados (Manager)

| Onde | Campo | Significado | Padrão |
|------|-------|-------------|--------|
| Skills | `impact_shake` | Força do tremor ao acertar (0–5; vazio = automático pelo tipo) | auto |
| Skills | `hit_stop_ms` | Congelamento no acerto (0–200 ms; vazio = automático) | auto |
| Skills (básico) | `hit_window_ms` | Momento do dano/impacto do ataque básico (vazio = 300) | 300 |
| Skills de NPC | `impact_shake`, `hit_stop_ms` | Igual, para golpes de NPC e chefe | auto |
| Fórmulas de combate | `feel_shake_scale_pct` | Multiplicador global do tremor | 100 |
| Fórmulas de combate | `feel_nearby_radius` | Raio (uu) em que quem está perto também treme | 1500 |
| Fórmulas de combate | `feel_nearby_scale_pct` | Força do tremor para quem está perto | 35 |
| Fórmulas de combate | `feel_hit_stop_scale_pct` | Multiplicador global do hit-stop | 100 |
| Fórmulas de combate | `feel_crit_bonus_pct` | Tremor extra no crítico | 50 |
| Fórmulas de combate | `feel_vfx_intensity_pct` | Intensidade global dos VFX | 100 |
| Fórmulas de combate | `feel_npc_basic_shake`, `feel_npc_basic_hit_stop_ms` | Sensação do ataque básico dos NPCs | 0,3 / 30 |

Automático: dano em área 1,2 / 60 ms; dano em alvo único 0,8 / 45 ms; ataque básico 0,4 / 35 ms; skill sem dano 0.

### Protocolo

- **92 CombatEventNotify:** trailing `[impactShakeTenths:u8][hitStopMs:u8][impactFlags:u8]` (bit0 = origem é NPC). Só vai no frame quando há sensação.
- **103 NpcCombatEvent:** trailing `[impactShakeTenths:u8][hitStopMs:u8]` depois do `animIndex`.
- **163 CombatFeelSync (novo):** servidor → cliente, com os valores globais. Enviado na autenticação da sessão e a todos no `reload_combat_formulas`.

### Cliente

- `UUmbraCombatFeelSubsystem` (novo): tremor (classe C++ `UUmbraImpactCameraShake`, sem asset), hit-stop por `CustomTimeDilation` no atacante e no alvo, intensidade dos VFX (parâmetro de usuário `UmbraIntensity` nos Niagara).
- Opções: `Slider_ImpactShake` e `Slider_VfxIntensity` (0–200%).

## 5) Resultado da F0 (auditoria, 2026-12-22)

Script: `tools/blender/umbra_anim_qa.py` (só leitura). Dados brutos em `D:/UmbraArt/anim/qa_audit/*.json`. As shared foram medidas a partir dos FBX exportados (`Downloads/UmbraAnimExport`); o script delas está em `D:/UmbraArt/anim/ref/umbra_shared_f.py` e entra no repo na F7.

### Cotovelo médio (L/R, graus; 180 = reto)

| Classe | Idle_Relaxed | Walk_F | Idle_Combat | CombatWalk_F | Run_F | CombatRun_F |
|--------|--------------|--------|-------------|--------------|-------|-------------|
| Alchemist | 143/145 | **133/134** | 104/104 | 107/103 | 101/98 | 107/80 |
| Assassin | 160/149 | **136/135** | **71/62** | **69/62** | 102/99 | 78/76 |
| Barbarian | 157/156 | 152/151 | 113/84 | 142/99 | 116/112 | 129/114 |
| DarkMage | 157/150 | 142/140 | 106/102 | 101/102 | 94/90 | 96/79 |
| Martial | 148/142 | **136/136** | **64/63** | **74/57** | 99/98 | 91/91 |
| Templar | **136/142** | **126/122** | 104/95 | 104/96 | 92/85 | **67**/89 |

Leitura:
- **Relaxado:** o andar relaxado de Templar, Alchemist, Assassin e Martial fica abaixo da meta de 140°. Templar é a pior (122°) e também falha no Idle_Relaxed.
- **Combate:** Assassin e Martial ficam com o braço fechado demais na guarda (57–74°). É o "super curvado" que o tester viu.
- **Corrida em combate:** Templar (braço esquerdo 67°) e Alchemist (braço direito 80°) também fecham demais.

### Outros achados

| Achado | Onde | Efeito |
|--------|------|--------|
| **Salto no loop** | Assassin `Idle_Combat` | O antebraço direito (`lowerarm_r`) gira 126° ao longo do clipe e estala na volta: a adaga "gira" a cada 4 s |
| Idles iguais em duração | Todas | `Idle_Combat` 4,03 s e `Idle_Relaxed` 6,03 s em todas as classes, um loop só |
| Básico sempre volta à guarda | Todas | `BasicAttack_A/B` começam e terminam a ≤ 2° da guarda (DarkMage 9°), todos com 0,8–1,0 s. Cada golpe "reseta", e isso dá a monotonia |
| Golpe lento | DarkMage A (1175 cm/s), Martial A/B (1138/1515), Barbarian B (1605) | Abaixo da referência de mocap (1700–3400 cm/s) |
| Shared | 12 clipes | Cotovelos dentro da meta; Death, JumpStart e Land não são loop (esperado) |

Consequência para as próximas fases:
- **F3:** os 5 golpes não voltam à guarda. Cada um termina na pose de entrada do seguinte, e só o 5º devolve à guarda.
- **F6:** começa por Templar (andar e idle relaxado), Assassin e Martial (guarda) e pelo loop da Assassin.

## 6) F1.1: correção do tremor (teste de 2026-12-23)

Queixa: tremor fora de sincronia com os golpes, exagerado e previsível.

| Causa | Correção |
|-------|----------|
| O VFX de impacto esperava o contato **real** da lâmina (`QueueContactImpact`), mas o tremor, o hit-stop e o número seguiam um timer fixo (`hitWindowMs`). Os dois nunca caíam no mesmo quadro | Com rastro de arma, tudo espera o contato da lâmina: `UUmbraWeaponTrailComponent::DetectContact` avisa `NotifyWeaponContact`, que é o mesmo instante do VFX. O timer vira só o limite (contato previsto + 0,4 s) |
| Perlin de 0,2 s com o mesmo ruído em todo golpe; o atacante tremia em 75% de cada básico | "Tranco" direcional amortecido de 0,16 s (`UUmbraImpactKickPattern`), ~40% mais fraco, na direção origem → alvo na tela; atacante em 40% |
| Sem variação nem descanso | Sorteio por acerto (força ±22%, ritmo ±15%, fase e lado da torção) e cansaço: cada tremor deixa o próximo ~30% mais fraco (até 35%), recuperando em ~1 s |
| Skill instantânea sem rastro: o dano chega antes da animação encostar | Fica para a F2: contato por clipe (`UmbraContact`) também nas skills |

## 7) Rework das animações: estados de conexão

O tester sentiu que "uma animação não se combina com a outra". O motivo: hoje cada clipe é um bloco fechado (guarda → golpe → guarda) e só pode ser interrompido pela fusão fixa de 0,15 s. O rework divide **todo golpe** (básico e skill) em fases, e cada fase diz o que pode acontecer a seguir.

### 7.1 Fases de um golpe

```
 ANTECIPAÇÃO ──► CONTATO ──► LIGAÇÃO ──► RECUPERAÇÃO ──► ASSENTAR (volta à guarda)
 (preparo)      (quadro do    (janela do    (cancelável     (só se nada
                 acerto)       próximo)      por tudo)       foi pedido)
```

| Fase | Começa em | O que pode cortar | O que acontece |
|------|-----------|-------------------|----------------|
| Antecipação | quadro 0 | dash (cancela o golpe, **sem dano**), CC, morte | arma sobe; telegraph do golpe grande |
| Contato | marca `UmbraContact` | nada (dura 1 quadro) | dano, tremor, hit-stop, VFX de impacto, número |
| Ligação | marca `UmbraLink` (≈ contato + 60–120 ms) | próximo golpe do combo, skill, dash | o comando guardado na fila sai **daqui**, entrando pela pose atual |
| Recuperação | marca `UmbraCancel` | tudo, inclusive andar | o personagem já pode sair andando (fusão curta de 0,1 s) |
| Assentar | fim da recuperação | tudo | volta à guarda; só toca se nada foi pedido |

- **Fila de comando (input buffer):** apertar durante a antecipação ou o contato guarda o comando por `input_buffer_ms` (padrão 250) e o executa no início da ligação. Assim, o jogador que aperta "um pouco cedo" não perde o golpe.
- **Super armor:** skills pesadas podem ignorar a reação de dano leve na antecipação (`super_armor` por skill). Dano pesado (stagger, knockdown) sempre interrompe.
- **Inertialization:** toda troca de clipe passa pelo nó `Inertialization` do ABP, que fecha a diferença de pose em 0,1–0,2 s sem precisar de clipe de transição para cada par.

### 7.2 Quem decide cada fase

- **Clipe (Blender → UE):** os tempos de contato, ligação e cancelamento são medidos pelo script a partir da curva de velocidade da mão/arma (como o contato do básico, medido em 2026-12-23) e viram **marcas no clipe**. O mesmo script gera o SQL com os valores sugeridos.
- **Manager (ajuste fino):** cada skill e cada golpe do combo ganha `contact_ms`, `link_ms`, `cancel_ms`, `input_buffer_ms` e `super_armor`. Vazio = vale a marca do clipe. Segue a regra de ajustes sempre editáveis no Manager.
- **Servidor (autoridade):** o dano do básico passa a sair **no contato** (igual às skills com tempo de cast, via `scheduleSkillHit`), e não mais no clique. Isso permite cancelar na antecipação sem dar dano. Também garante que tremor, número e animação usem o mesmo relógio. O servidor também valida o cancelamento (dash na antecipação cancela o hit agendado, como o opcode 122 já faz com cast).
- **Cliente (C++):** `UUmbraCombatComponent` vira uma pequena máquina de estados (`EUmbraStrikePhase`) que lê as marcas da montagem, guarda o comando na fila e escolhe o próximo clipe. O ABP só recebe o nó de Inertialization; nenhuma lógica vai no grafo.

### 7.3 Poses de ligação (hubs)

Para não precisar de um clipe de transição para cada par golpe → skill, cada classe tem **3 poses de ligação**:

| Hub | Pose | Quem termina nela | Quem começa nela |
|-----|------|-------------------|------------------|
| G | guarda | golpe 5 do combo, assentar | todas as skills (entrada padrão) |
| D | arma alta à direita (fim de corte da esquerda para a direita) | golpes 1 e 3 | golpes 2 e 4; skills com entrada `_FromD` |
| E | arma baixa à esquerda (fim de corte da direita para a esquerda) | golpes 2 e 4 | golpes 3 e 5; skills com entrada `_FromE` |

- Uma skill usada na ligação de um golpe que terminou em D toca a entrada `Skill_X_FromD` (se existir) ou a entrada padrão com Inertialization, que é suficiente para a maioria.
- Depois da skill, o próximo básico continua o combo (decisão 1), entrando pela pose em que a skill terminou (G): os golpes 2 a 5 aceitam começar de G com Inertialization.

### 7.4 Lista de clipes por classe

| Grupo | Clipes | Hoje | Depois |
|-------|--------|------|--------|
| Combo básico | `Combo_1`…`Combo_5` (golpe e ligação) + `Combo_1..4_Settle` (assentar) | 2 (`BasicAttack_A/B`) | 9 |
| Skills | cada skill refeita começando em G e terminando em G, com as marcas; entradas `_FromD/_FromE` só nas 2–3 skills mais usadas | 6–8 por classe | 6–8 + até 6 entradas |
| Guarda | `Idle_Combat` 8–10 s + 2 variações; `Idle_Relaxed` 8–10 s + 2–3 variações (F5) | 2 | 5–6 |
| Conexões de postura | `Draw` (relaxado → combate), `Sheathe` (combate → relaxado) | 0 | 2 |
| Locomoção | `CombatStart_F`, `CombatStop`, `Turn90_L/R` em combate | 0 | 4 |
| Dash | `Dash_Recover_G` (sai do dash direto na guarda, cancelável por golpe) | 0 | 1 |
| Reações (shared, F7) | `Hit_Front/Back/Left/Right` leve, `Stagger`, `Knockdown` + `GetUp`, `Stun_In/Loop/Out` | 2–3 | 10 |

### 7.5 Fases revisadas

| Fase | Conteúdo |
|------|----------|
| F2 | **Motor de conexão:** marcas `UmbraContact`/`UmbraLink`/`UmbraCancel` lidas da montagem; máquina de fases no `UUmbraCombatComponent`; fila de comando; Inertialization no ABP; dano do básico no contato (servidor), com cancelamento por dash na antecipação; campos no Manager. Funciona com os clipes atuais (marcas medidas pelo script) |
| F3 | **Combo de 5 golpes:** etapa autoritativa no servidor (trailing no 99), reset configurável, 9 clipes por classe nos hubs D/E/G, começando pelo Barbarian |
| F4 | **Skills no combo:** a etapa sobrevive à skill; entradas `_FromD/_FromE` das skills mais usadas; super armor |
| F5 | **Idles e postura:** variações de idle, `Draw`/`Sheathe`, start/stop/turn |
| F6 | **Braços e skills:** repasse por classe (Templar, Assassin e Martial primeiro), todas as skills com as marcas |
| F7 | **Shared e reações:** script no repo, reações direcionais leve/pesada, stagger, knockdown/levantar, stun |
| F8 | Guia final e QA com PIE de 2 players |

## 8) F2 em detalhe (2026-12-23)

Decisões: dano do básico no contato (servidor); dash cancela a antecipação de qualquer golpe, skill pesada pode ter super armor; Barbarian é a 1ª classe da F3.

| Camada | Arquivos |
|--------|----------|
| SQL | `www/umbra_api/scripts/add_strike_phases.sql` (`skills.link_ms`, `cancel_ms`, `super_armor`; `combat_formula_settings.feel_input_buffer_ms`, `feel_basic_hit_at_contact`) |
| Zone | `MovementProtocol.hpp` (97/99/163 trailing), `SkillTypes.hpp`, `SkillService.cpp` (`loadStrikeColumns`), `CombatCoreEngine.{hpp,cpp}` (`scheduleBasicHit`, `tickPendingBasicHits`, `resolveBasicAttackHit`, `cancelPendingBasicHit` no dash, fases no 97) |
| PHP | `api/admin/skill_admin_helpers.php`, `helpers/combat_formula_helper.php`, `api/admin/save_combat_formulas.php` |
| Manager | `MainViewModel.Skills.cs`, `SkillsEditorView.xaml`, `MainViewModel.CombatFormulas.cs`, `CombatFormulasView.xaml` |
| UE | `UmbraCombatComponent.{h,cpp}` (máquina de fases), `UmbraBasicAttackComponent.{h,cpp}` e `UmbraGameInstance.{h,cpp}` (fila), `UmbraCombatFeelSubsystem.{h,cpp}` (tempos do servidor) |
| Testes | `tests/test_arena_rules.cpp` (`StrikePhaseProtocol.*`, `CombatFeelProtocol.*`) |

Ligação e recuperação ficam vazias no banco (padrão do cliente): medir pela velocidade da mão no Blender não foi confiável, porque a velocidade cai logo depois do contato. A F3 grava as marcas direto nos clipes novos.

## 9) F3 em detalhe (2026-12-23)

- **Clipes:** 5 por classe (não 9): cada golpe já traz o assentar no fim. O golpe segura o hub até o f30 (cooldown) e só então assenta; o próximo golpe corta o assentar. Hubs: E (machado baixo à esquerda) e D (alto à direita), §7.3.
- **Ritmo:** o próximo golpe sai no cooldown do básico (1000 ms na Barbarian). O clique dado durante o cooldown fica guardado (até a Fila de comando) e sai quando ele libera.
- **Etapa:** decidida pela zone (`advanceBasicCombo`, reset `feel_combo_reset_ms`, nunca menor que cooldown + 200 ms). O cliente local prevê com a mesma regra e corrige pelo eco.
- **Dano:** igual em todos os golpes (decisão 2). Contato por etapa em `skills.combo_hit_ms`.
- **Golpes v2 (2026-12-23, após o 1º teste: "meio travado"):** cada golpe virou um movimento diferente puxado pelo giro do corpo: 1 corte com giro de quadril e pivô do pé de trás; 2 revés subindo com pivô no pé da frente; 3 ceifada giratória de 360° (`with_spin`, contato passou para f12 = 400 ms); 4 afundo com corte ascendente; 5 salto curto e machadada no chão. O platô parado no hub virou follow-through (`FOLLOW`: o corpo passa do hub e volta até o f30).
- **Golpes de volta (2 e 4), 2º ajuste:** batiam "com o machado voltando" (saíam do hub como rebote, sem preparação, subindo contra a gravidade; lâmina a 2.400–3.000 contra 3.300–4.300 dos golpes de ida). Agora têm preparação alta por cima do ombro esquerdo com pausa curta, corte com o peso descendo (2 horizontal, 4 diagonal até o chão) e a pegada gira (`Red`/`Rew`) para o fio largo do machado ir na frente (cos fio×movimento ≥ 0,9 no contato). Contatos: 2 → f10, 4 → f12; `combo_hit_ms` = 333,333,400,400,467.
- **Golpes v3 (2026-12-23, 2º teste: "nunca vi golpe de machado com impacto na volta"; pausa e tremida entre golpes):** saem os revéses. Todo golpe é de ida e o machado segue o arco por cima da cabeça até o próximo (hubs E e C; o D saiu): 1 horizontal → 2 machadada vertical → 3 giro de 360° → 4 diagonal com afundo → 5 salto e pancada no chão. Sai o follow-through que passava do hub e voltava (com a mola do `energize`, tremia no encadeamento); o corpo desacelera até o hub no f26. Contatos: 1 f10, 2 f15, 3 f14, 4 f15, 5 f14; `combo_hit_ms` = 333,500,467,500,467. A lâmina menor do machado duplo é quem chega na frente nos golpes de ida; girar a pegada na animação torce o pulso (130–156°), então a arma foi girada 180° no cabo: soquete `HandGrip_R_Barbarian` com roll 38,76 (era −141,24), `flip_r` no `tools/blender/umbra_anim_scene.py`, `sockets.json` regravado e aplicado por `tools/ue/set_weapon_sockets.py`. Vale para todas as animações da Barbarian; o fio largo agora vai na frente (cos +0,8 a +1,0 nos golpes 1, 3 e 4).
- **Cadência de 500 ms (3º teste: lento, dano no meio sem animação, acerto no machado subindo):** com cooldown de 500 ms o contato de 500 ms caía no início do golpe seguinte e o cliente (que guarda só o golpe mais recente) casava o dano com o golpe errado. Clipes comprimidos (`combo(..., k=)`): contatos 200, 267, 267, 267, 300 ms (`combo_hit_ms`), hub no f13, clipe de 30 quadros. E o detector de contato da lâmina ganhou trava de tempo (`ContactEarlySeconds` = 80 ms antes do contato previsto): o "fundo do arco" era detectado na subida da preparação e soltava dano, hit-stop e tremor ali.
- **Só golpes descendo (4º teste: "dano na volta do machado", golpe 4 parecendo de baixo para cima):** medido no Blender, a pose E segurava o machado em pé e ele rebatia de ~55 para ~150 cm depois do contato, cruzando o alvo de novo na subida. Pose E rebaixada (cabeça a ~60 cm), golpe 1 virou diagonal de cima para baixo (o giro do 3 ficou, a pedido do usuário, terminando com o machado baixo), contato do 2 no f9 (cabeça na altura do peito); `combo_hit_ms` = 200,300,267,267,300. O detector ignora toque com a lâmina subindo (`!bTipRising`).
- **Cadência de 700 ms e impacto preso ao clipe (5º teste):** o editor testado rodava a DLL antiga (as travas não estavam compiladas) e o contato do básico vinha do `combo_hit_ms` da zone (velho sem reiniciar). Agora o cliente registra o golpe pela marca `UmbraContact` do clipe tocando (`BeginStrike`, básico e skill; o eco do 99 não sobrescreve) e o impacto sai quando essa marca chega (`HasSwingReachedContact`), sem esperar a lâmina tocar a cápsula. Clipes retimados para 700 ms; contatos medidos no bake (cabeça do machado à frente do alvo, descendo): 267, 333, 333, 333, 367 ms.
- **QA do Blender:** os 5 com exagero cheio (ganho 1,0, piso 0,75). Sobras no nível dos clipes aprovados (pulso esquerdo 65,5°, lâmina 4,6–4,9 cm na coxa); o 5 crava a lâmina 14,5 cm no chão de propósito.

| Camada | Arquivos |
|--------|----------|
| SQL | `www/umbra_api/scripts/add_basic_combo.sql` |
| Zone | `MovementProtocol.hpp` (99 `comboStep`, path até 1024, 163 `comboResetMs`, `countComboPaths`, `parseComboHitList`), `CombatCoreEngine.{hpp,cpp}` |
| PHP | `api/admin/skill_admin_helpers.php` (`combo_hit_ms`), `helpers/combat_formula_helper.php`, `api/admin/save_combat_formulas.php` |
| Manager | `MainViewModel.Skills.cs`, `SkillsEditorView.xaml`, `MainViewModel.CombatFormulas.cs`, `CombatFormulasView.xaml` |
| UE | `UmbraCombatComponent.{h,cpp}`, `UmbraBasicAttackComponent.{h,cpp}`, `UmbraGameInstance.cpp`, `UmbraCombatFeelSubsystem.{h,cpp}`; assets `A_Barb_F_Combo_1..5` |
| Blender / UE tools | `tools/blender/umbra_anim_barbarian.py` (`Combo_1..5`), `tools/ue/import_combo_anims.py` |
| Testes | `tests/test_arena_rules.cpp` (`BasicComboProtocol.*`) |

Pendente: as outras 5 classes (mesmo molde), e a F4 (a etapa sobrevive à skill e a skill entra pela pose do hub).
