# GUIA — Barras sobre a cabeça e área do golpe inimigo (UE 5.6.1)

Fase **A11a** do [PLANO_MIGRACAO_ACTION_UE561.md](PLANO_MIGRACAO_ACTION_UE561.md). Só cliente: sem SQL, sem opcode novo e sem Manager.

## Objetivo

No combate action, o estado de cada personagem fica sobre a cabeça dele, sem depender de alvo travado:
- nome e nível (NPC);
- HP com **rastro de dano** (a parte perdida fica clara e esvazia com atraso);
- MP (players);
- buffs numa linha e debuffs na de baixo, com contorno vermelho;
- barra de **conjuração** com o nome da skill.

Também muda a **área vermelha no chão do golpe inimigo**: por padrão, o golpe básico comum não desenha mais o cone. Ele continua legível pelo rastro da arma, pelo brilho da janela de parry e pela animação de preparação. O cone fica para o que é perigoso: skill, golpe imbloqueável ou inaparável.

## Dados / Manager

| Dado | De onde vem |
|------|-------------|
| HP/MP de players | Opcode **87** (`PlayerVitalsUpdate`): a zone já manda para quem está perto e para o grupo |
| HP de NPC | Spawn e atualizações do NPC (`AUmbraNpcCharacter::GetCurrentHealth`) |
| Buffs e debuffs | Opcode **104** (caches de player e NPC no GameInstance) |
| Conjuração | Opcode **97** (`CastMs` + nome da skill enviado pela zone). Vale para skill de NPC e de qualquer classe; sem nome no frame, o cliente usa os metadados locais |

Nada para cadastrar no Manager.

## 0) Pré-requisitos

- Compilar o UE com os arquivos da seção 8. Mudaram headers: **reiniciar o editor** (não usar Live Coding).
- Sem o WBP, as barras já aparecem com o layout padrão montado em C++. O WBP serve para ajustar o visual.

## 1) Designer — WBP_OverheadBars (opcional)

### 1.1 Hierarquia

Todos os nomes são opcionais (`BindWidgetOptional`). Se faltar um, aquela parte não aparece.

```
SizeBox (largura 150)
└── VerticalBox
    ├── HorizontalBox (centralizado)
    │   ├── Text_Level      (TextBlock, "Nv 12")
    │   └── Text_Name       (TextBlock)
    └── Box_Bars            (VerticalBox: tudo que some quando o NPC está calmo)
        ├── SizeBox (altura 7)
        │   └── Overlay
        │       ├── PB_HealthTrail  (ProgressBar, embaixo: rastro do dano, com o trilho escuro)
        │       └── PB_Health       (ProgressBar, por cima: fundo transparente)
        ├── SizeBox (altura 4)
        │   └── PB_Mana     (ProgressBar)
        ├── HBX_Buffs       (HorizontalBox, centralizado)
        ├── HBX_Debuffs     (HorizontalBox, centralizado)
        └── Box_Cast        (Overlay)
            ├── SizeBox (altura 12) └── PB_Cast (ProgressBar)
            └── Text_Cast   (TextBlock, centralizado)
```

### 1.2 Criar o widget

1. No Content Browser, em `/Game/UI/HUD/`, clique com o direito → **User Interface → Widget Blueprint**, escolha **UmbraOverheadBarsWidget** como Parent Class e dê o nome `WBP_OverheadBars`.
2. Monte a hierarquia acima com os nomes exatos.
3. Em **PB_Health**, deixe a **Background Image** com Tint alfa 0 (o trilho fica no `PB_HealthTrail`).
4. Opcional, em **Class Defaults**:

