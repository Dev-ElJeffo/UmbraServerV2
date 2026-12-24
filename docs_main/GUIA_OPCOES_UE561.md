# GUIA — Configurações (Vídeo / Gráficos / Áudio / Jogo / Interface) (UE 5.6.1)

A janela de Configurações ganhou 5 abas, confirmação de resolução, detecção automática, itens de gráfico separados e várias opções novas de jogo e interface. **Toda a lógica está no C++** (`UUmbraOptionsWidget` + `UUmbraGameInstance`). O WBP só define a Parent Class, o layout e os nomes dos binds.

## Objetivo

- Corrigir o espaçamento da aba Vídeo (linhas esticadas por `Fill` e padding 20+10).
- Separar **Vídeo** (tela) de **Gráficos** (qualidade) e criar a aba **Interface**.
- Opções novas: escala de resolução 3D, brilho, FPS em segundo plano, detecção automática, 10 itens de qualidade, motion blur, mudo em segundo plano, campo de visão, alvos do Tab, auto-ataque, números de cura/EXP, nomes de NPC, HP de NPC sempre visível e contador de FPS.
- Opções que **existiam mas não faziam nada** e agora funcionam: "Mostrar números de dano" e "Mostrar nomes".
- **Sem** mudança de protocolo, SQL, PHP ou Manager. Tudo é local do cliente.

## Dados

| Dado | Onde fica | Observação |
|------|-----------|------------|
| Resolução, modo de janela, VSync, limite de FPS, escala de resolução, qualidade | `UGameUserSettings` → `Saved/Config/Windows/GameUserSettings.ini` | Padrão do UE |
| Volumes, sensibilidade, FOV, brilho, FPS de fundo, motion blur, opções de interface | `UUmbraClientSettings` (SaveGame, slot `UmbraClientSettings`) | `SettingsVersion = 2`; save antigo carrega os campos novos com o padrão |

> **Mudança de comportamento:** o motion blur agora vem **desligado** por padrão (antes ficava no padrão do engine). O jogador liga em **Gráficos → Motion blur**.

---

## 0) Pré-requisitos

1. Rebuild do módulo `UmbraEternumUE` (as classes mudaram de header).
2. **Parar o PIE** antes de editar o Designer.

**Assets:**

| Asset | Path | Parent Class |
|-------|------|--------------|
| WBP_Options | `/Game/Widgets/UI/Settings/WBP_Options` | `UmbraOptionsWidget` |
| WBP_PlayerHUD | `/Game/Widgets/HUD/WBP_PlayerHUD` | `UmbraPlayerHudWidget` |

---

## 1) Designer — WBP_Options

### 1.1 Espaçamento (padrão do design system §4)

- Linhas de opção (`HB_*`): **Size = Auto** (não `Fill`), slot padding **0, 0, 0, 8**.
- `Border_Panel_*`: padding **8 / 6** (horizontal / vertical).
- VB interno das páginas: padding **0**.
- Rótulo à esquerda com largura fixa (Size Box **Width Override = 200**), controle no meio com **Fill**, valor à direita (`Txt_*`) com Size Box **Width Override = 56**.

### 1.2 Hierarquia

```
Border_Window
  VB_Root
    Border_TitleBar …                       ← já existe
    Border_Clear_Tabs
      HB_Tabs
        Tab_Display  Tab_Graphics  Tab_Audio  Tab_Gameplay  Tab_Interface
    Border_Clear_Content
      VBox_Switcher
        Switcher_Pages
          Page_Display   → Border_Panel_Display   → VB_Display   (HB_Resolution … HB_AutoDetect)
          Page_Audio     → Border_Panel_Audio     → VB_Audio     (HB_VolMaster … HB_MuteInBackground)
          Page_Gameplay  → Border_Panel_Gameplay  → VB_Gameplay  (HB_MouseSens … HB_AutoAttack)
          Page_Graphics  → Border_Panel_Graphics  → VB_Graphics  (HB_OverallQuality … HB_MotionBlur)
          Page_Interface → Border_Panel_Interface → VB_Interface (HB_UiScaleRow … HB_HudButtons)
    Border_Panel_ConfirmDisplay (Collapsed)
      HB_Confirm: Txt_ConfirmDisplay · BTN_ConfirmKeep · BTN_ConfirmRevert
    Border_Clear_Footer
      HB_Footer: BTN_Apply · BTN_ResetDefaults
```

