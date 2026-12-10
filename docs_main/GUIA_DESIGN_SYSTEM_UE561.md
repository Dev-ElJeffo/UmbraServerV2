# GUIA — Design system dos widgets (UE 5.6.1)

Todos os widgets do jogo seguem um único visual: fundo escuro translúcido, contorno dourado fino, cantos arredondados e texto claro. **O C++ aplica o estilo** pelo nome dos widgets no WBP (`UmbraUI::ApplyChromeToTree` / `ApplyWidgetChrome`). No Designer você só monta o layout e dá os nomes certos.

## Objetivo

- O jogador vê o mesmo padrão em janelas, popups, linhas de lista, tooltips, login, criação de personagem e HUD.
- Sem opcode nem SQL: é só cliente.
- Números de dano mostram **só o número** (sem "Crítico", "Duplo" ou "Duplo crítico"); cor e tamanho ainda indicam o tipo.
- Porcentagens do Character Info e das chances de CC são inteiras (`321 (36%)`).
- **Enter abre o chat** mesmo depois de clicar no mundo ou em outro botão (antes era preciso clicar no chat primeiro).
- Rastreador de missões da HUD com cartão por missão e progresso alinhado à direita.

---

## 0) Pré-requisitos

1. Rebuild do editor (headers mudaram: `NativeOnInitialized` novo em vários widgets). Live Coding não basta.
2. **Parar o PIE** antes de editar o Designer.

**Tokens (`UUmbraUIStyle`, `Source/UmbraEternumUE/UI/Style/UmbraUIStyle.h`):**

| Token | Cor (RGBA linear) | Uso |
|-------|-------------------|-----|
| `WindowBackground` | 0.03, 0.028, 0.026, 0.96 | Fundo da janela |
| `WindowOutline` | 0.86, 0.68, 0.40, 0.30 | Contorno da janela/tooltip |
| `TitleBarBackground` | 1, 1, 1, 0.035 | Barra de título |
| `SurfaceBackground` / `SurfaceOutline` | 1, 1, 1, 0.03 / 1, 0.85, 0.6, 0.08 | Cartões de seção |
| `InputBackground` | 0, 0, 0, 0.45 | Campos de texto |
| `Accent` | 0.86, 0.66, 0.30 | Títulos de seção, botão principal, título de missão |
| `Danger` | 0.70, 0.19, 0.17 | Botão destrutivo |
| `TextPrimary` / `TextMuted` | 0.93, 0.90, 0.85 / 0.62, 0.59, 0.55 | Texto |

Fontes: título 15, corpo 11, meta 10. Raio dos cantos: 6 (cartões 4).

---

## 1) Designer — convenção de nomes

| Nome no WBP | Tipo | O que o C++ faz |
|-------------|------|-----------------|
| `Border_Window` | Border (filho do canvas raiz) | Moldura da janela; é o painel que se arrasta |
| `Border_TitleBar` | Border | Barra de título (área de arraste) |
| `Text_WindowTitle` | TextBlock | Fonte de título, uma linha, "..." se não couber |
| `Btn_WindowClose` ou `Btn_Close` | Button com TextBlock `✕` | Botão Ghost, alinhado à direita, tooltip "Fechar" |
| `Text_Section_<X>` | TextBlock | Título de seção (dourado, caixa alta) |
| `Border_Section_<X>` / `Border_Panel<X>` | Border | Cartão de seção |
| `Border_Row_<X>` | Border | Linha transparente (âncora de tooltip de stat) |
| `Border_Clear_<X>` | Border | Contêiner transparente (tira a textura antiga sem mexer no layout) |
| `Border_Tooltip` | Border | Moldura de tooltip (sem ele, a raiz ou o 1º Border filho da raiz) |
| qualquer nome com `NoChrome` | qualquer | **Ignorado** pelo C++ (mantém a arte do Designer) |

**Botões com texto** recebem o tipo pelo nome:

