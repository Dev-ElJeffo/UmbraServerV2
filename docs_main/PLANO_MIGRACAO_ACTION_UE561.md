# Plano — Migração completa para o combate action (UE 5.6.1)

Origem (2026-12-23): depois do PIE com A0–A3, o usuário definiu o combate action como **o combate do jogo**. Nas palavras dele, "infinitamente mais dinâmico" que o clássico. Este plano lista tudo o que ainda depende do modelo antigo (alvo travado, auto-ataque, golpe instantâneo) e a ordem para migrar.

Base já pronta: `docs_main/PLANO_COMBATE_ACTION_UE561.md` (A0–A3).
- câmera V, cruz e magnetismo;
- golpe por cápsula com compensação de latência;
- estamina, corrida e dash por cargas;
- guarda frontal com parry e quebra;
- HUD `WBP_ActionStatus`.

## 1) O que ainda está no modelo antigo (levantamento de 2026-12-23)

| Área | Como está hoje | Problema no action |
|------|----------------|--------------------|
| **Golpe básico do NPC** | `processNpcBasicAttack` acerta **na hora** quem está no alcance, preso ao alvo | Não dá para ver vindo, esquivar nem aparar no tempo certo |
| **Skill de NPC de alvo** (`aim_mode 0`) | Acerta o alvo onde ele estiver no fim do cast | Sair da área não adianta |
| **Skills de player** | Das 100 skills, **70 usam `aim_mode 0`** (alvo). Entre elas há buffs e curas, que estão certos. No modo action, a skill de dano de alvo único pega o alvo da cruz e acerta sempre | Dano garantido, sem mira |
| **Básico das classes à distância** | A cápsula padrão é uma linha do tamanho do `range_max`: acerta na hora | Precisa virar projétil (o 148 já existe) |
| **Interação** | `UmbraNpcInteractionComponent` acha o NPC mais perto, mas não há aviso na tela. A tecla E aponta para o `IA_Interact` do `Variant_SideScrolling` (sobra do template) | No modo action, o clique virou golpe |
| **Alvo** | Tab, seleção por clique e `WBP_NpcTargetInfo` ainda supõem alvo travado | No action, o "alvo" é o que está na cruz |
| **Auto-ataque / modo clássico** | `UmbraAutoAttackComponent` e o modo sem V continuam vivos | Decidir se o clássico fica como opção ou sai |
| **Bots da arena** | Atacam por alvo, não bloqueiam nem esquivam | No PvP action ficam fáceis demais |
| **Animações** | Faltam guarda, corrida, bloqueio, parry e quebra (fila do plano A) | A pose não muda em jogo |

Já existe e será reaproveitado:
- **Esquiva:** i-frames no dash.
- **Deslocamento:** knockback e puxão (123).
- **Proteção:** `super_armor` nas skills e chefe com `cc_immune`.
- **Golpe:** fases do golpe (`link_ms`/`cancel_ms`).
- **Telegraph:** por tipo (97).
- **NPC:** projétil, investida e salto de mob (E6a).
- **Teste de direção:** `ActionVitals::isFrontal`.

## 2) Fases

A ordem segue o impacto no jogo. Cada fase tem SQL, zone, Manager, UE e guia próprios (checklist do CLAUDE.md §3), com tudo ajustável no Manager.

