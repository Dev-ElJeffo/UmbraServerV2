# Plano — Retrabalho da HUD com o combate action (UE 5.6.1)

> Origem: gravações do PIE de 2026-12-24.
> - **Gravação 1:** `hud_000..045`, combate com o DarkMage.
> - **Gravação 2:** `hud2_000..129`, Barbarian com 13 janelas, editor da HUD, combate e morte.
>
> As capturas estão em `UmbraEternumUE/Saved/Screenshots/hud/`.
>
> **Objetivo:** cada informação tem um lugar fixo. O centro da tela fica livre para o combate, nada se sobrepõe, e as janelas abrem num lugar previsível e com o mesmo molde.
>
> **Regras:**
> - Toda a lógica fica em C++. O WBP só define layout e estilo, com `BindWidgetOptional` e `UmbraUIStyle`.
> - Opções de exibição ficam no `WBP_Options` (preferência do cliente). O que for regra de jogo vai para o Manager.

---

## 0) O que já existe e será reaproveitado

| Peça | Arquivo | Uso no retrabalho |
|------|---------|-------------------|
| Layout da HUD por elemento (âncora, posição e edição pelo jogador) | `UI/Hud/UmbraHudLayoutSubsystem.*`, `UmbraHudEditOverlayWidget.*` | Ganha os elementos novos (faixa de buffs, faixa de avisos, linha de EXP) e as zonas reservadas |
| Janelas: camadas, cascata e posições salvas | `Systems/UmbraWindowManagerSubsystem.*`, `UI/Window/UmbraWindowWidget.*` | Já tem `EUmbraWindowPlacement`. Falta dar posição padrão às janelas principais (hoje quase todas ficam em `Designer`) e criar a área proibida da base da tela |
| Painel do player e status action | `UI/UmbraPlayerHudWidget.*`, `UI/UmbraActionStatusWidget.*` | Redesenho do bloco central de baixo |
| Avisos de combate | `UI/UmbraActionToastWidget.*`, `UI/UmbraCombatFeedbackWidget.*` | Viram uma faixa única abaixo da cruz |
| Cruz | `UI/UmbraCrosshairWidget.*` | Ganha os arcos de estamina e guarda |
| Números e textos flutuantes | `Components/UmbraCombatFloatingTextComponent.*`, `UI/UmbraDamageNumberWidget.*` | Limite na tela, soma de acertos e faixa própria |
| Nameplates | `Components/UmbraOverheadBarsComponent.*`, `UI/UmbraOverheadBarsWidget.*`, `UmbraNpcOverheadWidget.*`, `UmbraRemoteNameplateWidget.*` | Modo compacto e afastamento entre nomes |
| Setas de dano | `UI/UmbraDamageDirectionWidget.*` | Só fora da tela ou pelas costas |

---

## 1) Fases

Cada fase é compilável e testável sozinha. A ordem segue o que mais atrapalha o combate.

### H1 — Centro da tela (combate)

> **Status (2026-12-24):** implementada, sem compilar e sem testar. Guia em `docs_main/GUIA_HUD_RETRABALHO_UE561.md`.
>
> **Diferenças do que estava no plano:**
> - O afastamento sobe até 42 px e, se ainda sobrepuser, esmaece para 35%.
> - O "!" foi para as barras novas.
> - O pisca do slot já entrou na H1.
> - Os ícones das skills sem arte (19 linhas no `DT_Skills_Client`) e os 15 do menu também já entraram, importados pelo MCP.

