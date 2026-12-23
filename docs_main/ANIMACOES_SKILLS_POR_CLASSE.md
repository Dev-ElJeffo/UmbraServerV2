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
| Dinamismo (revisão de 2026-12-20) | Mão a 1100–3100 cm/s nos golpes, braço a ~98% da extensão no impacto, clavícula e tronco acompanham o golpe. Os números "fora da meta" de cada classe abaixo são da 1ª versão; os atuais saem no `run.sh ... bake` |
| Nome | `A_<Classe>_F_<Nome>` (sequence) e `AM_<Classe>_F_<Nome>` (montage), em `/Game/Game/Animations/Combat/<Classe>/` (corpo masculino usa `_M_`) |

## Arma de cada classe

| Classe | Arma | Situação |
|--------|------|----------|
| Barbarian | Machado de duas mãos | definida |
| Templar | Espada de uma mão + escudo | definida (2026-12-20) |
| DarkMage | **Foice de duas mãos** (nas conjurações a foice fica na direita e a esquerda conjura) | definida (2026-12-10) |
| Alchemist | Maça curta na direita + frascos na esquerda (cinto) | usada nas animações (2026-12-20) |
| Assassin | Duas adagas em pegada reversa, uma em cada quadril | usada nas animações (2026-12-20) |
| Martial | **Cestus** (manoplas de luta nas duas mãos; luta de punhos e chutes) | definida (2026-12-10) |

A arma muda a guarda, a locomoção de combate, sacar/guardar e todos os golpes. Em 2026-12-20 as 6 classes estão animadas.

## Conjunto base de cada classe (além das skills)

| Anim | Frames | Obs. |
|------|--------|------|
| `Idle_Relaxed` | 180, loop | arma guardada; tem um gesto da classe no meio do ciclo (repasse de 2026-12-21) |
| `Walk_F/B/L/R` | 32, loop | passada para ~180 cm/s (o ABP ajusta o play rate) |
| `Run_F/B/L/R` | 20, loop | passada para 500 cm/s (`MaxWalkSpeed` do player) |
| `Idle_Combat` | 120, loop | guarda; tem um gesto de luta no meio do ciclo (repasse de 2026-12-21) |
| `CombatWalk_F/B/L/R` | 32, loop | com a arma em guarda |
| `CombatRun_F/B/L/R` | 20, loop | com a arma em guarda |
| `DrawWeapon` / `SheatheWeapon` | 30 | troca da arma no `draw_swap_ms` / `sheathe_swap_ms` |
| `BasicAttack_A` / `_B` | 30 | combo alternado, impacto no `hit_window_ms` |
| `Dash_F` / `_B` / `_L` / `_R` | 20 | esquiva (opcodes 149/150, 147 kind 4): arranca até o f2, impulso no f6, crava o pé no f9 e volta à guarda até o f16. Cada classe tem a sua |

## Movimentação em estado de combate

Tocam quando a arma está em punho (`combat_idle`, `combat_walk.*`, `combat_run.*`). Regras comuns:
- **Ciclos:** 32 f para andar e 20 f para correr, com contato do pé esquerdo no f0 e do direito na metade. O root fica parado e a passada casa com a velocidade (andar ~180 cm/s, correr 500 cm/s); o ABP ajusta o play rate.
- **Direção:** frente, trás, esquerda e direita olhando sempre para frente (strafe). O tronco **não** gira para o lado do passo e a arma fica na guarda, com balanço só de inércia.
- **Pés:** sem cruzar as pernas no strafe (passo lateral "abre e fecha"). Na corrida de costas, passada curta e corpo mais ereto.
- **Camadas:** skills e ataques tocam por cima no tronco, então a perna do ciclo precisa funcionar com qualquer pose de braço.

