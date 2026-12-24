# GUIA — Alvo e HUD do combate action (A11) (UE 5.6.1)

Na câmera de ação (V):
- o **botão do meio** trava a câmera de leve no alvo;
- o painel de alvo segue quem você mira ou acerta;
- a cruz pisca um **X** quando o golpe acerta;
- uma **seta vermelha** na borda da tela mostra de onde veio o dano.

Tudo é desenhado e decidido em C++. **Não há WBP para montar.**

## Objetivo

- **Trava suave (botão do meio).**
  - Trava no alvo da cruz. Sem ninguém na cruz, trava no alvo selecionado, se ele estiver à frente da câmera.
  - A câmera vira para o alvo aos poucos, sem prender o mouse.
  - O magnetismo da mira prefere o alvo travado, e um losango vermelho fica sobre ele.
  - Apertar de novo solta. A trava também solta sozinha quando:
    - o alvo morre;
    - o alvo passa de 35 m;
    - você fica 1,5 s sem linha de visão;
    - você sai da câmera de ação.
  - Com o cursor livre (Alt, janela aberta), a câmera para de seguir, mas a trava continua.
- **Tab com trava.** Troca o alvo da trava (o mesmo ciclo do Tab de sempre).
- **Painel de alvo segue a cruz.**
  - Mirar um alvo por 0,3 s o seleciona sem girar o personagem: o `WBP_TargetFrameNpc` / `WBP_TargetFramePlayer` mostra quem está na cruz.
  - Sem ninguém na cruz, o painel fica no último mirado ou acertado.
  - Golpear já selecionava o alvo da cruz.
- **Marcador de acerto.** Um X curto em volta da cruz quando o seu dano cai: branco no normal, amarelo no crítico, vermelho e maior no abate de mob.
- **Seta de dano.** Quando você leva dano de um player ou NPC, uma seta aparece numa elipse em volta do centro, apontando para a origem relativa à câmera. Ela some em 1,2 s, e golpes da mesma direção renovam a mesma seta. Vale nas duas câmeras.
- **Opcodes:** nenhum novo. O cliente lê o **92** (dano em player, com a flag "origem NPC") e o **103** (dano em NPC), no momento do contato do golpe.

## Dados / Manager

Nada no Manager nem no banco: é só cliente.

---

## 0) Pré-requisitos

1. **Rebuild do módulo `UmbraEternumUE`.** Há arquivos novos (`UmbraDamageDirectionWidget.h/.cpp`), então use o rebuild do editor e não o Live Coding.
2. Nada de SQL, PHP ou zone.

**Assets:** nenhum. A cruz (`UUmbraCrosshairWidget`) e a seta (`UUmbraDamageDirectionWidget`) são criadas pelo PlayerController a partir das classes C++.

---

## 1) Editor

Nada obrigatório. Ajustes opcionais, todos com valores padrão no C++, no **Blueprint do PlayerController em uso** (o que o GameMode define) → **Class Defaults**:

| Onde | Propriedade | Padrão | Efeito |
|------|-------------|--------|--------|
| PlayerController → **Umbra / SoftLock** | `SoftLockKey` | Botão do meio | Tecla da trava |
| `PlayerSelectionComponent` → **Umbra / SoftLock** | `bSoftLockEnabled` | ligado | Liga a trava |
| idem | `SoftLockCameraInterpSpeed` | 5 | Velocidade com que a câmera segue (0 = não segue) |
| idem | `SoftLockPitchWeight` | 0.35 | Quanto da inclinação acompanha |
| idem | `SoftLockMaxDistance` | 3500 | Distância em que a trava solta |
| idem | `SoftLockLostSightSeconds` | 1.5 | Tempo sem visão até soltar |
| idem | `bTargetPanelFollowsCrosshair` | ligado | Painel segue a cruz |
| idem | `CrosshairPanelDwellSeconds` | 0.3 | Tempo mirando até trocar o painel |

