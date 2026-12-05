# GUIA — HUD no design system (UE 5.6.1)

> Fase 11 do design system: HUD (barra de skills, vitais, menu, minimapa, nameplates, alvo, conjuração). Sem mudança de servidor, PHP ou protocolo. Posições continuam no `UmbraHudLayoutSubsystem` (modo de edição do HUD).

## Objetivo

Tirar as molduras ornamentadas antigas do HUD e usar painéis translúcidos, barras com cantos e botões de ícone do `UmbraUIStyle`, com cores editáveis no data asset.

Status por bloco:

| Bloco | Peça | Status |
|---|---|---|
| G | Helpers e cores do HUD | Feito |
| A | Barra de skills e slot | Feito |
| B | Vitais (HP/MP/EXP) | Feito |
| C | Menu de botões | Feito |
| D | Minimapa | Feito |
| E | Nameplates | Feito |
| F | Alvo, conjuração, boss, level up | Feito |

## Dados / Manager

Nada. Cores no data asset do estilo, categoria **Umbra / Style / HUD**:

| Token | Uso |
|---|---|
| `HudPanelBackground` | Fundo dos painéis do HUD |
| `HudPanelOutline` | Contorno fino dos painéis e slot cheio |
| `HealthColor` / `ManaColor` / `ExperienceColor` / `CastColor` | Barras |
| `BarTrack` | Parte vazia das barras |

Nameplates, categoria **Umbra / Style / Nameplate**:

| Token | Uso |
|---|---|
| `NameplateNeutral` | Nome de jogador e de NPC neutro |
| `NameplateHostile` | Nome de NPC atacável |
| `NameplateService` | Nome de NPC vendedor ou de missão |
| `NameplateGuild` | Linha `<Guilda>` |

## 0) Pré-requisitos

- Recompilar o editor (headers alterados: `UmbraUIStyle.h`, `UmbraSkillBarWidget.h`, `UmbraSkillSlotWidget.h`, `UmbraPlayerHudWidget.h`, `UmbraMinimapWidget.h`, `UmbraNpcOverheadWidget.h`, `UmbraSkillCastBarWidget.h`, `UmbraBossBarWidget.h`, `UmbraLevelUpWidget.h`).

## 1) Designer — barra de skills

### 1.1 Hierarquia (sem mudança de nomes)

```
WBP_SkillBar1 (UmbraSkillBarWidget)
└─ Background_Border          → painel do HUD (C++), tamanho segue os slots
   └─ VerticalBox_220
      ├─ MainBar_HBox         → slots 0–9
      ├─ SecondaryBar_HBox    → slots 10–19 (4 px abaixo)
      └─ BuffBar_HBox
WBP_SkillSlot (UmbraSkillSlotWidget)
└─ Border_Background          → moldura do slot (C++)
   Skill_Icon · Cooldown_Overlay(Cooldown_Fill, Cooldown_Text) · Keybind_Text · Quantity_Text · Resource_Warning · IMG_ControlLock
```

### 1.2 O que mudou no WBP (via MCP)

- `WBP_SkillBar1/Background_Border`: cantos 8, fundo translúcido e contorno dourado fino (era textura ornamentada).
- `WBP_SkillSlot/Border_Background`: cantos 4, fundo quase transparente e contorno claro fino.

O Event Graph do `WBP_SkillBar1` (cria os slots no Construct) é legado e ficou como está.

### 1.3 Cartão de vitais (`WBP_PlayerHUD`)

```
Border_Vitals                 → painel do HUD (C++)
└─ VB_Vitals
   ├─ Text_PlayerName         → NOVO: nome do personagem (padding esquerdo 42 para alinhar com as barras)
   ├─ HB_VitalsRow
   │  ├─ SB_LevelBadge 34×34  → NOVO
   │  │  └─ Border_LevelBadge → NOVO: círculo escuro com aro dourado
   │  │     └─ Text_PlayerLevel → NOVO: número do nível
   │  ├─ VB_VitalBars → OV_PlayerHP(SB_PlayerHP 18 → PB_HP, TXT_HP) · OV_PlayerMP(SB_PlayerMP 14 → PB_MP, TXT_MP)
   │  └─ BTN_AutoAttack(TXT_AutoAttack)
   └─ OV_PlayerEXP(SB_PlayerEXP 8 → PB_EXP, TXT_EXP)
```

Binds novos (todos opcionais): `Border_LevelBadge`, `Text_PlayerLevel`, `Text_PlayerName`. Sem eles, o cartão continua funcionando como antes.

