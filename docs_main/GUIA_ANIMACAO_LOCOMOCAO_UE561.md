# GUIA — Máquina de animação dos humanoides (UE 5.6.1)

Todos os personagens humanoides no esqueleto `SK_Mannequin` (as 6 classes e os NPCs humanoides) usam o **`ABP_PlayerHumanoid`**, com o parent C++ `UUmbraNpcAnimInstance`.

O **C++ já calcula todo o estado da máquina**: velocidade, direção, pulo e queda, atordoamento, morte e a camada de tronco. Ele também carrega as sequências do `anim_set_json`/`anim_states_json`, com fallback para o padrão do Manequim. O AnimGraph só liga variáveis prontas a nós; **não há Event Graph**.

Lista de todas as animações por estado e por classe, para produzir no Blender: [LISTA_ANIMACOES_PERSONAGENS.md](LISTA_ANIMACOES_PERSONAGENS.md).

## Objetivo

O que muda para o jogador:
- **Pulo completo:** início do pulo, queda em loop e aterrissagem. Cair de uma borda entra direto na queda.
- **Locomoção em 4 direções:** andar e correr para frente, trás, esquerda e direita. A histerese de 10° evita piscar na diagonal.
- **Pernas livres no ataque:** montage tocada andando ou no ar vale só do `spine_01` para cima, e as pernas seguem a locomoção. Parado, a montage usa o corpo inteiro. A troca segura 0,2 s para não estalar quando se para no meio do golpe.
- **Atordoado (CC):** fica no estado **Stunned**, com o loop `stun` ou, sem ele, parado no idle.
- **Morte:** o player agora toca a animação de morte e **fica caído** até o respawn. O NPC segura a pose final.
- **CC e status:** enraizado (`rooted`, pés presos e tronco livre), repelido (`knockback`) e puxado (`pulled`) com deslize até o destino, cast interrompido (`interrupted`) e golpe crítico recebido (`hit_heavy`).

**Protocolo:** usa os opcodes **89** (morte), **91** (respawn), **118** (CC), **119** (modo combate), **122** (cast interrompido), **123** (correção de posição) e o opcode novo **147** (`ActorDisplaced`, ver a seção 3).

## Dados / Manager

| Campo | Onde | Uso |
|-------|------|-----|
| `classes.anim_blueprint_path` | Manager → Classes | Todas as classes = `/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid.ABP_PlayerHumanoid_C` |
| `npc_templates.anim_blueprint_path` | Manager → NPCs | Humanoides = o mesmo caminho. Se ficar vazio e o mesh for `SK_Mannequin`, o cliente já usa o ABP novo |
| `anim_set_json.jump_start` | Manager → Classes → **Pulo** → "Início do pulo" | Vazio = `MM_Jump` |
| `anim_set_json.fall_loop` | Manager → Classes → **Pulo** → "Queda em loop" | Vazio = `MM_Fall_Loop` |
| `anim_set_json.land` | Manager → Classes → **Pulo** → "Aterrissagem" | Vazio = `MM_Land` |
| `anim_set_json.stun` | Manager → Classes → **Pulo** → "Atordoado em loop" | Vazio = idle. Usar o clipe de **loop** (ex.: `/Game/Characters/Anims_/WukongManny/Stun_Loop.Stun_Loop`), não o `Stun_Start`, que parece um hit |
| `anim_set_json.rooted` | Manager → Classes → **CC e status** → "Enraizado em loop" | Vazio = idle. Loop, pés e pélvis fixos |
| `anim_set_json.knockback` | Manager → Classes → **CC e status** → "Repelido" | Vazio = `MM_HitReact_Front_Hvy_01`. In-place, sem loop (0,4–0,7 s) |
| `anim_set_json.pulled` | Manager → Classes → **CC e status** → "Puxado" | Vazio = `MM_HitReact_Back_Med_01`. In-place, sem loop |
| `anim_set_json.interrupted` | Manager → Classes → **CC e status** → "Cast interrompido" | Vazio = `MM_HitReact_Front_Lgt_01`. Só tronco (montage no `DefaultSlot`) |
| `anim_set_json.hit_heavy` | Manager → Classes → **CC e status** → "Golpe crítico recebido" | Vazio = usa o hit normal (`hits`). Só tronco |
| `anim_set_json.death` | Manager → Classes → "Death" (já existia) | Agora é usada pelo player. Precisa ser **AnimSequence** (Montage cai no padrão `MM_Death_Front_01`) e **terminar deitado**: `MM_Death_Front_05` (0,3 s) termina agachado; usar `MM_Death_Front_01`–`_03`, `Back_01`, `Left_01` ou `Right_01` |

