# GUIA — Retrabalho da HUD (UE 5.6.1)

Retrabalho da interface para o combate action, em fases (plano em `docs_main/PLANO_RETRABALHO_HUD_UE561.md`). Este guia cobre a **H1 (centro da tela)** e os **ícones novos** (skills sem arte e micro-menu). O **C++ já resolve tudo**: no Editor só falta compilar; os WBP e assets já foram ajustados pelo MCP.

## Objetivo

- **Barras sobre a cabeça:**
  - completas só por 4 s depois de combate, com alvo, com a mira em cima ou para o próprio grupo;
  - fora disso, viram uma barra de vida fina e curta (inimigo ferido) ou somem (player calmo);
  - não se sobrepõem: as de trás sobem até 42 px e, se ainda encostarem, ficam a 35% de opacidade.
- **Aviso de golpe "!":** sai do nameplate antigo e fica nas barras novas, amarelo (bloqueável) ou vermelho (imbloqueável).
- **Números de dano:**
  - nascem acima das barras;
  - no máximo 8 na tela (o mais velho sai);
  - golpes da mesma faixa em até 150 ms somam num número só;
  - Errou, Evadiu e Aparado ficam cinza e pequenos.
- **Seta de dano:** só para quem bate de trás (mais de 110°) ou de fora da tela. Pode ser desligada em Opções.
- **Avisos de combate:** no máximo 2 linhas, 1,2 s, logo abaixo da mira.
  - "Cambaleio: Atordoado" a cada aplicação e expiração virou só "<CC>!" ao receber um controle.
  - "Cooldown: Xs" virou um pisca vermelho no slot.
- **Estamina e guarda:** dois arcos em volta da mira, estamina à esquerda e guarda à direita.
  - somem 0,8 s depois de cheios;
  - ficam vermelhos abaixo do mínimo e com a guarda quebrada.
- **Meu nome:** escondido por padrão (Opções → Interface → "Mostrar meu nome").
- **Ícones:**
  - 19 skills que apareciam como iniciais (AB, AD, P, CS…) ganharam ícone;
  - o micro-menu ganhou 15 ícones.
- **Protocolo:** nenhum opcode novo ou alterado.

## Dados / Manager

Nada novo. Os ícones das skills são resolvidos pelo `DT_Skills_Client` (chave = `skill_key`), não pelo `icon_path` do banco.

---

## 0) Pré-requisitos

1. **Rebuild do módulo** `UmbraEternumUE` (Live Coding serve; há membros novos em headers, então se algo não aparecer, rebuild completo).
2. **Parar o PIE** antes de abrir qualquer WBP.
3. Servidor: nada a fazer.

**Assets já alterados pelo MCP (só conferir):**

| Asset | Path | O que mudou |
|-------|------|-------------|
| `WBP_Options` | `/Game/Widgets/UI/Settings/WBP_Options` | Linhas `HB_ShowOwnName` e `HB_DamageDirection` na aba Interface (cópias de `HB_OwnOverheadBars`) |
| `WBP_PlayerHUD` | `/Game/Widgets/HUD/WBP_PlayerHUD` | **Class Defaults → Umbra\|HUD\|MicroMenu → Menu Icons** com 15 entradas |
| `DT_Skills_Client` | `/Game/Widgets/UI/Skills/DataTables/DT_Skills_Client` | 19 linhas novas (lista na §1.3) |
| Texturas de skill | `/Game/Widgets/UI/Skills/<Classe>/T_*` | 18 novas (o básico da Barbarian usa a `T_Barbarian_Base_Attack` que já existia) |
| Texturas do menu | `/Game/Widgets/HUD/MenuIcons/T_Menu_*` | 15 novas |

---

## 1) Editor

### 1.1 WBP_Options (aba Interface)