Para mudar a altura das barras, use o **Height Override** de `SB_PlayerHP`, `SB_PlayerMP` e `SB_PlayerEXP`.

### 1.4 Menu de botões (`WBP_PlayerHUD`)

```
Border_MainPanel              → painel do HUD (C++), canto inferior direito
└─ HorizontalBox_108
   └─ WB_MicroMenu (Wrap Size 600) → BTN_Skillbook … BTN_Settings (+ BTN_EditHud criado pelo C++)
```

Sem mudança de nomes. Os botões continuam vazios no Designer: o C++ põe o ícone ou o rótulo.

**Ícones (opcional, quando você tiver as texturas):**
1. Abra `WBP_PlayerHUD` → **Class Defaults** → **Umbra / HUD / MicroMenu** → **Menu Icons**.
2. Adicione uma entrada por botão. A chave é o nome exato (`BTN_Skillbook`, `BTN_QuestJournal`, `BTN_PlayerStore`, `BTN_Auction`, `BTN_StoragePanel`, `BTN_RefinementPanel`, `BTN_OpenEnchant`, `BTN_Craft`, `BTN_FriendList`, `BTN_BlockedPlayerList`, `BTN_Mailbox`, `BTN_GuildPanel`, `BTN_Settings`, `BTN_EditHud`) e o valor é a textura (`/Game/...`).
3. **Menu Icon Size** = 24 (botão de ~32 px). Com os 14 ícones o menu cabe numa fileira só (14 × ~36 px < 600); com rótulos em texto ele quebra em duas.

### 1.5 Minimapa (`WBP_Minimap`)

```
SB_Root → VB_Root
├─ Border_DragArea            → pílula translúcida (C++), área de arraste
│  └─ HB_Title → TXT_MinimapTitle (nome da zona) · BTN_ZoomOut(-) · BTN_ZoomIn(+)
└─ SB_Map → OV_Map
   ├─ Img_Map                 → M_MinimapMask (redondo)
   ├─ Canvas_Markers
   ├─ Img_PlayerArrow
   └─ Img_MapRing             → NOVO: aro dourado (Fill/Fill, Hit Test Invisible)
```

Bind novo opcional: `Img_MapRing`. Mais dois campos em **Class Defaults** → **Umbra / Minimap / Visual**:

| Campo | Padrão | Uso |
|---|---|---|
| **Zone Display Names** | vazio | Chave = nome do level sem prefixo de PIE (ex.: `Lvl_TestAuth`); valor = nome mostrado ("Arraxis"). Sem entrada, fica o texto do Designer ("Mapa") |
| **Map Ring Width** | 1,5 | Espessura do aro; 0 esconde |

O nome da zona é só do cliente (não há nome de zona no protocolo); por isso fica nessa tabela.

### 1.6 Nameplates

**Jogador** (`/Game/Widgets/HUD/WBP_PlayerNameplate`, parent `UmbraRemoteNameplateWidget`), sem mudança de nomes:

```
VB_Nameplate
├─ HBX_ShopBalloon → BTN_OpenPersonalShop(Text_ShopBalloon)
├─ TB_Title        → itálico, 9 px, TextMuted
├─ TB_GuildName    → "<Guilda>", 10 px, NameplateGuild
└─ TB_CharacterName → negrito, 12 px, NameplateNeutral
```

Só mudaram fonte e cor no Designer (para a prévia bater com o jogo).

**NPC** (`UmbraNpcOverheadWidget`): montado só em C++, sem WBP. Nada a fazer no editor.

**Palco de seleção/criação** (`UmbraStageNameplateWidget`): já estava no design system (fase 8); sem mudança.

### 1.7 Alvo, conjuração, boss e level up

Nenhum WBP mudou; o C++ acha os widgets pelos nomes que já existem:

| WBP | Path | Widgets usados |
|---|---|---|
| Quadro do alvo | `/Game/Widgets/UI/PlayerInteraction/PlayerSelection/WBP_SelectedNpcInfo` | `Border_Window`, `Border_TitleBar`, `Text_NpcName`, `Text_HP`, `Progress_HP` |
| Conjuração | `/Game/Widgets/HUD/WBP_SkillCastBar` | `ProgressBar_Cast` (o Border pai vira a moldura), `Text_SkillName`, `Text_Remaining` |
| Boss | `/Game/Widgets/UI/Instance/WBP_BossBar` | `Border_BossBar`, `ProgressBar_BossHealth`, `Text_BossName`, `Text_BossPhase`, `Text_BossHealthPct`, `Text_BossStatus` |
| Level up | `/Game/Widgets/HUD/WBP_Levelup` | `Border_Panel`, `Text_Level_1`, `Text_Level`, `Text_StatPoints`, `Text_Skillpoints`, `BTN_OpenCharacterInfo`; as bordas `Border`, `Border_1`, `Border_2` e `Border_204` ficam sem fundo |

