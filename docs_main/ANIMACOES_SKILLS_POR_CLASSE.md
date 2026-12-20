# Animações por classe — o que cada skill faz (corpo F)

Plano de animação das 6 classes, montado a partir do nome e dos efeitos de cada skill (kits R4, `R4_PROPOSTA_KITS.md`) e dos tempos que estão no banco (`skills.cast_time_ms`, `hit_window_ms`, `range_max`, `area_radius`, consultados em 2026-12-10).

Os 12 clipes compartilhados (pulo, hits, morte e CC) já estão prontos: ver `ANIMACOES_COMPARTILHADAS_F_PROMPTS.md`. O conjunto de estados de cada classe está em `LISTA_ANIMACOES_PERSONAGENS.md` §2.

## Regras

| Item | Regra |
|------|-------|
| fps / export | 30 fps, export a partir do f0 (loops: sem o quadro extra) |
| Frame do efeito | `frame = cast_time_ms × 0,03`. Com cast 0, usa o `hit_window_ms` (300 ms = **f9**) |
| Entrada e saída | Toda skill começa e termina na **guarda de combate** da classe (o blend do slot fecha o resto) |
| Root | In place. O deslocamento real vem do servidor (opcode 123/147); a animação nunca anda sozinha |
| Passivas | Sem animação (só stat no servidor). O campo `cast_anim_path` fica vazio |
| Silhueta | Cada skill precisa ser reconhecível pela silhueta: nada de repetir o ataque básico com outro VFX |
| Técnica | Curvas por parte do corpo (quadril lidera, coluna +1 f, cabeça +2 f, braços seguem os ombros), assimetria e overshoot, como nos compartilhados |
| QA | Pulso ≤ ~65°, folga braço × malha ≥ 1,4 cm, mãos na arma, pés plantados sem deslizar (≤ 1,9 cm), nada abaixo do chão (−2 cm) |
| Nome | `A_<Classe>_F_<Nome>` (sequence) e `AM_<Classe>_F_<Nome>` (montage), em `/Game/Animations/Combat/<Classe>/` |

## Arma de cada classe

| Classe | Arma | Situação |
|--------|------|----------|
| Barbarian | Machado de duas mãos | definida |
| Templar | Espada de uma mão + escudo | **proposta, a confirmar** |
| DarkMage | **Foice de duas mãos** (nas conjurações a foice fica na direita e a esquerda conjura) | definida (2026-12-10) |
| Alchemist | Maça curta na direita + frascos na esquerda (cinto) | usada nas animações (2026-12-20) |
| Assassin | Duas adagas | proposta (sem objeção) |
| Martial | **Cestus** (manoplas de luta nas duas mãos; luta de punhos e chutes) | definida (2026-12-10) |

A arma muda a guarda, a locomoção de combate, sacar/guardar e todos os golpes. Só a Barbarian pode ser animada antes da confirmação.

## Conjunto base de cada classe (além das skills)

| Anim | Frames | Obs. |
|------|--------|------|
| `Idle_Relaxed` | 60, loop | arma guardada |
| `Walk_F/B/L/R` | 32, loop | passada para ~180 cm/s (o ABP ajusta o play rate) |
| `Run_F/B/L/R` | 20, loop | passada para 500 cm/s (`MaxWalkSpeed` do player) |
| `Idle_Combat` | 60, loop | guarda |
| `CombatWalk_F/B/L/R` | 32, loop | com a arma em guarda |
| `CombatRun_F/B/L/R` | 20, loop | com a arma em guarda |
| `DrawWeapon` / `SheatheWeapon` | 30 | troca da arma no `draw_swap_ms` / `sheathe_swap_ms` |
| `BasicAttack_A` / `_B` | 30 | combo alternado, impacto no `hit_window_ms` |

## Movimentação em estado de combate

Tocam quando a arma está em punho (`combat_idle`, `combat_walk.*`, `combat_run.*`). Regras comuns:
- **Ciclos:** 32 f para andar e 20 f para correr, com contato do pé esquerdo no f0 e do direito na metade. O root fica parado e a passada casa com a velocidade (andar ~180 cm/s, correr 500 cm/s); o ABP ajusta o play rate.
- **Direção:** frente, trás, esquerda e direita olhando sempre para frente (strafe). O tronco **não** gira para o lado do passo e a arma fica na guarda, com balanço só de inércia.
- **Pés:** sem cruzar as pernas no strafe (passo lateral "abre e fecha"). Na corrida de costas, passada curta e corpo mais ereto.
- **Camadas:** skills e ataques tocam por cima no tronco, então a perna do ciclo precisa funcionar com qualquer pose de braço.

