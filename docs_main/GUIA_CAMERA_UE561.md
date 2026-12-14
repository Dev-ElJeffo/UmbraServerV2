# GUIA — Câmera do personagem (UE 5.6.1)

A colisão da câmera e a câmera de combate (tecla **V**) agora são resolvidas em C++ no `AUmbraEternumUECharacter`. **Não precisa mexer em Blueprint.**

## Objetivo

- A câmera **não aproxima** mais por causa de outro jogador, bot, NPC ou do que estiver anexado a eles (arma, armadura). Ela só encurta contra cenário estático (parede, terreno, prédio).
- Quando o obstáculo sai, a câmera **volta suave** à distância do zoom (antes voltava de uma vez).
- Câmera de combate (**V**) gira para as costas do personagem **sem tranco** e sem passar do ponto.
- Andando na direção da câmera, ela **não dá meia-volta**.
- Sem opcode, sem servidor.

### O que causava

| Problema | Causa |
|----------|-------|
| Aproximava com player ou obstáculo | O `SpringArm` usa o canal Camera. Cápsula, malha e peças anexadas aos outros personagens bloqueavam esse canal |
| V brusco | O giro usava `AddControllerYawInput`, que o UE multiplica pela escala legada de input (2,5×). Somado ao Lerp por frame, dava tranco e passava do ponto |

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE`.
2. Nada no Editor.

## 1) Ajustes (Class Defaults do BP do personagem local, ex.: `BP_ThirdPersonCharacter`)

**Camera | Collision**

| Propriedade | Padrão | Efeito |
|-------------|--------|--------|
| `bStaticOnlyCameraCollision` | ligado | Desligado: volta à colisão padrão do SpringArm (canal Camera) |
| `CameraProbeRadius` | 8 | Raio da sonda (cm). Menor = encosta menos em quinas |
| `CameraRecoverSpeed` | 5 | Velocidade de volta à distância do zoom. Encostar na parede é sempre imediato |
| `CameraMinCollisionLength` | 60 | Distância mínima quando um obstáculo encosta |

**Camera | Combat** (tecla V)

| Propriedade | Padrão | Efeito |
|-------------|--------|--------|
| `CombatCameraFollowSharpness` | 3 | Rapidez para alinhar às costas (maior = mais rápido) |
| `CombatCameraMaxTurnRate` | 220 | Teto de giro (graus/s) |
| `CombatCameraIgnoreAboveDeg` | 130 | Andando para a câmera (diferença maior que isso), ela não gira |

O zoom da roda do mouse (`MinCameraDistance`, `MaxCameraDistance`, `ZoomSpeed`) continua igual.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UpdateStaticCameraCollision` | `UmbraEternumUECharacter.cpp` | Desliga a colisão do SpringArm e faz uma varredura própria (esfera) só contra `WorldStatic`, ignorando o próprio personagem. Encurta na hora; volta com `FInterpTo` |
| `UpdateCombatCameraFollow` | `UmbraEternumUECharacter.cpp` | Com o V ligado, andando e sem mouse há 0,5 s: aproximação exponencial direto na `ControlRotation`, com teto de graus/s |
| `Zoom` | `UmbraEternumUECharacter.cpp` | A roda muda a distância pedida; a colisão aplica a distância final |

> Objetos móveis (`WorldDynamic`: porta, prop com física) não puxam mais a câmera. Se um prop do cenário precisar bloquear, deixe-o com **Object Type = WorldStatic** (Mobility Static).

## 4) QA (PIE com 2 players)

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Encostar o personagem num jogador ou bot, câmera atrás deles | A câmera não aproxima |
| 2 | Andar de costas para uma parede | A câmera encosta na parede sem atravessar |
| 3 | Sair de perto da parede | A câmera volta suave à distância do zoom |
| 4 | Zoom com a roda perto de uma parede | O zoom é lembrado; ao sair, volta ao valor escolhido |
| 5 | V ligado, andar em curva | A câmera acompanha as costas sem tranco |
| 6 | V ligado, andar na direção da câmera | A câmera não dá meia-volta |
| 7 | V ligado, mexer o mouse | O mouse manda; a câmera volta a seguir 0,5 s depois de parar |

## 5) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Câmera atravessa um prop | O prop é `WorldDynamic` ou não tem colisão | Mobility Static / Object Type WorldStatic com colisão |
| Câmera ainda aproxima com player | Módulo não recompilado, ou `bStaticOnlyCameraCollision` desligado no BP | Rebuild; conferir os Class Defaults |
| V lento demais | `CombatCameraFollowSharpness` baixo | Subir para 5 |
| V ainda brusco | `CombatCameraMaxTurnRate` alto | Baixar para 150 |

## 6) Referências

- Personagem: `UmbraEternumUE/Source/UmbraEternumUE/UmbraEternumUECharacter.{h,cpp}`.