Os slots vazios de locomoção usam o padrão do Manequim **no mesmo slot**: `MM_Idle`, `MF_Unarmed_Walk_*` e `MF_Unarmed_Jog_*`. Assim, uma classe sem `anim_set_json` (como o Assassin) já anda, corre e pula.

SQL (já aplicado no banco dev; rodar em produção):

```bat
mysql -u root -p umbra_eternum < www\umbra_api\scripts\update_humanoid_anim_blueprint.sql
```

O script coloca as classes e os NPCs `ABP_Unarmed` no ABP novo e corrige o `walk.bwd` quebrado do Barbarian. Depois dele: **reload de NPC templates** no Manager (ou reiniciar a zone) e relogar os clients.

---

## 0) Pré-requisitos

1. **Fechar o editor** e recompilar o módulo `UmbraEternumUE`. São `UPROPERTY` novas, que o Live Coding não registra direito.
2. Reabrir o editor (o token do MCP muda; o Claude recarrega).
3. SQL acima aplicado.
4. Manager novo compilado (`dotnet build tools/UmbraManagerWpf/UmbraManager.sln`). O Manager antigo **apaga** as chaves `jump_start`/`fall_loop`/`land`/`stun`/`rooted`/`knockback`/`pulled`/`interrupted`/`hit_heavy` ao salvar uma classe.
5. `zone_server` novo (opcode 147). Com a zone antiga, repulsão e puxão continuam teleportando, sem animação.

| Asset | Path | Parent Class |
|-------|------|--------------|
| ABP_PlayerHumanoid | `/Game/Characters/Mannequins/Anims/ABP_PlayerHumanoid` | `UmbraNpcAnimInstance` |
| Pulo padrão | `/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Jump`, `MM_Fall_Loop`, `MM_Land` | — |
| Morte padrão | `/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01` | — |
| CC padrão (provisório) | `/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Hvy_01`, `_Back_Med_01`, `_Front_Lgt_01` | — |

---

## 1) AnimGraph do `ABP_PlayerHumanoid` (montado pelo Claude via MCP)

O grafo é uma **árvore de blends** (Blend Poses by Bool/Int), e não uma state machine:
- **Por que não state machine:** o EngineWire 0.6.0 não grava estados (o `add_state` responde ok e não cria nada).
- **Mesmo comportamento:** cada transição virou um bool calculado no C++. Ao ativar, um bool de transição reinicia o filho (`Child Update Mode = Reset Child On Activate`), então JumpStart, Land e Death sempre começam do frame 0.

### 1.1 Visão geral