```
VB_Interface
  HB_OwnOverheadBars     ← já existia
  HB_DamageDirection     ← NOVO
    SB_DamageDirection
      Text_DamageDirection   "Seta de dano (fora da tela/costas)"
    Check_DamageDirection
  HB_ShowOwnName         ← NOVO
    SB_ShowOwnName
      Text_ShowOwnName       "Mostrar meu nome"
    Check_ShowOwnName
```

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Check_ShowOwnName` | `UCheckBox` | Não (`BindWidgetOptional`) | Liga o nome sobre o próprio personagem (padrão: desligado) |
| `Check_DamageDirection` | `UCheckBox` | Não (`BindWidgetOptional`) | Liga a seta de dano (padrão: ligado) |

Se quiser reordenar, arraste as linhas no Hierarchy, depois **Compile** + **Save**.

### 1.2 WBP_OverheadBars (opcional)

O texto do aviso de golpe é criado pelo C++ à esquerda do nome. Para posicioná-lo à mão, crie um **Text** chamado exatamente `Text_Strike` (**Is Variable** ligado, **Visibility** = **Collapsed**).

| Nome do bind | Tipo | Obrigatório | Função |
|--------------|------|-------------|--------|
| `Text_Strike` | `UTextBlock` | Não | "!" do golpe chegando (amarelo / vermelho), cresce até o impacto |

### 1.3 Ícones (já importados)

| `skill_key` | Skill | Textura |
|-------------|-------|---------|
| `BARB_BASIC_ATTACK` | Ataque Básico | `/Game/Widgets/UI/Skills/Barbarian/T_Barbarian_Base_Attack` |
| `TEMP_BASIC_ATTACK` | Ataque Básico | `/Game/Widgets/UI/Skills/Templar/T_Basic_Attack` |
| `DMAGE_BASIC_ATTACK` | Ataque Básico | `/Game/Widgets/UI/Skills/DarkMage/T_Basic_Attack` |
| `CLERIC_BASIC_ATTACK` | Ataque Básico (Alchemist, classe 4) | `/Game/Widgets/UI/Skills/Alchemist/T_Basic_Attack` |
| `ASSN_BASIC_ATTACK` | Ataque Básico | `/Game/Widgets/UI/Skills/Assassin/T_Basic_Attack` |
| `MONK_BASIC_ATTACK` | Ataque Básico | `/Game/Widgets/UI/Skills/Monk/T_Basic_Attack` |
| `BARB_STOMP` | Pisotear | `/Game/Widgets/UI/Skills/Barbarian/T_Stomp` |
| `BARB_CHAIN_THROW` | Arremesso de Corrente | `/Game/Widgets/UI/Skills/Barbarian/T_Chain_Throw` |
| `DMAGE_SHADOW_CHAINS` | Correntes Sombrias | `/Game/Widgets/UI/Skills/DarkMage/T_Shadow_Chains` |
| `DMAGE_VOID_WAVE` | Onda do Vazio | `/Game/Widgets/UI/Skills/DarkMage/T_Void_Wave` |
| `MONK_SPINNING_KICK` | Chute Giratório | `/Game/Widgets/UI/Skills/Monk/T_Spinning_Kick` |
| `MONK_SWEEP` | Varredura | `/Game/Widgets/UI/Skills/Monk/T_Sweep` |
| `TEMP_CHALLENGE` | Desafio | `/Game/Widgets/UI/Skills/Templar/T_Challenge` |
| `ALCH_ACID_FLASK` | Frasco Ácido | `/Game/Widgets/UI/Skills/Alchemist/T_Acid_Flask` |
| `ALCH_OFFENSIVE_ELIXIR` | Elixir Ofensivo | `/Game/Widgets/UI/Skills/Alchemist/T_Offensive_Elixir` |
| `ALCH_DEFENSIVE_ELIXIR` | Elixir Defensivo | `/Game/Widgets/UI/Skills/Alchemist/T_Defensive_Elixir` |
| `ALCH_PARALYZING_GAS` | Gás Paralisante | `/Game/Widgets/UI/Skills/Alchemist/T_Paralyzing_Gas` |
| `ALCH_INCENDIARY_BOMB` | Bomba Incendiária | `/Game/Widgets/UI/Skills/Alchemist/T_Incendiary_Bomb` |
| `ASSN_SMOKE_BOMB` | Bomba de Fumaça | `/Game/Widgets/UI/Skills/Assassin/T_Smoke_Bomb` |

Os ícones do menu ficam em `/Game/Widgets/HUD/MenuIcons/` (`T_Menu_Skillbook`, `T_Menu_Quests`, `T_Menu_Store`, `T_Menu_Auction`, `T_Menu_Storage`, `T_Menu_Refine`, `T_Menu_Enchant`, `T_Menu_Craft`, `T_Menu_Friends`, `T_Menu_Blocked`, `T_Menu_Mail`, `T_Menu_Guild`, `T_Menu_Companions`, `T_Menu_Settings`, `T_Menu_EditHud`).

**Para trocar um ícone por arte própria:**
- **skill:** reimporte por cima da textura (mesmo nome);
- **menu:** **WBP_PlayerHUD → Class Defaults → Menu Icons** e troque a entrada do botão.

**Para regerar (script):**

```bat
python tools\textures\make_skill_menu_icons.py UmbraEternumUE\Content\Widgets\UI\Skills\Source
```

Depois, no editor (fora do PIE), rode `tools/ue/import_skill_menu_icons.py` pelo console Python.

> **Skill nova ou renomeada:** precisa de uma linha no `DT_Skills_Client` com o `skill_key` novo. Sem ela, o slot mostra as iniciais.

---

## 2) O que o C++ já faz (não precisa de Graph)

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraOverheadBarsComponent` | `Source/UmbraEternumUE/Components/UmbraOverheadBarsComponent.cpp` | Decide completo / compacto / escondido. Resolve as sobreposições de todas as barras uma vez por frame (sobe as de trás e esmaece). Encaminha o aviso de golpe |
| `UUmbraOverheadBarsWidget` | `Source/UmbraEternumUE/UI/UmbraOverheadBarsWidget.cpp` | `SetCompact` (vida 4 px, largura 90) e `SetStrikeWarning` ("!" com tempo de impacto) |
| `UUmbraNpcOverheadWidget` | `Source/UmbraEternumUE/UI/UmbraNpcOverheadWidget.cpp` | Com as barras novas ativas, esconde o próprio "!" e repassa o aviso |
| `UUmbraCombatFloatingTextComponent` | `Source/UmbraEternumUE/Components/UmbraCombatFloatingTextComponent.cpp` | Âncora acima das barras, teto global de 8 e soma em 150 ms |
| `UUmbraDamageNumberWidget` | `Source/UmbraEternumUE/UI/UmbraDamageNumberWidget.cpp` | Errou, Evadiu e Aparado em cinza, tamanho 10 |
| `UUmbraDamageDirectionWidget` | `Source/UmbraEternumUE/UI/UmbraDamageDirectionWidget.cpp` | Seta só de costas (> 110°) ou fora da tela; respeita a opção |
| `UUmbraCombatFeedbackWidget` | `Source/UmbraEternumUE/UI/UmbraCombatFeedbackWidget.cpp` | 2 linhas, 1,2 s, 90 px abaixo da mira |
| `UUmbraGameInstance` (buffs) | `Source/UmbraEternumUE/Core/UmbraGameInstance.cpp` | Aviso só ao **receber** um CC ("Atordoado!"), sem aviso na expiração |
| `UUmbraSkillBarWidget` / `UUmbraSkillSlotWidget` | `Source/UmbraEternumUE/UI/UmbraSkillBarWidget.cpp`, `UmbraSkillSlotWidget.cpp` | "Cooldown" vira `FlashDenied()`: camada vermelha sobre o ícone por ~0,35 s |
| `UUmbraCrosshairWidget` | `Source/UmbraEternumUE/UI/UmbraCrosshairWidget.cpp` | Arcos de estamina e guarda (raio 30, fora do anel da carga) |
| `UUmbraOptionsWidget` + `UUmbraClientSettings` | `Source/UmbraEternumUE/UI/UmbraOptionsWidget.cpp`, `Core/UmbraClientSettings.cpp` | `bShowOwnName` (false) e `bShowDamageDirection` (true), salvos com as demais opções |
| `UUmbraRemoteNameplateWidget` | `Source/UmbraEternumUE/UI/UmbraRemoteNameplateWidget.cpp` | Nome do próprio personagem com opacidade 0 quando a opção está desligada |
| `UUmbraPlayerHudWidget` | `Source/UmbraEternumUE/UI/UmbraPlayerHudWidget.cpp` | `ApplyMenuIcon` usa o `MenuIcons` (já preenchido) |

Ajustes finos ficam em **Class Defaults** dos componentes e widgets (categorias `Umbra|...`):
- `CombatLingerSec`, `MaxDeclutterLiftPx` e `OccludedOpacity` nas barras;
- `MaxNumbersOnScreen` e `MergeWindowSec` nos números;
- `VitalsArcRadius` e `VitalsFadeDelaySec` na mira;
- `MaxLines` e `StackOffsetPx` nos avisos.

> **Não** adicione lógica no Event Graph.

---

## 4) QA (PIE com 2 players)

1. **Barras:**
   - 3+ mobs juntos: as barras não se sobrepõem; as de trás sobem ou ficam transparentes;
   - mira em cima de um mob: a barra dele fica completa e na frente;
   - 4 s sem combate: o mob ferido volta à barra fina e o calmo mostra só o nome (se a opção de nomes estiver ligada).
2. **Aviso "!":** mob preparando golpe mostra o "!" ao lado do nome nas barras novas, não mais no nameplate antigo.
3. **Números:**
   - golpe com vários acertos rápidos soma num número;
   - em área com 6+ alvos, nunca mais de 8 números;
   - Errou e Aparado em cinza pequeno.
4. **Seta:**
   - apanhar de frente não mostra seta;
   - de costas ou de fora da tela mostra;
   - desligar em Opções → Interface some.