| Item | O que muda | Arquivos |
|------|------------|----------|
| Nameplates | Nameplate completo (nome, nível, barra e "!") só para o alvo, para quem está sob a cruz, para quem apanhou ou bateu nos últimos 4 s e para NPC de missão. Os demais mostram só uma barra fina sem texto. O "!" sai de cima do nome e vai para a esquerda dele. | `UmbraOverheadBarsComponent.*`, `UmbraOverheadBarsWidget.*`, `UmbraNpcOverheadWidget.*`, `UmbraRemoteNameplateWidget.*` |
| Afastamento de nomes | Passo por quadro em C++: os retângulos em tela dos nameplates visíveis que se sobrepõem são empurrados para cima em degraus de 14 px, até 3 degraus. | `UmbraOverheadBarsComponent.*` (ou um gerenciador leve no `UmbraPlayerHudWidget`) |
| Barras de poise/stun dos mobs | Somem do nameplate compacto. No completo, viram uma linha de 3 px sob a vida, sem o texto "Mob Stun". | `UmbraOverheadBarsWidget.*` |
| Números de dano | Saem numa faixa acima do nameplate, nunca sobre ele. Máximo de 8 na tela (os mais antigos somem primeiro). Acertos no mesmo alvo dentro de 150 ms são somados num número só. "Errou", "Imune", "Evadiu" e "Aparado" ficam menores e em cinza. | `UmbraCombatFloatingTextComponent.*`, `UmbraDamageNumberWidget.*` |
| Setas de dano | Só aparecem para golpes de quem está fora da tela ou atrás do player (mais de 110° da câmera). Máximo de 4, somem em 0,6 s e ficam num anel fixo em volta da cruz. | `UmbraDamageDirectionWidget.*` |
| Próprio nome | Escondido por padrão. Opção "Mostrar meu nome" no `WBP_Options`. | `UmbraOverheadBarsComponent.*`, `UmbraClientSettings.*`, `UmbraOptionsWidget.*` |
| Faixa de avisos | "Guarda quebrada", "Cambaleio", "Atordoado", "Aparado" e "Contra-ataque" aparecem numa faixa fixa 90 px abaixo da cruz. São no máximo 2 linhas, sem repetir o mesmo aviso, cada uma visível por 1,2 s. O aviso em texto "Cooldown: Xs" deixa de existir (vira o pisca do slot na H2). | `UmbraActionToastWidget.*`, `UmbraCombatFeedbackWidget.*`, `UmbraHudLayoutSubsystem.*` (elemento `Feedback`) |
| Arcos na cruz | Estamina (arco esquerdo) e guarda/postura (arco direito) em volta da cruz, como o anel de carga. Ficam visíveis só quando não estão cheios ou durante o combate. | `UmbraCrosshairWidget.*` |

**Parte do usuário:** nenhum WBP novo. Só conferir no PIE (QA abaixo).

### H2 — Base central (painel, barras, skills e buffs)

> **Status (2026-12-24):** implementada, sem compilar e sem testar. Guia `GUIA_HUD_RETRABALHO_UE561.md`, seção H2.
>
> **Diferenças do que estava no plano:**
> - A conjuração fica acima da faixa de buffs (espaço fixo), não entre o painel e as skills.
> - Os ícones da faixa têm 28 px (em 24 px o tempo some) e não têm borda colorida por tipo.
> - Nome e nível continuam como estavam; a EXP não ganhou elemento próprio no layout.

| Item | O que muda | Arquivos |
|------|------------|----------|
| Painel do player | Fica estreito: nome e nível numa linha, vida e mana finas e com texto dentro, e o recurso da classe (fúria, carga etc.) com ícone e rótulo. Estamina e guarda saem do painel (estão nos arcos da H1). As cargas de dash "4/4" viram 4 pontinhos com o ícone de dash. | `UmbraPlayerHudWidget.*`, `UmbraActionStatusWidget.*`, `WBP_PlayerHud` (layout) |
| Barra de cast | Lugar fixo entre o painel e a barra de skills (elemento `CastBar` do layout). Nada mais aparece ali. | `UmbraSkillCastBarWidget.*`, `UmbraHudLayoutSubsystem.*` |
| Buffs e debuffs | Saem da barra de skills e vão para uma faixa própria logo acima do painel: buffs à esquerda, debuffs à direita, ícones de 24 px com borda fina da cor do tipo e até 16 de cada. Buff permanente não mostra tempo (some o "∞" e o "0.00"). | `UmbraBuffIconWidget.*`, `UmbraSkillBarWidget.*`, `UmbraHudLayoutSubsystem.*` (elemento `Buffs`) |
| Barra de skills | Todo slot ganha ícone: básico (AB), dash (AD), aparar (P) e carga (CS) passam a usar ícones próprios. O destaque dourado vira uma borda fina. A tecla fica no canto, em fonte legível. Skill em cooldown pisca o slot em vermelho ao ser apertada. | `UmbraSkillSlotWidget.*`, `UmbraSkillBarWidget.*` |
| EXP | Sai do painel e vira uma linha de 4 px de ponta a ponta na base da tela, com o texto no hover. | `UmbraHudExperienceWidget.*`, `UmbraHudLayoutSubsystem.*` (elemento `Experience`) |