| Classe | `Idle_Combat` (60 f, loop) | `CombatWalk_F/B/L/R` | `CombatRun_F/B/L/R` |
|--------|----------------------------|----------------------|---------------------|
| Barbarian | Guarda de duas mãos, machado em diagonal à frente, base larga com a esquerda à frente; respiração, troca de peso e machado oscilando num leve 8 | Passos pesados e largos, quadril baixo (−5 cm), ombros balançando com o peso; o machado quase parado na guarda, só a cabeça da lâmina oscila no contato | Corrida curvada, tronco 12° à frente, machado baixo à direita do corpo na diagonal (lâmina para trás), cabo atravessado; passada longa com "quique" forte no contato |
| Templar | Escudo à frente na altura do peito e espada recolhida ao lado, com a ponta para frente; o corpo de lado atrás do escudo | Passos curtos e firmes atrás do escudo, sem tirar o escudo da linha; a espada acompanha baixa | Escudo junto ao ombro esquerdo, espada baixa atrás; trote pesado, cabeça protegida pelo escudo |
| DarkMage | Foice em diagonal à frente com a lâmina alta atrás do ombro direito; tronco ereto, cabeça levemente inclinada, mão esquerda relaxada aberta | Passo deslizante e calmo, pés quase sem quicar; a lâmina oscila devagar como um pêndulo | Foice na mão direita, baixa e arrastando atrás (lâmina para trás), braço esquerdo em equilíbrio; corrida leve, sem muito quique |
| Alchemist | Maça na direita, baixa; mão esquerda perto do cinto de frascos; ombros um pouco curvados, olhar atento | Passo cauteloso, um pouco agachado, a mão esquerda segurando o cinto para os frascos não baterem | Corrida com a maça junto ao peito e a esquerda presa no cinto; passada curta e rápida |
| Assassin | Base baixa e larga, as duas adagas reversas (lâmina para trás) à frente do corpo, tronco inclinado e peso nos dedos dos pés | Passo felino, baixo, quase na ponta dos pés; ombros firmes e cabeça sem balançar | Corrida baixa e inclinada, adagas reversas coladas aos antebraços, braços mais para trás; passada muito leve |
| Martial | Guarda de luta: pé esquerdo à frente, punhos no queixo, cotovelos fechados, saltita de leve nos dedos | Passo de lutador: o pé da frente avança e o de trás acompanha ("arrasta-e-vem"), base sempre aberta, guarda alta | Corrida com a guarda baixa, punhos na altura do peito, cotovelos fechados; passada curta e explosiva |

Sacar e guardar a arma (`DrawWeapon`/`SheatheWeapon`, 30 f) seguem a mesma arma: a troca de malha acontece no `draw_swap_ms` / `sheathe_swap_ms` cadastrado no Manager. O Martial não saca nada: os cestus ficam sempre nas mãos, então o `DrawWeapon` dele é bater os punhos um no outro e subir a guarda, e o `SheatheWeapon` é abrir as mãos e relaxar os ombros.

---

## 1. Barbarian — machado de duas mãos, controle por impacto

**Ordem de refação:**
1. `Idle_Combat` (é a guarda de todas as outras);
2. ataque básico A/B;
3. as 11 skills ativas;
4. sacar/guardar e `Idle_Relaxed`;
5. as 16 de locomoção.

| Skill | Efeito (rank 1) | Anim | Frames / efeito | O que a animação faz |
|-------|-----------------|------|-----------------|----------------------|
| Ataque Básico A/B | 85% | `BasicAttack_A` / `_B` | 30 / **f10** (333 ms) | A: horizontal da direita para a esquerda no peito, com o quadril girando junto. B: volta em diagonal subindo da esquerda baixa para a direita alta. Recuperação rápida para emendar |
| Golpe da Ruína | 180% + double attack em si; stun (r5) | `RuinStrike` | 46 / **f15** (500 ms) | Machadada vertical por cima da cabeça: sobe devagar, "flutua" no topo, despenca com o quadril caindo ~22 cm, e a lâmina raspa o chão. Recupera como quem ergue algo pesado |
| Investida Selvagem | 140% + velocidade +30% em si + interrupt; alcance 700 | `WildCharge` | 30 / **f9** (300 ms) | Arrancada com o ombro: agacha, explode à frente num passo largo (o pé volta ao lugar no fim), ombro esquerdo lidera e o machado sobe num uppercut de baixo para cima. Sem deslocamento no servidor hoje; se virar dash, vira 3 partes (início, loop e golpe) |
| Rugido de Guerra | ATK +20% no grupo (raio 500) | `WarCry` | 54 / **f30** (1000 ms) | "Estandarte": base larga, ergue o machado com as duas mãos acima da cabeça, puxa o ar e ruge com o corpo arqueado e a cabeça para trás; tremor de tensão depois |
| Pisotear | 90% em área (300) + slow −30% + interrupt | `Stomp` | 36 / **f9** (300 ms) | Joelho direito sobe alto com o machado atravessado baixo nas mãos (contrapeso), e o pé desce num pisão seco no f9: o corpo afunda, os ombros caem e o machado treme. Onda de choque no VFX |
| Corte Dilacerante | 130% + DOT 40% 8 s | `RendingCut` | 32 / **f9** (300 ms) | "Carniceira": duas machadadas curtas pelo alto (f9 e f15, a 2ª mais funda) e arrasta a lâmina, rasgando |
| Arremesso de Corrente | 80% + **puxa** 500 uu + slow; alcance 800 | `ChainThrow` | 36 / **f9** (300 ms) | O machado vai para a mão direita, baixo. O braço esquerdo gira e arremessa a corrente por cima (f9). No f12–20 as duas mãos puxam para trás, com o corpo inclinado e os pés firmes (o alvo vem pelo opcode 147). A corrente é VFX |
| Recuperação Instintiva | cura 25% da vida | `InstinctRecovery` | 60 / **f45** (1500 ms) | Apoia a cabeça do machado no chão e curva sobre o cabo; inspiração longa (f15–40) e expiração forte no f45, endireitando a coluna "ignorando a dor" |
| Retaliação Primitiva | reação a crítico recebido: 120% | `PrimalRetaliation` | 30 / **f9** (300 ms) | "Encontrão com o cabo": bloqueia com o cabo no rosto, agacha e empurra o cabo horizontal num passo à frente. Único golpe sem lâmina |
| Frenesi Carmesim | double attack +35%, DEF −20% 12 s | `CrimsonFrenzy` | 45 / **f15** (500 ms) | "Transe": duas pancadas do cabo no próprio peito e cai numa postura curvada e instável, com o machado pendurado baixo e respiração pesada |
| Impacto Esmagador | 150% + esquiva −30% + silêncio 1,5 s | `CrushingImpact` | 48 / **f24** (800 ms) | Salto curto no lugar com o machado acima da cabeça (f8–18) e golpe vertical no chão ajoelhando sobre a perna de trás no f24. Segura 6 f e levanta |
| Avatar da Ruína (ult.) | ATK +40%, velocidade +25%, double attack +30% 20 s | `AvatarRuin` | 75 / **f60** (2000 ms) | Crava a lâmina no chão e curva sobre o cabo; ergue-se devagar com os punhos fechados e os braços abrindo, tremendo; grito no f60 com o peito para cima e arranca o machado de volta à guarda |
| Pele Endurecida, Sangue Quente, Resistência Brutal, Caçada Implacável | passivas | — | — | Sem animação. Hoje Pele Endurecida e Caçada Implacável têm uma anim emprestada no banco: **limpar o `cast_anim_path`** |