5. **Avisos:**
   - levar um stun mostra "Atordoado!" uma vez;
   - apertar skill em cooldown pisca o slot em vermelho, sem texto.
6. **Mira:**
   - correr gasta estamina e o arco esquerdo aparece e some 0,8 s depois de encher;
   - erguer a guarda mostra o arco direito;
   - com a guarda quebrada, o arco fica vermelho.
7. **Meu nome:** some por padrão; "Mostrar meu nome" traz de volta. O player 2 continua vendo o nome do player 1.
8. **Ícones:**
   - Barbarian, DarkMage, Monk, Templar, Assassin e Alchemist: a barra não mostra mais AB/AD/P/CS;
   - o micro-menu mostra ícones com tooltip.

| Sintoma | Causa | Ação |
|---------|-------|------|
| "Mostrar meu nome" não esconde o nome | O nameplate local não usa `UUmbraRemoteNameplateWidget` como parent | Conferir a parent class do WBP do nameplate local; avisar para eu cobrir a outra classe |
| Ainda aparece "Cambaleio: Atordoado" | O stat do buff não é reconhecido como CC | Avisar com o texto exato; ajusto a detecção |
| Slot ainda com iniciais | A skill não tem linha no `DT_Skills_Client` | Rodar de novo o `import_skill_menu_icons.py` ou criar a linha com o `skill_key` |
| Arcos não aparecem | Nenhum 165 recebido (`HasActionVitals` falso) | Conferir a zone; os arcos esperam o primeiro 165 |
| Menu ainda em texto | `MenuIcons` vazio no WBP filho | Abrir **WBP_PlayerHUD → Class Defaults → Menu Icons** e conferir as 15 entradas |

---

## H2 — Base central (painel, buffs, slots e EXP)

**O que muda:**
- **Painel do player:**
  - estamina e guarda saem (já estão nos arcos da mira);
  - equilíbrio e fúria ganham rótulo ("Equilíbrio 65/100", "Fúria 52/100");
  - as cargas do dash viram pontinhos de 9 px, sem o "4/4".
- **EXP:** sai do painel e vira uma linha de 4 px de ponta a ponta na base da tela. Com Alt e o mouse em cima, o tooltip mostra "Nível 50 · EXP 45,3%".
- **Buffs:**
  - saem da 3ª fileira da barra de skills e vão para uma faixa própria logo acima do painel;
  - buffs à esquerda, debuffs e controles à direita, até 16 de cada lado, ícones de 28 px;
  - permanente e passivo não mostram mais "∞"; expirado não mostra "0:00".
- **Barra de conjuração:** fica acima da faixa de buffs, num espaço fixo, mesmo com a faixa vazia.
- **Slots:** o botão de trocar a tecla (canto de cada slot) só aparece com o mouse em cima.

**Editor:** nada a fazer. A faixa é montada pelo C++ a partir do `BuffBar_HBox` que já existe no `WBP_SkillBar1`. No **Editar HUD** aparece um elemento novo, **"Buffs e debuffs"**, que pode ser arrastado.