## 2) O que o C++ já faz (não precisa de Graph)

- **Barra:** `ApplyHudPanel` no `Background_Border`, com padding 6×5 e Size To Content (o 700×200 fixo do WBP deixava caixa vazia). Os slots ficam 4 px um do outro e a 2ª fileira fica 4 px abaixo da 1ª.
- **Slot**, moldura arredondada por estado:
  - vazio: quase transparente;
  - com skill ou item: escuro com contorno dourado fino;
  - **sem recurso:** contorno vermelho (`Negative`), mais o `Resource_Warning`. A barra compara a mana atual com o custo fixo de mana de cada skill a cada 0,1 s (`RefreshResourceWarnings`); antes, esse aviso nunca era ligado;
  - **hover:** contorno `Accent` de 1,5 px.
- **Textos do slot:**
  - tecla e quantidade: 9 px, negrito, com sombra;
  - número do cooldown: 15 px, negrito, branco, com sombra.

- **Vitais** (`ApplyVitalsStyle`, uma vez no Construct):
  - `Border_Vitals` (ou o antigo `Border_58`) vira painel do HUD, com cantos 8 e padding 8×6;
  - `PB_HP`, `PB_MP` e `PB_EXP` com cantos e trilho escuro, nas cores `HealthColor`, `ManaColor` e `ExperienceColor` (EXP com cantos 3);
  - `TXT_HP`, `TXT_MP` e `TXT_EXP` brancos, negrito, centralizados, com sombra (10/9/8 px);
  - selo do nível redondo com aro `Accent`, e nome em 11 px negrito.
- **Nível e nome:** `Text_PlayerLevel` atualiza no load do personagem, no ganho de EXP e no level up; `Text_PlayerName` vem de `CharacterName`. Com o selo presente, `TXT_EXP` mostra só "EXP 45,3%".
- **Menu** (`ApplyMicroMenuLabels`):
  - `Border_MainPanel` vira painel do HUD, com cantos 8 e padding 5;
  - cada botão usa `ApplyIconButton`: quadrado escuro com cantos 4, contorno dourado no hover e tooltip com o nome e o atalho;
  - 2 px de espaço em volta de cada botão;
  - sem ícone, rótulo em `TextPrimary`, negrito, `MicroMenuFontSize` (10), com 6 px de folga lateral;
  - o `BTN_EditHud` recebe o mesmo estilo (antes copiava o do `BTN_Settings`).
- **Minimapa** (`ApplyMinimapStyle` e `RefreshZoneTitle`, no Construct):
  - `Border_DragArea` vira pílula translúcida com cantos 6;
  - `TXT_MinimapTitle` em `Accent`, 11 px, negrito, com sombra, e o nome vem de **Zone Display Names**;
  - `BTN_ZoomOut`/`BTN_ZoomIn` com `ApplyIconButton`, sinal em 12 px negrito e tooltip "Afastar"/"Aproximar";
  - `Img_MapRing` recebe um círculo vazado com contorno `Accent` (o raio grande vira círculo porque o `SB_Map` é quadrado).
- **Nameplate de jogador** (`ApplyNameplateLineTextsToUserWidget`, a cada atualização de nome/título/guilda):
  - guilda formatada como `<Guilda>` (sem duplicar se já vier com `<`);
  - nome, título e guilda com cor, tamanho e face do design system, centralizados e com sombra;
  - balão da loja pessoal com `ApplyButtonStyle(Secondary)` e texto `Accent`.
- **Nameplate de NPC:**
  - nome em 12 px negrito com sombra, na cor do papel: atacável = `NameplateHostile`, vendedor ou missão = `NameplateService`, resto = `NameplateNeutral` (reaplicada a cada 0,25 s, porque o ator pode chegar depois do 1º update);
  - nível em 9 px, `TextMuted`;
  - barra de HP fina (5 px, cantos 2, `HealthColor`), **só** em NPC atacável que esteja ferido ou selecionado como alvo.
- **Quadro do alvo** (`ApplyFrameStyle`):
  - `Border_Window` vira painel do HUD (cantos 8), e `Border_TitleBar` fica sem fundo (continua arrastável);
  - `Progress_HP` com `ApplyVitalBar` (`HealthColor`); `Text_HP` branco, negrito, 10 px, com sombra;
  - nome na mesma cor do nameplate: `NameplateHostile` / `NameplateService` / `NameplateNeutral` (antes, amigável era verde).