| Palavras no nome | Tipo |
|------------------|------|
| close, fechar | Ghost |
| tab | Tab |
| delete, remove, destroy, kick, leave, disband, excluir, remover, destruir, expulsar, sair | Danger |
| confirm, accept, apply, buy, send, create, save, _ok, login, play, join, claim, collect, craft, refine, enchant, aceitar, confirmar, comprar, enviar, criar, salvar, entrar, jogar | Primary |
| outro | Secondary |

Botão só com imagem (ou vazio) recebe só o fundo neutro; botão com conteúdo composto (HorizontalBox etc.) não é alterado. `EditableTextBox`, `MultiLineEditableTextBox` e `ComboBoxString` recebem o estilo de campo. `EditableText` (sem "Box") não tem estilo próprio: envolva-o num `Border_Panel_<X>`.

**Linhas com rótulo:** o valor fica num TextBlock dentro de um `HorizontalBox`; o C++ (`AttachRowLabel`) põe o rótulo à esquerda em runtime. No preview do editor o rótulo não aparece.

**WBP antigo sem `Border_Window`:** a moldura vai para o 1º filho do canvas raiz, se for um Border. Renomeie para `Border_Window` quando reformular o widget.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| Estilo central | `UI/Style/UmbraUIStyle.{h,cpp}` | Tokens, `ApplyChromeToTree`, `ApplyWidgetChrome`, `GuessButtonKind`, `ApplyTooltipFrame` |
| Janelas (38) | `UI/Window/UmbraWindowWidget.cpp` | `bApplyUmbraChrome = true` por padrão: moldura, barra, X e passada geral |
| Popups, linhas, login, criação, chat | `NativeOnInitialized` de cada `UUmbra*Widget` | `UmbraUI::ApplyWidgetChrome(this)` |
| Tooltips (item, stat, buff, refino, skill) | idem | `ApplyWidgetChrome(this, true)` (moldura de tooltip) |
| Rastreador de missões | `UI/UmbraQuestHudTrackerWidget.cpp` | Cartão por missão (até 3), título "Missões · N", fundo 72%, minimizado encolhe para a barra |
| Enter global do chat | `Core/UmbraSkillbarInputProcessor.cpp` + `UI/UmbraChatMainWidget.cpp` | Com foco no mundo/botão/nada, Enter abre o campo (ou devolve o foco a ele) |
| Campos multilinha | `UI/Style/UmbraUIStyle.cpp` | `ApplyMultiLineInputStyle` (MultiLineEditableTextBox com o mesmo estilo de campo) |
| Linhas de amigo/bloqueado | `UI/UmbraFriendSlotWidget.cpp`, `UI/UmbraBlockedPlayerSlotWidget.cpp` | `ApplyListRowStyle(Button_Slot)` |
| Menu de contexto do jogador | `UI/UmbraPlayerHudWidget.cpp` | `ApplyWidgetChrome` ao criar o WBP_PlayerContextMenu |
| Refino | `UI/UmbraRefinementWidget.cpp` | `ItemSlotBorder` transparente; nome do item em negrito 13 (Accent), sem a fonte serifada de título |
| Livro de Skills | `UI/UmbraSkillBookWidget.cpp`, `UI/SkillBook/UmbraSkillBookLayout.cpp` | Grade de cards + detalhe rico (ver `GUIA_SKILLBOOK_UE561.md`) |
| HUD — helpers (fase 11) | `UI/Style/UmbraUIStyle.cpp` | `ApplyHudPanel` (fundo translúcido + contorno fino), `ApplyVitalBar` (barra com cantos, trilho escuro), `ApplyIconButton` (botão quadrado de ícone com hover dourado). Cores no data asset em **Umbra / Style / HUD**: `HudPanelBackground`, `HudPanelOutline`, `HealthColor`, `ManaColor`, `ExperienceColor`, `CastColor`, `BarTrack` |
| HUD — vitais (fase 11, bloco B) | `UI/UmbraPlayerHudWidget.cpp` | `ApplyVitalsStyle`: `Border_Vitals` como painel, HP/MP/EXP com `ApplyVitalBar`, textos com sombra, selo de nível (`Border_LevelBadge`/`Text_PlayerLevel`) e nome (`Text_PlayerName`); `BTN_AutoAttack` com estilo de aba. Detalhes em `GUIA_HUD_UE561.md` |
| HUD — menu (fase 11, bloco C) | `UI/UmbraPlayerHudWidget.cpp` | `Border_MainPanel` com `ApplyHudPanel`; `BTN_*` e `BTN_EditHud` com `ApplyIconButton`; ícones por **Menu Icons** (Class Defaults) ou rótulo em `TextPrimary` |
| HUD — minimapa (fase 11, bloco D) | `UI/UmbraMinimapWidget.cpp` | `Border_DragArea` com `ApplyHudPanel`; +/- com `ApplyIconButton`; aro `Img_MapRing`; nome da zona por **Zone Display Names** (Class Defaults) |
| HUD — nameplates (fase 11, bloco E) | `UI/UmbraRemoteNameplateWidget.cpp`, `UI/UmbraNpcOverheadWidget.cpp` | Nome/título/`<Guilda>` com tokens **Umbra / Style / Nameplate** (`NameplateNeutral`, `NameplateHostile`, `NameplateService`, `NameplateGuild`); NPC com cor por papel e barra fina só ferido ou como alvo |
| HUD — alvo, conjuração, boss, level up (fase 11, bloco F) | `UmbraNpcTargetInfoWidget.cpp`, `UmbraSkillCastBarWidget.cpp`, `UmbraBossBarWidget.cpp`, `UmbraLevelUpWidget.cpp` | Painéis com `ApplyHudPanel`, barras com `ApplyVitalBar` (`HealthColor`/`CastColor`), nome do alvo com tokens de nameplate, level up com aro dourado |
| Números de dano | `UI/UmbraDamageNumberWidget.cpp` | Só o número; recebido com `-` |
| Porcentagem inteira | `UI/Character/UmbraStatCalculator.cpp`, `UI/UmbraCcChancesWidget.cpp` | `%d%%` |

