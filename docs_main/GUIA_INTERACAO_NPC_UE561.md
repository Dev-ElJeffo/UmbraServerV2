# GUIA — Interação com NPC pela tecla F (UE 5.6.1)

Ao chegar perto de um NPC interagível, o HUD mostra `[F] Comércio — Nome`; o F abre a janela do NPC, e a câmera de ação solta o cursor. **O C++ já resolve tudo**: o foco do NPC, o verbo do aviso, a tecla e o cursor. O WBP só tem o layout.

Fase A4 do `docs_main/PLANO_MIGRACAO_ACTION_UE561.md`.

## Objetivo

- **Tecla:** com o combate action, o clique virou golpe, então a interação passa para a tecla **F**. Ela funciona nos dois modos de câmera.
- **E:** saiu do `IMC_Default`. Apontava para o `IA_Interact` do `Variant_SideScrolling`, sobra do template.
- **Verbo do aviso**, por prioridade:
  1. **Entrar** (portal de instância);
  2. **Arena** (Mestre da Arena);
  3. **Conversar** (NPC com quest);
  4. **Comércio** (loja).
- **Sem mudança** de protocolo, SQL, PHP ou Manager: o raio de interação continua sendo o do template do NPC (Manager → NPCs → "Raio de interação").

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (classe nova `UmbraInteractPromptWidget`).
2. **Feche e abra o editor**: a tecla nova entra no CDO do PlayerController.
3. **Parar o PIE** antes de editar o Designer.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| `WBP_InteractPrompt` | `/Game/UI/HUD/WBP_InteractPrompt` | `UmbraInteractPromptWidget` |
| `WBP_PlayerHUD` | `/Game/Widgets/HUD/WBP_PlayerHUD` | `UmbraPlayerHudWidget` (já existe) |
| `IMC_Default` | `/Game/Input/IMC_Default` | E retirado (feito pelo EngineWire) |

O `WBP_InteractPrompt` já está montado e colocado no HUD (§1).

---

## 1) Designer — `WBP_InteractPrompt`

### 1.1 Hierarquia

```
[Canvas]
  PromptRoot (Border, cantos arredondados)    ← some/aparece (C++)
    HorizontalBox
      Border (fundo da tecla)
        KeyText (TextBlock)                   ← "F"
      ActionText (TextBlock)                  ← "Comércio"
      NpcNameText (TextBlock)                 ← "Ferreiro"
```

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `PromptRoot` | qualquer widget | Não | Painel que o C++ mostra/esconde; sem ele o widget fica transparente |
| `KeyText` | TextBlock | Não | Nome da tecla (`InteractKey` do PlayerController) |
| `ActionText` | TextBlock | Não | Verbo |
| `NpcNameText` | TextBlock | Não | Nome do NPC |

**Class Defaults** (opcional): `VerbTalk`, `VerbVendor`, `VerbPortal`, `VerbArena`.

> **Já montado (2026-12-23, via EngineWire).** A raiz `PromptRoot` é um Border escuro com cantos de 8 e contorno dourado. A tecla fica num quadrado claro de 26×26 (`SB_Key` → `Border_Key` → `KeyText`), seguido do verbo dourado em negrito, um separador "—" e o nome.
> No `WBP_PlayerHUD`, o widget usa âncora e alinhamento embaixo no centro, posição Y −404 (logo acima da `WBP_SkillCastBar`, em −348) e Size To Content.

### 1.2 No HUD

- **Onde:** o `WBP_InteractPrompt` fica no `CanvasPanel_47` do `WBP_PlayerHUD`, ancorado embaixo no centro, um pouco acima da barra de skills.
- **Visibility:** deixe **Not Hit-Testable**; o C++ controla o resto.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Tecla F | `UmbraEternumUEPlayerController.cpp` (`SetupInputComponent`, `OnInteractKeyPressed`) | `BindKey` no F. Com janela, menu ESC ou menu de contexto aberto, ignora. A tecla pode ser trocada em `InteractKey` (Class Defaults do PC) |
| Foco do NPC | `Components/UmbraNpcInteractionComponent.cpp` | Escolhe o NPC interagível mais perto dentro do raio. Com o personagem morto, nenhum NPC fica em foco. `GetFocusedInteractKind` dá o verbo |
| Aviso | `UI/UmbraInteractPromptWidget.cpp` | Lê o foco a cada frame, preenche a tecla, o verbo e o nome. Some com janela aberta |
| Abrir | `UUmbraGameInstance::OpenNpcDialog` | Portal entra na instância, Mestre da Arena abre a fila, os outros abrem o `WBP_NpcDialog` |
| Cursor | `PlayerTick` / `IsAnyUiOpen` | Janela aberta = cursor livre, sem a cruz. Ao fechar, a cruz volta |
| Portal e arena | `UmbraGameInstance.h` (`IsNpcPortal`, `IsNpcArenaMaster`) | Consultas para o verbo |

O hook `OnPromptShownCosmetic` serve só para som ou brilho. **Não** adicione lógica no Event Graph.

---

## 3) QA (PIE)

PIE com **Number of Players ≥ 2**.

| Cenário | Esperado |
|---------|----------|
| Chegar perto de um vendedor | `[F] Comércio — <nome>` aparece |
| Afastar-se | O aviso some |
| F perto do vendedor, câmera de ação (V) | A janela abre, o cursor aparece e a cruz some |
| Fechar a janela (X ou ESC) | A cruz volta e o mouse gira a câmera |
| F com a janela aberta | Nada acontece |
| Portal / Mestre da Arena | "Entrar" / "Arena"; o F entra ou abre a fila |
| NPC hostil | Sem aviso (não interagível) |
| Personagem morto | Sem aviso |
| E | Não faz mais nada |
| Player 2 | Só vê o próprio aviso |

## 4) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| O aviso nunca aparece | O WBP está fora do HUD ou a Parent Class está errada | Conferir o `WBP_InteractPrompt` no `WBP_PlayerHUD` (`/conferir-binds-ue`) |
| O aviso aparece, mas o F não abre | Editor não reaberto (CDO antigo) ou skill ligada ao F | Reabrir o editor; tirar o F da barra de skills |
| Abre, mas o cursor não aparece | A janela não usa `UmbraUI::ShowWindow` | Abrir pelo `OpenNpcDialog` |
| "Você está longe demais do NPC." | O raio do cliente é maior que o da zone | Ajustar o raio no Manager → NPCs |

## 5) Referência de código

- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/UI/UmbraInteractPromptWidget.{h,cpp}`
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Components/UmbraNpcInteractionComponent.{h,cpp}`
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/UmbraEternumUEPlayerController.{h,cpp}`
- Cliente: `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraGameInstance.h`

**Fim do guia.**