- **Conjuração** (`ApplyCastBarStyle`): barra lisa com cantos 4 em `CastColor`, moldura de painel do HUD, nome da skill em negrito e tempo em `TextMuted`. A cor de interrupção (`InterruptedFillColor`) continua no Class Defaults.
- **Boss** (`ApplyBossBarStyle`): painel do HUD, barra `HealthColor` com cantos 4, nome dourado (`Accent`, 15 px), fase em itálico, % branca no centro. As cores de estado ("Imune", "ENFURECIDO") seguem como antes.
- **Level up** (`ApplyToastStyle`): painel do HUD com aro dourado de 1,5 px; "Nível X" em `Accent` 20 px; pontos em texto claro; botão secundário com texto dourado. O fade e o tempo na tela não mudaram.
- **Auto-ataque:** `BTN_AutoAttack` usa o estilo de aba (ligado = aba ativa dourada; desligado = discreto). A cor de estado fica no texto: `AutoAttackOnColor` (verde) e `AutoAttackOffColor` (cinza), editáveis no **Class Defaults** do `WBP_PlayerHUD`, categoria **Umbra / HUD / AutoAttack**.

## 3) Fluxo de nós

Nenhum.

## 4) Protocolo

Sem mudança.

## 5) Manager

Nada.

## 6) QA (PIE)

| # | Passo | Esperado |
|---|---|---|
| 1 | Entrar no jogo | Barra com fundo translúcido e cantos, sem moldura ornamentada nem caixa vazia ao redor |
| 2 | Slot vazio × com skill | Vazio quase invisível; com skill, contorno dourado fino |
| 3 | Passar o mouse | Contorno dourado mais forte + tooltip |
| 4 | Usar skill com recarga | Ícone escurece, número grande no centro |
| 5 | Ficar sem mana | Contorno vermelho nos slots que não dá para usar |
| 6 | Poção na barra | Quantidade no canto, legível |
| 7 | PIE com 2 players | Cada cliente com sua barra, sem diferença de estilo |
| 8 | Cartão de vitais | Painel translúcido com cantos; nome acima; selo redondo com o nível à esquerda |
| 9 | Tomar dano / gastar mana | HP vermelho e MP azul arredondados; texto branco legível sobre a barra |
| 10 | Ganhar EXP / subir de nível | Barra dourada fina; "EXP x%"; número do selo muda no level up |
| 11 | Clicar em Auto | Ligado: fundo dourado e texto verde; desligado: fundo discreto e texto cinza |
| 12 | Morrer | `TXT_HP` mostra "Morto" |
| 13 | Menu de botões | Painel translúcido; botões escuros iguais, com texto claro (sem o amarelo antigo) |
| 14 | Passar o mouse num botão do menu | Contorno dourado + tooltip com nome e atalho |
| 15 | Clicar em cada botão (incluindo HUD) | Abre a janela certa, como antes |
| 16 | Modo de edição do HUD | O menu continua móvel e o tamanho acompanha os botões |
| 17 | Minimapa | Mapa redondo com aro dourado fino; barra do título translúcida acima |
| 18 | Clicar em + e − | Zoom muda; contorno dourado no hover; tooltip "Aproximar"/"Afastar" |
| 19 | Cadastrar o level em **Zone Display Names** | Título mostra o nome da zona |
| 20 | Modo de edição do HUD | Minimapa continua móvel |
| 21 | Ver outro jogador com guilda e título (PIE 2 players) | Título em itálico cinza; `<Guilda>` dourada clara; nome branco em negrito; legível sobre céu e chão claros |
| 22 | Jogador sem guilda/título | Só o nome; sem linha vazia |
| 23 | Abrir loja pessoal no 2º client | Balão com botão escuro e texto dourado; clicar abre o comprador |
| 24 | Monstro com vida cheia, sem alvo | Nome vermelho, sem barra |
| 25 | Selecionar o monstro | Barra fina aparece |
| 26 | Bater e tirar o alvo | Barra continua enquanto estiver ferido |
| 27 | Vendedor / NPC de missão | Nome dourado, sem barra |
| 28 | Selecionar um monstro | Quadro do alvo igual ao cartão de vitais; nome vermelho; barra arredondada |
| 29 | Selecionar um vendedor | Nome dourado no quadro do alvo |
| 30 | Usar skill com tempo de conjuração | Barra dourada lisa com moldura; nome e tempo legíveis |
| 31 | Ser interrompido | Barra fica vermelha e some |
| 32 | Entrar na luta de chefe | Barra do boss com painel translúcido, nome dourado, marcadores de fase visíveis |
| 33 | Subir de nível | Aviso no topo com aro dourado, "Nível X" grande; botão abre a ficha; some sozinho |

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---|---|---|
| Ainda aparece a moldura antiga | Editor sem rebuild | Recompilar o editor |
| Barra deslocada depois do rebuild | Layout salvo do HUD usava o tamanho fixo | Modo de edição do HUD → reposicionar / resetar |
| Contorno vermelho não aparece | Skill com custo em % ou recurso que não é mana | Esperado: só custo fixo de mana é checado no cliente (o servidor valida o resto) |
| Selo do nível vazio ou "1" fixo | Editor sem rebuild (bind novo) | Recompilar o editor |
| Barras quadradas e com textura antiga | `ApplyVitalBar` não rodou (editor sem rebuild) | Recompilar o editor |
| Botão Auto ainda verde chapado | Idem | Recompilar o editor |
| Botões do menu ainda com a arte antiga | Editor sem rebuild | Recompilar o editor |
| Ícone não aparece no botão | Chave do **Menu Icons** diferente do nome do botão | Usar o nome exato (`BTN_...`) |
| Menu em duas fileiras | Rótulos em texto passam de 600 px | Esperado sem ícones; ou aumentar o **Wrap Size** do `WB_MicroMenu` |
| Aro quadrado em volta do mapa | `SB_Map` não é quadrado | Usar **Width Override = Height Override** no `SB_Map` |
| Aro desalinhado do mapa redondo | `Img_MapRing` com padding ou alinhamento diferente do `Img_Map` | **Fill/Fill** e padding 0 nos dois |
| Título continua "Mapa" | Nome do level não está na tabela, ou chave com prefixo `UEDPIE_` | Usar o nome do level puro; o log Verbose `[UmbraMinimapWidget]` mostra a chave procurada |
| Nome do vendedor branco em vez de dourado | Ator do NPC não registrado no GI (`GetRemoteNpcActor`) | Esperar 0,25 s (a cor é reaplicada); se persistir, checar o registro do NPC no GI |
| Barra do NPC não aparece ao selecionar | Seleção não vem do `UmbraPlayerSelectionComponent` | Conferir `GetSelectedNpcInstanceId` no log do target frame |
| Guilda aparece "<<Nome>>" | Texto já chegava com `<` em outro formato | Esperado só com `<` no início; reportar o formato recebido |
| Quadro do alvo com barra de título de janela | Editor sem rebuild | Recompilar o editor |
| Moldura da conjuração não aparece | `ProgressBar_Cast` não está dentro de um Border | Esperado; a barra continua estilizada |
| Aviso de level up com molduras por linha | Bordas internas com outro nome | Renomear para `Border`, `Border_1`, `Border_2`, `Border_204`, ou remover o brush no Designer |
| Contorno vermelho não some após regenerar | Mana local não atualizou | Conferir o log de `ApplyLocalVitalsAndBroadcast`; a barra relê `CurrentCharacterInfo.CurrentMana` a cada 0,1 s |

