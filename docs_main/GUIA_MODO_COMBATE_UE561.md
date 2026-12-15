# GUIA — Modo combate / relaxado (sacar e guardar a arma) (UE 5.6.1)

Uma tecla alterna a personagem entre **relaxada** (arma nas costas, idle relaxada) e **combate** (arma nas mãos, idle de combate), com animações de **sacar** e **guardar**. Atacar ou usar skill relaxada **saca automático**. O estado é **replicado** (opcode **119**). Quase tudo é C++: no Editor você cria o AnimBP do player, o socket nas costas e a Input Action.

## Objetivo

- **Relaxado:**
  - arma no socket `WeaponBack`;
  - idle/locomoção do conjunto normal (`idle`, `walk`, `run` do `anim_set_json` da classe).
- **Combate:**
  - arma no `HandGrip_R`;
  - conjunto de combate (`combat_idle`, `combat_walk`, `combat_run`). Slot vazio usa o normal.
- **Tecla (padrão sugerido Z):**
  - entra em combate com a anim `draw` (a arma vai para a mão no `draw_swap_ms`);
  - sai com `sheathe` (a arma vai para as costas no `sheathe_swap_ms`).
- **Ataque básico / skill estando relaxado:** entra em combate na hora, sem anim de sacar. O golpe cobre a transição.
- **Rede:**
  - opcode **119** `CombatStanceState` (cliente → zone → todos);
  - quem entra no alcance recebe o estado no snapshot inicial;
  - ao logar, todos começam relaxados.
- **O que não muda:** opcodes de combate (96–99), movimento (25B/34B), PHP e SQL. As chaves novas vão no `anim_set_json` que já existe.

## Dados / Manager

| Chave no `classes.anim_set_json` | Manager → Classes → "Modo combate" | Uso |
|---|---|---|
| `idle` (já existia) | "Idle" (Animation Set) | Idle **relaxada** |
| `combat_idle` | "Idle de combate" | Idle em combate |
| `draw` | "Sacar a arma" | Anim de sacar (Sequence ou Montage) |
| `draw_swap_ms` | "Sacar: ms em que a arma vai p/ a mão" | Ms em que a arma troca de socket costas → mão |
| `sheathe` | "Guardar a arma" | Anim de guardar |
| `sheathe_swap_ms` | "Guardar: ms em que a arma vai p/ as costas" | Ms em que a arma troca de socket mão → costas |
| `combat_walk.fwd/bwd/left/right` | "Combate: walk …" | Andar em combate (vazio = andar normal) |
| `combat_run.fwd/bwd/left/right` | "Combate: run …" | Correr em combate (vazio = correr normal) |
| `sockets.main_hand` | "Sockets da arma" → "Mão principal — combate" | Socket da arma principal no combate (vazio = `HandGrip_R`) |
| `sockets.main_sheath` | "Mão principal — guardada" | Socket da arma principal no relaxado (vazio = `WeaponBack`; **""** com "Principal não é guardada" = fica na mão) |
| `sockets.off_hand` | "Mão secundária — combate" | Socket da mão secundária no combate (vazio = `HandGrip_L`) |
| `sockets.off_sheath` | "Mão secundária — guardada" | Socket da mão secundária no relaxado (ausente/"" = fica na mão) |

**Sem SQL e sem PHP novos:** o `anim_set_json` é gravado como JSON livre (`class_admin_helpers.php`).

**Valores da Barbarian (animações prontas):**

| Campo | Valor |
|---|---|
| Idle | `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Idle_Relaxed` |
| Idle de combate | `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_Idle_Combat` |
| Sacar | `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_DrawWeapon` |
| Sacar ms | **267** |
| Guardar | `/Game/Game/Animations/Combat/Barbarian/A_Barb_F_SheatheWeapon` |
| Guardar ms | **433** |
| Walk fwd / bwd / left / right | `/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd` / `_Bwd` / `_Left` / `_Right` |
| Run fwd / bwd / left / right | `/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd` / `_Bwd` / `_Left` / `_Right` |

> Walk/Run são as mesmas animações do `BS_Idle_Walk_Run` do `ABP_Unarmed`. Sem elas o player fica em idle ao andar (ou em T-pose sem a idle).

### Já feito no Editor via MCP (2026-11-09)