> Se você já salvou um layout no **Editar HUD**, a barra de conjuração continua onde estava. Use **Restaurar padrão** para pegar o empilhamento novo.

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraActionStatusWidget` | `Source/UmbraEternumUE/UI/UmbraActionStatusWidget.cpp` | `bShowStaminaGuardBars` (false) esconde as barras antigas; `DashPipSize` (9) e rótulos |
| `UUmbraPlayerHudWidget` | `Source/UmbraEternumUE/UI/UmbraPlayerHudWidget.cpp` | `MoveExperienceToScreenEdge` (linha de `ExperienceLineHeight` = 4) e registro do elemento `Buffs` |
| `UUmbraSkillBarWidget` | `Source/UmbraEternumUE/UI/UmbraSkillBarWidget.cpp` | `EnsureBuffStrip` cria `HB_BuffStrip` (`BuffBar_HBox` + `DebuffBar_HBox`); `BuffStripIconSize` (28) e `MaxBuffsPerSide` (16) |
| `UUmbraBuffIconWidget` | `Source/UmbraEternumUE/UI/UmbraBuffIconWidget.cpp` | Sem "∞" e sem "0:00" |
| `UUmbraSkillSlotWidget` | `Source/UmbraEternumUE/UI/UmbraSkillSlotWidget.cpp` | `Keybind_Button` escondido fora do hover |
| `UUmbraHudLayoutSubsystem` | `Source/UmbraEternumUE/UI/Hud/UmbraHudLayoutSubsystem.cpp` | Elemento `Buffs` (4 px acima do painel); conjuração 44 px acima do painel |

**QA (PIE com 2 players):**
1. O painel mostra só nome, nível, HP, MP, dash e, quando houver, equilíbrio e fúria (Barbarian).
2. A linha de EXP aparece na base da tela, e Alt + mouse em cima mostra o tooltip.
3. Poção + buff de skill aparecem à esquerda da faixa; levar um slow/stun ou DOT aparece à direita.
4. Conjurar uma skill com tempo de cast: a barra aparece acima da faixa de buffs, sem cobrir nada.
5. **Editar HUD:** "Buffs e debuffs" se move; **Restaurar padrão** volta tudo ao lugar.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Faixa de buffs no meio da tela | O elemento não registrou (barra de skills recriada depois do HUD) | Avisar; o registro passa a ser feito pela própria barra |
| Barra de conjuração colada no painel | Layout salvo antes da H2 | **Editar HUD → Restaurar padrão** |
| Texto "Equilíbrio 65/100" cortado | `SB_PoiseBar`/`ActionRoot` com largura fixa no `WBP_ActionStatus` | Aumentar a largura do `ActionRoot` ou me avisar para encurtar o rótulo |

### H2.1 — Ajustes depois do 1º teste (2026-12-24)

- **Barra de skills:**
  - slots de 44 px (`SlotSize`) com 3 px de espaço (`SlotGap`); o C++ reancora as peças do `WBP_SkillSlot` em `ApplyCompactLayout`;
  - slot vazio mostra só a moldura apagada, sem o quadrado cinza;
  - o painel ficou com metade da opacidade.
- **Editar HUD:** a barra de conjuração mostra uma prévia ("Barra de conjuração", 60%) e a faixa de buffs reserva 220 px, para as duas poderem ser arrastadas mesmo sem cast e sem buffs.
- **EXP:** a linha tem 5 px, com trilho claro e "EXP 45,3%" pequeno no canto direito.
- **Tamanho dos ícones:** os pontinhos do dash, os buffs sobre a cabeça (11 px) e os do overhead antigo de NPC (14 px) agora são travados por `SizeBox`. O `SetDesiredSizeOverride` sozinho deixava o ícone no tamanho da textura.
- **CC em dobro:** stun, root, slow e silence saem da fileira de debuffs das barras e ficam só no ícone grande do nameplate (`IMG_CcBreak`). Esse ícone aparece só enquanto o alvo está sob o controle, como antes.


### H2.2 — Avisos de combate no Editar HUD (2026-12-24)

O **Editar HUD** ganhou dois elementos novos:

| Elemento | O que move | Posição padrão |
|----------|------------|----------------|
| **Avisos de combate** | Pílulas "<Efeito>!", "X ativou!", "Cooldown: Xs" (`VB_FeedbackLines` do `WBP_CombatFeedback`) | 110 px abaixo da cruz |
| **Costas / Aparar** | Toast BACK ATTACK, ATINGIDO PELAS COSTAS, PARRY, APARADO e EVADE (`WBP_ActionToast`) | 160 px acima da cruz |

Enquanto o editor está aberto, os dois mostram um exemplo ("Avisos de combate (exemplo)" e "COSTAS / APARADO") para poderem ser arrastados. O exemplo some ao sair do editor.

**Editor:** nada a fazer. Layouts salvos antes desta versão usam a posição padrão para os dois elementos.

| Sintoma | Causa | Ação |
|---------|-------|------|
| "Avisos de combate" não aparece na lista do Editar HUD | `WBP_CombatFeedback` com outro nome no `WBP_PlayerHUD` | Renomear o widget para `WBP_CombatFeedback` |
| "Costas / Aparar" não aparece | `WBP_ActionToast` com outro nome ou fora do canvas raiz do HUD | Renomear para `WBP_ActionToast` e deixar no canvas raiz |

## H3 — Cantos (chat, menu, missões, minimapa e alvo)

O que muda:

- **Chat:** o seletor de canal virou uma fileira de **abas pequenas** no topo: Geral, Local, Global, Grupo, Guilda, **Sistema** e Combate. A aba ativa fica dourada, o fechar e a alça ficam à direita, e `bUseTabs` = false volta ao seletor. As seis abas antigas já estavam no `WBP_ChatMain` (escondidas); a `BTN_TabSystem` é criada pelo C++ antes da `BTN_TabCombat`. Os avisos de sistema (EXP, companheiros, avisos do servidor, troca de canal) vão só para lá. A aba **Geral** mostra conversa, sussurros, erros, subida de nível e a ajuda do `/?`.
- **Menu:**
  - Loja, Leilão, Armazém, Refino, Encantar, Criar e Bloqueados saem da fileira e vão para o popup **Mais**, que abre acima do menu.
  - O popup fecha ao clicar num item ou de novo em **Mais**.
  - A lista fica em `MenuMoreButtons` (Class Defaults do `WBP_PlayerHUD`) e as colunas em `MenuMoreColumns` (4).
  - Os ícones do menu agora ficam presos em `MenuIconSize` por um `SizeBox`.
- **Missões:**
  - O painel ficou sem fundo sólido (`PanelBackgroundAlpha` = 0) e o texto ganhou sombra.
  - A altura acompanha o conteúdo, e os cartões têm largura fixa (`CardWidth` = 250).
  - A barra do título continua, para minimizar.
- **Minimapa:** "Canal N" virou o botão **Canal N ▾**, que abre a janela de canais (a mesma do menu ESC → Canais). Os botões − e + continuam sendo o zoom.
- **Alvo:** "Morto" aparece uma vez só, na barra de HP. A etiqueta abaixo do nome fica só para "Fora de alcance".

**Editor:**
- **Opcional:** para o botão **Mais** ter ícone, adicionar a chave `BTN_MenuMore` em **MenuIcons** (Class Defaults do `WBP_PlayerHUD`). Sem ícone, ele mostra o texto "Mais".
- **Opcional:** dar à fonte do `TXT_ChannelLabel` um fallback com o caractere ▾. A fonte padrão costuma ter.

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraChatMainWidget` | `Source/UmbraEternumUE/UI/UmbraChatMainWidget.cpp` | `SetupSmallTabs` (abas de `TabFontSize` = 9, `Combo_ChatChannel` escondido); `PassesFilter` tira o sistema da Geral (exceto erro e `bShowInGeneral`) |
| `UUmbraPlayerHudWidget` | `Source/UmbraEternumUE/UI/UmbraPlayerHudWidget.cpp` | `BuildMenuMorePopup` (`VB_MenuStack` > `Border_MenuMore` > `Grid_MenuMore`, botão `BTN_MenuMore`); registro de Feedback e ActionToast |
| `UUmbraQuestHudTrackerWidget` | `Source/UmbraEternumUE/UI/UmbraQuestHudTrackerWidget.cpp` | Sem fundo, sombra no texto, `AutoSize` sempre, `CardWidth` |
| `UUmbraMinimapWidget` | `Source/UmbraEternumUE/UI/UmbraMinimapWidget.cpp` | `EnsureChannelButton` põe o `TXT_ChannelLabel` dentro do `BTN_ChannelSelect` → `ToggleChannels` |
| `UUmbraNpcTargetInfoWidget` / `UUmbraSelectedPlayerInfoWidget` | `Source/UmbraEternumUE/UI/` | `RefreshTag` sem "Morto" |

**QA (PIE com 2 players):**
1. Matar mobs: "+X EXP" e "Espírito da Fonte usou…" aparecem só em **Sistema**; a Geral fica limpa. Subir de nível aparece nas duas.
2. Digitar `/w NomeErrado oi`: o erro aparece na Geral.
3. **Mais** abre o popup acima do menu; clicar em **Refino** abre a janela e fecha o popup.
4. O rastreador de missões fica sem fundo, cresce com as missões e minimiza normalmente.
5. Clicar em **Canal 1 ▾** abre a janela de canais.
6. Matar o alvo: "Morto" aparece só na barra.
7. **Editar HUD:** mover "Avisos de combate" e "Costas / Aparar"; sair e conferir num combate.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Botão **Mais** não aparece; o Log não mostra "H3: botão Mais montado" | `WB_MicroMenu` renomeado ou sem pai no `WBP_PlayerHUD` | Manter o nome `WB_MicroMenu` (o C++ aceita qualquer pai, como o `HorizontalBox_108` atual) |
| Log confere: "H3: abas pequenas montadas (com Sistema)", "H3: botão de canal montado" | — | Se faltar uma dessas linhas, me mandar o trecho do Output Log |
| Missões com texto em uma linha só, muito largo | `VBox_QuestLines` fora do `Border_Window` com autosize | Me avisar com a hierarquia do `WBP_QuestHudTracker` |
| "Canal N ▾" mostra um quadrado no lugar de ▾ | Fonte sem o caractere | Trocar a fonte ou me pedir para tirar o ▾ |
| Abas cortadas à direita (chat estreito) | 7 abas não cabem na largura atual | Alargar o chat pela alça ou baixar `TabFontSize` nos Class Defaults do `WBP_ChatMain` |

### H3.1 — Chat limpo (2026-12-24)

Visual no estilo dos MMOs de ação:

- **Abas:** Geral, Grupo, Guilda, Sistema e Combate, só texto, com a ativa em dourado e sublinhada. Local e Global saem das abas (`bShowLocalGlobalTabs` = false), para as abas caberem no chat mínimo (260 px).
- **Canal de envio:** botão **[Local]** à esquerda do campo. Cada clique troca: Local → Global → Grupo → Guilda. `/l`, `/g`, `/p` e `/gu` continuam funcionando. Abrir a aba Grupo ou Guilda também passa a enviar nesse canal.
- **Campo:** sem o botão **Enviar** (o Enter envia) e sem a linha "Falando em".
- **Parado** (8 s sem mouse e sem digitar):
  - o fundo some (`IdleBackgroundOpacity` = 0) e as abas somem junto;
  - as mensagens com mais de 25 s (`LineVisibleSeconds`) se apagam.
- **Ativo:** passar o mouse ou apertar Enter mostra tudo de novo.
- **Texto:** contorno fino e sombra, para ler sem fundo; sem horário (`bShowTimestamps` = false).

## H4 — Janelas

O que muda:

- **Posição padrão por janela:** vale para as janelas que ainda abriam na posição do Designer. A tabela fica no C++ (`UmbraWindowPlacementTable`, em `UmbraWindowWidget.cpp`).

| Janela | Abre em |
|--------|---------|
| Personagem, Amigos, Bloqueados, Companheiros, Inspecionar | Coluna esquerda |
| Inventário | Coluna direita |
| Baú, Refino, Encantamento, Loja de NPC, Troca, Leilão | Ao lado do inventário |
| Livro de skills, Criação, Correio, Guilda, Opções, Menu ESC, Diário, Canais | Centro |
| Missões de Guilda | À direita da Guilda (ou à esquerda, se não couber) |

- **Faixa da base proibida:**
  - Nenhuma janela desce sobre a barra de skills, o painel de HP/MP ou os buffs. Isso vale ao abrir e ao arrastar.
  - A regra só se aplica quando a janela fica na mesma coluna da faixa.
  - Se você mover a barra para o alto no **Editar HUD**, ela deixa de contar.
  - Para desligar numa janela, use `bAvoidHudBottomBand`.
- **Chances de CC:** abre ao lado do painel da ficha. Antes, a âncora era o widget de tela cheia, e o painel caía por cima do cabeçalho.
- **Molde único:** o título "Correio" (`Text_Title`, 24 pt amarelo) recebe o mesmo estilo dos outros títulos.
- **Posições salvas:** na primeira vez que o jogo abre depois desta versão, as posições antigas das janelas são apagadas uma vez (`WindowPositionsVersion` = 2). As posições do **Editar HUD** ficam.
- **Camadas:** depois da H2 os buffs ficam no canvas da barra de skills (HUD), abaixo das janelas.

**Editor:** nada a fazer.

| Peça | Arquivo | Comportamento |
|------|---------|---------------|
| `UUmbraWindowWidget` | `Source/UmbraEternumUE/UI/Window/UmbraWindowWidget.cpp` | `GetEffectivePlacement`, `RightOfAnchorWindow`, `ClampTopLeft` com a faixa da base, `Text_Title` no molde |
| `UUmbraWindowManagerSubsystem` | `Source/UmbraEternumUE/Systems/UmbraWindowManagerSubsystem.cpp` | `GetOpenWindowRectByNativeClass` |
| `UUmbraHudLayoutSubsystem` | `Source/UmbraEternumUE/UI/Hud/UmbraHudLayoutSubsystem.cpp` | `GetBottomBandRectAbsolute` (SkillBar, Vitals, Buffs) |
| `UUmbraClientSettings` | `Source/UmbraEternumUE/Core/UmbraClientSettings.h` + `UmbraGameInstanceClientSettings.cpp` | `WindowPositionsVersion` |
| `UUmbraGameInstance` | `Source/UmbraEternumUE/Core/UmbraGameInstance.cpp` | Painel de CC ancorado no `Border_Window` da ficha |

**QA (PIE com 2 players):**
1. Abrir ficha, inventário, baú, refino, livro de skills, guilda e missões de guilda: cada uma no lugar da tabela, sem cobrir a barra de skills nem o painel.
2. **Chances de CC** na ficha: o painel abre ao lado, sem cobrir o cabeçalho.
3. Arrastar o inventário para baixo, sobre a barra de skills: ele para logo acima da faixa.
4. O Correio tem o título no mesmo tamanho das outras janelas.
5. **Menu ESC → Restaurar posições** recoloca as janelas abertas.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Janela alta abre colada no topo e ainda cobre a barra | Não cabe acima da faixa (altura maior que o espaço) | Esperado nesta versão; o teto de 70% com rolagem ainda não foi feito |
| Uma janela continua abrindo no lugar antigo | `DefaultPlacement` definido nos Class Defaults do WBP | Voltar para **Designer** nos Class Defaults (o C++ escolhe pela tabela) |

### H4.1 — Correções do 1º teste da H3/H4 (2026-12-24)

| Sintoma | Causa | Correção |
|---------|-------|----------|
| **Mais** não abria nada; "Canal N" não virou botão | Estrutura alterada depois do `NativeConstruct`: a árvore UMG mudava, o Slate não | Montagem passou para o `NativeOnInitialized` (HUD, chat e minimapa) |
| 2º clique em Missões, Skills, Correio, Menu ou Opções não fechava | Missões e Skills só abriam; o menu ESC ficava com raiz `Visible` em tela cheia e engolia o clique; `IsInViewport` não via janela da camada | Os botões alternam (`CloseOpenWindowOfClass`); menu e opções com raiz `SelfHitTestInvisible`; `UmbraUI::IsShown` |
| Chances de CC por cima da ficha e com texto fora da moldura | O widget de tela cheia inteiro era deslocado; `Border_Window` com tamanho fixo | `PlaceBeside` posiciona o `Border_Window` ao lado do painel da ficha; tamanho automático |
| Parte do chat aparecia com ele parado | Barra de rolagem, aviso "Novas mensagens" e linhas do combate não esmaeciam | Somem parados; o cabeçalho fica `Hidden` |
| Botão de fechar no chat | — | Removido (Enter abre, Esc fecha o campo) |

## H5.0 — Balão de fala e fim do quadro de alvo (2026-12-24)

**Balão de fala (chat Local, opcode 69).** Quem fala no canal Local ganha um balão sobre a cabeça, inclusive o seu personagem (a zone devolve o 69 para quem falou).