Cada linha `HB_*` = `SB_*` (Size Box 200, rótulo `Text_*`) + controle (Fill) + `SB_*Value` (Size Box 56, `Txt_*`) quando há valor. O fechar é o `Btn_Close` da barra de título (o bind casa sem diferenciar maiúsculas).

A ordem dos filhos do `Switcher_Pages` não importa: o C++ acha a página pelo nome.

### 1.3 Binds por aba

Todos são `BindWidgetOptional` (o nome precisa ser **exato**; se faltar, a opção só não aparece).

**Vídeo (`Page_Display`)**

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Combo_Resolution` | ComboBoxString | Resoluções suportadas (o C++ preenche) |
| `Combo_WindowMode` | ComboBoxString | Tela cheia / Janela sem borda / Janela |
| `Slider_ResolutionScale` + `Txt_ResolutionScale` | Slider + TextBlock | Escala 3D em %, passos de 5 |
| `Slider_FrameRate` + `Txt_FrameRate` | Slider + TextBlock | 30/60/90/120/144/165/240/Ilimitado |
| `Combo_BackgroundFps` | ComboBoxString | Sem limite extra / 10 / 15 / 30 / 60 FPS fora de foco |
| `Check_VSync` | CheckBox | Sincronização vertical |
| `Slider_Brightness` + `Txt_Brightness` | Slider + TextBlock | Gamma 1,60–3,00 (padrão 2,20) |
| `BTN_AutoDetect` | Button | "Detectar automaticamente" (benchmark do UE) |

**Gráficos (`Page_Graphics`)**

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Combo_OverallQuality` | ComboBoxString | Baixo…Cinemático; vira "Personalizado" se os itens ficarem misturados |
| `Combo_ViewDistance`, `Combo_Shadows`, `Combo_Textures`, `Combo_Effects`, `Combo_PostProcess`, `Combo_AntiAliasing`, `Combo_Foliage`, `Combo_Shading`, `Combo_Reflections`, `Combo_GlobalIllumination` | ComboBoxString | Distância de visão, Sombras, Texturas, Efeitos, Pós-processamento, Anti-aliasing, Folhagem, Sombreamento, Reflexos, Iluminação global |
| `Check_MotionBlur` | CheckBox | Motion blur |

**Áudio (`Page_Audio`)**

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Slider_Master`/`Txt_Master`, `Slider_Music`/`Txt_Music`, `Slider_Sfx`/`Txt_Sfx`, `Slider_Ui`/`Txt_Ui` | Slider + TextBlock | Volumes com prévia ao vivo |
| `Check_MuteInBackground` | CheckBox | Silenciar com a janela fora de foco |

**Jogo (`Page_Gameplay`)**

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Slider_MouseSens` + `Txt_MouseSens` | Slider + TextBlock | Sensibilidade 0,10–5,00 |
| `Check_InvertY` | CheckBox | Inverter eixo Y |
| `Slider_CameraZoom` + `Txt_CameraZoom` | Slider + TextBlock | Velocidade do zoom 10–150 |
| `Slider_FieldOfView` + `Txt_FieldOfView` | Slider + TextBlock | Campo de visão 70–125° |
| `Slider_ActionCamX` + `Txt_ActionCamX` | Slider + TextBlock | Câmera de ação: posição horizontal da personagem na tela (−1 esquerda … +1 direita), com prévia ao vivo |
| `Slider_ActionCamY` + `Txt_ActionCamY` | Slider + TextBlock | Câmera de ação: posição vertical (−0,5 acima … +1 abaixo), com prévia ao vivo |
| `Slider_TabTargets` + `Txt_TabTargets` | Slider + TextBlock | Alvos no ciclo do Tab (0 = Todos) |
| `Check_AutoAttack` | CheckBox | Mesmo estado do botão de auto-ataque da HUD |