| Fase | Conteúdo | Camadas | Protocolo |
|------|----------|---------|-----------|
| **A4** | Interação por tecla (F) com aviso no HUD | UE + guia | nenhum |
| **A5** | NPCs legíveis: preparação do golpe, acerto por cápsula no impacto, golpe imbloqueável | SQL, zone, PHP, Manager, UE | 167 (aviso de golpe) |
| **A6** | Posicionamento: bônus pelas costas e pelos flancos, por classe | SQL, zone, PHP, Manager, UE | campo no fim do 99/93 |
| **A7** | Derrubada, cambaleio e equilíbrio (poise) | SQL, zone, PHP, Manager, UE, anim | CC novo no 118, ou 168 |
| **A8** | Defesa expandida: guarda frontal por skill, esquiva perfeita, i-frames por skill | SQL, zone, PHP, Manager, UE | campos no fim do 165/166 |
| **A9** | Skills de player 100% action: revisão das 70 skills de alvo e básico à distância como projétil | SQL (dados), zone, Manager, UE | 148 (já existe) |
| **A10** | Mecânicas por classe: golpe carregado, contra-ataque, canalização mirada... | a desenhar | a definir |
| **A11** | Alvo e HUD action: trava suave, alvo da cruz no painel, indicador de dano por direção, marcador de acerto | UE (+ zone se a trava for usada nas skills) | nenhum |
| **A12** | PvP, duelo, arena e bots no action: bots bloqueiam, esquivam e mexem com o perfil | zone, Manager | nenhum |
| **A13** | Fim do clássico: o action vira o padrão, e o V passa a ser só a câmera (ou o clássico sai) | UE, opções, guia | nenhum |
| **Anim** | Fila do Blender, contínua, por classe (§4) | Blender, UE | — |

Sequência recomendada: **A4 → A5 → A6 → A7 → A8 → A9 → A12 → A10 → A11 → A13**, com as animações em paralelo. A5 vem antes porque, sem golpe de NPC legível, a guarda e o parry ficam na sorte.

### A4 — Interação por tecla (código feito em 2026-12-23, commitado em 8fdac46 / UE 7ffe7d7; guia `GUIA_INTERACAO_NPC_UE561.md`)

O E saiu do `IMC_Default` por decisão do usuário: só o F interage.

- **Tecla:** F (`BindKey` no `PlayerController`, como o Alt e o RMB). Funciona nos dois modos e ignora a tecla com janela aberta ou chat digitando.
- **Aviso:** widget `UUmbraInteractPromptWidget` dentro do `WBP_PlayerHUD`. Ele mostra `[F] <verbo> — <nome do NPC>`:
  - "Comércio" para quem vende;
  - "Conversar" para quem tem quest;
  - "Entrar" para portal;
  - "Arena" para o Mestre da Arena.
  O widget escuta o `OnFocusedNpcChanged`, que já existe.
- **Ao apertar:** chama o `OpenNpcDialog`, que já existe. A janela abre pelo `UmbraUI::ShowWindow` e a câmera de ação já solta o cursor sozinha (`IsAnyUiOpen`). Fechar a janela devolve a cruz.
- **Mais tarde (A4b):** a mesma tecla serve para pegar loot do corpo, coletar recurso e usar objetos (baú, alavanca). O componente passa a aceitar "interagíveis" que não são NPC.

### A5 — NPCs legíveis (código feito em 2026-12-23, commitado em 8fdac46 / UE 7ffe7d7; guia `GUIA_NPC_LEGIVEL_UE561.md`)

**Como ficou:**
- Os ajustes ficaram no **Perfil de IA** do mob, e não no template. Assim o SELECT posicional não muda.
- O golpe acerta só o alvo do mob, não todos os que estão no arco.
- A skill instantânea de alvo ganha a preparação (ligado por padrão).
- O aviso é um "!" sobre a cabeça do NPC, montado em C++ no widget dele, sem WBP.
- Os combos de chefe ficam para depois.

**Plano original:**

- **Golpe básico do NPC em 2 tempos:**
  1. A zone decide o golpe e manda o aviso (167: `npcId`, tipo, tempo até o impacto, flags `imbloqueável`/`inaparável`). O cliente toca a animação e mostra o brilho de aviso (vermelho = imbloqueável).
  2. No impacto (`basic_windup_ms` do template), a zone testa um arco ou cápsula na frente do NPC contra a posição dos players. O teste é **sem compensação de latência**, porque o player vê a própria posição na hora; uma folga ajustável cobre o atraso.
  Quem saiu, esquivou (i-frames) ou aparou não toma o golpe.