| Classe | `Idle_Combat` (120 f, loop) | `CombatWalk_F/B/L/R` | `CombatRun_F/B/L/R` |
|--------|----------------------------|----------------------|---------------------|
| Barbarian | Guarda de duas mãos, machado em diagonal à frente, base larga com a esquerda à frente; respiração, troca de peso e machado oscilando num leve 8 | Passos pesados e largos, quadril baixo (−5 cm), ombros balançando com o peso; o machado quase parado na guarda, só a cabeça da lâmina oscila no contato | Corrida curvada, tronco 12° à frente, machado baixo à direita do corpo na diagonal (lâmina para trás), cabo atravessado; passada longa com "quique" forte no contato |
| Templar | Escudo à frente na altura do peito e espada recolhida ao lado, com a ponta para frente; o corpo de lado atrás do escudo | Passos curtos e firmes atrás do escudo, sem tirar o escudo da linha; a espada acompanha baixa | Escudo junto ao ombro esquerdo, espada em pé ao lado do ombro direito; trote pesado, cabeça protegida pelo escudo |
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
| Golpe da Ruína | 180% + double attack em si; stun (r5) | `RuinStrike` | 40 / **f15** (500 ms) | Machadada vertical por cima da cabeça: sobe devagar, "flutua" no topo e despenca com um passo largo da esquerda (pousa no f14,6) e o quadril em estocada. A esquerda volta e a guarda fecha no f31 |
| Investida Selvagem | 140% + velocidade +30% em si + interrupt; alcance 700 | `WildCharge` | 30 / **f9** (300 ms) | Arrancada inclinada com uma passada longa da esquerda e uma diagonal descendente (braço do golpe 1 do combo); derrapa até o f16 e recupera com o machado pendurado de cabeça para baixo. Sem deslocamento no servidor hoje |
| Rugido de Guerra | ATK +20% no grupo (raio 500) | `WarCry` | 54 / **f30** (1000 ms) | "Estandarte": base larga, ergue o machado com as duas mãos acima da cabeça, puxa o ar e ruge com o corpo arqueado e a cabeça para trás; tremor de tensão depois |
| Pisotear | 90% em área (300) + slow −30% + interrupt | `Stomp` | 36 / **f9** (300 ms) | Passo de preparo da esquerda (f3–4,5), joelho direito alto com o cabo erguido à frente (contrapeso) e pisão seco no f9: o corpo afunda e os ombros caem. Onda de choque no VFX |
| Corte Dilacerante | 130% + DOT 40% 8 s | `RendingCut` | 32 / **f9** (300 ms) | "Carniceira": duas machadadas curtas pelo alto (f9 e f15, a 2ª mais funda), avançando a cada uma: a esquerda pisa à frente duas vezes e a direita arrasta |
| Arremesso de Corrente | 80% + **puxa** 500 uu + slow; alcance 800 | `ChainThrow` | 36 / **f9** (300 ms) | O machado vai para a mão direita, baixo. O braço esquerdo gira e arremessa a corrente por cima (f9). Passada à frente no arremesso; no f12–20 as duas mãos puxam para trás, a direita recua um passo e a esquerda arrasta (o alvo vem pelo opcode 147). A corrente é VFX |
| Recuperação Instintiva | cura 25% da vida | `InstinctRecovery` | 60 / **f45** (1500 ms) | Apoia a cabeça do machado no chão e curva sobre o cabo; inspiração longa (f15–40) e expiração forte no f45, endireitando a coluna "ignorando a dor" |
| Retaliação Primitiva | reação a crítico recebido: 120% | `PrimalRetaliation` | 30 / **f9** (300 ms) | "Encontrão com o cabo": bloqueia com o cabo no rosto, agacha e empurra o cabo horizontal numa passada longa, com a direita acompanhando. Único golpe sem lâmina |
| Frenesi Carmesim | double attack +35%, DEF −20% 12 s | `CrimsonFrenzy` | 45 / **f15** (500 ms) | "Transe": duas pancadas do cabo no próprio peito, a direita cambaleia para trás (f17–19,5) e cai numa postura curvada, com a mão esquerda no joelho; volta à guarda no f43 |
| Impacto Esmagador | 150% + esquiva −30% + silêncio 1,5 s | `CrushingImpact` | 48 / **f24** (800 ms) | **Salto de verdade:** agacha (f5,5), decola no f7 (o servidor desloca no mesmo instante, `leap_takeoff_ms` 200), o quadril sobe ~1 m com os pés recolhidos e o machado acima da cabeça; os pés tocam no f23 e o machado bate com força no chão no f24 (dano no pouso). Segura e levanta |
| Avatar da Ruína (ult.) | ATK +40%, velocidade +25%, double attack +30% 20 s | `AvatarRuin` | 75 / **f60** (2000 ms) | Crava a lâmina no chão e curva sobre o cabo; ergue-se devagar com os punhos fechados e os braços abrindo, tremendo; grito no f60 com o peito para cima, arranca o machado e fecha com um pisão da esquerda (f51–55,5) de volta à guarda |
| Pele Endurecida, Sangue Quente, Resistência Brutal, Caçada Implacável | passivas | — | — | Sem animação. Hoje Pele Endurecida e Caçada Implacável têm uma anim emprestada no banco: **limpar o `cast_anim_path`** |

### Progresso da Barbarian (2026-12-20): completo, 33 de 33