| Campo | Padrão | O que faz |
|-------|--------|-----------|
| `IconSize` | 9 | Tamanho dos ícones de buff/debuff |
| `MaxIconsPerRow` | 12 | Máximo de ícones por linha |
| `TrailHoldSec` | 0,45 | Quanto o rastro segura antes de descer |
| `TrailDrainPerSec` | 0,9 | Velocidade com que o rastro desce (fração da barra por segundo) |
| `TrailColor` / `ManaColor` / `CastColor` | — | Cores do rastro, da MP e da conjuração |
| `DebuffBorderColor` | vermelho | Contorno dos debuffs |

5. **Compile** e **Save**. O GameInstance já aponta para `/Game/UI/HUD/WBP_OverheadBars` (campo `OverheadBarsWidgetClass`).

Altura das barras: no **BP do GameInstance → Class Defaults → Umbra|Overhead**, `OverheadBarsHeightNpc` (22) e `OverheadBarsHeightPlayer` (12), em uu acima do topo da cápsula.

### 1.3 Opções (WBP de Configurações)

No WBP das Configurações (Parent `UmbraOptionsWidget`), acrescente:

| Página | Widget | Tipo | O que é |
|--------|--------|------|---------|
| Interface | `Combo_OverheadBars` | ComboBoxString | Barras sobre a cabeça: Desligado / Só em combate ou feridos / Sempre |
| Interface | `Check_OwnOverheadBars` | CheckBox | Mostrar minhas barras |
| Interface | `Slider_OverheadDistance` + `Txt_OverheadDistance` | Slider + TextBlock | Distância máxima (10 a 60 m) |
| Jogabilidade | `Combo_EnemyStrikeArea` | ComboBoxString | Área do golpe inimigo: Nunca / Só golpes perigosos / Sempre |

As opções dos combos são preenchidas pelo C++. Sem esses widgets, valem os padrões da tabela da seção 2.

## 2) O que o C++ já faz (não precisa de Graph)

- `UUmbraOverheadBarsComponent` é criado em runtime em cada NPC atacável e em cada player remoto. No player local, só quando **Mostrar minhas barras** está ligado.
- O componente cria o `UWidgetComponent` (espaço de tela) e lê os dados do GameInstance a ~10 Hz. A barra de conjuração anda a cada quadro.
- **Quando aparece** (modo padrão "Só em combate ou feridos"):
  - **NPC:** a linha do nome aparece sempre (respeita **Nomes de NPC**). As barras aparecem quando o NPC está ferido, selecionado, conjurando ou teve mudança de HP nos últimos 4 s.
  - **Player:** aparece quando está ferido, é do grupo, está conjurando ou teve mudança de HP/MP nos últimos 4 s. O nome continua no nameplate, e as barras sobem sozinhas acima dele (o C++ mede a altura do nameplate na tela).
  - **Sempre:** tudo sempre visível dentro da distância.
- **Distância:** até 25 m (padrão), esmaecendo nos últimos 28%.
- **Cores do HP:** inimigo vermelho, aliado/grupo verde, neutro amarelo. NPC atacável é inimigo; player hostil é o do duelo ou do time adversário na arena.
- Com as barras ligadas, o overhead antigo do NPC esconde nome, nível, HP e buffs. Ficam lá o marcador de missão, o "!" do golpe e o ícone de CC. O nameplate do player esconde a linha de buffs.
- NPC de serviço (não atacável) continua só com o overhead antigo.
- **Área do golpe inimigo** (`EnemyStrikeAreaMode`):
  - 0 = nunca;
  - **1 = só perigosos (padrão):** cone só em skill de NPC e em golpe imbloqueável ou inaparável;
  - 2 = sempre, como antes.

  O brilho da janela de parry e o rastro da arma continuam em todos os golpes.

## 3) Fluxo de nós (só se inevitável)

Nenhum.

## 4) Protocolo

São lidos os opcodes **87**, **97**, **104** e **167**: o `kind` do 167 diz se é golpe básico (0) ou skill (1); o 99 do player hostil conta como básico.