**Fora da passada automática (de propósito):** a passada genérica não toca o HUD e o mundo; desde a fase 11 cada peça tem estilo próprio em C++ (ver `GUIA_HUD_UE561.md`). Números de dano, ícones de buff e chat seguem com arte própria.

> **Não** adicione lógica no Event Graph para cor ou estilo. Se um widget precisa de exceção, use `NoChrome` no nome.

---

## 3) Status da reformulação (WBP)

| Widget | Path | Status |
|--------|------|--------|
| WBP_Inventory | `/Game/Widgets/UI/Inventory/WBP_Inventory` | Refeito (640×530) |
| WBP_CharacterInfo1 | `/Game/Widgets/UI/CharacterInfo/WBP_CharacterInfo1` | Refeito (500×700) |
| WBP_CcChances | `/Game/Widgets/UI/CharacterInfo/WBP_CcChances` | Refeito (360×210) |
| WBP_InspectPlayer | `/Game/Widgets/UI/CharacterInfo/WBP_InspectPlayer` | Refeito (680×500) |
| WBP_Storage | `/Game/Widgets/UI/Storage/WBP_Storage` | Refeito (580×520) |
| WBP_DeleteItem | `/Game/Widgets/UI/Inventory/WBP_DeleteItem` | Refeito (340×290) |
| WBP_AmountDialog | `/Game/Widgets/UI/Dialogs/WBP_AmountDialog` | Cores ajustadas |
| WBP_QuestHudTracker | `/Game/Widgets/UI/Quest/WBP_QuestHudTracker` | Refeito (280×260, HUD) |
| WBP_SkillBook | `/Game/Widgets/UI/Skills/WBP_SkillBook` | Bordas renomeadas (Section/Panel/Row/Clear), 900×600 |
| WBP_SkillTooltip | `/Game/Widgets/UI/Skills/WBP_SkillTooltip` | `Border_Tooltip` |
| WBP_HotkeyCapture | `/Game/Widgets/UI/Skills/WBP_HotkeyCapture` | `Border_Window` + `Border_Clear_*` |
| WBP_SkillBookEntry | `/Game/Widgets/UI/Skills/WBP_SkillBookEntry` | Linha de lista via C++ (`ApplyListRowStyle`) |
| WBP_EquipmentPanel / WBP_EquipmentSlot | `/Game/Widgets/UI/Inventory/…`, `/Game/Widgets/UI/CharacterInfo/…` | Estilo via C++ |
| WBP_ItemTooltipRefined | `/Game/Widgets/UI/Inventory/WBP_ItemTooltipRefined` | Estilo via C++ |
| WBP_GuildPanel / GuildMissions / GuildMissionRow / GuildInvitePopup | `/Game/Widgets/UI/Guild/…` | Bordas renomeadas; `Text_Section_*`; `Border_40` do GuildMemberRow mantido (C++) |
| WBP_QuestJournal / QuestInteraction / QuestOfferEntry | `/Game/Widgets/UI/Quest/…` | Bordas renomeadas (Section/Panel/Clear) |
| WBP_NpcVendor / Personal_Player_Store / PersonalShopBuyer | `/Game/Widgets/UI/…` | Bordas renomeadas; `Border_SlotBackground` do StoreSlot mantido (C++) |
| WBP_AuctionHouse | `/Game/Widgets/UI/Auction/WBP_AuctionHouse` | `Border_Clear_Tabs/Content`, `Border_Section_Filters/Register`, `Border_Panel_SearchBox/PriceBox` |
| WBP_AuctionListingRow | `/Game/Widgets/UI/Auction/…` | `Border_90` mantido (C++ aplica linha de lista) |
| WBP_Mail / WBP_MailListRow | `/Game/Widgets/UI/Mail/…` | `Border_Section_MailList/Detail`, `Border_Panel_Attachments`; `Text_Title` e `Text_AttachLabel` mantidos (bind) |
| WBP_FriendList / FriendSlot / FriendOptions / FriendRemoveConfirm / FriendRequested | `/Game/Widgets/UI/PlayerInteraction/FriendList/…` | Bordas renomeadas; **binds corrigidos**: `BTN_Close`, `Text_FriendName` (Options), `Text_Message` (RemoveConfirm) |
| WBP_BlockedPlayersList / Slot / Options | `/Game/Widgets/UI/PlayerInteraction/Block/…` | Bordas renomeadas; slots com linha de lista (C++) |
| WBP_PartyRequested / TradeRequested / DuelRequested | `/Game/Widgets/UI/…` | `Border_Clear_Message/Accept/Decline/Actions` |
| WBP_Trade | `/Game/Widgets/UI/PlayerInteraction/Trade/WBP_Trade` | `Border_Section_MyOffer/PartnerOffer`, `Text_Section_*`, `Border_Clear_Footer` |
| WBP_Whisper / WBP_ReportPlayer | `/Game/Widgets/UI/PlayerInteraction/…` | Bordas renomeadas; campo em `Border_Panel_Input` / `Border_Panel_Reason` |
| WBP_PlayerContextMenu | `/Game/Widgets/UI/PlayerInteraction/PlayerSelection/…` | `Border_Window`; estilo aplicado pelo HUD ao abrir (WBP sem classe C++) |
| WBP_CraftingMenu / ItemEnchant / RefinementWindow / RefinementTooltip | `/Game/Widgets/UI/…` | Bordas renomeadas; `ItemSlotBorder` do Refino fica transparente via C++. Refino: janela 540×600, sem moldura dupla (`Border_Clear_Inner` padding 0), `VerticalBox_505` (stats antigos) colapsado, textos de chance/info/resultado alinhados à esquerda, `Text_Section_Item`/`Text_Section_Material` |
| WBP_LootWindow / Companions / InstanceLobby(+Row) / DungeonComplete | `/Game/Widgets/UI/…` | `Border_Clear_Body`, `Border_Section_*`, `Text_Section_*` |
| WBP_GameMenu / WBP_Options | `/Game/Widgets/UI/Settings/…` | `Border_Clear_*` + `Border_Panel_*` por grupo de opção; Configurações com 5 abas e linhas Auto (ver `GUIA_OPCOES_UE561.md`) |
| WBP_DeathScreen / WBP_ServerDisconnect | `/Game/Widgets/UI/DeathScreen/…`, `/Game/Widgets/HUD/…` | `Border_Window` (morte); `Border_Clear_Header/Actions` (desconexão) |
| WBP_BuffTooltip / WBP_StatTooltip | `/Game/Widgets/UI/…` | `Border_Tooltip` + `Border_Clear_*` |
| WBP_Login2 / Register / CharacterSelection | `/Game/Widgets/…` | Já no padrão (cartões `Border_*Card`) |
| HUD e mundo (PlayerHUD, SkillBar, slots, frames, boss, minimapa, nameplate, toasts, chat, PartyMemberSlot) | `/Game/Widgets/HUD/…`, `/Game/Widgets/UI/…` | Arte própria; revisão visual no QA geral |