Os 33 clipes (`A_Barb_F_*`) foram refeitos do zero no rig V2, com mais giro de quadril e tronco, e importados em `/Game/Game/Animations/Combat/Barbarian/`. O cadastro está em `set_class_animations.sql`. Uso e ajustes: `GUIA_ARMAS_E_ANIMACOES_UE561.md`.

**Troca de socket:** sacar f8 = 267 ms; guardar f13 = 433 ms.

**QA aceito fora da meta:** contatos de até 8,8 cm com a pele e a coxa; pulso de 87° em 1 ou 2 quadros do `DrawWeapon`.

**Script:** `tools/blender/umbra_anim_barbarian.py`.

### Repasse das skills da Barbarian (2026-12-23)

As 11 skills foram retrabalhadas para mover o tronco e os pés e ligar uma na outra:

- cada uma tem passo, estocada ou arrasto de pé no golpe;
- a recuperação é mais curta e termina na guarda;
- o Rugido de Guerra ganhou um pisão da esquerda no f30;
- o Impacto Esmagador virou um salto real (ver `GUIA_FLUIDEZ_COMBATE_UE561.md` §11).

As marcas `UmbraContact` / `UmbraLink` / `UmbraCancel` vêm de `tools/ue/set_skill_strike_notifies.py` (tabela `SKILLS`). O contato é sempre o tempo de cast ou hit do banco.

---

## 2. Templar — espada e escudo, tanque sagrado

| Skill | Efeito | Anim | Frames / efeito | O que faz |
|-------|--------|------|-----------------|-----------|
| Ataque Básico A/B | — | `BasicAttack_A/_B` | 30 / **f10** (320 ms) | A: corte horizontal com a espada por trás do escudo. B: estocada curta saindo da guarda |
| Golpe Consagrado | 155% + DOT + interrupt | `ConsecratedStrike` | 36 / **f15** (500 ms) | Ergue a espada acima, a lâmina "acende" (VFX no f8) e desce num corte diagonal com o escudo recuando |
| Escudo de Voto | DEF/MDEF +30% 30 s | `VowShield` | 30 / **f12** (400 ms) | Bate a espada no escudo e o planta à frente, com a base firme. O brilho do escudo acende no f12 |
| Desafio | **taunt** em área (400) | `Challenge` | 36 / **f9** (300 ms) | Bate a espada no escudo duas vezes (f5 e f9) e abre os braços chamando, com o peito para frente |
| Luz das Cinzas | 160% em área (600) + MDEF −15% | `AshLight` | 45 / **f24** (800 ms) | Espada ao céu com a direita e escudo aberto ao lado, a luz cai num cone à frente no f24 |
| Aura do Guardião | resist. crítico no grupo | `GuardianAura` | 45 / **f30** (1000 ms) | Ajoelha numa perna, crava a espada no chão e segura o punho com a cabeça baixa; a aura sobe no f30 |
| Passo Guardião | redução de dano 20% (anda conjurando) | `GuardianStep` | 24 / **f9** (300 ms) | Só tronco (pode andar): ergue o escudo à frente e se encolhe atrás dele |
| Julgamento | 200% | `Judgment` | 42 / **f21** (700 ms) | Salta no lugar com a espada em pé e finca a lâmina para baixo à frente no f21 |
| Barreira Rúnica | escudo 400 + 25% | `RunicBarrier` | 42 / **f24** (800 ms) | Traça uma runa no ar com a espada (círculo) e empurra o escudo para frente no f24 |
| Oração de Campo | cura 25% num aliado (250) | `FieldPrayer` | 54 / **f36** (1200 ms) | Mão da espada no peito, escudo baixo, cabeça inclinada; estende a mão para o aliado no f36 |
| Marca do Juramento | ATK/MATK −20% no alvo + DOT | `OathMark` | 36 / **f18** (600 ms) | Risca a marca no ar com a ponta da espada e termina apontando para o alvo |
| Interposição | reação: recebe 50% do dano de um aliado | `Interpose` | 24 / **f9** (300 ms) | Passo largo de lado com o escudo erguido para cobrir alguém |
| Chama do Voto | ATK/MATK +30% no grupo (400) | `VowFlame` | 54 / **f30** (1000 ms) | Ergue espada e escudo juntos, cruzados acima da cabeça, e solta com um brado |
| Milagre das Cinzas (ult.) | cura 35% + DEF/MDEF +50% no grupo (700) | `AshMiracle` | 90 / **f75** (2500 ms) | Ajoelha e reza com a espada cravada; levanta devagar com os braços abertos e as mãos para o céu no f75 |
| Resistência Devota, Escudo Inquebrável | passivas | — | — | Sem animação (`cast_anim_path` NULL) |