**Parte do usuário:**
- ajustar o `WBP_PlayerHud` conforme os binds do guia;
- importar os 4 ícones (básico, dash, aparar, carga) nos paths que o guia indicar.

### H3 — Cantos (chat, menu, missões, minimapa e alvo)

> **Status (2026-12-24):** implementada, sem compilar e sem testar. Guia, seção H3. Fora do feito: a opção "Chat esmaece parado" no `WBP_Options` (o esmaecer já existe, sempre ligado); o menu mantém os ícones em 24 px (`MenuIconSize`).

| Item | O que muda | Arquivos |
|------|------------|----------|
| Chat | Fundo translúcido (25%) que esmaece depois de 8 s parado. Abas Geral, Grupo, Guilda e Sistema. Mensagens de sistema e de companheiro ("Espírito da Fonte usou…", anexos resgatados) vão para a aba Sistema. O dropdown de canal mostra o canal atual. | `UmbraChatMainWidget.*` |
| Menu | Os 15 botões viram uma fileira de ícones de 28 px com tooltip e tecla de atalho. Os menos usados vão para um botão "Mais". | `UmbraPlayerHudWidget.*` (montagem em C++), `WBP_PlayerHud` |
| Missões | Altura automática, sem fundo sólido (só sombra no texto), logo abaixo do minimapa. | `UmbraQuestHudTrackerWidget.*` |
| Minimapa | O "Canal 1 − +" vira um dropdown pequeno ("Canal 1 ▾"). | `UmbraMinimapWidget.*`, `UmbraChannelSelectWidget.*` |
| Alvo | "Morto" aparece uma vez só, na barra. | `UmbraNpcTargetInfoWidget.*`, `UmbraSelectedPlayerInfoWidget.*` |

**Parte do usuário:** ícones do menu (o guia lista os nomes) e ajuste dos WBP indicados.

### H4 — Janelas

> **Status (2026-12-24):** implementada, sem compilar e sem testar. Guia, seção H4. Fora do feito: teto de 70% da altura com rolagem (pede `ScrollBox` nos WBP) e Missões de Guilda como aba da Guilda (ficou ao lado dela).

| Item | O que muda | Arquivos |
|------|------------|----------|
| Posição padrão | Toda janela principal ganha uma posição no construtor C++ (tabela abaixo). Sai do `Designer`. | construtores das janelas |
| Área proibida | Janelas nunca cobrem a faixa da base (painel, skills e buffs). A posição e a cascata usam a tela menos essa faixa, calculada pelo layout da HUD. | `UmbraWindowManagerSubsystem.cpp`, `UmbraWindowWidget.cpp` |
| Janela filha | "Chances de CC" encaixa à direita da ficha, sem cobrir o cabeçalho. "Missões de Guilda" vira aba da Guilda ou encaixa à direita dela. | `UmbraCcChancesWidget.*`, `UmbraGuildWidget.*`, `UmbraGuildMissionsWidget.*` |
| Molde único | Mesmo título (fonte, tamanho e cor), mesmo botão de fechar, mesmo padding e altura pelo conteúdo, com teto de 70% da tela e rolagem. O Correio perde o título amarelo grande. | `UmbraWindowWidget.*`, `UmbraDraggableWindowWidget.*`, WBP das janelas (só layout) |
| Camadas | Buffs e números ficam abaixo das janelas. Hoje os buffs ficam por cima. | `UmbraWindowTypes.h` (ViewportZ), `UmbraBuffIconWidget.*` |
| Posições salvas | Uma vez, a versão das posições sobe e as posições salvas antigas são descartadas, para as novas regras valerem. O botão "Restaurar posições" continua existindo. | `UmbraWindowManagerSubsystem.cpp` |

| Janela | Posição padrão |
|--------|----------------|
| Personagem, Amigos, Bloqueados, Companheiros | `LeftColumn` |
| Inventário | `RightColumn` |
| Baú, Refino, Encantamento, Loja de NPC, Troca, Leilão | `NextToInventory` |
| Livro de skills, Criação, Correio, Guilda, Opções, Menu ESC | `Center` |
| Diálogo de NPC, convites | `TopCenter` (já está) |

### H5 — Conferência final

- **Gravação 3 pelo MCP:** arena (fila, sala e placar), grupo, opções, morte, e combate com 2 classes.
- Comparar com as gravações 1 e 2 e corrigir o que sobrar.
- Fechar o guia `docs_main/GUIA_HUD_RETRABALHO_UE561.md` (um guia só, crescendo por fase).