- O balão fica 5 s + 0,06 s por caractere (máximo 10 s) e some com fade de 0,4 s.
- Texto acima de 120 caracteres é cortado com "…". Uma fala nova do mesmo player troca o balão.
- O balão fica acima das barras sobre a cabeça (A11a) ou do nameplate e sobe junto quando as barras aparecem.
- Global, grupo, guilda, sistema e combate não geram balão. A mais de 4000 uu da câmera ele não aparece.
- **Opção:** Opções > Interface > **Balões de fala** (`Check_ChatBubbles`, `bShowChatBubbles`, padrão ligado). A linha já foi criada no `WBP_Options` (cópia de `HB_HealNumbers` → `HB_ChatBubbles` / `SB_ChatBubbles` / `Text_ChatBubbles`).
- **Sem WBP:** `UUmbraChatBubbleWidget` monta a árvore em C++. Um WBP filho opcional pode trocar o visual com os binds `Border_Bubble` e `Text_Bubble`.
- **C++:** `Components/UmbraChatBubbleComponent.*` (criado pelo `UUmbraGameInstance::ShowChatBubble` no handler do 69) e `UI/UmbraChatBubbleWidget.*`. Os tempos e a distância ficam nas propriedades `Umbra|ChatBubble` do componente.

**Quadro de alvo no topo removido.** `WBP_SelectedNpcInfo` e `WBP_SelectedPlayerInfo` não são mais criados (`UUmbraPlayerSelectionComponent::bShowTargetFrames = false`). Seleção, anel, trava, pedido de buffs (104), painel da cruz e menu de contexto do clique direito seguem iguais. Para voltar o quadro, ligue `bShowTargetFrames` no componente.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Balão não aparece | Opção desligada ou mensagem em outro canal | Opções > Interface > Balões de fala; falar no Local |
| Balão cobre o nome | Nameplate em widget de mundo (não de tela) | Avisar: a subida só mede widgets de tela |
| Quadro do alvo ainda aparece | Outro WBP (ex.: `WBP_PlayerHUD`) cria o painel no Graph | Remover o `CreateWidget` do Graph |

**QA (PIE com 2 players):** A fala no Local → balão sobre A nas duas telas; fala longa quebra linha e corta em 120; A entra em combate → balão sobe acima das barras; desligar a opção → nada de balão; selecionar mob e player → sem quadro no topo, menu do clique direito abre.

### H5.1 — Rodada de melhorias (2026-12-24)

| O que | Antes | Agora | Onde (C++) |
|-------|-------|-------|------------|
| Chat de jogador bloqueado | Aparecia (nem a zone nem o cliente filtravam) | 69/70/71/121 de bloqueado é descartado (chat e balão) | `UmbraGameInstance.cpp` (handler do chat) |
| Tempo nos ícones pequenos (faixa de buffs) | "0:08" com fonte de 48 px vazando do ícone | Formato curto "8", "2m", "1h" e fonte proporcional ao ícone, com contorno | `UmbraBuffIconWidget.cpp` |
| Popup "Mais" | Só fechava pelo próprio botão | Fecha com clique (esquerdo ou direito) fora dele, no mundo ou em outro widget | `UmbraPlayerHudWidget.cpp` (`NativeTick`) |
| Chat esmaece parado | Sempre ligado | Opção em Opções > Interface (`Check_ChatFade`, `bChatFadeWhenIdle`); desligada = chat sempre aceso | `UmbraChatMainWidget.cpp`, `UmbraOptionsWidget.*` |
| Botão de canal | "Canal N ▾" (glifo dependia da fonte) | "Canal N" | `UmbraMinimapWidget.cpp` |

`WBP_Options` já ganhou a linha nova pelo MCP (`HB_ChatFade` / `SB_ChatFade` / `Text_ChatFade` / `Check_ChatFade`, logo abaixo de Balões de fala). O rastreador de missões já tinha limite de 3 cartões + "+N missões no Diário" (pendência antiga encerrada).

**QA:** bloquear o player B → falas de B somem do chat e sem balão; desbloquear → voltam. Buff de 8 s na faixa → "8" dentro do ícone. Abrir "Mais" e clicar no chão → fecha. Desligar "Chat esmaece parado" → chat não some mais.

### H5.2 — Antes da gravação 3 (2026-12-24)

| O que | Como funciona | Onde (C++) |
|-------|---------------|------------|
| Números de dano **Reduzido** | Opção em Opções > Interface (`Check_DamageNumbersReduced`, `bReducedDamageNumbers`, padrão desligado). Ligada: o dano comum no mesmo alvo soma num número só por ~1 s (`ReducedMergeWindowSec`); o crítico sai sempre separado e não entra na soma. "Desligado" continua sendo o `Check_DamageNumbers`. | `UmbraCombatFloatingTextComponent.*` |
| Esc fecha o "Mais" | Com o popup aberto, o 1º Esc só fecha ele (antes de janelas, alvo e menu). | `UmbraEternumUEPlayerController.cpp`, `UmbraPlayerHudWidget::CloseMenuMoreFor` |

`WBP_Options` ganhou a linha pelo MCP (`HB_DamageNumbersReduced` / `SB_DamageNumbersReduced` / `Text_DamageNumbersReduced` / `Check_DamageNumbersReduced`, logo abaixo de Números de dano).

**QA:** ligar Reduzido e bater com básico rápido → um número subindo e somando; crítico aparece à parte. Abrir "Mais" e apertar Esc → fecha só o popup; 2º Esc segue o fluxo normal.

**Ficou para depois da gravação:** teto de 70% de altura nas janelas com rolagem e Missões de Guilda como aba (mexem na estrutura de vários WBP; melhor decidir vendo as capturas).

### H5.3 — Correções da gravação 3 (2026-12-24)

Gravação 3: 93 capturas `Saved/Screenshots/hud/hud3_000..092.png` (Barbarian: mundo, encantamento, opções, fila e partida de arena 3x3 com bots, morte e resultado). Funcionando: balão de fala, sem quadro de alvo no topo, tempo curto nos buffs, painel/barra/menu/minimapa/missões limpos.

| # | Sintoma | Correção | Onde |
|---|---------|----------|------|
| 2 | Minimapa da arena com "buraco" preto em volta do chão | Vazio da captura (preto puro) vira o fundo escuro da UI: `M_MinimapMask` ganhou `VoidColor` (vetor) e `VoidThreshold` (escalar, 40), feito pelo MCP e salvo | `/Game/Widgets/HUD/Minimap/M_MinimapMask` |
| 3 | Chat aceso e vazio depois de trocar de mapa | O chat nasce apagado; mensagem, mouse ou Enter acordam | `UmbraChatMainWidget.cpp` |
| 4 | "Alvo não hostil ×N" e a skill não saía (aliado ficou selecionado) | Skill ofensiva com jogador não hostil no alvo vai sem alvo (a mira/área decide) | `UmbraGameInstance.cpp` (UseSkill) |
| 5 | Nomes de longe empilhados ("[BOT][BOT][BOT]…") | Nome coberto por outro mais perto da câmera fica com 20% de opacidade | `UmbraRemoteNameplateWidget.*` |
| 6–8 | Encantamento, Configurações e Placar altos e vazios | `bFitHeightToContent` no molde de janela: altura pelo conteúdo (só encolhe; Configurações por aba). Ligado pela tabela para `UmbraArenaRosterWidget`, `UmbraItemEnchantWidget`, `UmbraOptionsWidget` | `UI/Window/UmbraWindowWidget.*` |
| 9 | "ASSISTÊNCIA" atrás da janela de resultado | Na fase Resultado o anúncio some e não aparece de novo (o feed continua) | `UmbraArenaScoreboardWidget.cpp` |

