# GUIA — Livro de Skills: grade de cards e detalhe rico (UE 5.6.1)

> Overhaul visual do `WBP_SkillBook`. Sem mudança de servidor, PHP ou protocolo: tudo sai do `FUmbraSkillData` que o cliente já carrega (`GI->AvailableSkills`).

## Objetivo

Trocar a lista de linhas + painel de 12 linhas de texto por:

- **Esquerda:** grade de cards (ícone 56, nome, selo e pips de rank), agrupada por faixa de nível ("NÍVEL 1", "NÍVEL 10"...), com filtros (Todas / Ativas / Passivas / Buffs), busca e "Só aprendíveis".
- **Direita:** detalhe com ícone 72, chips (tipo · alvo · elemento · tipo de dano), rank em pips, tiles de stats, descrição, efeitos, escala, chips de propriedades, comparação "atual → próximo rank" (★ no marco) e o botão de ação com custo e nível exigido.

O modo novo só liga quando o WBP tem `Panel_SkillGrid`. Sem ele, o livro funciona como antes (lista `Skills_VBox`).

## Dados / Manager

Nada novo. Os campos usados já vêm de `get_available_skills`: `SkillType`, `TargetType`, `Element`, `ElementColor`, `DamageType`, `RequiredLevel`, `CurrentRank`/`MaxRank`, `bCanLearn`/`bCanUpgrade`, `Next*` (preview do próximo rank) e os stats. A tecla do card vem de `GI->SkillbarSlots` (`Keybind`, ou número do slot).

## 0) Pré-requisitos

- Recompilar o editor (headers novos: `UmbraSkillBookWidget.h`, `UmbraSkillBookEntryWidget.h` e `UI/SkillBook/UmbraSkillBookLayout.h`).
- `WBP_SkillBook` com Parent Class `UmbraSkillBookWidget` (já é).

## 1) Designer — WBP_SkillBookCard (novo)

### 1.1 Hierarquia

```
WBP_SkillBookCard  (Parent Class: UmbraSkillBookEntryWidget)
└─ SizeBox (Width 92, Height 112)
   └─ Border_CardFrame            (Border — moldura pintada pelo C++)
      └─ BTN_SkillSelect          (Button — Padding 4)
         └─ Overlay
            ├─ VerticalBox (HAlign Center)
            │  ├─ Skill_Icon      (Image 56×56, HAlign Center)
            │  ├─ Skill_Name_Text (TextBlock, auto-wrap, Center)
            │  └─ Panel_RankPips  (HorizontalBox, HAlign Center)
            ├─ Text_Hotkey        (TextBlock — Overlay slot: Top/Left)
            └─ Text_CardBadge     (TextBlock — Overlay slot: Top/Right)
```

### 1.2 Criar o widget

1. **Content Browser** → `/Game/Widgets/UI/Skills/` → botão direito → **User Interface → Widget Blueprint** → parent `UmbraSkillBookEntryWidget` → nome `WBP_SkillBookCard`.
2. Montar a hierarquia acima com os **nomes exatos** (todos `BindWidgetOptional`).
3. Não criar nada no Event Graph. Compilar e salvar.

Se o card não existir, o C++ usa o `WBP_SkillBookEntry` antigo dentro da grade (funciona, mas como linha).

## 2) Designer — WBP_SkillBook

### 2.1 Hierarquia (overhaul)

```
Border_Window (980×620)
└─ VerticalBox
   ├─ Border_TitleBar  → Text_WindowTitle "Livro de Skills" · Title_Class · SkillPoints_Text · Reset_Button(Text_Reset_Button) · Btn_Close
   ├─ Border_Panel_Filters (HorizontalBox)
   │  ├─ Btn_Filter_All     ("Todas")
   │  ├─ Btn_Filter_Active  ("Ativas")
   │  ├─ Btn_Filter_Passive ("Passivas")
   │  ├─ Btn_Filter_Buff    ("Buffs")
   │  ├─ Check_OnlyLearnable + TextBlock "Só aprendíveis"
   │  └─ Input_SkillSearch  (EditableTextBox, Fill)
   └─ HorizontalBox (Fill)
      ├─ Border_Section_Grid (Fill 0,55) → Panel_SkillGrid (ScrollBox)
      └─ Border_Section_Detail (Fill 0,45) → VerticalBox
         ├─ Panel_SkillDetail (ScrollBox, Fill)
         └─ Border_Clear_Actions → Action_Info_1 + Action_Button_1(Text_Action_Button_1)
```

- O painel antigo de 12 linhas: renomear o contêiner para `Panel_SkillLegacyDetail` (o C++ colapsa) ou apagar.
- `Skills_VBox` pode ficar ou sair; com `Panel_SkillGrid` ele não é usado.

**Estado atual (montado via MCP):**
- `Skills_VBox` foi renomeado para `Panel_SkillGrid`, dentro do `Skills_ScrollBox`.
- Acima dele: `HB_SkillFilters`, com `Btn_Filter_*` e os textos `Text_Filter_*`.
- Depois: `HB_SkillSearch`, com `Check_OnlyLearnable`, `Text_OnlyLearnable` e `Input_SkillSearch`.
- No `Detail_VBox_1`: `Panel_SkillDetail` em cima e `Panel_SkillLegacyDetail` (colapsado, com o cabeçalho, a descrição, as linhas de stats, a escala, o rank e as estrelas antigas) logo abaixo; `Action_Info_1` e o botão de ação ficam no fim.
- Janela: 980×620; colunas com Fill 1,2 (grade) e 1,0 (detalhe).
- `WBP_SkillBookCard` criado: tamanho 92×112, com `Border_CardFrame`, `BTN_SkillSelect`, `Overlay_Card`, `VB_CardBody` (`Skill_Icon`, `Skill_Name_Text` e `Panel_RankPips`), `Text_Hotkey` e `Text_CardBadge`.