**Interface (`Page_Interface`)**

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Slider_UiScale` + `Txt_UiScale` + `BTN_UiScaleReset` | Slider + TextBlock + Button | Escala da interface 50–125% (prévia ao soltar) |
| `Check_DamageNumbers` | CheckBox | Números de dano/erro |
| `Check_HealNumbers` | CheckBox | Números de cura, mana e buff |
| `Check_ExpNumbers` | CheckBox | Números de EXP |
| `Check_Nameplates` | CheckBox | Nomes de jogadores |
| `Check_NpcNames` | CheckBox | Nomes de NPC (o selecionado sempre mostra) |
| `Check_AlwaysNpcHealth` | CheckBox | Barra de HP de NPC sempre visível |
| `Check_ShowFps` | CheckBox | Contador de FPS na HUD |
| `BTN_EditHud` | Button | Fecha as Configurações e abre "Editar HUD" |
| `BTN_ResetWindows` | Button | Volta todas as janelas à posição padrão |

**Rodapé e confirmação**

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `BTN_Apply` | Button | Salva tudo; só fica ativo com mudança pendente |
| `BTN_ResetDefaults` | Button | Restaura os padrões **só da aba aberta** (Aplicar salva) |
| `BTN_Close` | Button | Fecha (desfaz prévias não aplicadas) |
| `Border_Panel_ConfirmDisplay` | Border | Faixa da confirmação; deixe **Collapsed** |
| `Txt_ConfirmDisplay` | TextBlock | "Manter estas configurações de vídeo? … em N s." |
| `BTN_ConfirmKeep` / `BTN_ConfirmRevert` | Button | Manter / Reverter |

Abas: `Tab_Display` (Vídeo), `Tab_Graphics` (Gráficos), `Tab_Audio` (Áudio), `Tab_Gameplay` (Jogo), `Tab_Interface` (Interface). O estilo ativo/inativo é aplicado pelo C++.

## 1.4 Designer — WBP_PlayerHUD

| Nome do bind | Tipo | Função |
|--------------|------|--------|
| `Text_FpsCounter` | TextBlock | Contador de FPS; o C++ estiliza, mostra/esconde e atualiza a cada 0,5 s |

Coloque num canto livre (ex.: canto superior direito, abaixo do minimapa), **Visibility = Collapsed**, **Is Variable** ligado.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraOptionsWidget` | `UI/UmbraOptionsWidget.cpp` | Abas, preenchimento dos controles, pendência (Aplicar), qualidade geral × itens, confirmação de 15 s, detecção automática, padrões por aba, prévia e reversão de volume/escala |
| `UUmbraClientSettings` | `Core/UmbraClientSettings.{h,cpp}` | Campos novos com padrão; versão 2 |
| `UUmbraGameInstance::ApplyDisplayExtras` | `Core/UmbraGameInstanceClientSettings.cpp` | Gamma, motion blur (`r.MotionBlurQuality`), mudo fora de foco, FPS em segundo plano |
| `HandleApplicationActivationChanged` | `Core/UmbraGameInstance.cpp` (registro no `Init`) | Troca o limite de FPS ao ganhar/perder foco |
| FOV | `UmbraEternumUECharacter.cpp` (`ApplyClientGameplaySettings`) | `FollowCamera->SetFieldOfView` no pawn local |
| Números flutuantes | `Components/UmbraCombatFloatingTextComponent.cpp` | Filtra dano/erro, cura/mana/buff e EXP pela opção |
| Nomes de jogadores | `UI/UmbraRemoteNameplateWidget.cpp` | Opacidade do nome, título e guilda (checa a cada 0,25 s) |
| NPC | `UI/UmbraNpcOverheadWidget.cpp` | Nome/nível e barra de HP conforme as opções |
| Contador de FPS | `UI/UmbraPlayerHudWidget.cpp` | `Text_FpsCounter` |