---

## 4) Padding das janelas

Referência: **WBP_Inventory** e **WBP_CharacterInfo1**. A title bar encosta nas bordas da moldura e o respiro fica nas seções, não na moldura.

| Peça | Onde | Valor |
|------|------|-------|
| `Border_Window` (janela com title bar) | Details > **Padding** | **0** |
| `Border_TitleBar` | Slot (VerticalBox) | 0 (o padding 10/4/4/4 é aplicado pelo C++) |
| 1ª seção depois da title bar | Slot | **10 / 8 / 10 / 6** |
| Seções do meio | Slot | 10 / 0 / 10 / 6 |
| Última seção (rodapé, botões) | Slot | 10 / 0 / 10 / **10** |
| `Border_Clear_*` | Details > Padding | 0 (só agrupa; o slot já dá o recuo) |
| `Border_Section_*` | Details > Padding | 6 |
| `Border_Panel_*` (campo de texto) | Details > Padding | 6 / 4 / 6 / 4 |
| Linha de botões (`HB_Actions`, `HB_Footer`) | Slot de cada botão | 3 entre botões (0 nas pontas) |
| Popup/menu **sem** title bar (menu de contexto, opções de amigo) | `Border_Window` Padding | 8 |
| Diálogo sem title bar (captura de atalho) | `Border_Window` Padding | 12 / 10 / 12 / 12 |
| Frames de HUD (party, alvo, seleção) | — | Ficam compactos (5–8), fora desta regra; o aviso só dispara acima de 8 |