### 2.2 Binds novos (todos opcionais)

| Nome | Tipo | Função |
|---|---|---|
| `Panel_SkillGrid` | ScrollBox/VerticalBox | Liga o modo novo; recebe cabeçalhos de nível + WrapBox de cards |
| `Panel_SkillDetail` | ScrollBox/VerticalBox | Detalhe montado em C++ |
| `Panel_SkillLegacyDetail` | qualquer | Colapsado quando há `Panel_SkillDetail` |
| `Btn_Filter_All/Active/Passive/Buff` | Button | Filtro (aba ativa em dourado) |
| `Check_OnlyLearnable` | CheckBox | Só skills que dá para aprender/melhorar agora |
| `Input_SkillSearch` | EditableTextBox | Busca por nome, tipo ou elemento |
| `CardClass` (Class Defaults) | — | Padrão `/Game/Widgets/UI/Skills/WBP_SkillBookCard` |

## 3) O que o C++ já faz (não precisa de Graph)

- Agrupa por `RequiredLevel` com cabeçalho "NÍVEL N" (apagado se o jogador ainda não chegou).
- Card: moldura por situação — **dourado** (pode aprender), **verde** (pode melhorar), **dourado fraco** (nível ok, falta ponto), **cinza** + ícone apagado + selo vermelho "Nv N" (bloqueada), "MÁX" (rank máximo). Seleção: contorno Accent 2 px.
- Tecla da barra no canto do card; pips de rank nas aprendidas.
- Arrastar card aprendido (não passivo) para a barra: mesmo drag do entry antigo.
- Detalhe: cabeçalho com ícone emoldurado na cor do elemento, chips, rank, tiles (Poder, Custo, Recarga, Conjuração, Alcance, Área, Duração — só os que se aplicam), descrição formatada, efeitos em verde, "Escala com: FOR 120% · DES 30%", chips (Pode crítico, Exige alvo, Conjura em movimento, PvP %).
- Próximo rank: linhas "atual → próximo" (verde quando melhora), título dourado com ★ no marco, "Custa N pt · requer nível X" em vermelho se o nível não basta.
- Filtros e busca refazem a grade no cliente; o botão de ação, reset e pontos seguem iguais.

## 4) Protocolo

Sem mudança.

## 5) Manager — passo a passo

Nada a fazer. O `element_color` (hex) cadastrado na skill pinta o chip e a moldura do ícone.

## 6) QA (PIE)

| # | Passo | Esperado |
|---|---|---|
| 1 | Abrir o livro (K) com personagem nível baixo | Grade por "NÍVEL N"; skills acima do nível em cinza com "Nv N" |
| 2 | Clicar num card | Contorno dourado; detalhe à direita com chips, tiles e descrição |
| 3 | Filtro **Passivas** / **Buffs** / **Ativas** | Só o tipo escolhido; aba ativa destacada |
| 4 | Marcar **Só aprendíveis** | Só cards com "+" |
| 5 | Digitar parte do nome na busca | Grade filtra ao digitar |
| 6 | Aprender/melhorar uma skill | Pontos caem, pips sobem, detalhe atualiza, seleção mantida |
| 7 | Arrastar card aprendido para a barra | Vai para o slot; card passa a mostrar a tecla |
| 8 | Skill com próximo rank marco | Título "Próximo rank: N ★ marco" em dourado |
| 9 | PIE com 2 players | Livro de cada um independente (estado só local) |

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---|---|---|
| Livro ainda em lista | WBP sem `Panel_SkillGrid` | Renomear o ScrollBox da grade para `Panel_SkillGrid` |
| Cards viraram linhas largas | `WBP_SkillBookCard` não existe ou `CardClass` vazio | Criar o card (§1) ou conferir **Class Defaults → CardClass** |
| Card sem moldura colorida | Falta `Border_CardFrame` | Nome exato no card |
| Detalhe duplicado (antigo + novo) | Painel antigo sem o nome `Panel_SkillLegacyDetail` | Renomear ou apagar |
| Tecla não aparece | Skill não está na barra ou `Text_Hotkey` ausente | Arrastar para a barra; conferir nome |
| Filtros sem destaque | Botões com nome diferente | `Btn_Filter_All/Active/Passive/Buff` |

## 8) Referência de código

- `UmbraEternumUE/Source/UmbraEternumUE/UI/UmbraSkillBookWidget.{h,cpp}` — `PopulateCardGrid`, `BuildDetailPanel`, filtros.
- `UmbraEternumUE/Source/UmbraEternumUE/UI/UmbraSkillBookEntryWidget.{h,cpp}` — `ApplyCardDisplay`, `ApplyCardFrame`, `SetHotkeyLabel`.
- `UmbraEternumUE/Source/UmbraEternumUE/UI/SkillBook/UmbraSkillBookLayout.{h,cpp}` — chips, tiles, pips, cabeçalho de nível, comparação, filtro e tecla.