> **Não** adicione lógica no Event Graph.

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2** (as opções são locais; o segundo client confirma que nada vaza para o outro).

| Cenário | Esperado |
|---------|----------|
| Abrir Configurações | Aba Vídeo ativa; **Aplicar** desabilitado |
| Mexer em qualquer opção | **Aplicar** habilita |
| Mudar resolução → Aplicar | Faixa de confirmação com contagem de 15 s; sem clicar, volta à anterior |
| Mudar resolução → Aplicar → **Manter** | Fica a nova; reabrir mostra a nova |
| Fechar a janela durante a confirmação | Volta à resolução anterior |
| Qualidade geral = Baixo | Os 10 itens vão para Baixo |
| Mudar só Sombras | Geral vira **Personalizado** |
| **Detectar automaticamente** | Itens mudam para o recomendado e ficam salvos |
| Volume Geral a 0 e fechar sem Aplicar | Som volta ao volume salvo |
| Escala da interface 80% e fechar sem Aplicar | Interface volta à escala salva |
| Alt+Tab com FPS de fundo = 15 | FPS cai para ~15 (contador ligado) e volta ao focar |
| Mudo em segundo plano ligado + Alt+Tab | Som some fora de foco |
| FOV 110 → Aplicar | Câmera abre na hora; o outro client não muda |
| Números de cura desligados | Cura não mostra número; dano continua |
| Nomes de jogadores desligados | Client 1 não vê o nome do client 2 |
| Nomes de NPC desligados | Nome some; ao selecionar o NPC, aparece |
| HP de NPC sempre visível | Barra aparece em NPC atacável sem dano |
| Auto-ataque desmarcado → Aplicar | Botão da HUD acompanha |
| **Restaurar padrões** na aba Áudio | Só os volumes voltam; Aplicar salva |
| Save antigo (sem os campos novos) | Abre com os padrões, sem crash |

Logs esperados: `"[UmbraOptionsWidget] Opções aplicadas e salvas."`, `"[UmbraOptionsWidget] Resolução/modo revertidos"`, `"[UmbraOptionsWidget] Detecção automática: qualidade geral"`.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---------|----------------|------|
| Opção não aparece / não reage | Nome do bind diferente | Conferir o nome exato da tabela §1.3 (`/conferir-binds-ue`) |
| Aba não troca | Página fora do `Switcher_Pages` ou com outro nome | Página precisa ser filha do switcher com o nome `Page_*` |
| Linhas muito espaçadas | `HB_*` com Size = Fill | Size = Auto, padding 0,0,0,8 |
| Resolução muda sem confirmação | `Border_Panel_ConfirmDisplay` ausente | Criar a faixa (o C++ mantém sem perguntar se ela não existir) |
| Detectar automaticamente trava ~1 s | Benchmark do UE | Esperado |
| Contador de FPS não aparece | `Text_FpsCounter` ausente no WBP_PlayerHUD | Criar o TextBlock |
| Brilho sem efeito no PIE | O PIE no editor pode usar o gamma do viewport | Testar em Standalone |

## 8) Referência de código

- `UmbraEternumUE/Source/UmbraEternumUE/UI/UmbraOptionsWidget.{h,cpp}`
- `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraClientSettings.{h,cpp}`
- `UmbraEternumUE/Source/UmbraEternumUE/Core/UmbraGameInstanceClientSettings.cpp` (`ApplyDisplayExtras`, getters)
- `UmbraEternumUE/Source/UmbraEternumUE/UI/UmbraPlayerHudWidget.cpp` (`UpdateFpsCounter`)

**Fim do guia.**
