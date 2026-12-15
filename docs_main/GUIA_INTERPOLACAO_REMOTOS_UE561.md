# GUIA — Interpolação dos jogadores remotos (UE 5.6.1)

O movimento dos outros jogadores e dos bots da arena (StateUpdate, opcode **2**) agora é suavizado em C++ no `ANetMovementClient`. O ator é desenhado um pouco no passado, entre os dois frames recebidos. **Não precisa mexer em Blueprint.**

## Objetivo

- Remotos andam sem saltos, mesmo com frames espaçados (bot) ou chegando em rajada (lag, Wi-Fi).
- O que **não** muda:
  - o protocolo (frames 25B/34B iguais);
  - o servidor;
  - o spawn e o registro dos remotos, que continuam no `ProcessNextFrame` do BP;
  - o personagem local.

### Por que saltava

| Ponto | Como era |
|-------|----------|
| `ProcessNextFrame` (`BP_NetMovementClient2` e `BP_NetMovementClient`) | `Set Actor Location` com **teleport** na posição de cada frame |
| Lerp do Event Tick | Nunca rodava: o `ANetMovementClient` não tem tick. No `_2`, ele ainda filtrava pelo `MyPlayerId` (o próprio jogador). Também comparava o relógio local com o do remetente |
| Jogador real | Manda ~30 frames/s: o teleport a cada 33 ms quase não aparece |
| Bot da arena | Mandava 10 frames/s (~60 cm por salto). A zone agora manda 30 (`arena.bots.tick_hz`), e a interpolação cobre o resto |

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE`.
2. Nada no Editor: os Blueprints de movimento continuam como estão.

**Assets (sem alteração):**

| Asset | Path | Parent Class |
|-------|------|--------------|
| `BP_NetMovementClient2` | `/Game/Blueprints/BP_NetMovementClient2` | `NetMovementClient` |
| `BP_NetMovementClient` (antigo, só no `Lvl_Tutorial_`) | `/Game/Maps/BP_NetMovementClient` | `NetMovementClient` |

### Ajustes opcionais (Details da instância no level ou Class Defaults do BP)

Categoria **Umbra | Net | Interpolation**:

| Propriedade | Padrão | Efeito |
|-------------|--------|--------|
| `bCppRemoteInterpolation` | ligado | Desligado volta ao comportamento antigo (teleport a cada frame) |
| `InterpDelayFrames` | 1.5 | Atraso de exibição em intervalos médios entre frames. Maior = mais liso e mais atrasado |
| `InterpDelayMinMs` / `InterpDelayMaxMs` | 50 / 250 | Limites do atraso |
| `MaxExtrapolationMs` | 120 | Sem frame novo, o remoto segue na mesma direção por até esse tempo e para |
| `SnapDistance` | 1000 | Salto maior que isso (cm) entre dois frames é teleporte (respawn, viagem): vai direto, sem deslizar |

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Registro do frame | `Network/NetMovementClient.cpp` (`RecordRemoteMoveFrame`) | Depois do BP tratar o opcode 2:<br>1. lê o frame;<br>2. guarda a amostra no tempo local (o `tsMs` do remetente dá o espaçamento, sem o jitter da rede);<br>3. **desfaz o teleport do BP**, voltando à pose que estava sendo exibida |
| Exibição | `NetMovementClient.cpp` (`HandleWorldPostActorTick`) | Depois de todos os ticks de ator (`FWorldDelegates::OnWorldPostActorTick`):<br>- interpola posição e yaw (pelo caminho mais curto);<br>- sem frame novo, extrapola pouco tempo e para;<br>- põe no `CharacterMovement` a velocidade do trecho exibido, para a AnimBP não pulsar |
| Deslize (147) | `BeginRemoteDisplacement`, chamado por `UUmbraGameInstance::HandleActorDisplacedMessage` | Dash, investida, salto, repulsão e puxão de outro jogador: o boneco vai da pose exibida até o destino na duração do 147 (ease-out; salto com arco). Os frames que chegam no meio só entram na trilha, sem reiniciá-la; no fim, a trilha continua do destino |
| Limpeza | `RemoveRemoteActor`, `CleanupRemoteActors`, `EndPlay` | Apaga a trilha do remoto que saiu |
| Ator novo / respawn | `RecordRemoteMoveFrame` | Ator trocado, salto acima de `SnapDistance` ou relógio do remetente reiniciado: a trilha recomeça na posição exata |

> **Não** adicione lógica no Event Graph. Os nós `Set Actor Location` / `Set Actor Rotation` do `ProcessNextFrame` podem ficar: o C++ desfaz o efeito deles no mesmo instante.

---

## 4) QA (PIE com 2 players)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Client B corre em círculos; olhar pelo client A | Movimento contínuo, sem tremer. Animação de corrida estável |
| 2 | B para de repente | A vê B parar em até ~0,1 s, sem passar do ponto e voltar |
| 3 | B usa o dash (e uma investida/salto, se tiver) | A vê B deslizar até o destino na duração do dash, sem teleporte nem tranco no fim |
| 4 | B morre e renasce longe (arena) | Aparece direto no spawn, sem deslizar pelo mapa |
| 5 | Treino 1x1 na arena; observar o bot | Bot corre liso (antes: saltos de ~60 cm) |
| 6 | Desligar `bCppRemoteInterpolation` na instância do `BP_NetMovementClient2` | Volta ao teleport por frame (comparação) |
| 7 | `Lvl_Tutorial_` com 2 players | Igual aos itens 1 e 2 |

## 5) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Remoto continua saltando | Módulo não recompilado, ou `bCppRemoteInterpolation` desligado na instância | Rebuild; conferir a categoria **Umbra / Net / Interpolation** |
| Remoto "atrasado" demais | `InterpDelayFrames` alto | Baixar para 1.2 |
| Remoto treme com lag | Rede com jitter maior que o atraso | Subir `InterpDelayFrames` para 2 ou `InterpDelayMinMs` para 80 |
| Remoto desliza pelo mapa no respawn | Salto menor que `SnapDistance` | Baixar `SnapDistance` |
| Dash/investida do remoto ainda teleporta | UE não recompilado, ou o remoto ainda não tinha pose aplicada | Recompilar; conferir o log `BeginRemoteDisplacement` no client que assiste |
| Animação parada enquanto o remoto anda | AnimBP do remoto não lê a velocidade do `CharacterMovement` | Conferir a AnimBP; o C++ põe a velocidade lá a cada frame |

## 6) Referências

- Bots da arena (30 Hz no servidor): `docs_main/GUIA_ARENA_BOTS_UE561.md`.
- Frames de movimento: `src/zone/MovementProtocol.hpp` (StateUpdate 25B/34B).