**Nomes dos containers:** `VB_Root` (VerticalBox raiz), `HB_TitleBar` (dentro da title bar), `HB_Header`, `VB_Actions`/`HB_Actions` e `HB_Footer`. Evite `VerticalBox_697`: o nome aparece no Output Log e no audit.

**Aviso no Output Log:** em build de desenvolvimento, uma janela com `Border_TitleBar` e `Border_Window` com padding > 8 escreve `[UmbraWindowWidget] <Classe>: Border_Window com padding ...`. Só avisa; não muda nada na tela.

**Auditoria:** no editor, **Output Log > Python**:

```python
exec(open(r'D:\UmbraServerV2\tools\ue\audit_widget_padding.py', encoding='utf-8').read())
audit()                                  # todas as janelas; [!] = fora do padrão
audit(only=['WBP_FriendList'], depth=4)  # uma janela, mais fundo
```

Ele só lê, não altera nenhum asset.

| Lote | Janelas | Status |
|------|---------|--------|
| 1 — Social/popups | FriendList, BlockedPlayersList, FriendOptions, FriendRemoveConfirm, FriendRequested, BlockedPlayerOptions, PlayerContextMenu, ReportPlayer, Whisper, PartyPanel, PartyRequested, GuildInvitePopup, TradeRequested, DuelRequested, HotkeyCapture | **Feito** (padding + containers renomeados) |
| 2 — Comércio | Trade, LootWindow, Mail, NpcVendor, PersonalShopBuyer, Personal_Player_Store, AuctionHouse, SetPriceItem, AmountDialog | **Feito** (AmountDialog e SetPriceItem passaram a ter a title bar encostada, como as janelas) |
| 3 — Quest/NPC/skills | QuestJournal, QuestInteraction, QuestRewardPicker, NpcDialogWidget, SkillBook, Companions | **Feito** (QuestJournal e SkillBook já tinham `Border_TitleBar` dentro de `HB_TitleRow`; agora encostada nas bordas) |
| 4 — Sistemas | GuildPanel, ItemEnchant, RefinementWindow, CraftingMenu, GameMenu | **Feito** (`Border_Clear_Inner` mantido com padding 0; `Spacer_332` entre a barra e o corpo colapsado) |
| 4 — Sistemas (resto) | GuildMissions, Options, DungeonComplete, InstanceLobby | **Feito** |
| Ajuste extra | GuildPanel: linhas das seções Criar/Gerenciar com 8 px entre rótulo e campo | **Feito** |