```
Locomoção (direita = mais prioridade):
  Walk = Blend by Int (LocoDirIndex)  [WalkFwd, WalkBwd, WalkLeft, WalkRight]  0,2 s
  Run  = Blend by Int (LocoDirIndex)  [RunFwd,  RunBwd,  RunLeft,  RunRight ]  0,2 s
  Move    = Bool bIsRunning     T: Run              F: Walk            0,25 s
  IdlePose = Bool bIsRooted     T: Rooted (loop)    F: Idle            0,15 s
  Ground  = Bool bIsMoving      T: Move             F: IdlePose        0,2 s
  Landing = Bool bIsLanding     T: Land (sem loop)  F: Ground          0,1 / 0,2 s   [reset]
  AirPose = Bool bIsJumping     T: JumpStart (sem loop)  F: FallLoop   0,15 / 0,2 s  [reset]
  Body    = Bool bIsInAir       T: AirPose          F: Landing         0,15 / 0,1 s  [reset]
  Displace = Blend by Int (DisplaceKindIndex)  [Knockback, Pulled]  (sem loop)
  Shoved  = Bool bIsDisplaced   T: Displace         F: Body            0,1 / 0,2 s   [reset]
  Stun    = Bool bIsStunned     T: StunLoop         F: Shoved          0,15 / 0,25 s
  Dead    = Bool bIsDead        T: Death (sem loop) F: Stun            0,2 s         [reset]
  → Save cached pose "Loco"

Camada de montage:
  Use "Loco" → Slot 'DefaultSlot' → Save cached pose "LocoMontage"
  Layered Blend per Bone (spine_01, depth 0)
      Base Pose    ← Use "Loco"
      Blend Pose 0 ← Use "LocoMontage"
  Bool bUpperBodyLayer   T: Layered   F: Use "LocoMontage"   0,2 s
  → Output Pose
```

Todo Sequence Player tem o pino **Sequence** ligado a uma variável do C++ (`IdleSequence`, `WalkFwdSequence`... `DeathSequence`, `RootedSequence`, `KnockbackSequence`, `PulledSequence`). Nenhum tem asset fixo.

`interrupted` e `hit_heavy` não têm nó: o C++ toca como montage no `DefaultSlot` (andando, só o tronco).

### 1.2 Equivalência com os estados

| Estado | Entra quando | Sai quando |
|--------|--------------|------------|
| Idle | parado, no chão | `bIsMoving` |
| Move (4 dir. × andar/correr) | `bIsMoving` | `bIsIdle` |
| JumpStart | no ar subindo (`bIsJumping`) | passou do ápice → FallLoop |
| FallLoop | no ar sem subir (borda ou após o ápice) | tocou o chão |
| Land | tocou o chão parado (`bIsLanding`, até 0,6 s ou o fim do clip) | andou (corta na hora) ou o tempo acabou |
| Rooted | `bIsRooted` (tag `Combat.Rooted`, 118) e parado | fim do CC (andar já é bloqueado pelo root) |
| Displaced (knockback/pulled) | `bIsDisplaced` (147), pela duração do deslize | fim do deslize |
| Stunned | `bIsStunned` (118) | fim do CC |
| Dead | `bIsDead` (89 / IA Dying) | respawn (91) |

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Estado da máquina | `Source/UmbraEternumUE/Animation/UmbraNpcAnimInstance.cpp` | `bIsMoving`/`bIsIdle`/`bIsRunning`, `LocoDirIndex` com histerese, `bIsJumping` (no ar, subindo > 50 uu/s), `bIsFallingDown`, `bIsGrounded`, `bIsLanding` (toque no chão parado, `LandMaxSec` 0,6 s), `VerticalSpeed`, `bUpperBodyLayer` (anda ou no ar + 0,2 s) |
| Velocidade de remoto e NPC | idem | Player remoto e NPC são movidos por `SetActorLocation`, então o CMC não reflete o movimento. A velocidade vem do **deslocamento real** do actor (suavizado, `NetVelocitySmoothing` 12/s; salto > 3000 uu/s = teleporte, zera). No NPC vale o maior entre isso e o `VisualVelocity`. O remoto fica "no ar" quando um trace abaixo da cápsula (`RemoteAirTraceDist` 30 uu) não acha chão por 0,08 s |
| Sequências | idem | `anim_set_json` → slots; slot vazio → padrão do Manequim no mesmo slot → frente do mesmo grupo. Modo combate (119) troca o conjunto inteiro |
| Pulo, stun, morte | idem | Chaves `jump_start`, `fall_loop`, `land`, `stun`, `death`. `bIsStunned` vem da tag `Combat.Stunned` que o GameInstance põe no actor (118), no local, no remoto e no NPC |
| Morte do player | idem (`HandlePlayerDeath`/`HandlePlayerRespawned`) | Assina `OnPlayerDeath`/`OnPlayerRespawned` do GameInstance e liga `bIsDead` no pawn local ou no actor remoto daquele player |
| Morte do NPC | idem + `Actors/UmbraNpcCharacter.cpp` | `bIsDead` = IA em `Dying`; a sequência vem do `death` do template |
| NPC sem ABP | `Actors/UmbraNpcCharacter.cpp` (`ApplyVisualFromPaths`) | Mesh no `SK_Mannequin` sem ABP válido recebe o `ABP_PlayerHumanoid` (antes era `PlayAnimation`, que travava as pernas) |
| CC/status | `Animation/UmbraNpcAnimInstance.cpp` | `bIsRooted` (tag `Combat.Rooted`), `BeginDisplacement` (147 → `bIsDisplaced` + `DisplaceKindIndex`), `PlayInterruptedReaction`, `PlayHeavyHitReaction`. Chaves `rooted`, `knockback`, `pulled`, `interrupted`, `hit_heavy` |
| Repulsão/puxão | `Core/UmbraGameInstance.cpp` (`HandleActorDisplacedMessage`, `TickLocalDisplacement`) | NPC: `AUmbraNpcCharacter::BeginVisualDisplacement` desliza com ease-out até o destino. Player local: o 123 que vem logo depois desliza pelo trajeto varrido (input de movimento travado). Remoto: posição pelos StateUpdates, só o estado de anim |
| Interrompido / crítico | `Components/UmbraCombatComponent.cpp` + 122 no GameInstance | 122 com motivo ≠ "andou" toca `interrupted` (player e NPC). Dano crítico toca `hit_heavy` se a classe tiver; senão, o hit normal |
| Yaw dos remotos | `BP_NetMovementClient2` → `Interpolate Network Yaw Degrees` (C++) | Gira pelo caminho mais curto (antes o Lerp dava a volta perto de ±180°) |