O item 1 (próprio nome) não era bug: a opção "Mostrar meu nome" estava ligada.

**QA:** arena → minimapa sem preto (fundo escuro); entrar na arena → chat apagado; selecionar aliado e usar skill ofensiva → a skill sai, sem "Alvo não hostil"; bots longe → só o nome mais perto legível; abrir Encantamento e Configurações (trocar abas) → sem sobra embaixo; placar com 3 linhas compacto; fim da partida → só a janela de resultado no centro.

### H5.4 — Correções da gravação 4 (2026-12-24)

Gravação 4: 129 capturas `Saved/Screenshots/hud/hud4_000..128.png` (Barbarian + LoMartial em grupo: menu de contexto, livro de skills, diário, correio, guilda e missões de guilda, companheiros, leilão, menu, baú, refinamento, encantamento, arena 3x3 com bots). Funcionando: minimapa da arena com fundo escuro, resultado sem anúncio por cima, encantamento compacto, grupo com jogador real.

| # | Sintoma | Correção | Onde |
|---|---------|----------|------|
| 1 | "Alvo não hostil ×6/×10" morto ou na tela de resultado | Morto não manda skill. Na arena, inimigo morto ou fase sem luta (preparação, contagem, fim de rodada, resultado) = skill sai sem alvo, como a zone espera | `UmbraGameInstance.cpp` (UseSkill) |
| 2 | Chat acendia vazio com as mensagens da fila e da entrada na arena | Só acende com linha que aparece na aba atual (aviso de sistema fica na aba Sistema) | `UmbraChatMainWidget.cpp` (AddLine) |
| 3 | Guilda, Companheiros, Casa de Leilões e Refinamento altos e vazios, cobrindo a barra de skills | Entraram na tabela de altura pelo conteúdo (`FitHeightClasses`) | `UI/Window/UmbraWindowWidget.cpp` |
| 4 | Rodapé da Casa de Leilões quebrado numa coluna estreita | `TXT_AuctionInfo` ocupa a largura toda (slot Fill) e fica centralizado | `UmbraAuctionHouseWidget.cpp` |
| 5 | Baú com slots grudados (a célula era mais estreita que o slot) | 8 colunas (`StorageGridColumns`) e 2 px entre slots (`StorageSlotPadding`); `WBP_Storage` salvo pelo MCP com 8 colunas e `Grid_StorageSlots` com padding 2 | `UmbraStorageWidget.*`, `/Game/Widgets/UI/Storage/WBP_Storage` |

Sem ação nesta rodada: minimapa branco no último quadro (saída da arena, um quadro só; parece transitório) e o Placar, que ainda sobra um pouco embaixo.

**QA:** morrer na arena e apertar skills → nenhum aviso; no resultado, usar skill → sem "Alvo não hostil"; entrar na fila da arena com a aba Geral → chat continua apagado; abrir Guilda, Companheiros, Leilão e Refinamento → sem sobra embaixo e sem cobrir a barra de skills; aba Vender do leilão → rodapé numa linha só; abrir o baú → 8 slots por linha, com respiro.

### H5.5 — Correções da gravação 5 (2026-12-24)

Gravação 5: 111 capturas `Saved/Screenshots/hud/hud5_000..110.png` (Templar: baú, inventário, opções em todas as abas, menu, guilda e missões de guilda, diário, refinamento, encantamento de cristal, fila e partida de arena 3x3 com bots, mortes e resultado). Funcionando: baú com 8 colunas e respiro, guilda e refinamento compactos, nenhum "Alvo não hostil".

| # | Sintoma | Correção | Onde |
|---|---------|----------|------|
| 1 | Morto ou no resultado: "Silenciado ×20" e "Personagem não pode usar skills" | `ShouldSilentlySkipSkillUse()`: morto ou arena em Resultado/Fim de rodada → a skill não sai e não há aviso (barra de skills e `UseSkill`) | `UmbraGameInstance.*` |
| 2 | Chat aceso e vazio ao entrar na arena | O estado apagado é aplicado **depois** de `SetInputVisible(false)` e `SetActiveTab`, que marcavam atividade | `UmbraChatMainWidget.cpp` (NativeConstruct) |
| 3 | Texto dos combos preto no fundo escuro | Pelo MCP: cor do texto (0,93; 0,90; 0,85) e fonte 11 em todos os `ComboBoxString` dos WBP (`WBP_Options`, `WBP_Inventory`, `WBP_ChatMain`, `WBP_AuctionHouse`, `WBP_CraftingMenu`, `WBP_ArenaQueue`, `WBP_ArenaWager`, `WBP_ArenaRooms`, `WBP_Companions`, `WBP_ElementalRuleRow`) | WBP (salvos) |
| 4 | Opções: rótulos longos por cima da caixa de marcar e da barra | `WBP_Options`: coluna dos rótulos (`SB_*`) de 200 para 270 px; caixas de valor de 56 para 96 px ("Esquerda 35%") | WBP (salvo) |
| 5 | Placar: "(morto)" cobria o time inimigo | Morto vira " †" (a linha já fica cinza) | `UmbraArenaRosterWidget.cpp` |
| 6 | Quadro branco e minimapa branco antes de cair na arena | É o `Lvl_Arena_Hub` (level Basic com chão claro): o cliente abre o Hub, carrega a cópia como level instance e só então é posto na arena. Agora uma tela de carregamento cobre a espera | `UI/UmbraLoadingCoverWidget.*` (novo), `UmbraGameInstanceInstances.cpp`, `UmbraGameInstanceChannels.cpp` |

**Tela de carregamento (`UUmbraLoadingCoverWidget`):** montada em C++ (fundo quase preto + "Carregando…"), `AddToViewport(1000)`. Aparece quando:
- o 144 manda viajar para um level `Lvl_Arena_*` (mostrada no `PostLoadMapWithWorld` do level novo);
- o 135 "Entered" trava o pawn enquanto a cópia carrega (vale também para dungeons).

Some quando o pawn é posto na entrada (`FinishInstanceEnter`), na saída/erro da instância ou, por segurança, em 12 s. Sem WBP: um filho opcional pode trocar o layout com `Border_Cover` / `Text_Cover`. **Convenção:** o Hub e os mapas de arena precisam começar com `Lvl_Arena_`.

**QA:** morrer na arena e apertar skills pela barra → nenhum aviso; no resultado → nenhum aviso; entrar na arena → chat apagado e tela "Carregando…" até aparecer no ringue (sem chão branco); Opções → combos legíveis e rótulos sem sobrepor; Mestre da Arena → "Pontos"/"Aleatório" legíveis; placar com morto → "Nome †" sem invadir a outra coluna; entrar numa dungeon → tela de carregamento rápida até aparecer na entrada.