| Item | Estado |
|---|---|
| Socket `WeaponBack` no `SK_Mannequin` (`spine_05`) | Valor **atual (ajuste visual do usuário)**: Location (-7.42133, -5.14999, -125.569), Rotation P/Y/R (-8.2758, -51.5534, 14.66331), Scale 1.75. Valor calculado original (pegada das anims Draw f8 / Sheathe f13): Location (6.372, -89.639, -98.455), Rotation (-33.584, -35.354, 42.163). Se a arma "pular" na troca, as anims Draw/Sheathe precisam ser refeitas para a pegada nova. |
| `IA_ToggleCombat` (Boolean) + tecla **Z** no `/Game/Input/IMC_Default` | Criados e salvos |
| 4 animações em `/Game/Game/Animations/Combat/Barbarian/` | Importadas no `SK_Mannequin`. Idles com **Loop** ligado. |
| `/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid` (parent `UmbraNpcAnimInstance`) | AnimGraph montado: `IdleSequence`/`WalkFwdSequence`/`RunFwdSequence` → Blend por `bIsRunning` → Blend por `bIsMoving` → Slot `DefaultSlot` → Output. Compila. |
| `BP_ThirdPersonCharacter` → Mesh → **Anim Class** | `ABP_PlayerHumanoid_C` (antes `ABP_Unarmed_C`) |

Pendências do ABP (podem ser feitas depois):
- **locomoção em 4 direções:** hoje usa só os clips *Fwd* para qualquer direção (ver [GUIA_NPC_ANIM_STATES_UE561.md](GUIA_NPC_ANIM_STATES_UE561.md) §4);
- **pulo:** o `bIsInAir` ainda não está ligado.