As cores e os tamanhos do X e do losango ficam em `UUmbraCrosshairWidget`. Os da seta ficam em `UUmbraDamageDirectionWidget`. Os dois são `EditAnywhere`, mas são criados direto da classe C++: para mudar, altere o padrão no header e recompile.

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Trava | `Components/UmbraPlayerSelectionComponent.cpp` (`ToggleSoftLock`, `TickSoftLock`) | Escolhe o alvo, segue com a câmera (`SetControlRotation` interpolado), solta pelas regras acima |
| Magnetismo | `UmbraPlayerSelectionComponent::FindAimAssistTarget` | Com trava, devolve o alvo travado (golpe, skill de alvo e cruz usam isso) |
| Tab | `UmbraPlayerSelectionComponent::CycleTabTarget` | Com trava, o novo alvo vira o da trava |
| Painel | `UmbraPlayerSelectionComponent::TickCrosshairPanel` | Seleciona o alvo da cruz depois de 0,3 s, sem `FaceLocalPawnToward` |
| Tecla | `UmbraEternumUEPlayerController.cpp` (`OnSoftLockPressed`) | `BindKey(SoftLockKey)` sem consumir o input |
| Marcador e losango | `UI/UmbraCrosshairWidget.cpp` | `OnLocalHitLanded` pisca o X; o losango é a projeção do alvo travado |
| Seta | `UI/UmbraDamageDirectionWidget.cpp` | `OnLocalDamagedFrom` cria/renova a seta; o ângulo é recalculado a cada quadro (girar a câmera gira a seta) |
| Eventos | `Core/UmbraGameInstance.cpp` | No contato do golpe: 92 (local acertou player / local atingido) e 103 (local acertou NPC) |

## 4) Protocolo

Sem mudança. Lidos no cliente:
- **92**: `TargetId`, `SourceId`, `Delta`, `Reason`, `bCrit` e a flag `impactFlags & 0x01` (origem NPC);
- **103**: `NpcId`, `Src`, `Delta`, `bCrit`.

Cura (`reason 2`), erro (6), imune (7), desvio (8) e o reason 4 não geram marcador nem seta.

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2** e a câmera de ação ligada (V).

| Cenário | Esperado |
|---------|----------|
| Mirar um mob e apertar o botão do meio | Losango sobre o mob; a câmera passa a segui-lo quando ele anda |
| Botão do meio de novo | "Trava solta"; a câmera volta a ser livre |
| Botão do meio sem ninguém na cruz nem selecionado | "Nenhum alvo na mira" |
| Com trava, apertar Tab | A trava pula para o próximo alvo do ciclo |
| Matar o mob travado | A trava solta sozinha |
| Passar a cruz por outro mob e segurar 0,3 s | O painel de alvo muda para ele; o personagem não gira |
| Acertar um golpe | X branco na cruz (amarelo no crítico, vermelho no abate) |
| Levar dano de um mob atrás de você | Seta vermelha embaixo, na borda; girar a câmera gira a seta |
| Player B bate no player A pela esquerda | Seta à esquerda na tela de A |
| Câmera clássica | Sem trava; a seta de dano continua |

Logs esperados:
- `"[UmbraPlayerSelection] A11: trava suave em <ator>"`;
- `"[UmbraPlayerSelection] A11: trava suave solta"`.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Botão do meio não faz nada | Fora da câmera de ação, cursor livre (Alt) ou módulo não recompilado | Ligar o V, esconder o cursor, rebuild |
| Câmera "briga" com o mouse | `SoftLockCameraInterpSpeed` alto | Baixar para 3 |
| Painel troca demais ao passar a mira | Dwell curto | Aumentar `CrosshairPanelDwellSeconds` (0.5) ou desligar `bTargetPanelFollowsCrosshair` |
| Seta não aparece com dano de mob | Mob fora da AOI (sem ator) ou zone antiga sem a flag "origem NPC" no 92 | Normal para origem invisível; reiniciar a zone |
| Sem X no acerto | Câmera clássica (a cruz só existe no action) | Esperado |

## 8) Referência de código

- Cliente:
  - `Components/UmbraPlayerSelectionComponent.{h,cpp}`;
  - `UmbraEternumUEPlayerController.{h,cpp}`;
  - `UI/UmbraCrosshairWidget.{h,cpp}`;
  - `UI/UmbraDamageDirectionWidget.{h,cpp}`;
  - `Core/UmbraGameInstance.{h,cpp}`: `OnLocalHitLanded`, `OnLocalDamagedFrom` e `NotifyLocalDamagedFrom`.

**Fim do guia.**
