# Ossuário de Vael Thorn — fichas das criaturas (para gerar os modelos)

Este arquivo descreve **como cada inimigo deve parecer**, para você gerar as malhas. Números de combate, skills e fases estão no gerador `tools/dungeon/vael_thorn_roster.py`, já cadastrados no banco (templates 501–511). O plano está em `docs_main/PLANO_DUNGEON_VAEL_THORN_UE561.md`.

## História (para dar o tom)

Vael Thorn era bispo da **Ordem do Espinho**. Quando a peste chegou, ele recolheu os mortos dos fiéis numa cripta em forma de cruz e prometeu devolvê-los à vida. Devolveu como ossos obedientes. O ossuário é escuro, de pedra cinza-arroxeada, com velas, estandartes carmesins com o símbolo do espinho, jaulas de ferro, sarcófagos e um círculo ritual vermelho no centro.

## Regras comuns (valem para todas as fichas)

| Item | Regra |
|---|---|
| **Paleta** | Osso amarelado e envelhecido (#CBBE9C a #8E7F62); ferro escuro e oxidado (#2B2A2E); tecido carmesim gasto (#6E1018 a #9B1B24); brilho vermelho nos olhos e nas runas (emissivo #FF2A2A). Nada de branco puro nem de dourado brilhante (é o oposto da Ordem viva) |
| **Símbolo** | Espinho estilizado dentro de um círculo partido. Aparece nos estandartes, escudos, tabardos e no cetro |
| **Escala** | Altura real em cm (coluna "Altura" de cada ficha). Unidade do Blender em metros; UE em cm |
| **Pose do humanoide** | A-pose (braços a 45°), pés afastados na largura do quadril, de frente para **-Y** no Blender, pés em Z = 0. É a mesma pose do `SK_Mannequin`: o rig base de humanoide usa esse esqueleto |
| **Pose do quadrúpede** | De pé nas 4 patas, coluna reta, cabeça olhando para a frente (-Y), cauda reta para trás, boca fechada. Patas retas sob os ombros e o quadril |
| **Malha** | Uma peça só para o corpo (pode ter ilhas), quads de preferência, sem faces internas, normais para fora. **Separe as peças rígidas** (escudo, arma, cetro, correntes, jaula nas costas): elas vão para o socket da mão ou viram osso rígido |
| **Orçamento de triângulos** | trash 15–20k · elite 25–30k · chefe 40–60k (o corpo; peças rígidas contam à parte, até 5k cada) |
| **Material** | PBR com Base Color, Normal (OpenGL ou DirectX, avise qual) e ORM ou Roughness/Metallic separados. Emissivo separado para olhos e runas. Texturas 2K (trash) ou 4K (elite e chefe). A pintura é sua; eu ajudo com bake e camadas |
| **Formato** | `.glb` ou `.fbx`, salvo em `D:\UmbraArt\enemies\<chave>\src\` (a chave é a da ficha, ex.: `sentinel`) |
| **Originalidade** | Design próprio: não copiar criaturas de jogos existentes. Os prompts abaixo foram escritos para isso |

> **Prompts:** vão em inglês porque os geradores de imagem e 3D costumam responder melhor assim. O texto em português descreve a mesma coisa.

---

## Inimigos comuns (trash)

### 1. Sentinela de Ossos — `sentinel` (template 501)

| | |
|---|---|
| **Tipo** | Humanoide (esqueleto Manequim) |
| **Altura** | 185 cm |
| **Papel** | Corpo a corpo, segura a linha com escudo |
| **Silhueta** | Esqueleto alto e ereto, ombros largos de armadura, escudo grande retangular na mão esquerda e espada curta na direita |

**Aparência:** esqueleto humano completo, com ossos grossos e amarelados. Os restos de uma armadura de guarda cobrem o corpo: peitoral de ferro escuro amassado, ombreira só no ombro do escudo, saiote de tiras de couro podre e grevas. Um tabardo carmesim rasgado na frente traz o espinho bordado e meio apagado. O crânio fica sem elmo, com uma coroa de espinhos de ferro presa por arame, e as órbitas brilham em vermelho fraco.

**Peças separadas:**
- `SM_Sentinel_Shield`: escudo de torre de madeira escura com moldura de ferro e o espinho em relevo, ≈ 110 × 55 cm;
- `SM_Sentinel_Sword`: gládio de lâmina larga e lascada, ≈ 70 cm.

**Animações que precisa:** idle de guarda (escudo à frente), andar, correr, 2 ataques de espada, golpe de escudo, reação a golpe, morte (desmonta em pedaços).

**Prompt:** `full body game character, tall undead skeleton guard, thick aged yellowed bones, dented dark iron breastplate, single pauldron, torn crimson tabard with a stylized thorn-in-broken-circle emblem, rotten leather strap skirt, iron thorn crown wired to the skull, faint red glowing eye sockets, holding a large rectangular dark wood tower shield and a short broad chipped sword, A-pose, neutral background, dark fantasy, PBR, stylized realistic`

### 2. Arqueiro do Ossuário — `archer` (template 502)

| | |
|---|---|
| **Tipo** | Humanoide |
| **Altura** | 178 cm |
| **Papel** | À distância, recua quando você se aproxima |
| **Silhueta** | Esqueleto magro e encurvado, capuz carmesim, arco longo e aljava nas costas |

**Aparência:** esqueleto mais fino que a sentinela, com ombros caídos. Capuz e capa curta carmesim, desbotada e rasgada até a cintura. Braçadeira de couro no braço do arco. A aljava de couro nas costas leva flechas de pena preta, algumas com ponta verde (veneno). Uma tira de pano cobre a mandíbula, como máscara.

**Peças separadas:**
- `SM_Archer_Bow`: arco longo de madeira negra com chifres de osso nas pontas, ≈ 150 cm;
- `SM_Archer_Quiver`: aljava; pode ir presa à malha, se o gerador não separar.

**Animações:** idle, andar, correr para trás (kite), atirar, rajada carregada (puxa o arco com força, 1,1 s), reação, morte.

**Prompt:** `full body game character, gaunt hunched undead skeleton archer, faded torn crimson hood and short cape, cloth strip covering the jaw like a mask, leather bracer, leather quiver with black feathered arrows some with green tips, holding a long black wood bow with bone tips, A-pose, dark fantasy, PBR, stylized realistic`

### 3. Acólito Carmesim — `acolyte` (template 503)

| | |
|---|---|
| **Tipo** | Humanoide (vivo, não esqueleto) |
| **Altura** | 172 cm |
| **Papel** | Conjurador: maldição e círculo de sangue. Prioridade para matar |
| **Silhueta** | Túnica longa até o chão, capuz pontudo, mãos à frente segurando um incensário |

**Aparência:** cultista humano muito magro e pálido, com pele acinzentada e veias escuras. Usa túnica carmesim longa com faixa preta na cintura, capuz pontudo que esconde os olhos (só a boca costurada aparece) e colar de falanges. As mãos e os antebraços estão enfaixados em pano manchado de vermelho, com runas vermelhas brilhando nas faixas.

**Peças separadas:** `SM_Acolyte_Censer`, um incensário de ferro numa corrente curta (≈ 40 cm) que solta fumaça vermelha (a fumaça é VFX, não malha).

**Animações:** idle balançando o incensário, andar, conjurar à distância (0,8 s), ritual no chão (1,4 s, mãos para baixo), reação, morte.

**Prompt:** `full body game character, emaciated pale grey-skinned cultist with dark veins, long crimson robe with black sash, tall pointed hood hiding the eyes, stitched mouth, necklace of finger bones, forearms wrapped in blood-stained bandages with glowing red runes, holding an iron censer on a short chain, A-pose, dark fantasy, PBR`

### 4. Carniçal Faminto — `ghoul` (template 504)

| | |
|---|---|
| **Tipo** | Humanoide curvado (esqueleto Manequim, postura animada) |
| **Altura** | 160 cm curvado (≈ 180 ereto) |
| **Papel** | Rápido e frágil, vem em dupla, causa sangramento |
| **Silhueta** | Costas arqueadas, braços longos demais e garras |

**Aparência:** morto-vivo de carne seca e esticada sobre os ossos, cinza-esverdeado, com costelas aparentes. Os braços chegam aos joelhos e as mãos têm dedos longos de unhas pretas (garras). Mandíbula grande de dentes quebrados. Usa só uma tanga de pano sujo e uma corrente partida presa ao tornozelo, porque fugiu das jaulas. Os olhos são brancos leitosos.

**Peças separadas:** nenhuma. As garras fazem parte da mão.

**Rig:** usa o esqueleto do Manequim. **Modele em A-pose ereto** (mesmo que fique estranho); a postura curvada vem da animação.

**Animações:** idle ofegante e curvado, corrida em 3 apoios (rápida), 2 golpes de garra, dilacerar (rasgo duplo), reação, morte.

**Prompt:** `full body game character, starving undead ghoul, dried grey-green skin stretched over bones, visible ribs, arms too long reaching the knees, long black claws, large jaw with broken teeth, milky white eyes, dirty loincloth, broken iron shackle on one ankle, standing upright in A-pose, dark fantasy horror, PBR`

### 5. Cão de Ossos — `bone_hound` (template 505) — **quadrúpede**

| | |
|---|---|
| **Tipo** | **Quadrúpede** (rig `SK_UmbraQuadruped`) |
| **Tamanho** | 80 cm na cernelha (ombro), 140 cm do focinho à base da cauda |
| **Papel** | Matilha de 3, bote curto |
| **Silhueta** | Cão de caça esguio, focinho longo, coluna de vértebras salientes e cauda de vértebras |

**Aparência:** esqueleto de um cão grande de caça. O crânio tem focinho alongado e caninos grandes. Restos de pele preta presos por grampos de ferro cobrem as costas e os ombros, e a coluna tem vértebras pontudas como uma crista. A cauda é feita só de vértebras. Usa coleira de ferro com espinhos e um elo de corrente partido. Os olhos e a garganta brilham em vermelho (brasa dentro da caixa torácica).

**Peças separadas:** nenhuma; a coleira vai junto da malha.

**Animações** (kit quadrúpede, ver o guia do rig): idle farejando, andar, trote, galope, mordida, bote (salto curto à frente), uivo curto, reação, morte (desaba).

**Prompt:** `full body game creature, skeletal hunting hound, elongated canine skull with large fangs, scraps of black hide held by iron staples on back and shoulders, spiked vertebrae ridge along the spine, tail made of bare vertebrae, spiked iron collar with a broken chain link, red ember glow inside the ribcage and eye sockets, standing on four legs in neutral pose, side and front view, dark fantasy, PBR`

---

## Elites

### 6. Cavaleiro da Ordem Caída — `fallen_knight` (template 506)

| | |
|---|---|
| **Tipo** | Humanoide |
| **Altura** | 200 cm (no UE ainda escala 1,15) |
| **Papel** | Tanque: golpe giratório em cone e investida que empurra |
| **Silhueta** | Armadura completa, larga e pesada, montante de duas mãos e capa longa |

**Aparência:** cavaleiro da Ordem morto dentro da própria armadura. A placa é de ferro escuro com bordas de bronze gasto, e o elmo fechado em forma de bico, com uma fenda em cruz que deixa ver um brilho vermelho. A armadura tem frestas onde aparecem ossos e pó. Capa carmesim longa e pesada, rasgada na barra, com o espinho grande nas costas, e correntes com selos de cera nos ombros.

**Peças separadas:** `SM_FallenKnight_Greatsword`, montante de lâmina larga com o guarda-mão em forma de espinho, ≈ 160 cm.

**Animações:** idle com a espada fincada no chão, andar pesado, correr, 2 ataques, golpe giratório (0,9 s), investida (1,2 s de preparo + corrida), reação, morte (ajoelha e desmorona).

**Prompt:** `full body game character, undead knight of a fallen holy order, heavy dark iron plate armor with worn bronze trim, closed beak-shaped helmet with a cross-shaped slit showing red glow, gaps in the armor revealing bones and dust, long heavy torn crimson cape with a large thorn emblem, chains with wax seals on the shoulders, wielding a broad greatsword with a thorn-shaped crossguard, A-pose, dark fantasy, PBR`

### 7. Tecelã de Ossos — `bone_weaver` (template 507)

| | |
|---|---|
| **Tipo** | Humanoide |
| **Altura** | 180 cm (+ 40 cm do adorno da cabeça) |
| **Papel** | Controle: espinhos de osso no chão e corrente que puxa |
| **Silhueta** | Vestido longo e esvoaçante, adorno de costelas em leque atrás da cabeça e braços com fios |

**Aparência:** sacerdotisa morta-viva, metade corpo seco e metade esqueleto (o lado esquerdo do rosto é só osso). Vestido longo preto e carmesim em camadas, com franjas de contas de osso. Atrás da cabeça, um leque de costelas como uma auréola invertida. Fios vermelhos brilhantes saem dos dedos e se enrolam nos antebraços (são VFX, mas modele o carretel de osso no cinto). Dedos longos com anéis de ferro.

**Peças separadas:** `SM_Weaver_Spindle`, um fuso de osso com fio enrolado, ≈ 45 cm (mão direita).

**Animações:** idle flutuando levemente (só o tronco), andar, conjurar espinhos (1,5 s, braços abrindo), lançar corrente (1,0 s, puxão), reação, morte.

**Prompt:** `full body game character, undead priestess half dried flesh half skeleton, left side of the face bare skull, long layered black and crimson gown with fringes of bone beads, a fan of ribs behind the head like an inverted halo, long fingers with iron rings, a bone spindle with red thread in the right hand, A-pose, dark fantasy, PBR`

### 8. Carcaça Costurada — `stitched_carcass` (template 508) — **quadrúpede grande**

| | |
|---|---|
| **Tipo** | **Quadrúpede** (mesmo rig, proporção larga) |
| **Tamanho** | 220 cm na cernelha, 360 cm de comprimento |
| **Papel** | Aríete: arremetida em linha e pisotear |
| **Silhueta** | Corpo de touro ou javali gigante, cabeça baixa e blindada, ombros enormes |

**Aparência:** abominação feita de vários animais grandes costurados com corda grossa e grampos de ferro. As costuras são visíveis, com a pele de tons diferentes em cada retalho. A cabeça é um crânio grande de boi com chifres serrados, coberto por uma placa de ferro presa com rebites (aríete). No dorso há uma jaula de ferro vazia presa com correntes, que os acólitos usavam para carregar ossos. As patas são grossas, com cascos rachados, e a cauda é curta e grossa. Brilho vermelho só nas costuras do peito.

**Peças separadas:** `SM_Carcass_Cage`, a jaula do dorso (≈ 120 × 80 × 90 cm), que vira osso rígido no rig.

**Animações:** idle bufando, andar pesado, trote, ataque de cabeçada, arremetida (1,5 s de preparo raspando a pata + corrida), pisotear (empina e bate as patas da frente), reação, morte (tomba de lado).

**Prompt:** `full body game creature, huge stitched abomination quadruped, body sewn together from several large beasts with thick rope and iron staples, patches of different skin tones, massive ox skull head with sawn-off horns covered by a riveted iron ram plate, empty iron cage chained on its back, thick legs with cracked hooves, short thick tail, faint red glow along the chest stitches, standing on four legs neutral pose, dark fantasy, PBR`

---

## Chefes

### 9. Mordrek, o Carcereiro — `mordrek` (template 509)

| | |
|---|---|
| **Tipo** | Humanoide grande (escala 1,35 no UE; modele com 190 cm e proporção de gigante) |
| **Papel** | Chefe da ala leste (jaulas): correntes que puxam, jaula que prende, pancada no chão. Em 50%, solta 2 carniçais |
| **Silhueta** | Corpulento e corcunda, molho de chaves enorme no cinto e correntes enroladas no braço |

**Aparência:** carcereiro morto-vivo, gordo e corcunda, de pele cinza-arroxeada costurada na barriga. Usa avental de couro grosso manchado e máscara de ferro sem expressão, com só um buraco de olho e uma grade na boca. Leva um molho de chaves enormes pendurado no cinto e correntes grossas enroladas no braço esquerdo, terminando num gancho. Na mão direita, uma maça feita de um cadeado gigante num cabo de ferro.

**Peças separadas:**
- `SM_Mordrek_LockMace`: maça-cadeado, ≈ 110 cm;
- `SM_Mordrek_Chain`: corrente com gancho, se der para separar; senão, vai na malha, presa ao braço.

**Animações:** idle (balança as chaves), andar pesado, 2 ataques de maça, correntes (lança e puxa, 1,1 s), jaula (ergue o braço e aponta, 1,6 s), pancada no chão (1,8 s, ergue a maça com as duas mãos), transição de fase (ri e abre as celas com as chaves), morte.

**Prompt:** `full body game boss, huge hunched undead jailer, fat grey-purple skin with stitched belly, thick stained leather apron, expressionless iron mask with a single eye hole and a grated mouth, a ring of oversized keys hanging from the belt, heavy chains wrapped around the left arm ending in a hook, wielding a mace made of a giant padlock on an iron shaft, A-pose, dark fantasy, PBR`

### 10. Grimfang, o Cão do Ossuário — `grimfang` (template 510) — **quadrúpede chefe**

| | |
|---|---|
| **Tipo** | **Quadrúpede** (mesmo rig dos cães) |
| **Tamanho** | 170 cm na cernelha, 320 cm de comprimento |
| **Papel** | Chefe das catacumbas (ala oeste): bote, uivo, sopro de ossada. Em 40%, chama a matilha |
| **Silhueta** | Cão de ossos gigante, crista de chifres e ossos ao longo da coluna, três caudas de vértebras |

**Aparência:** a versão gigante e antiga do Cão de Ossos. O crânio é enorme, com mandíbula dupla de dentes serrilhados e chifres curvos para trás. Uma placa de ossos sobrepostos, como escamas, cobre o pescoço e o dorso, e ao longo da coluna há espinhos de costela. Tem **três caudas** feitas de vértebras. As patas da frente são maiores que as de trás, com garras de ferro, e no peito aberto queima uma brasa vermelha intensa (a origem do sopro). Uma coleira de ferro com o espinho da Ordem prende um pedaço de corrente partida.

**Peças separadas:** nenhuma.

**Animações:** idle rosnando, andar, galope, mordida, bote selvagem (0,9 s), uivo (1,4 s, cabeça para cima), sopro (1,6 s, boca aberta), transição de fase (uivo longo), morte.

**Prompt:** `full body game boss creature, giant ancient skeletal hound, huge skull with a double row of serrated teeth and backward curved horns, overlapping bone plates like scales on neck and back, rib spikes along the spine, three tails made of vertebrae, front legs larger than back legs with iron claws, open chest with an intense red ember core, iron collar with a thorn emblem and broken chain, standing on four legs neutral pose, dark fantasy, PBR`

### 11. Vael Thorn, o Bispo das Ossadas — `vael_thorn` (template 511) — **chefe final**

| | |
|---|---|
| **Tipo** | Humanoide (escala 1,4 no UE; modele com 195 cm) |
| **Papel** | Chefe final em 3 fases: lança de osso, círculo de sangue, tempestade de ossos, prisão e colheita |
| **Silhueta** | Mitra alta de osso, manto de bispo largo em camadas e cetro longo com relicário, flutuando levemente (a barra do manto não toca o chão) |

**Aparência:** o bispo caído, muito alto e magro, com o rosto como uma máscara de pele esticada sobre o crânio e o maxilar exposto. A mitra alta é feita de ossos encaixados, com o espinho da Ordem no centro em ferro vermelho incandescente. O manto de bispo é pesado e em camadas: vermelho-sangue por dentro e preto por fora, com estola bordada de ossos e franjas de dentes. Pelo manto há relicários pendurados (pequenas gaiolas de ferro com crânios). As mãos são esqueléticas e usam anéis de bispo. O cetro longo termina num relicário em forma de espinho, com um coração vermelho pulsando dentro (emissivo). Nas fases 2 e 3, ossos flutuam em volta dele (VFX).

**Peças separadas:** `SM_VaelThorn_Scepter`, cetro-relicário, ≈ 190 cm.

**Animações:**
- idle (flutua; o manto ondula pelo tecido);
- andar flutuando;
- 2 ataques à distância com o cetro;
- lança de osso (1,3 s, aponta o cetro);
- círculo de sangue (1,7 s, crava o cetro no chão);
- tempestade (1,2 s, ergue os braços);
- prisão (1,0 s, fecha o punho);
- colheita (2,5 s, abre os braços, ossos convergem);
- transições de fase (invulnerável: cai de joelhos e ergue-se);
- morte (desfaz-se em ossos e pó).

**Prompt:** `full body game final boss, very tall gaunt fallen bishop, face like stretched skin mask over a skull with exposed jaw, tall mitre made of fitted bones with a glowing red-hot iron thorn emblem, heavy layered bishop robe blood red inside and black outside, stole embroidered with bones and fringes of teeth, small iron reliquary cages with skulls hanging from the robe, skeletal hands with bishop rings, long scepter ending in a thorn-shaped reliquary with a glowing red heart inside, robe hem not touching the ground, A-pose, dark fantasy, PBR`

---

## Resumo de entrega

| # | Chave | Rig | Altura / tamanho | Tris (corpo) | Peças separadas |
|---|---|---|---|---|---|
| 1 | `sentinel` | humanoide | 185 cm | 15–20k | escudo, espada |
| 2 | `archer` | humanoide | 178 cm | 15–20k | arco (aljava) |
| 3 | `acolyte` | humanoide | 172 cm | 15–20k | incensário |
| 4 | `ghoul` | humanoide | 180 cm ereto | 15–20k | — |
| 5 | `bone_hound` | quadrúpede | 80 cm cernelha | 15–20k | — |
| 6 | `fallen_knight` | humanoide | 200 cm | 25–30k | montante |
| 7 | `bone_weaver` | humanoide | 180 cm | 25–30k | fuso |
| 8 | `stitched_carcass` | quadrúpede | 220 cm cernelha | 25–30k | jaula do dorso |
| 9 | `mordrek` | humanoide | 190 cm (×1,35) | 40–60k | maça-cadeado, corrente |
| 10 | `grimfang` | quadrúpede | 170 cm cernelha | 40–60k | — |
| 11 | `vael_thorn` | humanoide | 195 cm (×1,4) | 40–60k | cetro |

Quando um modelo ficar pronto, coloque em `D:\UmbraArt\enemies\<chave>\src\` e me avise. Eu passo pelo rig (`tools/blender/umbra_enemy_rig.py`), exporto e troco a malha provisória no template.