**Pendente:** a dica do cristal encaixado no Encantamento mostra "Item #67" (resolvido na H5.6).


### H5.6 — Correções da gravação 6 (2026-12-24)

Gravação 6: 113 capturas `Saved/Screenshots/hud/hud6_000..112.png` (Alchemist). Funcionando: tela de carregamento na entrada da arena, chat apagado na arena, nenhum aviso morto ou no resultado, combos legíveis, placar com †, janela de Companheiros cabendo.

| # | Sintoma | Correção | Onde |
|---|---------|----------|------|
| 1 | Chat aceso logo depois do login | O cursor parado em cima do chat contava como "passar o mouse". Agora o hover só vale depois que o cursor anda mais de 4 px | `UmbraChatMainWidget.*` (`IsHoverActivity`) |
| 2 | Na 2ª entrada da arena, a HUD sumia ~4 s depois da tela de carregamento | O Hub não tem HUD no Level Blueprint; dependia do fallback de 3 s. `FinishInstanceEnter` chama `EnsurePlayerHudToViewport()` antes de soltar o pawn | `UmbraGameInstanceInstances.cpp` |
| 3 | Painel com HP em 22% e "Você morreu" | No 89 (morte local) o HP local vai a 0 se ainda não estava | `UmbraGameInstance.cpp` |
| 4 | Personagem morto andando | Morto bloqueia mover, dash, seguir, guarda/carga (`IsLocalMovementBlocked`), pulo, e o Tick desliga o movimento se ele voltar a Walking | `UmbraEternumUEPlayerController.cpp`, `UmbraEternumUECharacter.cpp` |
| 5 | "Item #103 (sem na bolsa)" na regra do elemental e "Item #67" no cristal do Encantamento | Novo `RequestItemTemplatesIfMissing(ids)` busca em `get_item_templates.php` os moldes sem nome e dispara `OnItemTemplateCacheUpdated`; a regra mostra "Carregando…" e troca pelo nome real; o texto virou "(nenhum na bolsa)"; o cristal usa "Cristal — <encanto>" até o nome chegar | `UmbraGameInstance.*`, `UmbraElementalRuleRowWidget.*`, `UmbraItemEnchantWidget.*` |

Sem mudança: o aviso "Você saiu da fila" ao ligar o treino está certo (o treino tira da fila normal no servidor).

**QA:** logar com o mouse em cima do chat → chat continua apagado até mexer o mouse; entrar 2 vezes na arena → HUD aparece junto com o ringue; morrer → painel com HP 0; morto, apertar WASD, espaço e dash → não anda; Companheiros → regra com item que não está na bolsa mostra o nome real + "(nenhum na bolsa)"; Encantamento → passar o mouse no cristal encaixado mostra o nome do cristal.

### H7.1 — Correções das gravações 8 e 9 (2026-12-26)

Gravação 8: Ringue e Grande Arena com bots (1x1, 3x3 e 5x5). Gravação 9: grupo, balão de fala, Companheiros, Vael Thorn e Coliseu 3x3 em grupo. Funcionando: barras do grupo, balão de fala, pilares, tablado e tela de vitória. O usuário confirmou a câmera na rampa e o Alt.

| # | Sintoma | Correção | Onde |
|---|---------|----------|------|
| 1 | Seta do mouse ao logar e ao teleportar; precisava apertar Alt 2 vezes para o modo ação | O chat devolvia o foco do teclado para si (modo GameAndUI) mesmo com a câmera de ação; agora ele chama `RestoreGameplayInputMode()` e não pega o foco (o Enter continua abrindo o chat). O Alt firma a cruz quando o viewport perdeu o mouse sem janela aberta. Ao sair da tela de carregamento, a cruz é rearmada por 3 s (`ArmActionCursorSettle`) | `UmbraChatMainWidget.cpp` (`RestoreChatKeyboardCapture`), `UmbraEternumUEPlayerController.*` (`OnFreeCursorPressed`), `UmbraGameInstanceInstances.cpp` (`ShowLoadingCover`) |
| 2 | Câmera entrando no personagem em rampa | Se a sonda da câmera já nasce dentro do terreno, usa a distância mínima (`CameraMinCollisionLength`); abaixo de `CameraHideOwnerDistance` (75) o próprio corpo e o que está preso nele somem só para a câmera local (`SetOwnerNoSee`) | `UmbraEternumUECharacter.*` (`UpdateStaticCameraCollision`, `SetOwnerHiddenByCamera`) |
| 3 | Aviso de CC repetido como "+N" na barra de skills | "Não é possível usar habilidades" é tratado como recarga: a barra só pisca o slot, sem texto | `UmbraSkillBarWidget.cpp` (`OnSkillFailed`) |
| 4 | Correio não fechava no 2º clique do botão | O X só escondia a janela e cada clique criava um correio novo. O X agora fecha de verdade (`CloseWindow`); o botão procura todas as cópias do correio na tela: se alguma está visível, fecha todas; senão, abre uma | `UmbraMailWidget.cpp` (`CloseMail`), `UmbraPlayerHudWidget.cpp` (`OnMailboxClicked`, log `[UmbraPlayerHudWidget] Correio: N na tela, aberto=X`) |
| 5 | Encantamento abrindo colado no topo, sobre o rastreador de missões | A posição padrão era calculada com a altura do Designer e a janela encolhia depois (altura pelo conteúdo). No 1º encolhimento, se não foi arrastada e não tem posição salva, a janela recentra uma vez (`bRecenterAfterFit`). Vale também para Refino, Leilão, Guilda, Companheiros, Opções e o painel da Arena | `UI/Window/UmbraWindowWidget.*` (`UpdateFitHeight`) |
| 6 | Vael Thorn estourada de branco no modo Iluminado | Blocagem aberta, sem teto, com o céu do mundo e luzes fortes. Agora a fase `art` fecha a dungeon, com tochas e braseiros, e o molde usa céu `none` | `GUIA_DUNGEON_VAEL_THORN_UE561.md` §2.1, `fix_vael_thorn_sky_none.sql` |

Sem mudança: o céu só aparece no modo **Iluminado**. No PIE, **Alt+3** é atalho do editor e troca o viewport para Apagado, porque o Alt também é a tecla do cursor. Para testar o visual, volte o viewport para **Iluminado**.

**QA:**
- **Cursor:** logar e teleportar → já entra na cruz, sem seta; um Alt solta a seta e outro volta para a ação.
- **Câmera:** subir uma rampa encostado → a câmera não entra no corpo.
- **CC:** sob atordoamento, apertar skills → o slot só pisca, sem "+N".
- **Correio:** clicar no botão 3 vezes → abre, fecha, abre; o X fecha.
- **Janelas:** abrir Encantamento e Refino pelo **Mais** → janela centralizada, sem cobrir o rastreador.
