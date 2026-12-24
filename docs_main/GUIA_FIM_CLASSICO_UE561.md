# GUIA — Fim do modo clássico (A13, UE 5.6.1)

O combate action passa a ser o único modo. A câmera de ação fica sempre ligada, o auto-ataque sai e o V não alterna mais nada. O **C++ já resolve tudo**: no Editor, você só apaga o que ficou órfão nos WBP/BP.

## Objetivo

- **Câmera:** de ação sempre, com a cruz. O Alt continua mostrando a seta do mouse sem segurar.
- **V:** não alterna mais a câmera. O mapeamento fica sem uso.
- **Auto-ataque:** aposentado. O botão no HUD e a opção em Opções somem (o C++ esconde até você apagar).
- **Tab:**
  - sem trava, trava o alvo da cruz;
  - com trava, troca o alvo travado.
- **Zone:** todo básico de player vira action (opcode **98** sem a flag action é convertido para a direção do alvo). Cliente antigo continua acertando.
- **Protocolo:** nenhum opcode novo.

## Dados / Manager

Nada novo.

---

## 0) Pré-requisitos

1. **Rebuild completo do editor**, não Live Coding: o `UmbraAutoAttackComponent.h/.cpp` foi **apagado**.
2. **Parar o PIE** antes de editar.
3. `zone_server` recompilado e reiniciado.

---

## 1) Limpeza no Editor

| Asset | Path | O que fazer |
|-------|------|-------------|
| `WBP_PlayerHUD` | `/Game/UI/...` (o HUD com parent `UmbraPlayerHudWidget`) | Apagar `BTN_AutoAttack` e o `TXT_AutoAttack` dentro dele. **Compile** + **Save** |
| `WBP_Options` | `/Game/UI/...` (parent `UmbraOptionsWidget`) | Apagar `Check_AutoAttack` e a `HorizontalBox` da linha dele. **Compile** + **Save** |
| `BP_ThirdPersonCharacter` | `/Game/Blueprints/Player_BP/BP_ThirdPersonCharacter` | Abrir e dar **Compile** + **Save**. Ele tinha `Toggle Camera Mode Action` preenchido; a propriedade saiu do C++. Se aparecer aviso de propriedade removida, é esperado |
| Input Mapping Context do player | `/Game/Input/...` | Remover a linha do V (a IA que estava em `Toggle Camera Mode Action`). Opcional: apagar a IA |

> Se você não apagar, nada quebra: o C++ deixa `BTN_AutoAttack`, `TXT_AutoAttack` e `Check_AutoAttack` como **Collapsed**.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `AUmbraEternumUECharacter` | `Source/UmbraEternumUE/UmbraEternumUECharacter.cpp` | `bCombatMode` sempre true; liga a câmera de ação no BeginPlay; LMB só chama `TryBasicAttack` |
| `AUmbraEternumUEPlayerController` | `Source/UmbraEternumUE/UmbraEternumUEPlayerController.cpp` | `OnPossess` liga `SetActionCamera(true)` |
| `UUmbraPlayerHudWidget` | `Source/UmbraEternumUE/UI/UmbraPlayerHudWidget.cpp` | `HideRetiredAutoAttackButton()` esconde o botão antigo |
| `UUmbraOptionsWidget` | `Source/UmbraEternumUE/UI/UmbraOptionsWidget.cpp` | Esconde `Check_AutoAttack` e a linha dele; a opção não é mais salva |
| `UUmbraGameInstance::UseSkillFromSlot` | `Source/UmbraEternumUE/Core/UmbraGameInstance.cpp` | Básico arrastado para a barra = golpe pela cruz (`TryBasicAttack`) |
| `UUmbraPlayerSelectionComponent::CycleTabTarget` | `Source/UmbraEternumUE/Components/UmbraPlayerSelectionComponent.cpp` | Tab trava ou troca a trava |
| `CombatCoreEngine::processBasicAttack` | `src/zone/CombatCoreEngine.cpp` | Básico sem flag action vira action, mirando o alvo enviado |

---

## 3) QA (PIE com 2 players)

1. Entrar com os dois: a câmera já nasce de ação, com a cruz.
2. Apertar V: nada muda.
3. HUD: sem botão de auto-ataque. Opções: sem a caixa de auto-ataque.
4. LMB com a arma sacada golpeia na direção da cruz; com a arma guardada, nada.
5. Tab sem trava: trava o mob mais à frente. Tab de novo: troca para o próximo.
6. Alt: mostra a seta; Alt de novo: volta a cruz.
7. Básico da barra de skills (slot): golpeia pela cruz.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Erro de link `UmbraAutoAttackComponent` | Live Coding com arquivo apagado | Fechar o editor e dar rebuild completo |
| `BP_ThirdPersonCharacter` com aviso ao abrir | Propriedade `ToggleCameraModeAction` removida | **Compile** + **Save** no BP |
| Botão de auto-ataque ainda aparece | WBP sem parent `UmbraPlayerHudWidget` ou nome diferente | Conferir o nome `BTN_AutoAttack` ou apagar o botão |
| Câmera clássica no login | Pawn não é `AUmbraEternumUECharacter` | Conferir o GameMode/Default Pawn |
