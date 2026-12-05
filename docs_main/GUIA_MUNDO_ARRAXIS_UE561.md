# GUIA — Mundo de Arraxis: relevo e pintura gerados a partir do mapa (UE 5.6.1)

O landscape do mundo é gerado **fora do UE**, a partir do mapa oficial (`mapa_mundo_rotulado.png`) e de um layout em JSON. O script `tools/world/gen_world.py` gera o heightmap de 16 bits e um weightmap por camada, com a soma das camadas sempre em 100%: não existe terreno "sem pintura". No editor fica só a importação.

## Objetivo

- O continente, as cordilheiras, as cidades, as estradas, os rios e as ilhas seguem o mapa, num landscape quadrado de 8 km com escala Z 200 (±512 m).
- Cada região usa um bioma do material de biomas (`GUIA_TERRENO_BIOMAS_UE561.md`). Não precisa de material novo, só da camada `Classico_Estrada`.
- O layout do mundo é **relativo**: a régua de 400 km do desenho é ignorada. Se o mundo crescer, muda `meters_per_px` e o resto acompanha.
- Não há protocolo, servidor, PHP nem Manager envolvidos. As faixas de nível do Codex ficam anotadas no layout (`plateaus[].nivel`, `poi[]`) para virarem zonas do servidor depois.

## Peças

| Peça | Onde | Função |
|------|------|--------|
| Mapa de referência | `D:/UmbraArt/terrain/world/ref/mapa_mundo_rotulado.png` | Contorno da costa (pelas cores) e coordenadas de tudo |
| Layout | `tools/world/world_layout.json` | Regiões, cordilheiras, vulcões, cidades, estradas, rios, lagos e POIs, em **pixels do mapa** |
| Gerador | `tools/world/gen_world.py` | Gera o heightmap, os weightmaps e os previews (só CPU: numpy + Pillow) |
| Saída | `D:/UmbraArt/terrain/world/out/` | `heightmap_8129.png`, `weight/<Camada>.png`, `preview/`, `relatorio.json` |
| Camadas | `tools/ue/terrain_biomes.json` | O gerador só pinta as camadas que existem (ligadas) no material |

## Regiões e lore

| Região (mapa) | Bioma | Relevo | Nível (Codex) |
|---------------|-------|--------|---------------|
| Fortedras | Planicies + paredão automático | **Mesa** de +75 m com paredões, rampa pelas estradas | 40+ (O Limiar) |
| Refúgio Fraturado + Catacumbas | Planicies | Platô baixo no pé de Fortedras | 1–10 / 10–20 |
| Velkaris | Planicies | Platô no sopé do Vale do Gelo Partido | 10–25 |
| Grimholt + Ossuário de Vael-Tor | Planicies | Platô; o Ossuário fica nas colinas ao norte, na borda da Carne Negra | 10–25 |
| Eremos + Ruas Invertidas + Lago da Névoa | Silenciosas | Planície baixa com o lago | 10–25 / 20–40 |
| Montanhas de Drakon | Montanhas | Maciço de até ~450 m com vale interno | — |
| Vale do Gelo Partido | Montanhas | Duas cristas com o vale no meio | — |
| Cordilheira de Aldran | Montanhas | Cordilheira leste–oeste de até 350 m | — |
| Planícies da Carne Negra | Corrompido | Ondulado com espinhos | 25–40 |
| Vale dos Portais Mortos | Corrompido | Península com cratera de frente para o **Vazio Rubro** (ilhota da fenda) | 25–40 |
| Pântano Sombrio | Pantano | Quase no nível do mar | — |
| Floresta Sombria / Bosque dos Sussurros | Floresta | Colinas onduladas | — |
| Deserto de Khar-Duum + Fornalhas | Deserto + Vulcanico | Dunas; vulcão de 170 m com cratera; Fornalhas no pé | 10–25 |
| Ilha de Rubicina — **Coração da Neblina** | Corrompido + Vulcanico | Ilha vulcânica com cratera | 40+ |
| Ruínas de Avaris — **Arraxis Prime** | Planicies | Ruínas no extremo sudeste | 55+ |
| Costa Quebrada | Costa | Falésia de 30 m | — |
| Praias, ilhas e fundo do mar | Costa | Faixa de 90 m; mar até −45 m | — |

> Os locais do Codex que não aparecem no mapa (Vale dos Portais, Coração da Neblina, Arraxis Prime, Vael-Tor, Catacumbas e Ruas Invertidas) receberam uma **posição proposta** em `poi[]`, com o motivo de cada uma. Para mudar, edite o `p` e rode o gerador de novo.

---

## Fluxo atual: base gerada + escultura à mão (`"mode": "base"`)

O relevo 100% procedural (níveis, picos, erosão, cânions, rios e estradas entalhados) ficou artificial. Desde 2026-11-30 o gerador entrega só a **base**, e o detalhe é esculpido no UE.

### O que a base tem

| Item | Como sai |
|------|----------|
| Costa | Contorno do mapa. A terra começa a +1,5 m na linha d'água e chega a **+6 m em 70 m**: nada fica rente ao mar. O mar desce suave até −45 m |
| Regiões | Altura por bioma, com transição de ~500 m: Pântano 7, Silenciosas 14, Planícies 24, Floresta 30, Corrompido 45, Deserto 55 m (`base.biome_m`) |
| Ondulação | Só grande (2,2 km ±10 m e 800 m ±3 m). Sem ruído fino |
| Montanhas | Domos e cristas largas nas `ranges` (até ~280 m), com sela nos `passes`. Sem picos nem terraços: o desenho das encostas é seu |
| Vulcões | Khar-Duum e Rubicina como cones suaves, sem cratera |
| Lago da Névoa | Bacia rasa. Desde 30/11 fica num platô plano ao norte do lugar original, a ~920 m (veja "Mar, costa e lago") |
| Cidades | Área plana no nível do entorno. Fortedras fica ~45 m acima, com borda suave |
| Pintura | **Uma camada Base por bioma** (9 camadas), transição larga. Praia (`Costa_Base`) até 35 m da água, neve (`Montanhas_Base`) acima de 230 m. A rocha das encostas é automática no material |
| Rios e estradas | **Não mexem no relevo.** São só guias (abaixo) |

### Guias no level (pasta `Arraxis_Guias` do Outliner)

- `Guia_Cidade_*`: texto dourado acima de cada cidade. `Guia_Ponto_*`: texto rosa em cada dungeon/ponto da lore. Os dois ficam ocultos no jogo.
- `Guia_Estrada_*`: splines simples com o traçado de cada estrada. Elas **não deformam** o terreno. O MCP só cria uma Landscape Spline por landscape, então as estradas de verdade são suas (abaixo).
- Para recriar os marcadores: `tools/ue/world_guides.py` (lê `out/guias.json`; apaga e recria).
- Para esconder tudo: clique no **olho** da pasta `Arraxis_Guias`.

### Passo a passo da escultura

1. **Salve o level** (Ctrl+S) com a base importada.
2. Importe os pesos da base: **Gerenciar → Importar**, com o **heightmap desmarcado**. Marque só as 9 camadas que têm arquivo em `out/weight/` (`*_Base`) e desmarque as outras.
3. **Crie uma Edit Layer para esculpir.** No painel **Edit Layers** do modo Landscape, clique com o botão direito → **Create Layer** e dê o nome **`Escultura`**. Selecione essa camada antes de esculpir.
   A base fica na camada de baixo. Se a base for regerada, o Claude importa só nela, e a sua escultura continua por cima.
   **Atenção:** testado em 30/11: o import do MCP sempre grava na **camada da base** (a primeira), qualquer que seja a camada selecionada. Por isso o que o Claude gera entra na base, e a `Escultura` nunca é tocada. Uma camada extra, como a `Mar`, fica vazia e pode ser apagada.