FBX (Blender → UE): `Downloads\UmbraAnimExport\` (`A_Barb_F_Idle_Relaxed.fbx`, `A_Barb_F_Idle_Combat.fbx`, `A_Barb_F_DrawWeapon.fbx` e `A_Barb_F_SheatheWeapon.fbx`). Import igual aos golpes: Skeleton `SK_Mannequin`, sem mesh, *Exported Time*, escala 1. Nas duas idles, marque **Loop** na AnimSequence.

---

## 0) Pré-requisitos

1. **Rebuild** do módulo `UmbraEternumUE`. O header do personagem e do AnimInstance mudou, então Live Coding não basta.
2. `zone_server` recompilado e **reiniciado** (opcode 119).
3. **Parar o PIE** antes de mexer em assets.

**Assets:**

| Asset | Path | Parent Class / tipo |
|---|---|---|
| `ABP_PlayerHumanoid` | `/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid` | `UmbraNpcAnimInstance` |
| `IA_ToggleCombat` | `/Game/Input/Actions/IA_ToggleCombat` | Input Action (Digital/bool) |
| Socket `WeaponBack` | `SK_Mannequin`, filho do osso `spine_05` | Socket |

---

## 1) AnimBP do player (obrigatório)

Hoje o `BP_ThirdPersonCharacter` usa o `ABP_Unarmed` do template, que **não lê** o `anim_set_json`. Sem trocar o AnimBP, nem as idles nem o modo combate aparecem.

1. **Content Browser** → `/Game/Characters/Mannequins/Anims/` → botão direito → **Animation → Animation Blueprint**.
2. Skeleton: **SK_Mannequin**. Parent Class: clique em **All Classes** → `UmbraNpcAnimInstance`. Nome: `ABP_PlayerHumanoid`.
3. Monte o **AnimGraph** exatamente como no [GUIA_NPC_ANIM_STATES_UE561.md](GUIA_NPC_ANIM_STATES_UE561.md):
   - §4: locomoção `IdleSequence` / `Walk*Sequence` / `Run*Sequence`, com `bIsMoving`, `bIsRunning` e `MoveDirection`;
   - §5: **Slot `DefaultSlot`** na saída da locomoção (obrigatório para sacar/guardar e golpes).
4. **Pulo (opcional, recomendado):** antes do `DefaultSlot`, um **Blend Poses by Bool** com `bIsInAir` (True = a anim de pulo/queda que o `ABP_Unarmed` usava, False = a locomoção).
5. **Compile** + **Save**. Não use o Event Graph: as variáveis são preenchidas pelo C++.
6. Abra `BP_ThirdPersonCharacter` → componente **Mesh** → **Anim Class** = `ABP_PlayerHumanoid_C`. **Compile** + **Save**.
7. No Manager → Classes → Barbarian, deixe **anim_blueprint_path** vazio ou com `/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid.ABP_PlayerHumanoid_C`. O valor atual (`ABP_Unarmed` sem `_C`) falha ao carregar.

> As sequences ativas trocam sozinhas quando o estado muda. O C++ troca o que está em `IdleSequence`, `Walk*Sequence` e `Run*Sequence`, então o AnimGraph não precisa saber do modo combate. Se quiser, `bCombatStance` também está disponível (só leitura).

## 2) Sockets de arma por classe

Todas as classes usam o mesmo esqueleto (`SK_Mannequin`), mas cada uma tem arma e animações diferentes. Por isso **cada classe tem os próprios sockets**, com nome diferente, e um não desajusta o outro. O nome usado por cada classe é configurado no **Manager → Classes → Modo combate → Sockets da arma** (`anim_set_json.sockets`). Campo vazio usa o padrão antigo (`HandGrip_R` / `WeaponBack` / `HandGrip_L`).

**Sugestão de nomes e ossos:**

| Classe | Mão principal — combate | Principal — guardada | Mão secundária — combate | Secundária — guardada |
|---|---|---|---|---|
| Barbarian | `HandGrip_R_Barbarian` (hand_r) | `WeaponBack_Barbarian` (spine_05) | — | — |
| Templar | `HandGrip_R_Templar` (hand_r) | `WeaponHip_L_Templar` (pelvis) | `HandGrip_L_Templar` (hand_l, escudo futuro) | `ShieldBack_Templar` (spine_05) |
| Dark Mage | `HandGrip_R_DarkMage` (hand_r) | `WeaponBack_DarkMage` (spine_05) | — | — |
| Alchemist | `HandGrip_R_Alchemist` (hand_r) | `WeaponBack_Alchemist` (spine_05) | — | — |
| Assassin | `HandGrip_R_Assassin` (hand_r) | `WeaponHip_R_Assassin` (pelvis) | `HandGrip_L_Assassin` (hand_l) | `WeaponHip_L_Assassin` (pelvis) |
| Martial | `HandGrip_R_Martial` (hand_r) | **Principal não é guardada** | `HandGrip_L_Martial` (hand_l) | **Secundária não é guardada** |

**Socket na própria arma (recomendado):** para várias armas da mesma classe não exigirem recalibrar o socket da classe, abra cada StaticMesh de arma → **Socket Manager** → crie:
- `Grip` — o ponto onde a mão segura (X do socket apontando para a lâmina/cabeça da arma);
- `Back` (opcional) — o ponto de encaixe na posição guardada; sem ele usa o `Grip`.

O C++ aplica o **inverso** desse socket: o `Grip` da arma coincide com o socket de mão da classe, e o `Back` com o de guardar. Arma sem `Grip` funciona como antes (pivô da malha no socket). Com `Grip`, deixe os sockets da classe **sem escala** (1.0) e ajuste tamanho e pegada na arma.

### 2.0 Regra das malhas de arma (pivô e eixos)

Toda arma StaticMesh precisa chegar no UE com o **pivô no ponto de pegada** e uma orientação fixa. Assim os sockets da classe servem para todas as armas dela, e o preview do Skeleton mostra o mesmo que o jogo.

| Tipo | Pivô (origem) | +X | +Z | Y |
|------|---------------|----|----|---|
| Arma de mão (espada, machado, adaga, foice, cajado) | Meio do cabo, onde a mão fecha | Direção da lâmina/cabeça | Lado "chato" da lâmina | Largura da guarda/lâmina |
| Escudo | Centro da alça (parte de trás) | Topo do escudo | Face da frente | Largura |

- **No Blender:** origem no ponto de pegada (**Object → Set Origin → Origin to 3D Cursor**, com o cursor no cabo) → girar para a tabela acima → **Apply All Transforms** → exportar.
- **Escala:** a arma no tamanho final (1 unidade = 1 cm no UE). Não compense tamanho no socket da classe.
- **Sintoma de pivô errado:** no preview do Skeleton a arma aparece longe do personagem (no GLB/FBX de pacote é comum a geometria estar a metros da origem).
- **Arma já importada com pivô errado:** dá para corrigir no UE sem voltar ao DCC. Foi feito assim na `sword_001` e no `shield` da Templar (Geometry Script: transladar até o cabo e girar para a convenção). O **Reimport** desfaz.
- **Socket `Grip` na arma:** com a regra acima ele fica em (0,0,0) e é opcional. Só use `Grip`/`Back` com valor quando uma arma específica precisar de ajuste fino sem mexer no socket da classe.

### 2.0.1 Armas base por classe (placeholder) e sockets já criados

Malhas simples, geradas no Blender (texto `umbra_weapons_base.py` no `.blend` de animação), já na convenção acima. Ficam até a arte final; ao trocar pela malha definitiva, mantenha o pivô e os eixos, e os sockets continuam valendo. Os sockets abaixo foram criados no `SK_Mannequin` (escala 1.0) a partir da pose de repouso do rig.

| Classe | Malha (`main_hand` / `off_hand`) | Sockets (osso: Location; Rotation P, Y, R) |
|---|---|---|
| Dark Mage | `/Game/Models/weapons/DarkMage/SM_DarkMage_Scythe_Test` | `HandGrip_R_DarkMage` (hand_r: −8,04 2,53 0,42; 83,02 −164,61 −81,75) · `WeaponBack_DarkMage` (spine_05: −6 −19,73 −3,41; −18,03 24,51 −113,18) |
| Alchemist | `/Game/Models/weapons/Alchemist/SM_Alchemist_Mace_Base` (maça de 65 cm) | `HandGrip_R_Alchemist` (= mão da DarkMage) · `WeaponBack_Alchemist` (spine_05: 13,02 −10,62 13; −22,78 −167,76 90): cabo para cima atrás do ombro direito, cabeça descendo para a esquerda |
| Assassin | `/Game/Models/weapons/Assassin/SM_Assassin_Dagger_Base` nas duas mãos (adaga de 38 cm) | `HandGrip_R_Assassin` / `HandGrip_L_Assassin`: **pegada reversa** (lâmina sai pelo lado do mindinho) · `WeaponHip_R_Assassin` / `WeaponHip_L_Assassin` (pelvis): horizontais na lombar, cabos para fora, a direita 7 cm acima da esquerda |
| Martial | `/Game/Models/weapons/Martial/SM_Martial_Cestus_R_Base` / `SM_Martial_Cestus_L_Base` | `HandGrip_R_Martial` / `HandGrip_L_Martial` (sem socket de guardar) |

- As armas guardadas ficam a ~1,9 cm do tronco na pose de repouso.
- O cestus é um molde ajustado à mão do `SKM_Quinn_Simple` (placa no dorso, tira na palma junto ao pulso e 4 cravos nos nós dos dedos). Cada mão tem uma malha; no Manager, a esquerda vai em `off_hand_mesh_path`.
- A adaga é uma malha só para as duas mãos (lâmina de dois fios); a pegada reversa está no socket, não na malha.

**Barbarian (migração):** o socket que estava em `spine_05` (hoje `WeaponSlot`) vira `WeaponBack_Barbarian`; crie `HandGrip_R_Barbarian` (mesma posição do `HandGrip_R` atual) e preencha os dois no Manager. O `HandGrip_R`/`HandGrip_L` sem sufixo continuam para os NPCs.

### 2.1 Calibrar o socket de guardar (ex.: Barbarian)

O machado vai **invertido nas costas**: cabo para cima, saindo por trás do ombro direito, e lâmina embaixo, perto do quadril esquerdo. As animações foram feitas para a mão direita pegar o cabo **exatamente** no ponto de pegada, então a troca de socket não dá "pulo".

1. Abra **SK_Mannequin** (Skeleton). Na árvore: botão direito em **spine_05** → **Add Socket** → renomeie para `WeaponBack_Barbarian`.
2. Botão direito no socket `WeaponBack_Barbarian` → **Add Preview Asset** → a malha do machado. Faça o mesmo no `HandGrip_R_Barbarian`.
3. No painel de animação do Skeleton, escolha **A_Barb_F_DrawWeapon** e pause em **0,267 s** (f8): é o instante em que a mão segura o cabo nas costas.
4. Ajuste **Relative Location/Rotation** do `WeaponBack_Barbarian` até o machado dele **coincidir** com o do `HandGrip_R_Barbarian` nesse frame.
   - Referência: o ponto de pegada fica ~18 cm à direita, ~14 cm atrás e ~8 cm acima da cabeça do osso `spine_05`.
   - O cabo desce em diagonal para o quadril esquerdo.
5. Confira também em **A_Barb_F_SheatheWeapon** em **0,433 s** (f13). Deve coincidir do mesmo jeito.
6. **Save**. Remova os preview assets se quiser (não afetam o jogo).

> Só armas **StaticMesh** trocam de socket. Arma SkeletalMesh (leader pose) segue o esqueleto e fica na mão. Socket configurado que não existe no esqueleto gera o aviso `[Appearance] socket <nome> ausente no esqueleto (classe N)` (uma vez por aplicação de aparência) — confira o nome no Manager e no Skeleton Tree.

## 3) Input — `IA_ToggleCombat`

1. `/Game/Input/Actions/` → botão direito → **Input → Input Action** → `IA_ToggleCombat` (Value Type **Digital (bool)**).
2. Abra o **Input Mapping Context** do jogador (o mesmo do `IA_BasicAttack`) → **+** → `IA_ToggleCombat` → tecla **Z** (ou a que preferir). **Save**.
3. Não precisa ligar nada no BP. O C++ carrega `/Game/Input/Actions/IA_ToggleCombat` se o campo **Toggle Combat Stance Action** do `BP_ThirdPersonCharacter` estiver vazio.

---

## 4) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|---|---|---|
| `UUmbraCombatStanceComponent` | `Components/UmbraCombatStanceComponent.cpp` | Máquina Relaxado ↔ Combate:<br>• toca `draw`/`sheathe` (via `UmbraCombatComponent`);<br>• timer no `*_swap_ms` troca a arma de socket;<br>• `EnsureCombatForAttack()` para ataque/skill;<br>• envia o 119 e aplica o 119 dos remotos (auto = sem anim);<br>• cooldown de 0,5 s entre teclas. |
| `UUmbraNpcAnimInstance` | `Animation/UmbraNpcAnimInstance.cpp` | Conjuntos relaxado e combate. `SetCombatStance()` troca `Idle/Walk/Run*Sequence` (slot vazio usa o normal). `bIsInAir` para o pulo. `ParseStanceAnims()` lê `draw`/`sheathe`/`*_swap_ms`. |
| `UUmbraPlayerAppearanceComponent` | `Components/UmbraPlayerAppearanceComponent.cpp` | Lê `anim_set_json.sockets` da classe (`ParseWeaponSockets`). Armas nascem no socket de guardar (relaxado). `SetMainHandWeaponSheathed()` reanexa **as duas mãos** (guardada ↔ mão). Aplica o inverso dos sockets `Grip`/`Back` da arma. Reanexa as armas depois do refresh do Leader Pose (a arma não nasce mais na mão por o rig ainda não ter carregado). `GetWeaponSocket(slot)` também é usado pelo VFX de refino. |
| `AUmbraEternumUECharacter` | `UmbraEternumUECharacter.cpp` | Cria o componente `CombatStance`; bind de `IA_ToggleCombat` → `ToggleStance()`. |
| `UUmbraBasicAttackComponent` | `Components/UmbraBasicAttackComponent.cpp` | Ataque básico relaxado → `EnsureCombatForAttack()` antes do envio. |
| `UUmbraGameInstance` | `Core/UmbraGameInstance.cpp` | `SendCombatStanceViaWebSocket`; handler do 119 → `OnCombatStanceChanged` (eco do próprio player ignorado); cast de skill relaxado → `EnsureCombatForAttack()`. |
| `NetMovementClient` | `Network/NetMovementClient.cpp` | Encaminha o 119 ao GameInstance. |

> **Não** adicione lógica no Event Graph.

---

## 5) Protocolo

### Opcode 119 (`CombatStanceState`)

`[119][playerId u32 LE][stance u8][flags u8]` — cliente → zone → **todos** (broadcast) e snapshot inicial para quem conecta.

| Campo | Tipo | Observação |
|---|---|---|
| `playerId` | `u32` | Precisa ser o player do `cid`. Outro id é ignorado e gera log `CombatStanceState ignorado`. |
| `stance` | `u8` | 0 = relaxado, 1 = combate |
| `flags` | `u8` | bit0 = **auto** (entrou atacando / snapshot) → remoto aplica **sem anim**. **Trailing**: frame de 6 bytes → 0. |

- **Servidor:**
  - `src/zone/MovementProtocol.hpp` (`encodeCombatStanceState`/`decodeCombatStanceState`);
  - `src/zone/MovementServer.hpp`: handler sem DB, `PlayerStateNet::combatStance` e snapshot. Sem mudança, não retransmite.
- **Cliente:** `ProcessSocialWebSocketMessage` (`MsgType == 119`) em `UmbraGameInstance.cpp`.
- **Teste:** `tests/test_zone.cpp` (`CombatStanceProtocolTest`).

## 6) Manager — passo a passo

1. **UmbraManager** → **Classes** → selecione **Barbarian**.
2. Em **Animation Set**: preencha **Idle** (relaxada) e Walk/Run normais.
3. Em **Modo combate**: Idle de combate, Sacar (267), Guardar (433). Combate walk/run por enquanto vazios.
4. **Salvar**. O cliente lê as classes no login: **relogue** para valer.

---

## 7) QA (PIE)

PIE com **Number of Players ≥ 2**.

| Cenário | Esperado |
|---|---|
| Logar | Idle relaxada, machado nas costas (nos dois clientes). |
| Apertar Z | Sacar: a mão busca o cabo atrás do ombro, a arma passa para a mão em ~0,27 s, termina na guarda e a idle vira a de combate. O outro cliente vê igual. |
| Apertar Z de novo | Guardar: a arma volta às costas em ~0,43 s, idle relaxada. O outro cliente vê igual. |
| Atacar relaxada (LMB ou skill) | Arma na mão na hora (sem anim de sacar), golpe normal, fica em combate. O outro cliente vê a arma na mão (sem anim de sacar). |
| Spam de Z | No máximo 1 troca a cada 0,5 s. Sem arma "presa" no lugar errado. |
| Cliente 2 entra depois, com o 1 em combate | O 2 já vê o 1 com a arma na mão (snapshot). |
| Frame 119 curto (6 bytes) | Sem crash. `flags` = 0. |

Logs (com `Log LogTemp Verbose`): `[UmbraCombatStance] ... stance=combate anim=1 auto=0`, `[UmbraGI] opcode 119 player=… stance=…`.

## 8) Troubleshooting

| Sintoma | Causa provável | Ação |
|---|---|---|
| Idle não muda / player fica em T-pose | Mesh ainda no `ABP_Unarmed` ou AnimGraph sem as sequences | §1: `ABP_PlayerHumanoid` com parent `UmbraNpcAnimInstance` no `BP_ThirdPersonCharacter`. |
| Ao andar fica parado na idle | `walk`/`run` normais vazios no Manager | Preencher Walk/Run em Classes → Animation Set. |
| Sacar/guardar não tocam | Sem slot `DefaultSlot` no AnimGraph ou path errado | §1 passo 3 (Slot). Conferir o path (`/Game/Game/...` se importou nessa pasta). |
| Arma "pula" na troca | Socket `WeaponBack` desalinhado | §2: alinhar com o `HandGrip_R` em 0,267 s do Draw. |
| Arma sempre na mão | Socket `WeaponBack` não existe ou arma é SkeletalMesh | §2. Ver o log `socket WeaponBack ausente`. |
| Remoto não guarda a arma (sacar funciona) | Zone antiga: o `MoveUpdate` recriava o estado do player e zerava o `combatStance`, então o "guardar" (0) era descartado como "sem mudança" | Corrigido em `MovementServer.hpp` (atualiza só os campos de movimento). Recompilar e reiniciar a `zone_server`. |
| Remoto volta "relaxado" após sair e voltar do alcance | Ator remoto recriado nascia relaxado | Corrigido: o GameInstance guarda o último 119 por player e reaplica sem anim ao registrar o ator. |
| Tecla não faz nada | `IA_ToggleCombat` não criado/mapeado | §3. Log `IA_ToggleCombat ausente`. |
| O outro cliente não vê | Zone antiga (sem 119) | Recompilar e reiniciar a zone. |

## 9) Referência de código

- Servidor: `src/zone/MovementProtocol.hpp`, `src/zone/MovementServer.hpp` (`CombatStanceState`)
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Components/UmbraCombatStanceComponent.{h,cpp}`, `Animation/UmbraNpcAnimInstance.{h,cpp}`, `Components/UmbraPlayerAppearanceComponent.{h,cpp}`, `UmbraEternumUECharacter.{h,cpp}`, `Components/UmbraBasicAttackComponent.cpp`, `Core/UmbraGameInstance.{h,cpp}`, `Network/NetMovementClient.cpp`
- Manager: `tools/UmbraManagerWpf/UmbraManager/ViewModels/MainViewModel.Classes.cs`, `Views/ClassesEditorView.xaml`
- Animações: `docs_main/ANIMACOES_BARBARIAN_F_PROMPTS.md` (seção "Modo combate")

**Fim do guia.**