---

## 5) HUD — barras, chat e menu (rodada 12)

| Peça | Onde | O que o C++ faz |
|------|------|-----------------|
| Barra de cast (`WBP_SkillCastBar`) | `UmbraUIStyle.cpp` (`ApplyVitalBar`) | O pincel da barra tem altura mínima de 12 px. A barra sem Size Box não some mais (antes ficava com altura 0 e "não carregava") |
| Barra de skills (`WBP_SkillBar1`) | `UmbraSkillBarWidget.cpp` (`ApplyHudStyle`) | Slots com 2 px entre si e 0 nas pontas; fileiras centradas, sem margem lateral; 2ª fileira e buffs 4 px abaixo. Âncora (0.5, 1) do `UmbraHudLayoutSubsystem`: cresce para cima |
| Slot de skill | `UmbraSkillSlotWidget.cpp` (`ApplySlotFrame`) | Slot cheio com contorno dourado discreto; vazio quase invisível; tecla de atalho em dourado |
| Chat (`WBP_ChatMain`) | `UmbraChatMainWidget.cpp` (`ApplyChatStyle`) | Itens descritos na lista abaixo da tabela |
| Companheiros | `UmbraPlayerHudWidget.cpp` | `BTN_Companions` no `WB_MicroMenu`: rótulo "Companheiros", tooltip "Companheiros (P)", abre a janela da tecla P |

O que o `ApplyChatStyle` aplica no chat:
- painel do HUD (`ApplyHudPanel`, cantos 8, padding 8/6);
- combo de canal escuro e fechar como botão de ícone;
- campo de digitação no visual de input, com "Enviar" principal;
- feed separado do campo por 4 px.

O fade ocioso continua funcionando.

Ícone do botão Companheiros: adicionar `BTN_Companions` no mapa **Menu Icons** (Class Defaults do `WBP_PlayerHUD`) com a textura desejada. Sem ícone, o botão mostra o texto.

---

## 6) QA (PIE)

PIE com **Number of Players ≥ 2**.