### Progresso da Templar (2026-12-20): completo, 35 de 35

Os 35 clipes (`A_Templar_F_*`) foram feitos no rig V2 e importados em `/Game/Game/Animations/Combat/Templar/`. Cadastro: `set_class_animations.sql`.

**QA aceito fora da meta:** ponta do escudo até 7 cm na coxa esquerda em poses agachadas (poucos quadros); pulso de 65° a 70° em alguns quadros (meta 64°). A espada não atravessa o escudo em nenhum clipe.

**Script:** `tools/blender/umbra_anim_templar.py`.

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

### Progresso da DarkMage (2026-12-20): completo, 34 de 34

Os 34 clipes (`A_DarkMage_F_*`) foram feitos no rig V2 e importados em `/Game/Game/Animations/Combat/DarkMage/`. Malha da foice, sockets e ajustes: `GUIA_ARMAS_E_ANIMACOES_UE561.md`. A malha `SM_DarkMage_Scythe_Test` não é mais usada.

**Troca de socket:** sacar f8 = 267 ms; guardar f13 = 433 ms.

**QA aceito fora da meta:**
- pulso de 88 a 95° em 1 ou 2 quadros de sacar e guardar;
- contatos de até 6,7 cm com a coxa;
- lâmina 16 a 20 cm dentro do chão em `ShadowChains` e `ArcaneCollapse` (é cravada);
- salto de 73° num quadro da `RealityTwist`.

**Script:** `tools/blender/umbra_anim_darkmage.py`.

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
| **Refeitos** | os 36, ainda em 2026-12-20: base dos pés mais estreita (as pernas ficavam abertas) e movimentos mais amplos |
| **Falta** | conferir o retargeting do esqueleto (abaixo) e testar no PIE a versão refeita |

**Troca de socket:** `DrawWeapon` f8 = **267 ms** (`draw_swap_ms`); `SheatheWeapon` f13 = **433 ms** (`sheathe_swap_ms`).

**Velocidade nativa da locomoção:** andar 180 cm/s, correr 500 cm/s. A UE não escala o play rate; fora dessas velocidades o pé desliza um pouco.

**Retargeting do `SK_Mannequin` (vale para todas as classes):** em 2026-12-20 os 275 ossos estavam em *Skeleton*. Assim o UE ignora a descida do quadril e, nos agachamentos, os pés é que sobem (na `RestoringMist`, cerca de 30 cm). Aplicar o passo de retargeting do `GUIA_PIPELINE_PERSONAGENS_UE561.md` §2: `pelvis` em **Animation Scaled**, `root` e os `ik_*` em **Animation**.

**Diferenças em relação à tabela:**
- `ManaCatalyst`: a cabeça da maça serve de pilão sobre o frasco, porque a direita já segura a maça e não sobra mão para um segundo frasco.
- `DisruptiveBomb`: a direita encaixa a tampa ainda segurando a maça; a esquerda segura a bomba e a rola pelo chão.
- `FieldTonic`: o gesto do polegar é discreto; o que se lê é o giro do tronco no arco.
- Os frascos não fazem parte da animação: são props ou VFX na mão esquerda, do f2 até o quadro de soltura.

**QA:** pulso de no máximo 58°, pés plantados sem deslizar nas skills, nada abaixo do chão e salto máximo de 65° por quadro no braço (golpe e arremesso).
O socket `WeaponBack_Alchemist` foi recalculado sobre o casaco; a maça guardada não entra mais nele.

**Scripts:** `tools/blender/umbra_anim_alchemist.py` (poses e tempos), `umbra_anim_kit.py` (clipes, locomoção e exportação), `umbra_anim_solver.py` (motor por trilhas com IK, folga do tronco e QA) e `umbra_anim_lib.py` (dedos e exportação). Rodam com o Blender em segundo plano:

```bash
bash D:/UmbraArt/anim/run.sh alchemist bake+sheet+export [clipes]
```

`sheet` grava as folhas de quadros em `D:/UmbraArt/anim/alchemist_m/qa/` (faixa laranja = quadro do efeito). O motor não depende da classe.

---

## 5. Assassin — duas adagas, dano explosivo e furtividade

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

### Progresso do Assassin (2026-12-20): completo, 34 de 34

O Assassin é masculino: os 34 clipes usam o prefixo `A_Assassin_M_` e estão em `/Game/Game/Animations/Combat/Assassin/`. As adagas ficam uma em cada quadril (`WeaponHip_R/L_Assassin`) e saem juntas ao sacar (troca no f8 = 267 ms; ao guardar, f13 = 433 ms). A pegada é reversa: a lâmina sai pelo lado do mindinho. Cadastro: `set_class_animations.sql`.