### Progresso da Barbarian (atualizado em 2026-12-10)

**Onde parou:** etapas 1 a 3 da ordem de refação concluídas e exportadas. `Idle_Relaxed` também já foi refeita. **Próximo passo:** `DrawWeapon` / `SheatheWeapon` (etapa 4) e depois as 16 de locomoção (etapa 5).

| Situação | Clipes |
|----------|--------|
| **Exportados** (FBX em `Downloads\UmbraAnimExport\`, erro de ida e volta 0,0 cm) | `Idle_Combat`, `Idle_Relaxed`, `BasicAttack_A`, `BasicAttack_B`, `RuinStrike`, `WildCharge`, `WarCry`, `Stomp`, `RendingCut`, `ChainThrow`, `InstinctRecovery`, `PrimalRetaliation`, `CrimsonFrenzy`, `CrushingImpact`, `AvatarRuin` (15) |
| Pendentes no Blender | `DrawWeapon`, `SheatheWeapon` (existe uma v1 antiga no .blend), `Walk_F/B/L/R`, `Run_F/B/L/R`, `CombatWalk_F/B/L/R`, `CombatRun_F/B/L/R` |
| Importados no UE | os 15 em `/Game/Animations/Combat/Barbarian/` (commits `9884cdf` e `7451730` do submódulo) |
| Pendentes no UE | criar as montages `AM_Barb_F_*` e apontar o `cast_anim_path` no Manager |

**Onde está o trabalho:**
- `.blend`: `Downloads\Quinn_Base_to_animate.blend`, com o rig Quinn, `PREVIEW_Axe` na `hand_r` e as versões antigas guardadas como `*_v1` (com fake user).
- Scripts (textos dentro do .blend):
  - `umbra_anim_lib.py`: IK do machado, solver e QA;
  - `umbra_barb_f.py`: um `build_*()` por clipe, todos chamados no `__main__`.
- Export: `export_action_fbx(nome, from_zero)` (skills `True`, loops `False`).

**Adaptações em relação à tabela acima** (o machado fica preso no socket da mão direita):
- `InstinctRecovery`: a cabeça do machado apoia no chão com o cabo inclinado ~60° para a frente e para a direita, e não na vertical, porque na vertical a torção do pulso é impossível.
- `AvatarRuin`: a mão direita segura o cabo cravado o tempo todo e só o braço esquerdo solta e abre. O grito acontece numa base larga com os joelhos flexionados, para a mão direita alcançar o cabo. Para abrir os dois braços, o machado teria que sair do socket no UE.
- `CrushingImpact`: usa `unwrap_r` (opção nova do `solve_arm` na lib) para o antebraço não dar giro de 180° com o machado no alto. A opção fica desligada nos outros clipes.

**Pontos de QA aceitos fora da meta:**
- antebraço a 9–11 cm do eixo do tronco nas poses curvadas sobre o cabo (`InstinctRecovery`, `AvatarRuin`) e com o machado no alto (`CrushingImpact`);
- pulso de 75° num único quadro da subida da `CrushingImpact`;
- folga de malha entre 0,1 e 0,4 cm em alguns quadros de contato (roça, sem atravessar).

---

## 2. Templar — espada e escudo, tanque sagrado (arma a confirmar)

| Skill | Efeito | Anim | Frames / efeito | O que faz |
|-------|--------|------|-----------------|-----------|
| Ataque Básico A/B | — | `BasicAttack_A/_B` | 30 / **f10** (320 ms) | A: corte horizontal com a espada por trás do escudo. B: estocada curta saindo da guarda |
| Golpe Consagrado | 155% + DOT + interrupt | `ConsecratedStrike` | 36 / **f15** (500 ms) | Ergue a espada acima, a lâmina "acende" (VFX no f8) e desce num corte diagonal com o escudo recuando |
| Escudo de Voto | DEF/MDEF +30% 30 s | `VowShield` | 30 / **f12** (400 ms) | Bate a espada no escudo e o planta à frente, com a base firme. O brilho do escudo acende no f12 |
| Desafio | **taunt** em área (400) | `Challenge` | 36 / **f9** (300 ms) | Bate a espada no escudo duas vezes (f5 e f9) e abre os braços chamando, com o peito para frente |
| Luz das Cinzas | 160% em área (600) + MDEF −15% | `AshLight` | 45 / **f24** (800 ms) | Espada ao céu com as duas mãos no pomo, a luz cai num cone à frente no f24 |
| Aura do Guardião | resist. crítico no grupo | `GuardianAura` | 45 / **f30** (1000 ms) | Ajoelha numa perna, crava a espada no chão e segura o pomo com a cabeça baixa; a aura sobe no f30 |
| Passo Guardião | redução de dano 20% (anda conjurando) | `GuardianStep` | 24 / **f9** (300 ms) | Só tronco (pode andar): ergue o escudo à frente e se encolhe atrás dele |
| Julgamento | 200% | `Judgment` | 42 / **f21** (700 ms) | Salta no lugar com a espada em pé e finca a lâmina para baixo à frente no f21 |
| Barreira Rúnica | escudo 400 + 25% | `RunicBarrier` | 42 / **f24** (800 ms) | Traça uma runa no ar com a espada (círculo) e empurra o escudo para frente no f24 |
| Oração de Campo | cura 25% num aliado (250) | `FieldPrayer` | 54 / **f36** (1200 ms) | Mão da espada no peito, escudo baixo, cabeça inclinada; estende a mão para o aliado no f36 |
| Marca do Juramento | ATK/MATK −20% no alvo + DOT | `OathMark` | 36 / **f18** (600 ms) | Aponta a espada para o alvo e a mão do escudo "grava" a marca no ar |
| Interposição | reação: recebe 50% do dano de um aliado | `Interpose` | 24 / **f9** (300 ms) | Passo largo de lado com o escudo erguido para cobrir alguém |
| Chama do Voto | ATK/MATK +30% no grupo (400) | `VowFlame` | 54 / **f30** (1000 ms) | Ergue espada e escudo juntos, cruzados acima da cabeça, e solta com um brado |
| Milagre das Cinzas (ult.) | cura 35% + DEF/MDEF +50% no grupo (700) | `AshMiracle` | 90 / **f75** (2500 ms) | Ajoelha e reza com a espada cravada; levanta devagar com os braços abertos e as mãos para o céu no f75 |
| Resistência Devota, Escudo Inquebrável | passivas | — | — | Sem animação (limpar o `cast_anim_path` emprestado) |

---

## 3. DarkMage — foice de duas mãos, dano e controle à distância

Guarda: foice em diagonal à frente, lâmina alta atrás do ombro direito, com a ponta voltada para o alvo. Nas conjurações a foice passa para a mão direita (baixa, lâmina para trás) e a esquerda conjura.

| Skill | Efeito | Anim | Frames / efeito | O que faz |
|-------|--------|------|-----------------|-----------|
| Ataque Básico A/B | projétil (alcance 900) | `BasicAttack_A/_B` | 30 / **f11** (350 ms) | A: ceifada horizontal que solta uma meia-lua carmesim (o projétil sai da lâmina). B: ceifada de volta, subindo na diagonal |
| Rajada de Névoa Carmesim | 170% (cast 0,8 s) | `CrimsonBurst` | 40 / **f24** (800 ms) | Gira a foice num círculo à frente (a névoa se junta na lâmina) e estoca com a ponta do cabo para o alvo |
| Marca Dimensional | MDEF −25% no alvo | `DimensionalMark` | 36 / **f18** (600 ms) | Foice na direita; a esquerda desenha um símbolo no ar com dois dedos e o "joga" no alvo |
| Correntes Sombrias | 60% + **root** 2 s | `ShadowChains` | 36 / **f9** (300 ms) | Crava a ponta da lâmina no chão à frente e puxa o cabo para trás, como quem arranca correntes do solo sob o alvo |
| Selo de Ruptura | DOT 80% 12 s (anda conjurando) | `RuptureSeal` | 30 / **f21** (700 ms) | Só tronco: foice na direita; a palma esquerda aberta à frente torce num punho fechado |
| Orbe da Corrupção | 145% em área (anda conjurando) | `CorruptionOrb` | 45 / **f36** (1200 ms) | Só tronco: o orbe cresce na mão esquerda e é lançado num arco alto, com a foice recolhida |
| Dreno Carmesim | 120% + lifesteal 40% | `CrimsonDrain` | 36 / **f15** (500 ms) | Engancha o ar com a lâmina à frente e puxa a foice para o próprio peito, arqueando |
| Convergência Rubicina | MATK +30% 12 s | `RubicineConvergence` | 36 / **f18** (600 ms) | Foice na vertical à frente do rosto, com a lâmina no alto; as mãos sobem pelo cabo e o poder converge |
| Torção da Realidade | precisão −25%, silêncio, slow | `RealityTwist` | 33 / **f15** (500 ms) | Gira a foice no ar acima da cabeça (360°) e trava a lâmina apontada para o alvo |
| Passo Entre Fendas | blink 5 m (anda conjurando) | `RiftStep` | 18 / **f6** | Só tronco: recolhe a foice junto ao corpo, encolhe e some (o teleporte é do servidor) |
| Colapso Arcano | 200% (cast 1,5 s) | `ArcaneCollapse` | 60 / **f45** (1500 ms) | Ergue a foice acima da cabeça com as duas mãos e desce a lâmina cravando no chão no f45. A energia colapsa sobre o alvo |
| Onda do Vazio | 90% em área + **knockback** 400 | `VoidWave` | 33 / **f9** (300 ms) | Ceifada de 360° baixa em volta de si (giro do corpo inteiro), empurrando tudo ao redor |
| Abertura do Portal Menor (ult.) | 250% em área (800) | `MinorPortal` | 90 / **f75** (2500 ms) | Levita alguns cm (pélvis sobe, pés soltos), ergue a foice e rasga o ar de cima para baixo com a lâmina; o portal abre no corte, no f75 |
| Eco Arcano, Mente Profunda, Reflexo do Véu | passivas | — | — | Sem animação |

### Progresso da DarkMage (atualizado em 2026-12-11)

**Onde parou:** guarda, `Idle_Relaxed`, `DrawWeapon`, `SheatheWeapon` e básico A/B feitos e exportados. **Próximo passo:** as 13 skills, na ordem da tabela.

| Situação | Clipes |
|----------|--------|
| **Exportados** (FBX em `Downloads\UmbraAnimExport\`, erro de ida e volta 0,0 cm) | `A_DarkMage_F_Idle_Combat` (60 f, loop), `A_DarkMage_F_Idle_Relaxed` (60 f, loop), `A_DarkMage_F_DrawWeapon` (30 f), `A_DarkMage_F_SheatheWeapon` (30 f), `A_DarkMage_F_BasicAttack_A` (30 f, impacto f11), `A_DarkMage_F_BasicAttack_B` (30 f, impacto f11) |
| Pendentes no Blender | as 13 skills, as 16 de locomoção |
| Pendentes no UE | importar os 6 em `/Game/Animations/Combat/DarkMage/`, criar o socket `WeaponBack_DarkMage` e preencher no Manager → Classes → Modo combate; o básico A/B vai como lista no `cast_anim_path` (igual à Barbarian) |

**Básico A/B com uma mão (mudança em relação à tabela):** com as duas mãos no cabo, toda ceifada horizontal põe o antebraço esquerdo cruzando o peito a 12–13 cm do eixo da coluna. Como a frente do tronco do rig fica a 13–17 cm desse eixo, o braço atravessa o corpo. Por isso, no básico a **direita ceifa sozinha** e a esquerda faz a parte "mágica", o que bate com a regra da classe (nas conjurações a esquerda conjura) e com o básico ser um projétil:
- **A** (direita → esquerda): no f6 a foice vai para trás à direita (lâmina a 97°, 147 cm) e a esquerda aponta o alvo; no f11 a lâmina passa à frente (2°, 138 cm) e a esquerda empurra a meia-lua; no f15 termina à esquerda (−43°), com a esquerda aberta para equilibrar.
- **B** (esquerda baixa → direita alta): no f6 a foice desce cruzando para a esquerda (−73°, 86 cm) com a esquerda recolhida; no f11 a lâmina sobe pela frente (5°, 150 cm); no f15 termina alta à direita (55°, 165 cm).
- QA: pulso de no máximo 52° no A (61° num único quadro da mão esquerda) e 49° no B; antebraço a pelo menos 20 cm do eixo; pés sem deslizar. A foice chega a 1,9 cm do corpo em um quadro da volta à guarda do B.
- As skills de duas mãos (Colapso Arcano, Rajada etc.) precisam de poses com as mãos longe do peito (cabo vertical ou acima da cabeça), não de varreduras horizontais.

**Sacar e guardar:**

| Clipe | Troca de socket | Manager | O que faz |
|-------|-----------------|---------|-----------|
| `DrawWeapon` | **f8 = 267 ms** (`draw_swap_ms`) | costas → mão | f0 relaxada; f4–8 o braço abre por fora e a mão pega o cabo atrás das costas, na altura da lombar; f10 puxa a foice com o cabo passando por trás da cabeça; f12–14 a foice fica vertical à direita e a lâmina gira por cima da cabeça até apontar para a frente; f19 desce à frente; f24 overshoot; f30 guarda |
| `SheatheWeapon` | **f13 = 433 ms** (`sheathe_swap_ms`) | mão → costas | O caminho inverso: f6 vertical à direita, f8 giro, f10 por trás da cabeça, f13 encaixa nas costas, f16 o braço abre ao soltar, f30 relaxada |

No quadro da troca, a foice da mão coincide com a das costas (0 cm e 0°). Para ajustar o socket `WeaponBack_DarkMage` (filho do `spine_05`) no `SK_Mannequin`, use o mesmo método da Barbarian (`GUIA_MODO_COMBATE_UE561.md`): preview da foice no `HandGrip_R_DarkMage` e no `WeaponBack_DarkMage`, a anim `DrawWeapon` parada em **0,267 s**, e alinhar o das costas até coincidir com o da mão.

**Nas costas:** a foice fica inclinada (cabo para a esquerda no alto), com a lâmina no alto à esquerda apontando para fora e a ponta de baixo à direita, na altura da coxa (~42 cm do chão). A mão a pega atrás da lombar.

**Pontos de QA aceitos fora da meta:**
- pulso de 72° num único quadro do giro da lâmina (f11 do `DrawWeapon`, f9 do `SheatheWeapon`); o giro direto passava de 85°;
- lâmina a 17,6 cm da cabeça quando passa por cima dela no giro.

**Foice de preview:** `PREVIEW_Scythe` presa à `hand_r` (os `PREVIEW_Axe*` ficam escondidos). Tem cabo de 142 cm, sendo 78 cm abaixo do punho direito e 64 cm acima, e lâmina curva de 72 cm saindo do topo. O fio é côncavo e fica voltado para o cabo. A foice usa a convenção do machado na lib: `grip` = mão direita, `up` = cabo em direção à lâmina e `edge` = para onde a lâmina aponta. A malha final da foice no UE precisa seguir essas medidas, com o pivô no ponto de pegada.

**Foice de teste no UE:** `Downloads\UmbraAnimExport\SM_DarkMage_Scythe_Test.fbx` é a mesma malha da `PREVIEW_Scythe`. O pivô fica na pegada e a malha segue a convenção de `GUIA_MODO_COMBATE_UE561.md` §2.0: +X no cabo em direção à lâmina, Z na face chata e lâmina para −Y no UE. A bounding box vai de X −78 a +64 cm e a lâmina tem 74 cm. Os sockets da classe foram calculados a partir do rig na pose de repouso, já no espaço de osso do UE (Y invertido):

| Socket | Osso | Location (X, Y, Z) | Rotation (Roll, Pitch, Yaw) |
|--------|------|--------------------|-----------------------------|
| `HandGrip_R_DarkMage` | `hand_r` | (−8,04; 2,53; 0,42) | (−81,75; 83,02; −164,61) |
| `WeaponBack_DarkMage` | `spine_05` | (−6,00; −19,73; −3,41) | (−113,18; −18,03; 24,51) |

Os dois sockets foram **criados no `SK_Mannequin` via MCP** (escala 1.0). A conversão foi conferida: o `hand_r` relativo ao `lowerarm_r` no Blender, com Y invertido, dá exatamente o transform do osso no UE, (−26,1; 0; 0) e (P −10,44; Y −3,75; R −72,65). Para outra arma ou classe, a fórmula é a mesma: matriz do objeto relativa ao `bone.matrix_local` na pose de repouso, conjugada por diag(1, −1, 1).

**Guarda:** a foice fica só na direita (`one_hand`), com a pegada em c(18, 24, 118) e o cabo apontando para c(0,2; −0,55; 1). A lâmina sai por cima e por trás do ombro direito, com a ponta para a frente. A mão esquerda fica solta e meio aberta. No QA, o pulso chega a 49°, a foice fica a 4,7 cm do corpo e a 21 cm da cabeça, e os pés não deslizam.

**Script:** `umbra_darkmage_f.py`, texto dentro do .blend, com um `build_*()` por clipe. `qa_action(nome)` mede quadro a quadro o pulso, as folgas (braço, foice × corpo e foice × cabeça) e o deslize dos pés.

---

## 4. Alchemist — maça e frascos, suporte alquímico

| Skill | Efeito | Anim | Frames / efeito | O que faz |
|-------|--------|------|-----------------|-----------|
| Ataque Básico A/B | — | `BasicAttack_A/_B` | 30 / **f10** (340 ms) | A: pancada curta da maça de cima para baixo. B: golpe lateral de volta |
| Frasco Ácido | 120% + DOT (alcance 900) | `AcidFlask` | 30 / **f9** (300 ms) | Pega o frasco no cinto e arremessa por baixo, numa parábola baixa |
| Elixir Ofensivo | buff de STR/INT num aliado | `OffensiveElixir` | 30 / **f15** (500 ms) | Agita o frasco e o lança suave para o aliado (arco alto) |
| Tônico de Campo | cura 20% em área aliada | `FieldTonic` | 33 / **f18** (600 ms) | Destampa o frasco com o polegar e borrifa num arco em volta de si |
| Elixir Defensivo | buff de VIT/DEF num aliado | `DefensiveElixir` | 30 / **f15** (500 ms) | Igual ao Ofensivo, mas com o frasco erguido e girado antes (silhueta diferente) |
| Gás Paralisante | 50% + slow em área (900) | `ParalyzingGas` | 30 / **f9** (300 ms) | Arremesso por cima do ombro, como uma granada |
| Bomba Incendiária | 110% + DOT em área (900) | `FireBomb` | 30 / **f9** (300 ms) | Acende o pavio com a maça (faísca), gira e arremessa por cima com força |
| Névoa Restauradora | cura 18% em área aliada | `RestoringMist` | 45 / **f30** (1000 ms) | Quebra o frasco no chão a seus pés e abre os braços na névoa que sobe |
| Revestimento Protetor | DEF/MDEF +20% num aliado | `ProtectiveCoat` | 33 / **f18** (600 ms) | Despeja o frasco na mão e "pinta" o ar em direção ao aliado |
| Estimulante de Combate | velocidade + double attack num aliado | `CombatStimulant` | 30 / **f15** (500 ms) | Sacode o frasco com força e arremessa direto, rápido |
| Neutralizador | remove 3 debuffs | `Neutralizer` | 24 / **f9** (300 ms) | Estala os dedos sobre o frasco aberto e aponta |
| Ampola de Estabilização | escudo num aliado | `StabilizingAmpoule` | 30 / **f15** (500 ms) | Quebra a ampola entre os dedos à frente do peito |
| Catalisador de Mana | mana num aliado | `ManaCatalyst` | 33 / **f18** (600 ms) | Mistura dois frascos (um em cada mão) e aponta o resultado |
| Bomba Disruptiva | 60% + debuffs + interrupt em área | `DisruptiveBomb` | 36 / **f24** (800 ms) | Prepara a bomba com as duas mãos (encaixa a tampa) e rola pelo chão à frente |
| Protocolo de Sobrevivência (ult.) | cura 30% + DEF/MDEF no grupo | `SurvivalProtocol` | 75 / **f60** (2000 ms) | Abre o cinto e lança três frascos para cima em sequência (f20, f35 e f50); eles estouram juntos no f60 |
| Preparação Antecipada | passiva | — | — | Sem animação |

### Progresso do Alchemist (2026-12-20): completo, 36 de 36

O Alchemist é masculino: as animações foram feitas no rig dele, com o prefixo `A_Alchemist_M_`.

| Situação | O quê |
|----------|-------|
| **Feitos e exportados** (30 fps, erro de ida e volta 0,0 cm) | `Idle_Combat`, `Idle_Relaxed` (60 f, loop); `DrawWeapon`, `SheatheWeapon`, `BasicAttack_A/B` (30 f); as 14 skills da tabela; `Walk_`, `CombatWalk_` (28 f, loop) e `Run_`, `CombatRun_` (18 f, loop) em `F/B/L/R` |
| **Importados no UE** | os 36 em `/Game/Game/Animations/Combat/Alchemist/` (esqueleto `SK_Mannequin`) |
| **Cadastro** | `www/umbra_api/scripts/set_alchemist_animations.sql` (rodado no banco local em 2026-12-20) preenche `anim_set_json`, o básico A/B e o `cast_anim_path` das 14 skills. As chaves compartilhadas (stun, morte, pulo, hits, sockets) não mudam |
| **Falta** | o retargeting do esqueleto (abaixo) e o teste no PIE |

**Troca de socket:** `DrawWeapon` f8 = **267 ms** (`draw_swap_ms`); `SheatheWeapon` f13 = **433 ms** (`sheathe_swap_ms`).

**Velocidade nativa da locomoção:** andar 180 cm/s, correr 500 cm/s. A UE não escala o play rate; fora dessas velocidades o pé desliza um pouco.

**Retargeting do `SK_Mannequin` (vale para todas as classes):** em 2026-12-20 os 275 ossos estavam em *Skeleton*. Assim o UE ignora a descida do quadril e, nos agachamentos, os pés é que sobem (na `RestoringMist`, cerca de 30 cm). Aplicar o passo de retargeting do `GUIA_PIPELINE_PERSONAGENS_UE561.md` §2: `pelvis` em **Animation Scaled**, `root` e os `ik_*` em **Animation**.

**Diferenças em relação à tabela:**
- `ManaCatalyst`: a cabeça da maça serve de pilão sobre o frasco, porque a direita já segura a maça e não sobra mão para um segundo frasco.
- `DisruptiveBomb`: a direita encaixa a tampa ainda segurando a maça; a esquerda segura a bomba e a rola pelo chão.
- `FieldTonic`: o gesto do polegar é discreto; o que se lê é o giro do tronco no arco.
- Os frascos não fazem parte da animação: são props ou VFX na mão esquerda, do f2 até o quadro de soltura.

**QA:** pulso de no máximo 58°, pés plantados sem deslizar nas skills, nada abaixo do chão e salto máximo de 65° por quadro no braço (golpe e arremesso).
Fora da meta: com a maça guardada, a cabeça dela entra até 8 cm no casaco, por causa da posição do socket `WeaponBack_Alchemist` (o casaco é grosso). Para corrigir, afastar o socket alguns cm para trás; o ponto de pegada do `DrawWeapon` se desloca a mesma distância.

**Scripts:** `tools/blender/umbra_anim_alchemist.py` (poses e tempos), `umbra_anim_solver.py` (motor por trilhas com IK, folga do tronco e QA) e `umbra_anim_lib.py` (dedos e exportação). Rodam com o Blender em segundo plano:

```bash
blender.exe -b D:/UmbraArt/anim/alchemist_m/alchemist_anim.blend --python tools/blender/umbra_anim_alchemist.py -- bake+sheet+export [clipes]
```

`sheet` grava as folhas de quadros em `D:/UmbraArt/anim/alchemist_m/qa/` (faixa laranja = quadro do efeito). O motor não depende da classe e serve para o Templar e o Assassin.

---

## 5. Assassin — duas adagas, dano explosivo e furtividade (arma a confirmar)

| Skill | Efeito | Anim | Frames / efeito | O que faz |
|-------|--------|------|-----------------|-----------|
| Ataque Básico A/B | — | `BasicAttack_A/_B` | 24 / **f8** (250 ms) | A: corte cruzado com as duas adagas. B: estocada da direita com giro curto |
| Golpe nas Sombras | 160% + silêncio | `ShadowStrike` | 27 / **f9** (300 ms) | Abaixa e sobe por trás, com a adaga reversa entrando nas costelas, de baixo para cima |
| Passo Invisível | **furtividade** 5 s | `VanishStep` | 21 / **f6** | Agacha, cruza os braços à frente do rosto e se dissolve (o sumiço é do servidor) |
| Lâmina Precisa | 140% + precisão | `PreciseBlade` | 24 / **f8** (250 ms) | Uma estocada reta e longa com a adaga direita, com o corpo todo alinhado |
| Ataque Duplo | 2 × 110% | `DoubleStrike` | 30 / **f9** e f15 (300 ms) | Dois cortes em X, primeiro a esquerda e depois a direita |
| Corte de Tendão | 120% + slow −40% | `HamstringCut` | 30 / **f12** (400 ms) | Abaixa numa base baixa e corta na altura do joelho do alvo, varrendo |
| Sangramento Profundo | DOT 70% 10 s | `DeepBleed` | 30 / **f15** (500 ms) | Crava a adaga e torce o pulso antes de puxar |
| Reflexos Mortais | reação: esquiva 100% por 0,5 s | `DeadlyReflex` | 18 / **f3** | Desvio lateral rápido do tronco com um passo curto e volta à guarda |
| Bomba de Fumaça | silêncio 2 s em área (anda conjurando) | `SmokeBomb` | 21 / **f9** | Só tronco: joga a bomba no chão a seus pés com a mão esquerda |
| Execução | 200% + execute abaixo de 25% | `Execution` | 36 / **f18** (600 ms) | Agarra com a mão esquerda e as duas adagas descem juntas num golpe vertical |
| Olho do Predador | ignora 50% da esquiva | `PredatorEye` | 24 / **f9** (300 ms) | Dois dedos passam diante dos olhos e a cabeça trava no alvo |
| Passo Entre Golpes | velocidade + double attack (anda conjurando) | `BetweenStrikes` | 18 / **f6** | Só tronco: gira as adagas nas mãos e baixa a guarda, pronta |
| Assassinato Perfeito (ult.) | 280% crítico garantido | `PerfectAssassination` | 45 / **f15** (500 ms) | Salto curto no lugar para trás do alvo, as duas adagas entram pelas costas e sai com um giro |
| Caçador Noturno, Recuperação Sombria, Nervos Frios | passivas | — | — | Sem animação |

---

## 6. Martial — cestus, combo de punhos e chutes, disciplina

Guarda: base de luta com o pé esquerdo à frente, punhos fechados na altura do queixo, cotovelos junto às costelas e o queixo baixo. Os cestus são parte da mão (sem pegada de arma); os golpes saem do quadril.

| Skill | Efeito | Anim | Frames / efeito | O que faz |
|-------|--------|------|-----------------|-----------|
| Ataque Básico A/B | — | `BasicAttack_A/_B` | 27 / **f8** (280 ms) | A: jab de esquerda rápido. B: direto de direita com giro do quadril. Volta à guarda para emendar |
| Corte Técnico | 150% + precisão + interrupt | `TechnicalCut` | 30 / **f12** (400 ms) | Golpe preciso com a borda do cestus: passo curto à frente e um cruzado curto descendente, cortante, na altura da clavícula do alvo |
| Guarda Alta | DEF +25% 8 s | `HighGuard` | 24 / **f9** (300 ms) | Bate os cestus um no outro à frente do rosto e fecha a guarda alta, com os antebraços cobrindo a cabeça |
| Sequência Disciplinada | 130% + double attack | `DisciplinedSequence` | 36 / **f15** (500 ms) | Combo de três: jab (f7), jab (f11) e direto (f15), com a base sempre firme |
| Passo Tático | velocidade +40% (anda conjurando) | `TacticalStep` | 18 / **f6** | Só tronco: saltita leve nos ombros, a guarda baixa e o queixo fechado |
| Golpe Quebrador | 160% + DEF −20% + stun 1,5 s | `BreakerStrike` | 39 / **f18** (600 ms) | Junta os punhos acima da cabeça e desce um martelo duplo, esmagando a guarda do alvo |
| Ripostar | reação a esquiva: 110% | `Riposte` | 24 / **f9** (300 ms) | Esquiva pendular de tronco para o lado e contra-ataca com um gancho curto |
| Respiração de Combate | cura 20% | `CombatBreath` | 45 / **f30** (1000 ms) | Abre as mãos baixas com as palmas para baixo; inspira subindo os braços e solta o ar no f30, descendo-os |
| Chute Giratório | 120% em área + **knockback** 350 | `SpinKick` | 30 / **f9** (300 ms) | Chute circular de 360° na altura do peito, com os punhos fechados em guarda |
| Varredura | 100% + **root** 1,5 s | `Sweep` | 30 / **f9** (300 ms) | Abaixa e varre a perna do alvo com a perna estendida, rente ao chão, com uma mão apoiada |
| Execução Marcial | 180% + execute + lifesteal | `MartialExecution` | 45 / **f24** (800 ms) | Agarra com a esquerda, puxa o alvo e solta um uppercut de direita que sobe com o corpo todo no f24 |
| Ritmo de Guerra | double attack + velocidade 15 s | `WarRhythm` | 30 / **f15** (500 ms) | Bate os cestus duas vezes à frente do peito, no ritmo dos pés |
| Forma do Veterano (ult.) | ATK/DEF/precisão/esquiva 20 s | `VeteranForm` | 60 / **f45** (1500 ms) | Saudação de punho na palma, desce numa postura baixa e larga e fixa os olhos no alvo no f45 |
| Postura Precisa, Disciplina de Ferro, Armadura Mental | passivas | — | — | Sem animação (limpar o `cast_anim_path` emprestado) |

---

## Totais (corpo F)

| Classe | Skills com anim | Base (idle, locomoção, sacar/guardar, básico) | Total |
|--------|-----------------|------------------------------------------------|-------|
| Barbarian | 11 | 22 | 33 |
| Templar | 13 | 22 | 35 |
| DarkMage | 13 | 22 | 35 |
| Alchemist | 14 | 22 | 36 |
| Assassin | 12 | 22 | 34 |
| Martial | 12 | 22 | 34 |
| **Total** | **75** | **132** | **207** |