4. **Ordem recomendada** (do grande para o pequeno):

   | Etapa | Ferramenta (Sculpt) | Onde |
   |-------|---------------------|------|
   | Silhueta das montanhas | **Sculpt** (raio 3000–8000, força 0,3) e **Erosion**/**Hydro Erosion** depois | Drakon, Gelo Partido, Aldran: cristas, vales internos, trilhas de subida |
   | Níveis e paredões onde fizer sentido | **Flatten** (com *Use Slope Flatten* desligado) + **Ramp** para as subidas | Planalto de Fortedras, bordas do Corrompido e do Deserto |
   | Rebaixar áreas | **Sculpt** com Ctrl (abaixa) + **Smooth** | Cânion de Khar-Duum, Fenda dos Portais, Abismo da Carne Negra, Pântano |
   | Rios | **Landscape Splines** com *Raise/Lower Terrain* (leito) ou **Sculpt** com Ctrl e **Smooth** | Seguindo os vales que você criou |
   | Estradas | **Manage → Splines**: Ctrl+clique para pôr os pontos sobre `Guia_Estrada_*`, depois botão direito → **Apply Splines to Landscape**, com a camada `Classico_Estrada` no segmento | Ligando as cidades |
   | Ruído fino | **Noise** (força baixa) + **Erosion** | Só onde o jogador anda perto |

5. Pinte o detalhe (Sec, Solo, Detalhe de cada bioma) com o **Paint** por cima da Base.

> Para mostrar ao Claude o que você quer, esculpa e salve. Ele exporta o relevo (`export_heightmap`), compara com a base e ajusta a base de baixo (altura de região, montanhas) sem tocar na sua camada.

### Mar, costa e lago (relevo esculpido)

- **Nível do mar = Z do `Umbra_Oceano` = −191,73 m** (`sea_level_m` no layout). O oceano foi baixado para dar altura ao continente: a terra vai de ~95 m a ~700 m acima da água. Se mover o oceano, avise: o nível do mar entra na pintura e no fundo.
- **Fundo do mar e costa:** `tools/world/fix_seabed.py`:
  - lê o relevo exportado (`export_heightmap`) e a base;
  - troca o mar (o fundo antigo e o fosso) por um fundo em declive natural: faixa rasa de ~60 m e queda irregular até ~250 m abaixo da água;
  - faz a costa descer até a água numa faixa de até 400 m, alternando praia (~30%), encosta e falésia (~20%);
  - o resultado é somado à base, e a `Escultura` fica igual.
  ```
  py tools/world/fix_seabed.py <relevo_atual.raw> <base.raw> <saida_diferenca.raw> --sea -191.73
  ```
- **Lago da Névoa:** fica num platô plano a ~920 m ao norte do lugar original (o lugar antigo ficou sob o platô de Eremos).
  - Bacia de 7 m de profundidade, entalhada na base.
  - A água (`Umbra_Lago_Lago_da_Névoa`) fica em Z = 7626 cm, com escala 480 × 320.
  - Se esculpir em volta, deixe a margem acima de 76,3 m (absoluto), senão a água aparece fora da bacia.

### Altura reduzida (escala Z 0,65) e reparo do relevo (2026-12-03)

**Escala:** o relevo estava alto demais, com paredões enormes. O ator `Landscape` passou para **Scale Z = 130** (era
200) e **Location Z = −6710,55 cm** (era 0). O pivô é o nível do mar, que fica onde estava (−191,73 m). O heightmap
cru não mudou.
- **Para reverter:** nos **Details** do ator, volte para Scale Z 200 e Location Z 0.
- Ao reverter, a vegetação, os atores `Dressing_*`, os rios e as plaquinhas ficam na altura errada. Rode de novo
  `world_dressing.py` e `world_rivers.py`.
- Conversão: Z mundo (cm) = −6710,55 + 0,65 · (v − 32768) · 200/128, com `v` o valor u16 do heightmap.

**Reparo:** `tools/world/terreno_reparo.py <entrada.raw> <saida.raw> --k 0.65`, rodado sobre o `export_heightmap`. O
script faz cinco passos:

| Passo | O que faz |
|---|---|
| Picos | remove pontas isoladas (laplaciano > 5 m) |
| Círculos | tampa os 7 discos de artefato de pincel (lista `CIRCULOS`, em km) |
| Degraus | suaviza a escadinha em chão de até 15–25° e no fundo do mar |
| Rampas | liga cada platô isolado ≥ 0,04 km² à região andável com rampa de ≤ 26°, 12 m de largura e ≤ 250 m |
| Rios | entalha o leito dos rios de `out/zonas/rios.json` e grava `rios_reparo.json`, com as cachoeiras |

Resultado da rodada de 2026-12-03:
- 3 rampas, com 102 m, 136 m e 74 m;
- região andável principal de 22,4 km²;
- só a ilha SE (0,71 km²) fica isolada, cercada pelo mar, de propósito.

As imagens ficam em `D:\UmbraArt\terrain\world\out\analise_2026-12-03\`.

**Depois do reparo:**
1. Rios: rode `world_rivers.py` com
   `UMBRA_RIOS_JSON = "D:/UmbraArt/terrain/world/out/zonas/rios_reparo.json"`.
2. Vegetação: foi reassentada no chão, e as árvores em declive acima de 40° ou dentro d'água foram apagadas.

**Backups:**
- level: `/Game/Maps/Backup/Lvl_OpenWorldArraxis_bkp_2026_12_03`;
- relevo cru: `D:\UmbraArt\terrain\world\backup_level\2026-12-03\heightmap_antes_correcoes.raw`.

| Sintoma | Causa | Ação |
|---|---|---|
| Rampa reta demais | é gerada em linha | alise à mão com **Smooth**/**Erosion** |
| Disco fraco no chão | resto de artefato de pincel | **Smooth** com raio grande |
| Árvore flutuando depois de esculpir | a foliage não segue o relevo | Foliage → **Reapply** / **Snap to ground**, ou `world_dressing.py` |

### Material EDITÁVEL do terreno (atual, desde 2026-12-01) — tudo à mão no editor

**Assets** (`/Game/Environment/Terrain/Editavel/`):

| Asset | O que é |
|---|---|
| `MI_Umbra_LandscapeEditavel` | **o painel**: texturas (com miniatura), escalas, ângulos e cores |
| `M_Umbra_LandscapeEditavel` | grafo de nós normal, com `LandscapeLayerBlend` de 12 camadas |
| `Functions/MF_Umbra_Camada` | textura de chão: Cor/Normal/ORM, escala, cor e repetição maior à distância |
| `Functions/MF_Umbra_Rocha` | rocha projetada pelos 3 eixos |
| `Functions/MF_Umbra_Bioma` | base → encosta → rocha pelo ângulo do chão |
| `Textures/T_Umbra_Base_Cor`, `T_Umbra_Base_ORM` | padrão da camada `Base` (cinza médio, fosco) |
| `LayerInfo/` | 12 LayerInfo |

**Landscape (recriado em 2026-12-01):** o atual (`Landscape_1`) foi criado limpo, com o relevo
`heightmaps/mundo_v16.raw`.

**Edit Layers DESLIGADAS (desde 2026-12-02).** Com elas ligadas, a UE 5.6.1 tem o bug **UE-313488**: depois de
"Clear Layer" ou de pincelada grande, o merge das camadas deixa pesos fantasma (soma ≠ 1). Aparecem quadrados
escuros ou brilhantes, do tamanho de um componente. A Epic confirmou o bug e não há hotfix para a 5.6.1.
**Mantenha `Enable Edit Layers` desmarcado.** Se aparecer um quadrado brilhante, pinte por cima com a camada certa a
100%.