**Campo trailing novo no 97 (`SkillCastBroadcast`):** depois do bloco de fases do golpe vem `[skillName u16 + UTF-8]`, com no máximo **96 bytes** (cortado sem quebrar caractere). Quando há nome, a zone sempre escreve o bloco de forma e o de fases (zeros = sem forma / automático), para que o nome caia na posição certa. Frame antigo sem o campo continua válido: o cliente usa o nome dos metadados locais. **Reiniciar a zone** depois de atualizar o `zone_server.exe`.

## 5) Manager — passo a passo

Não se aplica.

## 6) QA (PIE)

PIE com **2 players**, perto de goblins.

| # | Passo | Esperado |
|---|-------|----------|
| 1 | Chegue perto de um goblin sem atacar | Só o nome e o nível sobre ele, sem barras |
| 2 | Bata no goblin | Barra de HP vermelha aparece; a parte perdida fica clara e esvazia depois de ~0,5 s |
| 3 | Pare de bater e espere o goblin curar | As barras somem 4 s depois de o HP encher |
| 4 | Aplique um debuff no goblin | Ícone na linha de baixo, com contorno vermelho |
| 5 | Player B toma dano | No cliente A aparecem HP e MP sobre o B (amarelo; verde se estiverem em grupo) |
| 6 | Player B usa uma skill com conjuração | Barra laranja sobre o B com o nome da skill (se for da mesma classe) |
| 7 | Players em duelo | HP do oponente vermelho |
| 8 | Opções → Barras: **Sempre** | Barras sempre visíveis até 25 m, esmaecendo perto do limite |
| 9 | Opções → **Mostrar minhas barras** | Barras sobre a própria personagem |
| 10 | Vários goblins atacando | Golpe básico sem cone no chão; o rastro da arma e o brilho de parry continuam |
| 11 | Skill de mob (ex.: Mordrek) | O cone continua no chão |
| 12 | Opções → Área do golpe inimigo: **Sempre** | O básico volta a mostrar o cone |

## 7) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Nenhuma barra aparece | Modo "Desligado" nas Opções ou save antigo com 0 | Opções → Interface → Barras sobre a cabeça |
| Barras só nos NPCs, nunca em players/bots | Build antigo: a limpeza do nameplate escondia o WidgetComponent `OverheadBarsWidget` | Compilar o UE com a correção (o nameplate ignora `OverheadBarsWidget`) |
| Barras em cima do nameplate do player | Nameplate em World Space (o C++ só mede o de Screen) | Deixar o WidgetComponent do nameplate em **Screen**; folga em `NameplateGapPx` (3 px) no componente |
| Player sem barras mesmo ferido | Nenhum 87 dele chegou ainda (fora do alcance da zone) | Chegar mais perto; a zone manda 87 para quem está perto |
| Conjuração sem nome | Zone antiga (sem o nome no 97) ou skill sem `skill_name` no banco | Reiniciar a zone com o build novo; preencher o nome da skill no Manager |
| Nome do NPC some | "Nomes de NPC" desligado e NPC calmo | Ligar nas Opções |

## 8) Referência de código

- `UI/UmbraOverheadBarsWidget.h/.cpp` (novo): widget e layout padrão.
- `Components/UmbraOverheadBarsComponent.h/.cpp` (novo): regras de exibição.
- `Core/UmbraGameInstance.h/.cpp`:
  - `EnsureOverheadBars`, `GetOverheadPlayerVitals`, `GetOverheadCast`, `GetOverheadBuffs`;
  - ganchos no 87, no 97, no registro de players e NPCs;
  - `PresentIncomingStrike(..., bBasicStrike)`.
- `Core/UmbraGameInstanceClientSettings.cpp`, `Core/UmbraClientSettings.h/.cpp`: as 4 opções novas.
- `UI/UmbraOptionsWidget.h/.cpp`: combos, checkbox e slider.
- `UI/UmbraNpcOverheadWidget.cpp`, `UI/UmbraRemoteNameplateWidget.cpp`: escondem o HP e os buffs antigos.