**QA aceito fora da meta:** na `HamstringCut` (golpe baixo agachado), a adaga esquerda encosta ~4 cm na coxa esquerda por poucos quadros.

**Script:** `tools/blender/umbra_anim_assassin.py`.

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

### Progresso do Martial (2026-12-20): completo, 34 de 34

O Martial é masculino: os 34 clipes usam o prefixo `A_Martial_M_` e estão em `/Game/Game/Animations/Combat/Martial/`. Os cestus ficam sempre nas mãos (sockets de guardar vazios). Uso e ajustes: `GUIA_ARMAS_E_ANIMACOES_UE561.md`.

**Diferença em relação ao plano:** o `CombatWalk` usa passos alternados com a guarda alta, e não o "arrasta-e-vem".

**QA aceito fora da meta:** na `Sweep`, a mão de apoio fica a ~12,6 cm do chão e o pé entra 3,2 cm; na `MartialExecution`, contato de 2,8 cm.

**Script:** `tools/blender/umbra_anim_martial.py`.


---

## Repasse de 2026-12-21 (mãos e dinamismo)

O que mudou nas 6 classes:
- idles longos, com gesto no meio do ciclo;
- dash próprio de cada classe;
- **todas** as skills e os dois básicos retrabalhados.

O retrabalho das skills trouxe:
- cabeça liderando e acompanhando o golpe;
- antecipação maior e assentamento depois do impacto;
- respiração nas poses paradas;
- tremor de tensão nas canalizações;
- pontas dos pés nas poses com a arma erguida.

Uma correção do solver também vale para todas as classes: o plano da perna do bind tinha ruído e girava a coxa ~90°, deixando as pernas tortas (`_leg` em `umbra_anim_solver.py`).

| Classe | Idles e gesto | Dash | Destaques das skills |
|--------|---------------|------|----------------------|
| Barbarian | Respira e troca o peso | Arranca agachada, machado colado ao quadril | Cabeça guia os golpes; Recovery ofegante ajoelhada; tremor na cabeça em WarCry e Avatar; Rending e Crushing passam a ganho 1.0 |
| Templar | Ajusta o escudo | Avança atrás do escudo; para trás o escudo cobre o rosto | Pontas dos pés em AshLight e VowFlame; respiração em Prayer, Aura e Miracle; tranco do impacto em GuardStep; cabeça segue a runa em Barrier |
| DarkMage | Gira a foice | Desliza com a foice baixa | Recuo depois da palma; tremor de poder em Chains, Drain, Converge e Seal; Portal oscila levitando; ArcaneCollapse sai do ganho 0 para 1.0 |
| Alchemist | Agita o frasco (combate); examina o frasco (relaxado) | Maça atrás, braço livre equilibra | Passo e cabeça seguindo o arco nos arremessos; Defensive nas pontas dos pés; Catalyst acompanha o pilão; básico A passa a ganho 1.0 |
| Assassin | Finta e gira a adaga (combate); mão no punho e estala o pescoço (relaxado) | Salto rasteiro; nos lados a adaga de fora varre baixo | Todas as skills refeitas: Shadow agarra o ombro, Execution sobe na ponta e desaba, Smoke cobre o rosto com o antebraço |
| Martial | Jab-jab, esquiva de cabeça, rola o ombro (combate); estala os dedos e gira o pescoço (relaxado) | Entrada de boxeador; recuo com guarda alta; pêndulo nos lados | Breaker arqueia com os punhos atrás da cabeça; Rhythm pisa e solta um brado; Riposte passa a ganho 1.0 |

Logs e folhas de cada classe ficam em `D:/UmbraArt/logs/log_<classe>_pass*.txt` e `D:/UmbraArt/anim/<classe>/qa/`.

## Totais (corpo F)

| Classe | Skills com anim | Base (idles, locomoção, sacar/guardar, básico, 4 dashes) | Total |
|--------|-----------------|------------------------------------------------|-------|
| Barbarian | 11 | 26 | 37 |
| Templar | 13 | 26 | 39 |
| DarkMage | 12 | 26 | 38 |
| Alchemist | 14 | 26 | 40 |
| Assassin | 12 | 26 | 38 |
| Martial | 12 | 26 | 38 |
| **Total** | **74** | **156** | **230** |

Prontas em 2026-12-20: 206 (as 6 classes). Em 2026-12-21 entraram os 24 dashes: 230.