### H5.6 — Correções da gravação 6 (proposta, 2026-12-24)

| # | Sintoma | Direção |
|---|---------|---------|
| 1 | Chat aceso logo após o login (cursor parado em cima) | Hover só acende depois que o mouse se mexer |
| 2 | HUD de baixo aparece ~4 s depois da tela de carregamento (2ª entrada na arena) | A tela só sai com a HUD principal na tela |
| 3 | "Você saiu da fila" junto com "Partida encontrada" | Sem aviso quando a saída é por partida encontrada (152) |
| 4 | "Você morreu" com o painel em 22% | Morte zera a vida do painel na hora |
| 5 | **Personagem morto andando** | Morte trava movimento e input (`HandleLocalDeath`), mas fim de CC, empurrão/lançamento (147) e destravar instância podem religar o `MOVE_Walking`. Trava central: enquanto `IsLocalPlayerDead()`, nada devolve o movimento (CC, 147, instância, dash) e o input de mover/pular/esquiva retorna cedo; só o 91 (respawn) libera |
| 6 | "Item #103 (sem na bolsa)" / "Item #67" | Nome pelo molde (carrega se faltar) e "(nenhum na bolsa)" |

### H6 — Telas de carregamento (análise, 2026-12-24; implementada sem compilar, ver `GUIA_TELAS_CARREGAMENTO_UE561.md`)

**Hoje:**

| Passo | Como é | O que o jogador vê |
|-------|--------|--------------------|
| Login → lista de personagens | `UmbraLoginWidget::OpenCharacterSelectionLevel` → `OpenLevel` direto | Tela congela durante a carga síncrona do level; depois o palco aparece sem os modelos prontos |
| Lista → mundo | `UmbraCharacterItemWidget` espera `PlayOpenLevelDelay` e os canais (`OnEntryChannelsLoaded`), depois `OpenLevel(GameplayLevel)` | Congela na carga; ao abrir, o mundo chega "cru": WS da zone ainda conectando, sessão (109) e personagem chegando, NPCs e remotos aparecendo, texturas/landscape baixando mip, HUD montando aos poucos, cursor visível |
| Mundo → arena (H5.5) | `OpenLevel(Lvl_Arena_Hub)` + level instance (135) | Já coberto pelo `UUmbraLoadingCoverWidget` |
| Entrar em dungeon (135) | level instance + pawn travado | Já coberto (H5.5) |

**Proposta (duas camadas, tudo em C++):**

1. **Durante o `OpenLevel` (carga bloqueante):** `MoviePlayer` (`GetMoviePlayer()->SetupLoadingScreen`) com um widget Slate próprio (fundo, logo, dica, "Carregando…") registrado no `PreLoadMap` do GameInstance. Sem isso o jogo só congela na última imagem. Módulo `MoviePlayer` no `Build.cs`; `bAutoCompleteWhenLoadingCompletes = false` + `bWaitForManualStop` para a 2ª camada assumir sem piscar.
2. **Depois do level aberto até o mundo ficar pronto:** o mesmo `UUmbraLoadingCoverWidget` (com logo, dica e barra de etapas) segura a tela até os sinais de "pronto":
   - lista de personagens: palco montado e modelos/aparência aplicados;
   - mundo: WS conectado + sessão aceita (109) + pawn local no lugar com chão abaixo + primeiro pacote de NPCs/remotos próximos + `UWorld::IsStreamingLevelBeingConsidered`/streaming do landscape concluído no raio inicial + HUD principal construída (barra de skills carregada) + modo ação aplicado (sem cursor);
   - teto de segurança (ex.: 20 s) com aviso no log.
3. **Etapas no texto:** "Conectando ao servidor…", "Carregando personagem…", "Carregando o mundo…", para o jogador saber onde travou.
4. **Assets do usuário:** imagem de fundo e logo em `/Game/Widgets/UI/Loading/` (soft path no C++, com fallback de cor sólida); dicas aleatórias numa lista em C++ (depois, se quiser, pelo Manager).

**Arquivos previstos:** `Build.cs` (MoviePlayer), `Core/UmbraGameInstance.{h,cpp}` (PreLoadMap/PostLoadMap, estado de prontidão), `UI/UmbraLoadingCoverWidget.*` (layout, etapas, dicas), `UI/UmbraLoginWidget.cpp`, `UI/UmbraCharacterItemWidget.cpp`, `UI/UmbraCharacterSelectionWidget.cpp`, guia `docs_main/GUIA_TELAS_CARREGAMENTO_UE561.md`.