> **Não** adicione lógica no Event Graph. Se algo parecer exigir nó, avise; o caminho é expor no C++.

---

## 3) Protocolo

**Opcode 147 `ActorDisplaced`** (Servidor → clientes perto do alvo), 33 bytes fixos, little-endian:

| Offset | Campo | Tipo |
|--------|-------|------|
| 0 | msgType = 147 | u8 |
| 1 | targetType (1 = player, 2 = NPC) | u8 |
| 2 | targetId | u32 |
| 6 | kind (0 = knockback, 1 = pull) | u8 |
| 7 | from x, y, z | f32 × 3 |
| 19 | to x, y, z | f32 × 3 |
| 31 | durationMs (`duration_ms` do efeito, 150–1500; 0 = 450) | u16 |

- Sai no efeito `KNOCKBACK` (`value_flat` > 0 = repulsão, < 0 = puxão) em `CombatCoreEngine.cpp`.
- No player, sai **antes** do 123 (mode 1): o cliente sabe que aquele teleporte é um deslize.
- Encode/decode em `src/zone/MovementProtocol.hpp` (teste `ActorDisplacedProtocolTest` em `tests/test_zone.cpp`).
- Cliente antigo ignora o 147 (fora da lista de forward do `NetMovementClient.cpp`).

---

## 4) QA (PIE com 2 players + 1 mob humanoide)