## 8) Referência de código

- `UI/Style/UmbraUIStyle.{h,cpp}` — `ApplyHudPanel`, `ApplyVitalBar`, `ApplyIconButton` e tokens HUD.
- `UI/UmbraSkillBarWidget.{h,cpp}` — `ApplyHudStyle`.
- `UI/UmbraSkillSlotWidget.{h,cpp}` — `ApplySlotFrame`, `ApplySlotTextStyle`.
- `UI/UmbraPlayerHudWidget.{h,cpp}` — `ApplyVitalsStyle`, `ApplyExperience`, `RefreshAutoAttackButton`, `ApplyMicroMenuLabels`, `ApplyMenuIcon`.
- `UI/UmbraMinimapWidget.{h,cpp}` — `ApplyMinimapStyle`, `RefreshZoneTitle`.
- `UI/UmbraRemoteNameplateWidget.cpp` — `StyleNameplateLines`, guilda `<>`.
- `UI/UmbraNpcOverheadWidget.{h,cpp}` — `ApplyNameDisposition`, `UpdateHealthBarVisibility`.
- `UI/UmbraNpcTargetInfoWidget.cpp` — `ApplyFrameStyle`.
- `UI/UmbraSkillCastBarWidget.{h,cpp}` — `ApplyCastBarStyle`.
- `UI/UmbraBossBarWidget.{h,cpp}` — `ApplyBossBarStyle`.
- `UI/UmbraLevelUpWidget.{h,cpp}` — `ApplyToastStyle`.