- **Skill de NPC de alvo:** no fim do cast, acerta se o alvo ainda estiver no alcance e no arco. A forma vem de `npc_skills` (já existe para as skills com forma).
- **Parry e guarda:** passam a usar o momento real do impacto, então a janela de parry fica justa.
- **Manager** (Templates de NPC): preparação do golpe (ms), alcance e arco do golpe, chance de golpe imbloqueável. Nas skills de NPC: flag imbloqueável e flag inaparável.
- **Chefes:** combos de 2 a 3 golpes com ritmo, usando as fases que a E6b já tem.

### A6 — Posicionamento (costas e flancos) (código feito em 2026-12-23, commitado em 8fdac46 / UE 7ffe7d7; guia `GUIA_POSICIONAMENTO_UE561.md`)

**Como ficou:**
- O bônus fica na própria tabela `classes` (Manager → Classes), e os cones nas Fórmulas.
- Costas protegidas é uma opção do perfil de IA.
- Pedidos do usuário durante a fase:
  - toast **BACK ATTACK!** e um aviso de **PARRY!**/**APARADO!**;
  - **EVADE!** no desvio real (92 reason 8), com o "Errou" só para o erro dos status;
  - o escudo da guarda sobre a cabeça (`IMG_GuardState` no nameplate), saindo do HUD.
- O SQL foi rodado com os valores iniciais da tabela abaixo.

**Plano original:**

- **Zona do golpe:** a zone calcula o ângulo entre a frente do alvo e o atacante, usando a posição do momento do golpe com a compensação de latência e o mesmo `isFrontal`. O resultado é **frente**, **flanco** ou **costas**.
- **Ajustes por classe** (Manager → Classes, ou Fórmulas de combate): multiplicador e bônus de crítico pelas costas e pelos flancos, mais o ângulo das costas. Exemplo: Assassin 1,5× e +20% de crítico pelas costas; as outras classes 1,1×.
- **Skills:** condição `from_behind` no `effects_json`, para efeito extra só pelas costas (por exemplo, sangramento do Assassin).
- **NPC:** chefe com "costas protegidas" (flag) não recebe o bônus.
- **Cliente:** o texto flutuante mostra "Costas!" (flag num campo no fim do evento de dano).

### A7 — Derrubada, cambaleio e equilíbrio (código feito em 2026-12-23, commitado em 8fdac46 / UE 7ffe7d7; guia `GUIA_EQUILIBRIO_UE561.md`)

- **Decisões do usuário:** liga/desliga no PvP (ligado por padrão); equilíbrio do mob no Perfil de IA; ícones de super armor e de i-frames sobre a cabeça (como o escudo da guarda), sem texto nos i-frames; cápsulas de depuração para mob e skills.

- **Equilíbrio (poise):** valor por classe e por NPC. Cada golpe tira equilíbrio (`poise_damage` por skill e no básico). Zerado:
  - **cambaleio** curto (interrompe o golpe ou o cast);
  - golpe pesado com flag derrubada causa **derrubada**: no chão por N ms, levantar com i-frames, e acertos no chão com dano reduzido.
- **Proteção:** `super_armor` e chefes imunes ignoram.
- **Protocolo:** CC novo (bit no 118) com a animação `knockdown`/`getup`/`stagger` do `anim_set_json`. Se o 118 não comportar, usar o 168.
- **Manager:** equilíbrio por classe e template, recuperação, duração da derrubada e i-frames ao levantar.

### A8 — Defesa expandida (código feito em 2026-12-24, commitado em 8fdac46 / UE 7ffe7d7; guia `GUIA_DEFESA_EXPANDIDA_UE561.md`)

- **Como ficou:** colunas próprias nas skills (`frontal_guard_ms`/`frontal_guard_pct`, `iframe_start_ms`/`iframe_end_ms`) em vez de efeito no `effects_json`, no mesmo padrão de `super_armor` e `poise_damage`.
- **Esquiva perfeita:** devolve estamina e soma crítico ao próximo golpe (contra-ataque), configurável nas Fórmulas.
- **Protocolo:** 166 com os eventos 7 e 8 e `[durationMs:u16]` no fim.
- **Pendente:** clipe `perfect_dodge` (fila do Blender); hoje sai o dash normal com o rótulo.


- **Guarda frontal por skill:** efeito `frontal_guard` no `effects_json` (por N s, reduz X% do dano que vem de frente, sem segurar RMB; por exemplo, o escudo do Templar). Usa o mesmo `resolveIncoming`.
- **Esquiva perfeita:** um golpe que cai dentro dos i-frames do dash, nos primeiros N ms, devolve estamina e dá um buff curto (crítico ou velocidade). O 166 ganha o evento "esquiva perfeita".
- **I-frames por skill:** `iframe_start_ms`/`iframe_end_ms` nas skills (rolamento, salto).
- **Guarda já é frontal:** o ângulo está no Manager (`block_angle_deg`, padrão 120°). Golpe pelas costas passa a guarda e, com a A6, ainda leva bônus.

### A9 — Skills de player 100% action (código feito em 2026-12-24, sem commit; guia `GUIA_SKILLS_ACTION_UE561.md`; SQL rodado)

**Levantamento (2026-12-24):** das 70 skills com `aim_mode 0`, 39 são do próprio corpo, de área ou de grupo e ficam como estão. As que importam são as 6 de ataque básico, as 16 de inimigo único (3 delas reativas) e as 9 de aliado único.

**Limite hoje:** toda forma (cone, linha, círculo, projétil que atravessa) acerta até **10** inimigos (`kMaxAreaTargets`, fixo no código). Converter um golpe de alvo único para cone o transforma em golpe em área. Por isso a proposta cria `skills.max_targets` (0 = padrão 10; 1 = só o primeiro acertado), editável no Manager.

#### A9.1 — Ataques básicos

| ID | Classe | Skill | Hoje | Proposta |
|----|--------|-------|------|----------|
| 91 | Barbarian | Ataque Básico | cápsula (A1) | Fica |
| 92 | Templar | Ataque Básico | cápsula | Fica |
| 95 | Assassin | Ataque Básico | cápsula | Fica |
| 96 | Martial | Ataque Básico | cápsula | Fica |
| 93 | DarkMage | Ataque Básico (1100) | linha que acerta na hora | **PROJÉTIL** 1100, largura 100, 2200 cm/s |
| 94 | Alchemist | Ataque Básico (800) | linha que acerta na hora | **PROJÉTIL** 800, largura 100, 2000 cm/s |

#### A9.2 — Inimigo único (o que muda de verdade)

| ID | Classe | Skill | Alcance / cast | Efeitos | Proposta | Alvos |
|----|--------|-------|----------------|---------|----------|-------|
| 1 | Barbarian | Golpe da Ruína | 320 / 500 ms | dano + buff | **CONE** 320, 70° | 1 |
| 10 | Barbarian | Retaliação Primitiva | reação | dano | Fica (responde a quem bateu) | — |
| 55 | Templar | Marca do Juramento | 800 / 600 ms | debuff + DOT | **PROJÉTIL** 800, largura 120, 2200 | 1 |
| 17 | DarkMage | Marca Dimensional | 1500 / 600 ms | debuff | **PROJÉTIL** 1500, largura 100, 2400 | 1 |
| 20 | DarkMage | Selo de Ruptura | 1200 / 700 ms | DOT | **PROJÉTIL** 1200, largura 100, 2200 | 1 |
| 24 | DarkMage | Dreno Carmesim | 1000 / 500 ms | dano + roubo de vida | **PROJÉTIL** 1000, largura 120, 2000 | 1 |
| 26 | DarkMage | Torção da Realidade | 1200 / 500 ms | debuff + lentidão | **CÍRCULO NO CHÃO** 1200, raio 250 | 3 |
| 28 | DarkMage | Colapso Arcano | 1500 / 1500 ms | dano + buff | **CÍRCULO NO CHÃO** 1500, raio 250 (o cast longo vira aviso) | 1 |
| 79 | Assassin | Ataque Duplo | 290 / 300 ms | 2× dano | **CONE** 290, 60° | 1 |
| 81 | Assassin | Sangramento Profundo | 290 / 500 ms | DOT | **CONE** 290, 60° | 1 |
| 86 | Assassin | Execução | 290 / 600 ms | dano + execução | **CONE** 290, 45° | 1 |
| 90 | Assassin | Assassinato Perfeito (ult) | 290 / 500 ms | dano | **INVESTIDA** 600, largura 120, 2400 | 1 |
| 31 | Martial | Corte Técnico | 310 / 400 ms | dano + buff | **CONE** 310, 70° | 1 |
| 42 | Martial | Execução Marcial | 310 / 800 ms | dano + execução + roubo de vida | **LINHA** 400 × 150 (estocada) | 1 |
| 38 | Martial | Ripostar | reação | dano | Fica | — |
| 27 | DarkMage | Passo Entre Fendas | próprio corpo | teleporte | Fica, **ou** teleporte na direção da mira (código novo) | — |

Alternativas para decidir: 20/24 podem ser **LINHA** (feixe) em vez de projétil; 26 pode ser projétil de alvo único; 90 pode ser cone em vez de investida.

#### A9.3 — Aliado único (ficam de alvo, regra nova no action)

54 Oração de Campo, 57 Interposição (Templar) e 62 Elixir Ofensivo, 64 Elixir Defensivo, 68 Revestimento Protetor, 69 Estimulante de Combate, 70 Neutralizador, 71 Ampola de Estabilização, 72 Catalisador de Mana (Alchemist).

Proposta: no modo action, vai no **aliado que está na cruz**; sem aliado na cruz, vai **no próprio caster**. Sem mira, porque cura e buff errando não acrescentam nada.

#### A9.4 — Código necessário (além dos dados)

| Item | Camadas |
|------|---------|
| `skills.max_targets` (0 = 10; 1 = só o primeiro) aplicado em todas as formas | SQL, zone, PHP, Manager |
| Básico à distância por projétil (o básico com `aim_mode 6` dispara pelo 148 em vez da linha) | zone, UE |
| Skill de aliado no action: aliado da cruz ou o próprio caster | UE |
| (Se escolhido) teleporte na direção da mira para a 27 | zone, UE |
| Dash cancela o cast nas janelas `cancel_ms` | já existe |

Depois da escolha do usuário: um SQL de dados (`set_action_a9_skills.sql`, idempotente) aplica as formas e os limites, e as skills seguem editáveis no Manager.

#### A9 (resumo original)

- **Revisão das 70 skills `aim_mode 0`:** classificar cada uma em:
  - buff, cura ou próprio corpo: fica;
  - dano de alvo único: vira PROJÉTIL, CONE, LINHA ou "alvo da cruz com cápsula de confirmação";
  - controle de alvo: projétil ou cone.
  A lista sai numa tabela neste plano para o usuário decidir classe por classe. O dado muda no Manager; o código só cobre o modo novo, se precisar.
- **Básico à distância:** DarkMage e Alchemist (e quem mais tiver `range_max` alto) passam a disparar projétil pelo 148, com velocidade e raio no Manager. O melee continua por cápsula.
- **Cancelamento:** o dash cancela o cast nas janelas `cancel_ms`, que já existem.

### A10 — Mecânicas por classe (desenho com o usuário)

**Barbarian feita em 2026-12-24 (sem commit, falta compilar o UE; guia `GUIA_BARBARIAN_CARGA_FURIA_UE561.md`; SQL `add_action_charge_fury.sql` rodado):**
- golpe carregado: segurar o LMB > 0,35 s e soltar; carga medida no relógio da zone; valores no Manager → Skills (básico);
- fúria por classe no Manager → Classes (ganho ao bloquear, no parry e ao apanhar; dano extra; a carga cheia consome).
- Sem opcode novo: 164 kind 2, 98 flag 0x02, trailing no 99/165, eventos 9/10 no 166.
- **Carga em todas as classes (2026-12-24, sem commit; SQL `add_action_charge_all_classes.sql` rodado):** segurar o LMB só carrega (nenhum básico sai), e o toque sai na soltura (antes de 0,35 s). Classe sem carga continua golpeando no aperto, um golpe por aperto. O básico à distância carregado leva o bônus no projétil.
- **Templar e Martial (2026-12-24, sem commit; SQL `add_action_class_guard.sql` rodado; guia `GUIA_GUARDA_CLASSE_UE561.md`):** guarda e parry por classe no Manager → Classes. Templar anda a 80% com a guarda, bloqueia +15 e tem contra-golpe (+50% de crítico por 1,5 s). Martial tem parry +60 ms, contra-golpe +25% e o próximo básico pula para a última etapa do combo. 166 evento 11 = contra-golpe armado.
- **Assassin (2026-12-24, sem commit; SQL `add_action_class_ambush.sql` rodado; mesmo guia):** esquiva perfeita +80 ms e emboscada (atacar quebrando a furtividade = 1,5 s de crítico garantido e +50% pelas costas).
- **Correção do login (2026-12-24):** o HUD trocava o modo de entrada e deixava o cursor visível no primeiro login (o Alt não voltava à cruz). Agora o HUD usa o modo do controller, o Alt destrava cursor sem janela e o controller firma a cruz nos primeiros segundos depois do possess.
- **Alchemist (2026-12-24, sem commit; SQL `add_action_alchemist_lob.sql` rodado; guia `GUIA_ALCHEMIST_ARREMESSO_UE561.md`):** aim_mode **8 = arremesso em arco**. O frasco voa em parábola até o ponto e a skill só resolve no pouso (bombas 65/66/73 em círculo; poções 63/67 curam no círculo do pouso, não mais no caster). Trailing do 148 `[arcApexUu:u16][targetZ:f32]`; o impacto (`hit_vfx_path`) nasce no pouso.
- **Correção da tela de morte (2026-12-24):** a cruz do modo action escondia o cursor por cima da tela de renascer. A tela agora registra-se no controller (`SetCursorScreen`) e conta como UI aberta.
- **DarkMage (2026-12-24, sem commit; SQL `add_skills_channel_beam.sql` rodado; guia `GUIA_DARKMAGE_FEIXE_UE561.md`):** aim_mode **9 = feixe canalizado** e **opcode 169** ChannelBeam (cliente: mira/parar; zone: início/giro/fim). Dreno Carmesim (24): 2,5 s, acerto a cada 250 ms (poder dividido), até 3 alvos, giro 360°/s, anda a 40%. Corta com outra skill, básico, dash, guarda, CC ou morte. Colunas `skills.channel_*` no Manager. Falta o Niagara `NS_DMage_Drain_Beam` (parâmetros `User.BeamStart/BeamEnd/BeamWidth`).
- **A10 completa nas 6 classes.** Próximo: teste do usuário e depois o repasse das animações por classe (§4.2).

Tabela decidida pelo usuário ("como está"):

| Classe | Mecânica |
|--------|----------|
| Barbarian | Golpe carregado (segurar o LMB) e fúria ao bloquear |
| Templar | Escudo com guarda frontal móvel e contra-golpe após parry |
| Assassin | Costas (A6), esquiva perfeita mais longa e furtividade que garante crítico pelas costas |
| Martial | Parry gera combo e o contra-ataque pula etapas |
| DarkMage | Canalização mirada (feixe que segue a cruz) |
| Alchemist | Arremesso com arco (granada) e poções em área |

### A11a — Barras sobre a cabeça (código feito em 2026-12-23, commitado em 8fdac46 / UE 7ffe7d7; guia `GUIA_BARRAS_CABECA_UE561.md`)

- Painel único sobre NPCs atacáveis e players: nome/nível (NPC), HP com rastro, MP, buffs, debuffs e conjuração. Só cliente (87/97/104).
- Decisões do usuário: aparece em combate, ferido, no grupo ou na mira; some 4 s depois; até 25 m; HP vermelho/verde/amarelo; 6 + 6 ícones; opção "minhas barras" desligada.
- O cone no chão do golpe **básico** de mob poluía com vários mobs: agora, por padrão, só golpe perigoso (skill, imbloqueável, inaparável) mostra o cone. Opção "Área do golpe inimigo" (Nunca / Só perigosos / Sempre).

### A11 — Alvo e HUD (código feito em 2026-12-24, sem commit, falta compilar o UE; guia `GUIA_ALVO_HUD_ACTION_UE561.md`)

- **Trava suave opcional** (botão do meio): a câmera acompanha o alvo, e o magnetismo prioriza ele.
- **Painel de alvo:** o `WBP_NpcTargetInfo` segue o alvo da cruz (último acertado ou mirado).
- **Indicador de dano por direção** (seta na borda da tela) e **marcador de acerto** na cruz.
- **Tab:** passa a trocar o alvo da trava.

### A12 — PvP e bots (código feito em 2026-12-24, sem commit; guia `GUIA_BOTS_ACTION_UE561.md`; SQL `add_arena_bot_guard.sql` rodado)

- **Regras:** duelo e arena usam a guarda, o parry e as costas sem mudança, porque a zone já é a autoridade.
- **Bots:**
  - golpe por cápsula (`resolveActionBasicHit` com a direção do bot);
  - erguer a guarda quando o inimigo prepara o golpe;
  - dash para esquivar.
  Chances e reação no perfil do bot (Manager → Bots).

### A13 — Fim do modo clássico (código feito em 2026-12-24, sem commit, falta compilar o UE; guia `GUIA_FIM_CLASSICO_UE561.md`)

Decisão do usuário: **(b) o clássico sai.**
- Câmera de ação sempre; o V não alterna mais; o auto-ataque foi apagado (`UmbraAutoAttackComponent`).
- Tab sem trava trava o alvo da cruz; com trava, troca.
- A zone converte todo básico de player para action.

## 3) Decisões para o usuário

| Tema | Pergunta |
|------|----------|
| A4 | Manter também o E, ou deixar só o F (e retirar o mapeamento do E, que aponta para o `Variant_SideScrolling`)? |
| A5 | Sem compensação de latência na defesa: aceito? É o padrão de jogos action, porque o defensor vê a própria posição |
| A6 | Valores iniciais do bônus pelas costas por classe |
| A7 | Derrubada também no PvP, ou só no PvE? |
| A9 | Tabela classe a classe das skills de alvo |
| A10 | Quais mecânicas por classe |
| A13 | Opção (a) ou (b) |

## 4) Animações novas (fila do Blender, por classe)

Além da fila do plano A (`guard_idle`, `guard_walk`, `sprint`, `guard_block`, `parry`, `guard_break`):

| Clipe | Chave | Fase |
|-------|-------|------|
| Cambaleio (≤ 0,6 s) | `stagger` | A7 |
| Derrubada (queda + chão) | `knockdown` | A7 |
| Levantar | `getup` | A7 |
| Esquiva perfeita (variação do dash) | `perfect_dodge` | A8 |
| Golpe carregado (preparar e soltar) | `charge_hold` / `charge_release` | A10 |
| Preparação do golpe de mob, por esqueleto | `windup` (no conjunto do NPC) | A5 |

### 4.1 Golpe carregado de cada classe (A10, código pronto e esperando os clipes)

O código já carrega as duas chaves do `anim_set_json` de cada classe (Manager → Classes). Sem os clipes, a carga funciona sem pose, e a soltura usa o básico normal.

Regras para todas:
- `charge_hold`: **loop**, 24–36 quadros a 30 fps. Pélvis parada (o personagem anda devagar com ele, montage no `DefaultSlot`); tronco tensionado e respiração no loop.
- `charge_release`: **sem loop**, 18–24 quadros. Marca `UmbraContact` no impacto (o servidor usa o `hitWindow` do básico); recuperação curta.
- O básico tem várias variações (A/B e combo); a soltura é **uma** só, mais pesada que todas elas.

| Classe | `charge_hold` (preparar e segurar) | `charge_release` (soltar) |
|--------|------------------------------------|---------------------------|
| Barbarian | Machado recuado acima do ombro, peso no pé de trás | Golpe de cima para baixo, de duas mãos, com o peso indo à frente |
| Templar | Escudo à frente, espada recuada na altura do quadril, ombro baixo | Investida curta: pancada de escudo seguida de estocada (um só golpe, contato na estocada) |
| Assassin | Agachada, adagas cruzadas junto ao peito, calcanhar levantado | Bote para a frente com as duas adagas em X (contato no cruzamento) |
| Martial | Base larga, punho direito recuado na cintura, mão esquerda medindo a distância | Direto explosivo com rotação do quadril (contato no punho esticado) |
| DarkMage | Foice na guarda, mão esquerda aberta à frente juntando energia, tremor leve | Empurrão com a palma (o projétil sai da mão esquerda, como o básico) |
| Alchemist | Frasco recuado atrás da cabeça, braço armado, peso no pé de trás | Arremesso por cima do ombro (o projétil sai da mão no quadro do contato) |

DarkMage, feixe (aim_mode 9): clipe `channel_hold` em loop (mão esquerda estendida soltando o feixe, foice recuada), 24–36 quadros.

Alchemist, arremesso de skill (aim_mode 8): por enquanto usa o `cast_anim_path` de cada skill. No repasse, um clipe `lob_throw` (arremesso por cima do ombro, frasco sai da mão no contato, 18–24 quadros) para as bombas e as poções.

Fila: entra no mesmo lote das próximas classes da A10. Cada mecânica de classe que pedir clipe acrescenta aqui.

### 4.2 Depois da migração: animações próprias por classe

Decisão do usuário (2026-12-24): quando **toda** a migração action terminar (A10 nas 6 classes e A13 testada), voltar às animações de **todas as classes**:
- trocar os clipes compartilhados `A_Shared_F_*` por versões específicas de cada classe (guarda parada/andando, bloqueio, parry, quebra de guarda, aparado, corrida, cambaleio, derrubada, levantar, esquiva perfeita);
- fazer os clipes das mecânicas de cada classe (carga da Barbarian e os da tabela da A10);
- revisar o básico e as skills de cada classe no mesmo passe (ver o repasse em `docs_main/ANIMACOES_SKILLS_POR_CLASSE.md`).

## 5) Protocolo previsto

Último opcode em uso: **168** (`PoiseState`). O próximo livre é 169. A A9 não precisa de opcode novo.

| Opcode | Fase | Uso |
|--------|------|-----|
| 167 | A5 | Zone → AOI: aviso de golpe de NPC `[npcId u32][kind u8][impactMs u16][flags u8]` |
| 168 | A7 | Só se o 118 não comportar a derrubada |
| Fim do 99/93 | A6 | Flag de posição (frente/flanco/costas) |
| Fim do 165/166 | A8 | Evento de esquiva perfeita; estado de guarda frontal por skill |