**Riscos:** o MoviePlayer não roda no PIE da mesma forma que no jogo empacotado (no PIE a 1ª camada pode não aparecer; testar em Standalone); a 2ª camada roda nos dois.

---

## 2) Opções novas no `WBP_Options` (cliente)

| Opção | Padrão |
|-------|--------|
| Mostrar meu nome | Desligado |
| Nameplates | Inteligente (completo só no alvo e em quem está em combate) / Sempre completo |
| Números de dano | Normal / Reduzido (soma tudo e mostra só os críticos) / Desligado |
| Setas de dano | Ligado |
| Chat esmaece parado | Ligado |

---

## 3) QA por fase (PIE com 2 players + mobs)

| Fase | Conferir |
|------|----------|
| H1 | 5+ mobs em volta sem nome sobreposto; números somados acima dos nomes; no máximo 2 avisos abaixo da cruz; setas só pelas costas |
| H2 | Painel estreito; buffs fora da barra; slots todos com ícone; cooldown pisca; EXP na base |
| H3 | Spam de sistema só na aba Sistema; menu em ícones; missões sem fundo; "Morto" uma vez |
| H4 | Abrir as 13 janelas da gravação 2: nenhuma cobre o painel ou as skills; ficha + CC lado a lado; baú ao lado do inventário |

---

## 4) Fora do escopo (fica para depois)

- Tema visual novo (cores e fontes): continua o `UmbraUIStyle`.
- HUD de dungeon e instância (`UmbraInstanceHudWidget`) e boss bar: entram na H5 se a gravação 3 mostrar problema.
- Gamepad.

---

## Situação em 2026-12-24 (depois da gravação 7)

**Feito:** H1–H4 (centro, base, cantos, janelas), H5.0–H5.6 (balão de fala, fim do quadro de alvo, correções das gravações 3–6) e H6 (telas de carregamento). Gravação 7 (108 capturas `hud7_*.png`, Barbarian, arena 1x1 contra bot): tela de carregamento na entrada da arena com dica, painel com "Morto" e HP zerado, nenhum aviso de skill morto, placar com †, combos legíveis. O usuário confirmou as telas de login → lista → mundo.

**Falta (vai para a QA geral):**

| Item | Onde |
|------|------|
| Camada MoviePlayer só testável em Standalone; testar lá | `GUIA_TELAS_CARREGAMENTO_UE561.md` |
| Fundo e logo da tela (`T_Loading_Background`, `T_Loading_Logo`) ainda não criados | Editor (usuário) |
| "Pronto" do mundo não espera NPCs/remotos próximos nem o modo ação sem cursor | `UmbraGameInstanceInstances.cpp` |
| Câmera atravessa as paredes da arena; paredes com faces pretas e céu preto no mapa da arena | Level da arena + colisão da câmera |
| "Silenciado ×N" com CC real ainda aparece em sequência (legítimo; avaliar reduzir) | `UmbraCombatFeedbackWidget` |
| Nome do item da regra do elemental cai em "Item #N" se a busca falhar; loot do companheiro sem busca | `UmbraElementalRuleRowWidget`, `UmbraGameInstanceCompanions.cpp` |
| Morto em queda só trava ao pousar | `UmbraEternumUECharacter.cpp` |
| Dicas altas de item podem passar da borda de baixo | tooltips |
| QA com 2 players reais (grupo, arena 3x3) das fases H3/H4 | PIE 2 clients |

**Próximos passos:**

1. **QA geral da HUD (H7):** PIE com 2 clients + Standalone, roteiro da §3 para H1–H6 numa gravação só (login, lista, mundo, todas as janelas, grupo, arena 3x3, dungeon, morte). Corrigir o que aparecer em H7.x.
2. **Arena:** revisar o mapa (faces pretas, céu) e a colisão da câmera com as paredes (sonda da câmera no canal certo).
3. **Telas de carregamento:** o usuário cria fundo/logo; depois, dicas pelo Manager se quiser.
4. Voltar ao plano do combate action (`PLANO_MIGRACAO_ACTION_UE561.md`) e, terminada a migração, ao repasse das animações específicas de cada classe.