1. **Pulo parado:** espaço → início do pulo, queda e aterrissagem, de volta ao idle. O outro client vê o mesmo.
2. **Pulo correndo:** espaço correndo → aterrissa e volta a correr, sem travar no Land.
3. **Cair de uma borda:** entra direto no FallLoop, sem tocar o início do pulo.
4. **Direções:** andar de costas e de lado toca o clip certo, sem piscar na diagonal (se o personagem gira para a direção do movimento, fica sempre em frente, e está correto).
5. **Atacar andando:** pernas continuam andando, tronco ataca. Parado, ataque de corpo inteiro. Parar no meio do golpe não estala.
6. **Mob perseguindo e atacando:** o mob humanoide ataca enquanto anda sem deslizar com as pernas paradas.
7. **Stun:** aplicar um CC de atordoar → estado Stunned. Ao acabar, volta ao idle.
8. **Morte:** morrer → anim de morte, fica caído (e o outro client vê caído). Respawn → volta de pé.
9. **Modo combate (119):** sacar a arma troca idle, walk e run para o conjunto de combate. Pulo continua igual.
10. **Assassin (sem `anim_set_json`):** anda, corre e pula com o padrão do Manequim.
11. **Root:** skill com `ROOT` → parado no `rooted`; atacar e conjurar continuam tocando no tronco.
12. **Repulsão em mob:** skill com `KNOCKBACK` positivo → o mob desliza para trás tocando `knockback`, sem andar de costas, e para no destino.
13. **Puxão em player:** `KNOCKBACK` negativo (Arremesso de Corrente) num player → ele desliza até perto do caster tocando `pulled`, sem input no meio; o outro client vê o mesmo clipe.
14. **Interrupção:** interromper um cast (skill com `INTERRUPT` ou knockback no caster) → toca `interrupted`. Andar durante o próprio cast **não** toca.
15. **Crítico:** com `hit_heavy` configurado, dano crítico toca a reação forte; sem ele, o hit normal.
16. **Tela de seleção:** os personagens do palco ficam no idle (não caem em loop).

| Sintoma | Causa | Ação |
|---------|-------|------|
| T-pose em um estado | Sequência `None` (path inválido no JSON e sem padrão) | Output Log: `[UmbraNpcAnimInstance] anim padrao ausente`; conferir o path no Manager |
| Pernas travadas no ataque andando | Montage em slot que não é `DefaultSlot` | Montage precisa do slot `DefaultSlot` (o grafo só tem esse) |
| Não sai do Land | Land com loop ligado | O Sequence Player do Land tem `Loop Animation` desligado; conferir se alguém religou |
| Land não toca | Módulo C++ antigo (sem `bIsLanding`) | Recompilar o módulo; o bool do blend Landing precisa da variável ligada |
| Remoto anda de lado ao ir para frente/trás | Módulo antigo (direção vinha do CMC parado do remoto) | Recompilar; a direção agora vem do deslocamento real |
| Mob desliza logo após atacar | Módulo antigo (CMC zerado com o mob andando) | Recompilar; legs seguem o deslocamento real |
| Stun toca só o hit | Módulo antigo (procurava o componente de CC no pawn) ou `stun` = `Stun_Start` | Recompilar; usar `Stun_Loop` no `stun` |
| Personagem cai em loop na seleção | Módulo antigo (palco tratado como remoto) | Recompilar; só remoto registrado no GameInstance usa o trace de chão |
| Repulsão teleporta sem anim | Zone antiga (sem 147) ou cliente sem o 147 no forward | Rodar o `zone_server` novo; conferir no Output Log `ActorDisplaced (147)` |
| Mob anda de costas ao ser repelido | Estado Displaced ausente no grafo | Conferir o blend `Shoved` (`bIsDisplaced`) no AnimGraph |
| Morte termina agachado | `death` com clipe curto (`MM_Death_Front_05`) | Trocar por `MM_Death_Front_01`–`_03` |
| Player morto se levanta sozinho | Death é Montage ou é curta demais | Usar AnimSequence em `death`; o estado segura o último frame |
| Remoto não pula | Frame sem `IsInAir` (cliente antigo) | Atualizar os dois clients |
| NPC humanoide sem animação | Mesh com esqueleto diferente do `SK_Mannequin` | Pôr um ABP próprio no template (Manager → NPCs) |