Backup do level de antes da recriação: `D:\UmbraArt\terrain\world\backup_level\`.

**Camadas de pintura** (Landscape → Paint): `Base`, `Planicies`, `Floresta`, `Pantano`, `Montanhas`, `Deserto`,
`Costa`, `Corrompido`, `Silenciosas`, `Estrada`, `Trilha` e `Rocha`.
- `Base` é o fundo neutro: cinza fosco por padrão. Na MI (grupo "19 Base") as texturas podem ser trocadas por
  arrastar. Onde ainda está cinza, falta pintar.
- Pintar um **bioma** aplica base, encosta e rocha automáticas pelo ângulo.
- `Estrada` e `Trilha` são texturas únicas.
- `Rocha` força rocha onde você pintar.

**Ligar as camadas (uma vez):**
1. Em **Target Layers**, clique **+** e dê o **nome exato** da camada.
2. Escolha o LayerInfo de mesmo nome em `/Editavel/LayerInfo/`.
3. Clique com o botão direito em `Base` e escolha **Fill Layer**. O mapa inteiro fica cinza, e você pinta os
   biomas por cima.

**Pintura inicial por imagem (opcional):** os PNGs de `D:\UmbraArt\terrain\world\out\pintura_inicial\` (soma = 255)
podem ser importados por **Gerenciar → Importar**, todas as camadas de uma vez, com o heightmap desmarcado.
**Não importe de novo depois de pintar à mão**, porque isso sobrescreve a sua pintura.

**Não faça por script:** ligar ou desligar as Edit Layers (só pelo checkbox **Enable Edit Layers** nos Detalhes:
por Python o editor cai) e exportar o ator Landscape inteiro em T3D (também derruba o editor).

**Trocar textura:**
1. Abra a MI e, no grupo do bioma (por exemplo "05 Deserto"), arraste do Content Browser para `Deserto Base Cor`,
   `Deserto Base Normal` e `Deserto Base ORM`.
2. Use o trio do **mesmo** asset do Fab/Megascans: `_B`/`_D` para a Cor, `_N` para a Normal e `_ORM`/`_ORDp`
   para a ORM.
3. Qualquer superfície baixada do Fab serve direto.

**Ajustes na MI:**
- `<Bioma> Encosta Inicio/Fim graus` e `<Bioma> Rocha Inicio/Fim graus`: a partir de que inclinação entram a
  encosta e a rocha. 40° é o limite de caminhada.
- `<…> Escala cm`: o tamanho de uma repetição.
- `<…> Cor Mult`: o tint.
- `Geral Longe`, `Geral Distancia cm`: o disfarce da repetição à distância.
- `Geral Rocha Contraste`, `Geral Rocha Borda Irregular graus`.

**Costa e fundo do mar automáticos (grupo "23 Costa e Mar" da MI, desde 2026-12-03).** Depois da mistura das
camadas, o `M_` põe areia na beira d'água e textura de fundo abaixo do mar. Isso **só age onde a pintura é `Base` ou
`Planicies`**: se você pintar outra camada (Costa, Rocha, Pantano...), a sua pintura prevalece.

| Slider | O que faz |
|---|---|
| `Mar Nivel cm` | altura da água (−19173) |
| `Praia Altura cm` / `Praia Suave cm` | até onde a areia sobe acima da água e a largura da transição |
| `Praia Borda Irregular cm` / `Praia Borda Escala cm` | quanto e em que tamanho a borda da areia ondula |
| `Praia Declive Max graus` | acima disso não entra areia (paredão fica rocha) |
| `Praia Intensidade` / `Fundo Intensidade` | 0 desliga cada parte |
| `Fundo Inicio cm` / `Fundo Suave cm` | quantos cm abaixo da água começa o fundo e a largura da transição |
| `Praia …` / `Fundo do Mar …` (Cor/Normal/ORM/Escala/Cor Mult) | texturas trocáveis por arrastar |

**Mudança estrutural:** abra o grafo (`M_` ou as `MF_`) e edite os nós. Por exemplo, para trocar a mistura de
uma camada para Height Blend, use o nó `LandscapeLayerBlend`.

**Regerar o material (só se preciso):** `tools/ue/build_terrain_editavel.py` com `steps` `["funcoes", "material"]`.
Isso **refaz o grafo e perde edições feitas nele**. Ajustes feitos na MI ficam. O script tira o material do
landscape durante a montagem e o recoloca no fim.

| Sintoma | Causa | Ação |
|---|---|---|
| Manchas escuras e brilhantes (às vezes com borda reta em blocos de ~1 km) | peso das camadas somando 50% (componente corrompido) | medir com `render_weightmap` por camada; se o pincel a 100% der 0,5, recriar o landscape (ver acima) |
| Terreno todo preto e brilhante | `Use Material Attributes` marcado no `M_` | desmarcar (o script já desmarca) |
| Áreas pretas sem textura | nenhuma camada pintada ali | **Fill Layer** em `Base` |

### Material automático do terreno (2026-12-01) — SUBSTITUÍDO pelo material editável acima

> Fica como reserva (`/Auto/MI_Umbra_LandscapeAuto`). Era controlado por script e por número de textura, não à mão.

A textura **não é mais pintada**: o `MI_Umbra_LandscapeAuto` escolhe sozinho pelo bioma da zona, pelo declive e
pela altura. Não há weightmaps para importar e nada se acumula. As 44 camadas antigas foram apagadas.

**Como funciona (o que o C++/material já faz, sem Graph):**
- **Bioma** vem da zona (`tools/world/zones.json` → `pintura`), com borda ondulada e transição de 48 m.
- **Por bioma:** base, encosta (por declive), detalhe (manchas), base baixa (abaixo de uma altitude: neve em
  cima / cascalho embaixo em Drakon; areia / grama na Costa), praia (até 2,5 m acima do mar), fundo do mar e
  leito de rio.
- **Paredão** começa em **40°** (o limite de caminhada da zone): rocha = "não dá para subir". São 3 rochas por
  bioma: A e B em manchas grandes, C em **faixas de estrato** pela altura. Cada uma tem escala e rotação
  próprias.
- **Estradas:** principal e trilha (secundárias + rampas das bancadas), com borda irregular e acostamento gasto.
- **Desempenho:** o chão é calculado no RVT (`RVT_Umbra_Landscape`, só as camadas com peso) e o paredão no passe
  principal. As 36 texturas ficam em 3 Texture Arrays (90 MB).

**Painel de controle: abra `/Game/Environment/Terrain/Auto/MI_Umbra_LandscapeAuto`.**
Mudou, aparece na hora. São 8 vetores por bioma, no grupo **"NN Bioma <nome>"**:

| Parâmetro | R | G | B | A |
|---|---|---|---|---|
| `<Bioma>_1_Camadas` | base | encosta | detalhe | base baixa |
| `<Bioma>_2_Escalas_cm` | base | encosta | detalhe | base baixa |
| `<Bioma>_3_Paredoes` | rocha A | rocha B (manchas) | rocha C (estrato) | escala cm |
| `<Bioma>_4_Estradas` | estrada principal | trilha | praia | escala cm |
| `<Bioma>_5_Regras_graus` | encosta começa | encosta completa | paredão começa | paredão completo |
| `<Bioma>_6_Altitude` | altitude m (0 = desliga) | suavidade m | cobertura do detalhe 0–1 | manchas de detalhe (m) |
| `<Bioma>_7_Tint_Chao` | cor × | | | — |
| `<Bioma>_8_Tint_Paredao` | cor × | | | altura do estrato (m) |

- **Camadas, rochas e estradas usam o número da textura** (a lista também aparece no tooltip do parâmetro):

  0 Wild Grass · 1 Fine Dirt · 2 Rock Cliff 4 · 3 Clover Grass · 4 Forest Floor · 5 Mossy Forest · 6 Mossy Cliff ·
  7 Wild Ferns · 8 Soil Mud · 9 Mossy Riverbed · 10 Mossy Ground 1 · 11 Fresh Snow · 12 Trampled Snow ·
  13 Tundra Gravel · 14 Rock Cliff 6 (ferrugem) · 15 Icy Road · 16 Rippled Sand 1 · 17 Windswept Sand ·
  18 Sandstone Cliff · 19 Desert Sand · 20 Rippled Sand 2 · 21 Coast Grass · 22 Rock Cliff 2 (calcário) ·
  23 Ground Gravel · 24 Dry Soil · 25 Fallen Leaves · 26 Rock Cliff 3 · 27 Cracked Mud · 28 Ground Rubble ·
  29 Mossy Ground 2 · 30 Icelandic Ground · 31 Lawn Grass · 32 Gravel Soil · 33 Arid Gravel ·
  34 Rock Cliff 5 (escura) · 35 Rock Cliff 1 (granito)
- **Globais** (grupo "00 Auto"):
  - `VariacaoMacro` (brilho em manchas grandes);
  - `ParedaoManchasM` (tamanho das manchas de rocha A/B);
  - `ParedaoRuidoGraus` (borda da rocha);
  - `EstradaBordaRuido`, `EstradaAcostamento` e `EstradaVariacao`;
  - `DetalheForca` e `DetalheSuave`;
  - `PraiaM`, `NivelMarCm` e `NormalForca`;
  - `FundoMarIdx` e `LeitoRioIdx`.
- **Depois de ajustar a MI, peça ao Claude um "ler_mi"**: os valores voltam para `tools/ue/terrain_biomes.json`.
  Assim, uma remontagem do material não perde o seu ajuste.

**Retoque pintado:** camadas No Weight-Blend em **Landscape → Paint → Target Layers**. Apagar com a borracha volta
ao automático.

| Camada | Efeito |
|---|---|
| `Ov_Grama` | força a base do bioma (tira rocha e terra) |
| `Ov_Terra` | força a encosta do bioma |
| `Ov_Rocha` | força as rochas do bioma (no deserto vira arenito) |
| `Ov_Estrada` | força a estrada do bioma |
| `Ov_Livre1` / `Ov_Livre2` / `Ov_Livre3` | pinta a textura escolhida em **`Livres_Texturas`** (R/G/B = número) e na escala de `Livres_Escalas_cm` |

Para ligar uma camada: **+** em Target Layers, nome exato, e o LayerInfo de mesmo nome em
`/Game/Environment/Terrain/Auto/LayerInfo/`.

**Regerar (Claude):**
1. `py -I tools/world/terrain_masks.py` gera biomas, caminhos e a prévia.
2. No editor, `build_terrain_auto.py` com `steps`:
   - `["mascaras"]` reimporta as máscaras;
   - `["material"]` remonta o master (solta e religa o landscape sozinho);
   - `["paleta_json"]` grava o JSON na MI e **sobrescreve** os ajustes feitos à mão;
   - `["ler_mi"]` traz a MI de volta para o JSON.
3. Para textura nova: cadastrar em `ue_imports`, acrescentar **no fim** de `auto.camadas`, rodar
   `pack_terrain_layers.py` e depois `["arrays"]`.

### Compactação de escarpas (`tools/world/compact_escarpas.py`)

- **Problema:** encostas largas de 40–55° (a "encosta morta") nas bordas de zona: não dá para andar e não lê como
  paredão.
- **O que a ferramenta faz:** entre o platô de cima e o de baixo, cria **um paredão único** e os platôs crescem.
  - Nenhum ponto andável vira não andável: a regra é garantida.
  - Estradas, rios, lago e costa ficam protegidos.
  - Faces com mais de 120 m de desnível (montanha) ficam como estão.
- **Uso:** `simular <relevo.raw>` gera números e imagens em `out/escarpas`. `aplicar <relevo.raw> <base.raw>
  <base_nova.raw>` grava a diferença na base, pelo fluxo incremental.
- **Aplicada em 2026-12-01:** gerou a base_v15. Andável 79,1 → 82,3%; encosta morta jogável 11,7 → 5,7%.

### Pintura a partir do relevo esculpido (`"mode": "paint"`) — APOSENTADA em 2026-12-01

> Substituída pelo material automático acima. Mantida só como registro. Não importe esses weightmaps de novo.

Gera **só os weightmaps**. O heightmap não é escrito.
1. Peça ao Claude para exportar o relevo (`export_heightmap` → `UmbraEternumUE/Saved/Heightmaps/mundo_atual.raw`, que é o `paint.heightmap` do layout).
2. Rode `py tools/world/gen_world.py`.
3. Importe os pesos de `out/weight/` (heightmap desmarcado), uma camada por arquivo.

| Onde | Camada |
|------|--------|
| Topo e plano | `<Região>_Base` |
| Encosta média (`sec_slope`) | `<Região>_Sec` |
| Pé de paredão (`talus_m`) | `<Região>_Solo` |
| Acima de `montane_m` (420 m) | `Montanhas_Sec` (grama de altitude) |
| Acima de `snow_m` (500 m) | `Montanhas_Base` (neve) |
| Costa nova, baixa e suave | `Costa_Base` (areia) |
| Fundo do mar | `Costa_Base` (raso) → `Costa_Solo` (fundo) |
| Paredão (> `cliff_slope`) | Rocha automática do material |

**Pintura mais contida (30/11):** Solo só no pé de paredão grande (faixa íngreme larga, `paredao_faixa`), na força `solo_forca` (0,5). Sec só em encosta de 22–35° (`sec_slope` 0,40–0,70).

**Texturas trocadas (30/11):** `Corrompido` Base **Mud 3**, Sec **Hell 9**, Solo **Mud 1** (antes Flesh 7, Hell 8, Burned Earth 1: o vermelho chapado); `Deserto_Sec` **Sand 3** (antes Desert 3). Para trocar: `terrain_biomes.json` → `py tools/textures/pack_terrain_layers.py` → `mi_only` no editor.

**Rocha dos paredões (30/11):** o material foi configurado para o mar em Z = 0. Com o oceano em −19173 cm, o `DepthStart` (−800) fazia quase toda a terra baixa ganhar rocha em encosta leve, e ela aparecia salpicada. Valores atuais na MI (modo `{"globals": {...}}` do `build_terrain_material.py`): `DepthStart` −19473, `AltitudeStart` 20827, `SlopeSoft` 0,3, `SlopeNoise` 0,08, `RockEdgeSharp` 2,0.

**Texturas (30/11, 2ª rodada):** Z14 pinta como `Costa` (areia de praia, escala de 5 m); `Deserto` base **MS Arid Soil 1** (terra árida) com manchas de **MS Dry Sand 1**; Z09 pinta como `Montanhas` (neve), com `Montanhas_Sec` **Snowy Grass 1**.

**Regra de estilo (30/11, decisão do usuário):** a **base é sempre clássica (Megascans)**. As estilizadas entram só como apoio: `Sec` em encostas, `Solo` no pé de paredão e **`Detalhe` em manchas pontuais nos planos** (`paint.detalhe`: cobertura e escala por bioma).
- **Não usar:** Cave Wall 1–9 e Mystical. Grama estilizada também não como base.
- **Neve:** Snow 1/2/3/8; grounds e gelos só em pontos.
- **Costa:** sem Beach 1, que tem água desenhada.
- **Folhas de miniaturas para escolher:** `D:/UmbraArt/terrain/world/out/texturas/` (A–F, mais `indice.json`).

| Bioma | Base (clássica) | Sec | Solo | Detalhe (manchas) | Rocha |
|-------|-----------------|-----|------|-------------------|-------|
| Planícies | MS Wild Grass 1 | MS Clover Grass 1 | MS Mossy Soil 1 | Grass 7 (5%) | MS Rock Cliff 2 |
| Floresta | MS Mossy Ground 1 | MS Wild Ferns 1 | MS Mossy Soil 1 | Grass 9 (6%) | MS Rock Cliff 1 |
| Pântano | MS Mossy Riverbed 1 | Swamp 5 | Mud 3 | Swamp 6 (15%) | MS Rock Cliff 3 |
| Montanhas (neve) | Snow 1 | Snow 8 | Snow Ground 4 | Ice 4 (6%) | MS Rock Cliff 2 |
| Corrompido | MS Mossy Ground 2 | Mud 2 | Burned Earth 3 | Cave Floor 11 (10%) | MS Rock Cliff 3 |
| Deserto | MS Arid Soil 1 | MS Dry Sand 1 | Desert 2 | Sand 4 (15%) | MS Rock Cliff 2 |
| Costa | MS Dry Sand 1 | Sand 6 | MS Arid Soil 1 | Beach 7 (6%) | MS Rock Cliff 1 |
| Silenciosas | MS Mossy Ground 2 | MS Lawn Grass 1 | MS Mossy Soil 1 | Grass 17 (6%) | MS Rock Cliff 3 |

**Rodada de 30/11 (3ª):**
- `max_layers_per_component` passou para **8**. Os cortes caíram de 120 para 19 componentes e somem os blocos retangulares.
- As regras globais de altitude (`montane_m`/`snow_m`) foram desligadas: a neve agora vem **só** da zona Z09 (`neve_zona_m` 320).
- Deserto: base **MS Dry Sand 1** com tinta dourada e encostas em **MS Arid Soil 1**.
- Tinta da costa reduzida, de 1,6 para 1,3.

**Neve em Drakon:** a zona Z09 só fica nevada acima de `paint.neve_zona_m` (240 m). Abaixo disso, transição para a grama clássica.

**Memória de vídeo:** o bioma Vulcânico e as camadas Clássicas sem uso (menos `Estrada`) foram desligados. O material caiu de ~45 para 33 camadas e de 54 para 30 conjuntos de textura.

**Bioma da textura por zona** (`paint.zonas = true`): cada zona usa o `pintura` dela em `zones.json`, com transição de `transicao_m` (60 m) na fronteira. Aldran e Drakon usam a grama das Planícies na base. Grama de altitude e neve continuam vindo da altura.

Rode de novo sempre que o relevo mudar bastante. A pintura manual feita por cima se perde na reimportação, então deixe os retoques de textura para o fim.

### Zonas, acessos, spots e spawns (`tools/world/sculpt_zones.py`)

**Zonas:** `tools/world/zones.json` define 14 zonas com polígono, nível, bioma e papel, e as conexões entre elas. As coordenadas estão em `px8` (1 px = 8 m a partir do canto do landscape).

| Zona | Nível | Zona | Nível |
|------|-------|------|-------|
| Z01 Refúgio Fraturado | 1–10 | Z08 Carne Negra e Ossuário | 25–40 |
| Z02 Coração de Arraxis (central) | 10–20 | Z09 Montanhas de Drakon | 15–30 |
| Z03 Velkaris e a Forja | 10–25 | Z10 Vale dos Portais Mortos | 25–40 |
| Z04 Floresta Sombria | 10–20 | Z11 Cordilheira de Aldran | 25–40 |
| Z05 Silenciosas e Eremos | 20–40 | Z12 Ruínas de Avaris | 55+ |
| Z06 Deserto de Khar-Duum | 10–25 | Z13 Ilha de Rubicina | 40+ |
| Z07 Grimholt e Pântano | 10–25 | Z14 Costa de Khar-Duum | 5–15 |

```
py tools/world/sculpt_zones.py mapa <relevo.raw>                         (só mapa + números, não muda nada)
py tools/world/sculpt_zones.py esculpir <relevo.raw> <base.raw> <base_nova.raw>
```

**Ponto de partida:** sempre o relevo exportado **antes** das zonas (`Saved/Heightmaps/mundo_r6.raw`). Assim cada rodada refaz tudo do zero, em vez de empilhar mudanças. A base resultante atual é `base_v5.raw`.

**O que `esculpir` faz, em ordem:**
0. **Relevo grande:**
   - `mover_ilha`: Rubicina foi afastada ~470 m para sudeste, e o fundo do mar no lugar antigo foi refeito;
   - `expandir`: a costa de Z10, Z09, Z08 e Z12 avança sobre o mar, com a terra nova subindo devagar até `teto_m`, nunca acima da terra vizinha mais 5 m, e uma plataforma rasa fora da costa nova;
   - `mover_macico`: leva o que sobe acima do chão do entorno (interpolado das bordas) para outro lugar. Drakon foi ~560 m para o norte e a crista da Carne Negra ~400 m, liberando a frente das zonas. As feições da Carne Negra e os pontos do Ossuário e das Planícies foram juntos (`_movido` no JSON evita mover duas vezes);
   - `suavizar`: todo penhasco com desnível local acima de 40 m (janela de 120 m) vira encosta de ~35°. Degraus menores ficam. Cidades e o lago não mudam.
   - `encostas`: só nas encostas (inclinação acima de 0,15), desloca o relevo de lado até ~16 m (quebra os contornos concêntricos dos degraus) e cava ravinas rasas de até 2,5 m. Os planos e os paredões ficam como estão.
1. **Relevo desenhado** (`relevo` no zones.json), cada item escrito à mão:
   - Costa de Khar-Duum: linha de costa ~250 m mais ao sul, praia de 0–4 m e planície subindo devagar até emendar no deserto;
   - patamar das Ruínas de Avaris;
   - pátio do Ossuário e duas brechas na crista da Carne Negra;
   - duas agulhas (marcos visuais);
   - cratera das Planícies da Carne Negra.
2. **Spots por zona** (`spots_por_zona`): clareira, mirante, depressão, arena e rochedo. Ficam em chão plano, longe de cidades, passagens, lagos (`evitar`) e uns dos outros.
3. **Acessos:**
   - cada conexão liga o **maior pedaço andável** de cada zona;
   - pedaços ilhados dentro de uma zona ligam ao pedaço já conectado mais perto;
   - **passagens largas** (34 m) com no máximo 30% de inclinação, sem ziguezague, com borda irregular e uma curva suave no meio;
   - **reparo:** depois das passagens, confere a ligação real e liga qualquer pedaço grande (≥ 0,05 km²) que ainda esteja ilhado;
   - as laterais nunca passam de 50% de inclinação, para a rampa não virar vala;
   - **nunca cruzam o mar** (as ilhas ficam separadas) e não entram na área protegida do lago.
3c. **Estradas com greide (rodam ANTES das passagens; são a espinha dos acessos):**
   - O A* cobra a inclinação do **próprio trajeto** (desnível do passo dividido pelo comprimento). Acima de `greide_max` (20%) fica `mult_ingreme` vezes mais caro, então a estrada atravessa a encosta em diagonal e faz **ziguezague sozinha** onde precisa.
   - Paredão acima de `paredao_max` só é cruzado se não existir outra rota.
   - O perfil da estrada é ajustado ao greide máximo, com corte e aterro limitados a `corte_max_m` (14 m), para não abrir trincheira. As laterais crescem até `ombro_max_m` com no máximo 50%.
   - O `caminhos.json` traz, por estrada, `greide_max_pct`, `corte_max_m` e `aterro_max_m`: é o relatório de subidas e descidas.
   - As passagens largas só entram onde a estrada não chegou.
   - O destino de uma estrada pode ser uma coordenada `px8` (por exemplo, Topo de Drakon e Praia de Khar-Duum).
3d. **Caminhos (esboço, versão anterior):**
   - `caminhos.lista` traz a rede de trilhas (os nomes vêm do `guias.json`);
   - o traçado é um A* pelo relevo: inclinação acima de `incl_max` (~20°) custa muito mais, água e lago são proibidos, e trecho já usado custa menos, para as trilhas se juntarem;
   - **principais** (6 m): Refúgio → Fortedras, e Fortedras → Velkaris, Grimholt, Ferrotaça, Torre de Vigia → Avaris; Refúgio → Eremos;
   - **secundárias** (4 m): Catacumbas, Ossuário, Carne Negra, Vale dos Portais e Fornalhas;
   - o leito é nivelado de lado, até `leito_max_m` (2,5 m);
   - a pintura vai na camada `Classico_Estrada` (o `gen_world` lê o `paint.caminhos`), e o traçado sai em `out/zonas/caminhos.json`, que serve de guia para as Landscape Splines de verdade.
4. **Validação:** mostra a % do chão de cada zona ligada à rede principal (inclinação abaixo de 40°).
5. **Spawns:** pontos planos a cada ~140 m, até 20 por km², fora de cidades e rampas. Clareiras e arenas ganham um grupo de 3 (acampamento). Cada ponto tem zona, nível, bioma e uma sugestão de criatura.
6. **Saída:**
   - a base nova (base + diferença), que o Claude importa e confere com `export_heightmap`;
   - em `D:/UmbraArt/terrain/world/out/zonas/`: `mapa_acessos.png`, `acessos.json`, `spots.json`, `spawns.json` e `zonas.json`.

**No level** (pasta `Arraxis_Guias`, tudo oculto no jogo):

| Marcador | Aparência |
|----------|-----------|
| `Guia_Zona_*` | Nome da zona, branco e grande |
| `Arraxis_Guias/Spots/Guia_Spot_*` | Azul-claro |
| `Arraxis_Guias/Spawns/Guia_Spawn_*` | Vermelho: "x criatura nv faixa" |

Para recriar: `tools/ue/world_guides.py` com `zonas`, `spots` e `spawns` em `UMBRA_GUIDES_ARGS`.

> Os spawns são **pontos de referência**, não NPCs. Para virarem spawns reais no servidor, eles vão para `npc_instances` pelo Manager, numa feature futura que converte o `spawns.json`.

| Sintoma | Causa | Ação |
|---------|-------|------|
| Rampa vira vala ou dique que corta caminho | Ombro curto num corte/aterro grande | Já tratado: o ombro cresce até 90 m. Se aparecer, suavize com **Smooth** na `Escultura` |
| A água do lago aparece fora da bacia | Alguma edição baixou a margem | Coloque o lago em `evitar` com `protege_rx_m`/`protege_ry_m`; a área protegida volta ao relevo original |
| Texturas não mudaram depois da remontagem completa do material (ex.: verde-limão antigo continua) | A MI já existente guardava as texturas antigas; só o master mudava | Já corrigido: o build completo chama o `mi_only` no fim. Em versão antiga, rode `{"mi_only": True}` |
| Cor da textura clássica não combina (ex.: areia avermelhada) | O albedo Megascans é escuro e dessaturado | Ajuste a tinta da camada: `{"globals": {"tints": {"Deserto_Base": [r, g, b]}}}` (multiplica o albedo, sem recompilar) |
| Retângulos de textura no limite dos componentes | Componente com mais camadas que `max_layers_per_component` (6): as mais fracas são cortadas | O Detalhe é cortado primeiro. Se ainda aparecer, reduza a cobertura do Detalhe naquele bioma |
| Uma zona continua ilhada | O pedaço tem menos de 0,03 km² ou fica do outro lado do mar | Junte com **Sculpt**, ou adicione uma conexão em `zones.json → conexoes` |

### Montanhas em bancadas (`tools/world/mountain_benches.py`) — padrão esculpido pelo usuário em Velkaris

As montanhas viram **bancadas em anel seguindo as curvas de nível** (piso plano, paredão entre níveis), ligadas por **rampas de encosta** que cortam o paredão na diagonal, não reto contra ele.

**Princípios de level design de MMO aplicados:**
- **Espiral de progressão:** sobe conforme o nível, com um marco no topo (como a progressão em espiral das Dragon Isles de WoW).
- **Nunca um caminho sinuoso único:** patamares de 3 ha ou mais ganham uma **segunda ligação** (volta). Zonas com uma trilha só são a crítica clássica a Nektulos (EQ2).
- **Terreno legível:** as rampas são pintadas como trilha.
- **Medidas:** patamares de **30 m** de largura (combate em grupo), níveis a cada **45 m** de altura e rampas de **14 m** com até **25%** de greide.

```
py tools/world/mountain_benches.py <relevo_atual.raw> <base_atual.raw> <base_nova.raw>
py tools/world/refit_rivers.py     <relevo_atual.raw> <base_atual.raw> <base_nova.raw>   (rios no relevo novo)
```

- **Configuração:** `zones.json → bancadas`.
  - `montanhas`: centro, raio, setores em graus (0 = leste, 90 = sul), `espaco_m`, `largura_m`.
  - `ligar_zonas`, `greide`, `largura_rampa_m`, `volta_min_ha`.
- **Saída:** `out/zonas/bancadas.json` (rampas, patamares de 2 ha ou mais, entradas de caverna) e `mapa_bancadas.png`. O `dressing.py` põe acampamento ou obelisco nos patamares e portões de pedra (`SM_gate_stone`) como entradas de caverna.
- **Resultado em 30/11:**
  - Velkaris (as bancadas do usuário) passou de 5 pedaços para **97,9%** do chão ligado.
  - Novas bancadas: Drakon (9 níveis, face sul), Aldran (7, norte e sul), flanco leste de Eremos (8) e Carne Negra (3, face sul).
  - **45 rampas** (9 delas são voltas), com greide médio de 21%.
  - Os rios foram retraçados e as quedas viraram cascatas (15 cachoeiras).

**Fluxo atual, incremental:** o pipeline não refaz mais do zero (o `Saved/Heightmaps` foi apagado por um rebuild).
1. O usuário **esconde a `Escultura`** e o Claude exporta a base.
2. Relevo atual = base + escultura.
3. As operações rodam no relevo atual e a diferença é somada **só na base**.
4. O usuário mostra a `Escultura` de novo.

As bases ficam guardadas em `D:/UmbraArt/terrain/world/heightmaps/`.

### Vegetação e marcos (`tools/world/dressing.py` → `tools/ue/world_dressing.py`)

**Fora do UE:** `py tools/world/dressing.py` calcula, a partir do relevo exportado, das zonas, das estradas e dos spots:
- `out/dressing/foliage.json`: orçamento fixo de instâncias por zona (~6.400 no total), para a GPU integrada;
- `out/dressing/marcos.json`: ruínas, portais, farol, ossadas, obeliscos;
- `out/dressing/preview.png`.

**Regras de colocação:**
- nada na água, nas estradas (12 m), nas cidades (200 m), nos spots (40 m) nem no lago;
- árvores em inclinação até ~24°, em bosques (manchas de ruído); arbustos nas bordas dos bosques; rochedos nas encostas;
- os abetos de Drakon só abaixo da neve.

| Zona | Vegetação |
|------|-----------|
| Z04 Floresta | Faia de floresta densa (`/Game/EuropeanBeech/...Forest_01/03_PP`, escala 0,4–0,55) + arbustos |
| Z01/Z02/Z03 | Faias isoladas (`Field_01_PP`) e bosques; abetos em Velkaris |
| Z07 Pântano, Z05 | Árvores mortas (`/Game/Valley_Gul/Meshes/SM_Lord_Tree_Old_1/2`) + arbustos |
| Z09 Drakon, Z11 Aldran | Abetos (`/Game/PN_interactiveSpruceForest/.../spruce_full_0x_low`, escala 1,2–2,0) |
| Z08/Z10/Z12/Z13 corrompidas | Árvores mortas |
| Todas | Rochedo Megascans (`Nordic_Boulder`) nas encostas |

**Marcos (atores `Dressing_*`, pasta `Arraxis_Dressing`):**

| Onde | O quê |
|------|-------|
| Arena (spot) | Anel de 6 colunas (`SM_Column_Circle`) |
| Clareira (spot) | Fogueira de acampamento (`SM_Fireplace_1`) |
| Mirante (spot) | Obelisco (`/Game/Necropolis/.../SM_obelisk`) |
| Depressão (spot) | Rocha (`SM_Rock_1`) |
| Vale dos Portais | 3 portais em arco (`SM_gate_arch`) + 5 colunas quebradas |
| Ossuário de Vael-Tor | Pilhas de ossos e esqueletos |
| Ruínas de Avaris | 2 muralhas, 2 torres em ruína, 3 muros e 2 estátuas |
| Costa de Khar-Duum | Farol (`SM_Wall_Castle_Tower` ×3) + 2 muros |
| Rubicina (cratera) | 4 obeliscos + 4 gárgulas na borda |

**No UE:** `tools/ue/world_dressing.py` cria os `FT_Umbra_<tipo>` em `/Game/Environment/Foliage`, com corte por distância (árvores ~450 m, rochedos ~320 m, arbustos ~120 m). Ele apaga **só** as instâncias desses tipos e os atores `Dressing_*`, e recria. Foliage pintado à mão com outros tipos não é tocado.

> Marcos e árvores são o **esboço** para você refinar: mover, girar, trocar mesh ou apagar à vontade. Se rodar o script de novo, ele recria os `Dressing_*`; o que for ajustado à mão deve ser renomeado (tirar o `Dressing_`) para não ser apagado.

### Voltar ao gerador antigo

Use `"mode": "procedural"` (ou `"base"` para a base suave) no `world_layout.json`. As seções 3 e 4 abaixo descrevem esse modo, e os blocos `tiers`, `erosion`, `roads.routing` etc. só valem nele.

---

## 0) Pré-requisitos

1. Python 3 com numpy e Pillow (os mesmos do empacotador de texturas).
2. Material de biomas com a camada **`Classico_Estrada`** (placeholder `MS Arid Soil 1`). Ele precisa ser regerado com um level **sem landscape** aberto (§5.3 do guia de biomas).
3. LayerInfo de cada camada listada em `relatorio.json` → `camadas_pct`. A nova é `Classico_Estrada`.

---

## 1) Gerar

1. Preview rápido (~2,5 min, só a grade de 4 m):
   ```
   py tools/world/gen_world.py --preview
   ```
2. Confira em `D:/UmbraArt/terrain/world/out/preview/`:
   - `sobre_o_mapa.png`: biomas e relevo **por cima do mapa**, com estradas (amarelo), rios (azul), cidades (círculos) e POIs (rosa);
   - `biomas_relevo.png`: o mundo inteiro, de cima;
   - `altura.png`: altura em cinza.
3. Final (~5–10 min, resolução cheia):
   ```
   py tools/world/gen_world.py
   ```
   O resultado sai em `out/heightmap_8129.png` e `out/weight/*.png`.

## 2) Importar no UE

1. Abra o **`Lvl_OpenWorldArraxis`**. Se já existir um landscape de teste, selecione e apague (o `RVT_Umbra_Landscape_Volume` fica).
2. Modo Landscape (**Shift+2**) → **Gerenciar** → **Novo** → **Importar do arquivo**:
   - **Heightmap File:** `D:/UmbraArt/terrain/world/out/heightmap_8129.png`
   - **Material:** `MI_Umbra_Landscape_Mundo`
   - **Location:** `0, 0, 0` (o mar fica em Z = 0). **Scale:** `100, 100, 200`
   - Conferir: **Section Size** `127x127`, **Sections Per Component** `2x2`, **Components** `32 x 32`, resolução `8129 x 8129`
   - **Enable Edit Layers:** ligado
3. Em **Camadas**, clique no ícone ao lado (**Create Layers from Assigned Materials**) para a lista vir do material. Para cada camada com arquivo em `out/weight/`:
   - **Layer Info:** o `<Camada>_LayerInfo` de `/Game/Environment/Terrain/LayerInfo/`
   - **File:** `out/weight/<Camada>.png`

   Camada sem arquivo fica vazia.
4. **Import**. Aguarde os shaders compilarem e não mexa no editor enquanto a barra roda (GPU integrada).
5. Oceano: o plano `Umbra_Oceano` (material `/Game/Environment/Terrain/Water/M_Umbra_OceanSimple`, Z = 0, 25 km, sem colisão) já está no level. É provisório e opaco; o plugin Water fica para depois.
6. Peça ao Claude o `only_level` (ajusta a caixa do RVT para ±512 m) e **salve o level** (Ctrl+S).

> **Máximo de camadas pintadas por componente:** em Details do landscape, use `5`. O gerador já respeita esse limite: em cada componente ficam as 5 camadas mais fortes, e a camada cortada some aos poucos antes da borda.

---

## 3) O que o script faz no modo procedural (`"mode": "procedural"`)

| Etapa | Como |
|-------|------|
| Costa | Cores do mapa (mar escuro/azul) − cortes (legenda, título, névoas) + preenchimentos (montanhas cinza, áreas pálidas). Buracos fechados por flood fill; ilhotas pequenas removidas; contorno quebrado com ruído (`coast_warp_m`) |
| Regiões | Voronoi suave das `biome_seeds`, com borda ruidosa (`warp_m`) e transição de `border_m` |
| Relevo por bioma | `terrain_by_biome`: altura base + ondulação; dunas no deserto; espinhos no corrompido |
| **Níveis (tiers)** | `tiers`: o mapa é dividido em células de ~480 m; cada uma recebe um nível múltiplo de `step_m` (35 m) pela altura desejada da região (`biome_m`: Pântano 8, Silenciosas 28, Floresta 55, Planícies 70, Corrompido 95, Deserto 105 m) + subida para o interior; 35% das células sobem/descem um degrau. Bordas viram **paredão** (`cliff_w_m`) ou **rampa** (`ramp_w_m`, em `ramp_cover` das bordas). A terra fica em média ~100 m acima do mar |
| Costa | `tiers.coast`: **falésia** (`cliff_m`) na maior parte e **praias** em `beach_cover` da costa (rampa de `beach_ramp_m`) |
| Cânions e bacias | `canyons` (polilinha, `depth_m`, `floor_m`, `wall_m`) e `basins` (`c`, `r_px`, `depth_m`): áreas bem rebaixadas com paredes íngremes |
| Relevo geral | `relief` (ondulação do continente, ~2,6 km) + `hills_m` por bioma (colinas de 1–1,6 km); mínimo suave acima do nível do mar |
| Maciços exploráveis | `ranges`: **planalto** largo (`massif_px`, `uplift_m`) com sopé andável, **picos** só em parte dele (`peak_px`, `peak_m`, `peak_cover`), **terraços** em manchas (`terrace_m`) e **passos** (`passes`) que rebaixam a crista para trilhas e estradas. Bioma Montanhas acima de `montane_start_m`; neve só acima de ~300 m |
| Erosão | `erosion`: stream power implícito numa grade de 16 m (priority-flood para a água sempre achar o mar) + difusão de encosta. Abre vales e ravinas (até ~120 m de entalhe) |
| Vulcões/crateras | `cones` (bioma Vulcanico) |
| Costa | Praia (bioma Costa) até 90 m da água e abaixo de 7 m; falésia em `cliff_coasts`; mar descendo até −45 m. Canais finos do mapa (rios/brasões) fechados por `closing_px`; cidades sempre em terra |
| Rios | Saem da **drenagem da erosão**: bacia acima de `min_area_km2` vira leito escavado com margem `Classico_SoloMusgo`. Lago da Névoa em `lakes` |
| Cidades | Platô aplainado no nível do entorno + `rise_m`. Fortedras é mesa com paredão |
| Estradas | **Roteadas** (A*) entre os pontos de `roads.list[].pts`: evitam encosta acima de `max_slope`, mar e travessias de rio, e usam os passos. Traçado simplificado + curva Catmull-Rom; perfil suavizado com rampa máxima `max_grade` (corte/aterro suave, sem vala) |
| Papéis | Base / Sec / Solo / Detalhe em manchas de ruído (`roles`). Solo puxa para lugares úmidos; nas montanhas, Sec embaixo e Detalhe (gelo) no alto |
| Limite por componente | Máximo de 5 camadas, com prioridade para as Bases, a estrada e a margem de rio; o papel cortado vai para a Base do mesmo bioma |
| Pesos | Soma 255 em todo pixel, então o problema do "terreno sem pintura" não existe |

## 4) Mudar o mundo

Todas as coordenadas são em **pixels do mapa rotulado** (1536×1024; x = leste, y = sul). Abra o mapa num editor de imagem para ler as posições.

| Quero... | Edite em `world_layout.json` |
|----------|------------------------------|
| Mover ou criar região | `biome_seeds.seeds[]` (`biome`, `p`, `r` = tamanho relativo) |
| Montanha mais alta, larga ou comprida | `ranges.list[]` (`spine`, `massif_px`, `uplift_m`, `peak_px`, `peak_m`, `terrace_m`) |
| Mais/menos degraus, platôs maiores, mais rampas | `tiers.step_m`, `tiers.cell_m`, `tiers.ramp_cover` |
| Região mais alta/baixa | `tiers.biome_m.<Bioma>` |
| Rebaixar uma área (cânion/bacia) | `canyons[]` / `basins[]` |
| Passagem por uma cordilheira | `passes.list[]` (`c`, `r_px`, `depth_m`) |
| Vales mais fundos / menos erosão | `erosion.k` e `erosion.iterations` |
| Cidade/platô | `plateaus.list[]` (`c`, `r_m`, `rise_m`, `mesa`) |
| Estrada | `roads.list[]` (`pts` = pontos de passagem; o traçado entre eles é calculado), `roads.routing` |
| Rios (mais/menos) / lago | `rivers.min_area_km2` / `lakes[]` |
| Ilha nova | `land.fill_circles[]` ou `fill_polys[]` |
| Tirar terra que o mapa inventou | `land.cut_rects[]` / `cut_polys[]` |
| Relevo geral de um bioma | `terrain_by_biome.<Bioma>` |
| Distribuição dos papéis | `roles` (`coverage`, `scale_m`, `alt_below`, `alt_above`, `wet`) |
| Mundo maior | `map_to_world.meters_per_px` (e `landscape.resolution` se o landscape mudar) |

Depois de editar: `--preview` → conferir → geração final → **reimportar**: os pesos pela tela **Gerenciar → Importar** (heightmap desmarcado) e o relevo pelo Claude via MCP (`heightmap_8129.r16`). Use **Gerenciar → Importar** no landscape existente, com os mesmos arquivos. Isso substitui heightmap e pesos, então pintura manual feita por cima se perde. Faça os retoques à mão só no fim. Se quiser mostrar uma ideia esculpindo, o Claude exporta o relevo do editor (`export_heightmap`) e compara com o gerado para transformar a ideia em regra.

## 5) QA

| Cenário | Esperado |
|---------|----------|
| Voo por cima do continente | Silhueta igual ao mapa; cidades em platôs; Fortedras numa mesa com paredões de rocha |
| Encostas de Drakon/Aldran | Rocha automática nas encostas, neve no alto |
| Pintar uma camada qualquer | Só muda onde o pincel passa (sem quadrado inteiro mudando) |
| Estradas | Faixa de terra contínua ligando as cidades, terreno aplainado em volta |
| Litoral | Praia de areia descendo para o mar; Costa Quebrada em falésia |
| PIE com 2 players | Spawn/teleporte nas cidades sem cair; colisão bate com o visual |
| Base (modo `base`) | Nenhum ponto de terra rente à água (mínimo ~6 m a 70 m da costa); sem degraus, platôs ou picos gerados; uma textura por região, com transição larga |
| Edit Layer `Escultura` | Esculpir nela e pedir ao Claude para regerar a base: a escultura continua por cima |

## 6) Troubleshooting

| Sintoma | Causa | Ação |
|---------|-------|------|
| Terreno degrau/serrilhado | Heightmap de 8 bits ou escala Z errada | Usar o `heightmap_8129.png` (16 bits) e escala Z **200** |
| Relevo achatado ou alto demais | Escala Z diferente da do layout | Escala Z = `landscape.scale_z` (200). Já importou com 100? Selecione o landscape → Details → **Scale Z = 200** (o relevo se ajusta sozinho) |
| Reimportei o heightmap e o relevo **não mudou** (continua o antigo) | Na tela **Gerenciar → Importar**, com edit layers, o heightmap não chegou ao relevo visível (os pesos entram, a altura não) | Peça ao Claude: ele importa `out/heightmap_8129.r16` pelo MCP (`edit_landscape import_heightmap`) e confere exportando o relevo de volta. Os pesos continuam pela tela Importar |
| Terreno sem pintura depois de importar (pesos 0) | A lista de **Camadas** ficou vazia na importação | **Gerenciar → Importar** no landscape existente, só weightmaps, com o ícone de Camadas e um arquivo por camada |
| Uma camada aparece cinza/xadrez | LayerInfo faltando ou camada sem arquivo | Criar o LayerInfo e reimportar com o arquivo |
| Recorte reto de textura na borda de componente | Componente com mais de 5 camadas, corte inevitável | Afastar as sementes de região (menos biomas se encontrando) ou aceitar; retocar à mão no fim |
| Pintura some em morro alto | Caixa do RVT antiga (±266 m) | `only_level` com o landscape novo e salvar o level |
| Costa com pedaço errado | Cor do mapa confundiu mar e terra | `cut_rects`/`cut_polys` ou `fill_polys` no layout |
| Editor cai na importação | GPU integrada compilando o material em todos os componentes | Importar com o editor recém-aberto, sem outros levels/assets abertos; esperar a barra de shaders |
| Esculpi e a regeração da base apagou tudo | A escultura estava na mesma Edit Layer em que a base é importada | Esculpir sempre na camada `Escultura`. O Claude importa só na camada de baixo |
| Os textos-guia aparecem no jogo | Marcador criado à mão sem *Hidden in Game* | Rodar de novo o `tools/ue/world_guides.py` ou marcar **Actor Hidden In Game** |
| `AVISO: camada X não existe no material` | Camada desligada/ausente em `terrain_biomes.json` | Ligar a camada e regerar o material (level sem landscape) |

## 7) Referência

- Gerador: `tools/world/gen_world.py`
- Layout: `tools/world/world_layout.json`
- Material e camadas: `tools/ue/build_terrain_material.py`, `tools/ue/terrain_biomes.json`, `docs_main/GUIA_TERRENO_BIOMAS_UE561.md`
- Lore: Codex Umbrium (§6 Geografia, §24 Dungeons e Raids)

**Fim do guia.**