| Cenário | Esperado |
|---------|----------|
| Abrir inventário, armazém, character info, inspecionar | Mesma moldura escura, barra de título, X à direita |
| Passar o mouse num item / stat / buff / skill | Tooltip com moldura escura e contorno dourado |
| Golpe crítico / duplo | Só o número (cor e tamanho maiores), sem texto |
| Character Info | `321 (36%)` sem casas decimais |
| Clicar no mundo e apertar Enter | Campo do chat abre com foco; Enter de novo envia |
| Campo do chat aberto, clicar no mundo, apertar Enter | Foco volta ao campo (sem perder o texto) |
| Diálogo de quantidade aberto + Enter | Confirma o diálogo (não abre o chat) |
| Rastreador com 4+ missões | 3 cartões + linha "+N missões no Diário" |
| Minimizar o rastreador | Só a barra e "Missões: N" |
| Janela aberta sobre o rastreador | Janela por cima |
| Clique direito num jogador | Menu de contexto com moldura escura; "Denunciar"/"Bloquear" legíveis |
| Opções de um amigo | Nome do amigo aparece; botão "Fechar" fecha o menu |
| Leilão, correio, troca, crafting, refino, encantamento, opções | Sem textura antiga atrás das seções; cartões escuros arredondados |
| Lote 1: abrir amigos, bloqueados, sussurro, denúncia, party, pedidos de troca/duelo/party/guilda | Title bar encostada nas bordas; conteúdo a ~10 px da moldura; botões alinhados ao texto |
| Lote 1: clique direito num jogador / opções de amigo | Menu compacto (8 px), botões colados um no outro (2 px) |
| Output Log ao abrir as janelas do lote 1 | Nenhum aviso `Border_Window com padding` |
| Lote 2 + refino, encantar, crafting, guilda, menu: abrir cada uma | Title bar encostada; seções a ~10 px da moldura; sem faixa vazia entre a barra e o conteúdo |
| Diálogo de quantidade e definir preço | Title bar encostada; campo e botões alinhados com o texto |
| Lotes 3 e 4: diário de missões, interação de missão, recompensa, diálogo de NPC, livro de skills, companheiros, missões de guilda, opções, lobby e fim de dungeon | Title bar encostada; conteúdo a ~10 px; sem aviso de padding no Output Log |
| Guilda > Criar / Gerenciar | Rótulos ("Nome", "Tag", "Convidar") separados do campo |
| `audit()` no editor | `janelas fora do padrão: 0` |
| Usar skill com cast | Barra de cast aparece e enche até o fim |
| Barra de skills com e sem buffs | Fileiras alinhadas entre si e centradas; a barra não "pula" quando um buff entra |
| Chat | Painel escuro arredondado, combo e campo no padrão; fade ao ficar parado |
| Botão Companheiros no menu | Abre/fecha a janela de companheiros |
| Loja pessoal aberta → fechar o painel → reabrir | Itens à venda continuam nos slots (carregados do servidor) |
| Montar loja sem iniciar → fechar o painel → reabrir | Itens, preços e nome do rascunho restaurados |
| Tooltip de atributo (Character Info) | Nome em pt-BR, descrição completa, fórmula, texto quebrando em ~300 px |

---

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Janela com fundo branco/cinza no jogo | Sem `Border_Window` e o 1º filho do canvas não é Border | Renomear o painel para `Border_Window` |
| Botão perdeu a arte | Botão de imagem recebeu o fundo neutro | Pôr `NoChrome` no nome do botão |
| Botão com cor errada (vermelho/dourado) | Nome contém palavra de outro tipo | Renomear (ver tabela de tipos) |
| Preview do Designer diferente do jogo | Preview não roda C++ | Conferir no PIE |
| Enter não abre o chat | Foco num widget que trata teclas (diálogo) ou chat oculto | Fechar o diálogo; conferir se o chat está visível |
| Rótulo da linha não aparece | Valor não está dentro de HorizontalBox | Envolver o TextBlock num HorizontalBox |
| Aviso `Border_Window com padding` no Output Log | Janela fora do padrão da §4 | Ajustar os paddings pela tabela da §4 (ou aguardar o lote dela) |
| Conteúdo encostado na moldura | Seção sem padding no slot | Slot da seção 10 / x / 10 / x (§4) |
